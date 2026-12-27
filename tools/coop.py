"""Launch a shared game on a trusted LAN."""
import argparse
from http.server import BaseHTTPRequestHandler, HTTPServer
import ipaddress
import io
import os
from pathlib import Path
import re
import secrets
import subprocess
import tempfile
import time

from PIL import Image

PAGE = Path(__file__).with_suffix('.html').read_bytes()
INPUT = re.compile(r'input/([1-9][0-9]{0,19})/(click/([0-9]{1,5})/([0-9]{1,5})|up|down|cancel|deck|map|focus|log|draw|discard|exhaust|end)')


# 继承 HTTPServer 复用连接接收与请求调度。房间路径和访问前缀保存在服务器实例上，多个请求才能共享同一局的配置。
class GameServer(HTTPServer):
    def __init__(self, address, room):
        super().__init__(address, Room)
        self.room = room
        self.prefix = '/' + secrets.token_urlsafe(24) + '/'
        self.timeout = .5
        self.player = None
        self.expires = 0
        self.revision = None
        self.frame_time = 0

    def release(self):
        self.player = self.revision = None
        (self.room / 'command').unlink(missing_ok=True)
        for frame in self.room.glob('frame-*.png'):
            frame.unlink(missing_ok=True)


# 继承 BaseHTTPRequestHandler 复用 HTTP 报文解析。请求处理器只负责当前请求，跨请求的房间状态从关联的服务器取得。
class Room(BaseHTTPRequestHandler):
    timeout = 3

    def log_message(self, *args):
        pass  # Keep invitation tokens out of logs.

    def reply(self, code, body=b'', mime='text/plain', revision=None, mode=None):
        self.send_response(code)
        self.send_header('Content-Type', mime)
        self.send_header('Content-Length', str(len(body)))
        self.send_header('Cache-Control', 'no-store')
        self.send_header('Referrer-Policy', 'no-referrer')
        self.send_header('X-Frame-Options', 'DENY')
        if revision is not None:
            self.send_header('X-Revision', revision)
            self.send_header('X-Scene', mode)
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        server = self.server
        if self.path == server.prefix:
            return self.reply(200, PAGE, 'text/html; charset=utf-8')
        if self.path != server.prefix + 'frame':
            return self.reply(404)
        player = self.headers.get('X-Player', '')
        if not re.fullmatch('[0-9a-f]{32}', player):
            return self.reply(403)
        now = time.monotonic()
        if now >= server.expires:
            server.release()
        if server.player and server.player != player:
            return self.reply(409)
        server.player, server.expires = player, now + 8
        frame = next(server.room.glob('frame-*.png'), None)
        if frame is None:
            (server.room / 'request').touch()
            return self.reply(204)
        _, revision, mode = frame.stem.split('-')
        try:
            if time.time() - frame.stat().st_mtime > 2:
                return self.reply(204)
            with Image.open(frame) as image:
                image.thumbnail((1280, 720))
                compressed = io.BytesIO()
                image.convert('RGB').save(compressed, 'JPEG', quality=85)
        except OSError:
            return self.reply(503)
        finally:
            frame.unlink(missing_ok=True)
            (server.room / 'request').touch()
        server.revision, server.frame_time = revision, now
        self.reply(200, compressed.getvalue(), 'image/jpeg', revision, mode)

    def do_POST(self):
        server = self.server
        now = time.monotonic()
        if (not self.path.startswith(server.prefix) or not server.player or
                self.headers.get('X-Player') != server.player or now >= server.expires):
            return self.reply(403)
        path = self.path[len(server.prefix):]
        if path == 'leave':
            server.release()
            return self.reply(204)
        match = INPUT.fullmatch(path)
        if not match or (match[3] and max(int(match[3]), int(match[4])) > 10000):
            return self.reply(400)
        command = server.room / 'command'
        if match[1] != server.revision or now - server.frame_time > 2 or command.exists():
            return self.reply(409)
        temp = command.with_suffix('.tmp')
        temp.write_text(match[1] + ' ' + match[2].replace('/', ' '), encoding='ascii')
        temp.replace(command)
        server.revision = None
        self.reply(204)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('address', type=ipaddress.IPv4Address)
    parser.add_argument('game', type=Path, nargs='?', help='默认查找本仓库的 Debug 可执行文件')
    parser.add_argument('--training', action='store_true', help='直接进入不读写旅程的实战训练')
    args = parser.parse_args()
    networks = ['10.0.0.0/8', '172.16.0.0/12', '192.168.0.0/16', '127.0.0.0/8']
    if not any(args.address in ipaddress.ip_network(n) for n in networks):
        parser.error('请指定本机的局域网 IPv4 地址')
    root = Path(__file__).resolve().parents[1]
    game = args.game
    if game is None:
        if os.name == 'nt':
            game = next((root / 'win-build').glob('**/Debug/SlayTheLimit.exe'), None)
        else:
            game = root / 'mac-build/bin/SlayTheLimit/Debug/SlayTheLimit.app/Contents/MacOS/SlayTheLimit'
    if not game or not game.is_file():
        parser.error('请先构建 Debug，或在地址后指定游戏可执行文件路径')
    game = game.resolve(strict=True)
    with tempfile.TemporaryDirectory() as folder, GameServer((str(args.address), 8765), Path(folder)) as server:
        active = server.room / 'active'
        active.touch()
        env = dict(os.environ, SLAY_COOP_DIR=folder)
        if args.training:
            env['SLAY_COOP_TRAINING'] = '1'
        process = subprocess.Popen([str(game)], cwd=game.parent, env=env)
        print(f'http://{args.address}:8765{server.prefix}', flush=True)
        try:
            while process.poll() is None:
                server.handle_request()
        except KeyboardInterrupt:
            pass
        finally:
            active.unlink(missing_ok=True)
