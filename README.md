# Nintendo Handheld UI (Python + HTML Preview)

Nintendo Switch–style **glass-gel** home screen for a **Raspberry Pi Zero 2 W** with a **5" display** (default **800×480**).

| Part | Tech | Purpose |
|------|------|---------|
| **Actual UI** | Python + pygame | Runs on your Pi handheld |
| **Preview** | HTML + CSS | See the same look in your browser before deploying |

## Preview (HTML)

1. Open `preview/index.html` in Chrome or Edge (double-click or drag into browser).
2. Click tiles — they **squish** with gel animation.
3. Click dock tabs — sliding pill moves like the Python UI.

## Run on Windows (test before Pi)

```powershell
cd nintendo-handheld-ui
python -m venv .venv
.\.venv\Scripts\activate
pip install -r requirements.txt
cd ui
python main.py
```

## Run on Raspberry Pi Zero 2 W

```bash
sudo apt update
sudo apt install -y python3-pip python3-venv python3-pygame libsdl2-dev
cd nintendo-handheld-ui
chmod +x run_pi.sh
./run_pi.sh
```

Fullscreen on the 5" panel:

```bash
# Edit ui/config.py → FULLSCREEN = True
SDL_VIDEODRIVER=kmsdrm ./run_pi.sh
```

## Screen size

Edit `ui/config.py` if your 5" panel is not 800×480:

```python
SCREEN_W = 800   # e.g. 720, 854
SCREEN_H = 480
```

## Controls

| Input | Action |
|-------|--------|
| Touch / mouse | Tap tiles and dock |
| ← → | Move tile focus |
| Enter / Space | Press tile |
| Tab | Cycle dock |
| Esc | Quit |

## Project layout

```
nintendo-handheld-ui/
  requirements.txt
  run_pi.sh
  preview/
    index.html    ← open in browser
    style.css
    app.js
  ui/
    main.py       ← run on Pi
    glass_ui.py
    spring.py
    config.py
```

## Glass-gel effects (both preview & Python)

- Frosted glass panels with gloss + shimmer
- Spring squash on press (wider + shorter, then bounce back)
- Hover lift on tiles
- Sliding dock pill (Nintendo red tint)
- Ambient red / cyan glow orbs
