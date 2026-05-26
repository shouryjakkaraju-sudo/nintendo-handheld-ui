#!/bin/bash
# Run on Raspberry Pi Zero 2 W
cd "$(dirname "$0")"
python3 -m venv .venv 2>/dev/null || true
source .venv/bin/activate 2>/dev/null || true
pip install -q -r requirements.txt
cd ui
# Use kmsdrm on bare Pi display; x11 if desktop
export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-kmsdrm}"
python3 main.py
