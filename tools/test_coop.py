import tempfile
import unittest
from http.client import HTTPConnection
from pathlib import Path
from threading import Thread

from PIL import Image
from coop import GameServer


# 继承 unittest.TestCase 让测试运行器发现用例并提供断言。每个场景独立检查请求结果，避免把人工打开浏览器作为唯一验证方式。
class CoopTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.room = Path(folder.name)
        self.server = GameServer(('127.0.0.1', 0), self.room)
        self.addCleanup(self.server.server_close)
        thread = Thread(target=self.server.serve_forever, args=(.02,), daemon=True)
        thread.start()
        self.addCleanup(thread.join)
        self.addCleanup(self.server.shutdown)

    def request(self, path, status, player='a'):
        conn = HTTPConnection(*self.server.server_address, timeout=2)
        method = 'GET' if path in ('frame', '') else 'POST'
        conn.request(method, self.server.prefix + path, headers={'X-Player': player * 32})
        response = conn.getresponse()
        self.assertEqual(response.status, status, path)
        if path == 'frame' and status == 200:
            self.assertEqual(response.getheader('X-Scene'), 'battle')
        data = response.read()
        conn.close()
        return data

    def frame(self, revision):
        Image.new('RGB', (20, 10)).save(self.room / f'frame-{revision}-battle.png')
        self.assertTrue(self.request('frame', 200).startswith(b'\xff\xd8'))

    def test_seat(self):
        self.request('frame', 403, 'z')
        self.request('frame', 204)
        self.request('frame', 409, 'b')
        self.request('leave', 403, 'b')
        self.request('leave', 204)
        self.request('frame', 204, 'b')
        self.server.expires = 0
        self.request('frame', 204)
        self.request('input/1/end', 403, 'b')

    def test_actions(self):
        self.request('frame', 204)
        self.frame(0)
        self.request('input/1/end', 409)
        self.frame(7)
        self.request('input/7/click/10001/0', 400)
        self.request('input/7/K', 400)
        self.request('input/6/end', 409)
        self.request('input/7/end', 403, 'b')
        self.request('input/7/click/5000/2500', 204)
        self.request('input/7/end', 409)
        command = self.room / 'command'
        self.assertEqual(command.read_text(), '7 click 5000 2500')
        command.unlink()
        self.frame(9)
        self.server.frame_time -= 3
        self.request('input/9/end', 409)
        self.frame(10)
        self.request('input/10/deck', 204)
        self.assertEqual(command.read_text(), '10 deck')


if __name__ == '__main__':
    unittest.main()
