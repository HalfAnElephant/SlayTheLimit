#!/bin/zsh
set -eu
cd "${0:A:h}/.."
game="SlayTheLimit.app/Contents/MacOS/SlayTheLimit"
if [[ ! -x "$game" ]]; then
    game="mac-build/bin/SlayTheLimit/Debug/SlayTheLimit.app/Contents/MacOS/SlayTheLimit"
fi
if [[ ! -x "$game" ]]; then
    echo "未找到游戏，请先构建 macOS Debug。"
    exit 1
fi
if ! python3 -c 'from PIL import Image' 2>/dev/null; then
    echo "请先安装 Python 3，再运行 python3 -m pip install Pillow"
    exit 1
fi
address=$(ipconfig getifaddr en0 || true)
read "hostIP?房主局域网地址（回车使用 $address） "
read "mode?输入 1 进入双人实战训练，回车进入标题页 "
options=()
if [[ "$mode" == 1 ]]; then
    options+=(--training)
fi
exec python3 tools/coop.py "${hostIP:-$address}" "$game" "${options[@]}"
