# The menu's console, rendered

Blender 4.3 scene of the Famicom, built from the owner's STL parts and sticker sheet
(the models and the sheet are not in the repository). Paths in the scripts point at a
scratch directory `S` with `bl/` (these scripts, `chakra.ttf`) and `fc/` (the STL files:
body_top, body_bottom, cap, handle, controller, door).

1. `pdftoppm -r 1500 -x 4600 -y 850 -W 7800 -H 1250 -png stickers.pdf hi`, then
   `python3 -I stickers.py` cuts the stickers and makes our own name plate.
2. `blender -b --factory-startup -P console.py -- OUT pct samples angles variants`
   - front: `fz 100 110 0 closed`
   - door steps: `fd 100 110 0 door30,door60,door90,door120,door150,door180`
   - turn: `fr 60 40 -25.2,...,-1.8 closed` (14 steps of 1.8), profile: `fi 100 100 -27 closed`
3. `python3 insert.py` from the repository root puts them into `hub/menu.html`
   (written for the menu of 2.26.0), then `tools/hub_assets.py`.
