# "All games" as a rendered cabinet (tools/render3d/cabinet.py) in hub/menu.html
import io, base64, sys, re
import numpy as np
from PIL import Image
src = sys.argv[1]; im = Image.open(src).convert('RGBA'); k = im.width/2000; I = np.array(im).astype(np.float32); assert im.width == 2000, im.size
Y = [139, 549, 976, 1403, 1519]                      # below the top board, end of shelf 1, 2, 3, bottom
def uri(a, q=76):
    i = Image.fromarray(a.clip(0,255).astype(np.uint8)); i = i if (a[..., 3] < 250).any() else i.convert('RGB'); b = io.BytesIO(); i.save(b, 'webp', quality=q, method=6); print(i.size, len(b.getvalue())//1024, 'KB'); return 'data:image/webp;base64,' + base64.b64encode(b.getvalue()).decode()
A, B = I[Y[1]:Y[2]].copy(), I[Y[2]:Y[3]].copy(); n = 70; t = np.linspace(0, 1, n)[:, None, None]
for c in (slice(0, 50), slice(1950, 2000)): B[-n:, c] = B[-n:, c]*(1-t) + I[Y[1]-n:Y[1], c]*t   # so the posts run on from B into the next A
top, foot = uri(I[:Y[0]]), uri(I[Y[3]:]); a, b = uri(A), uri(B)
p = 'hub/menu.html'; s = open(p, encoding='utf-8').read()
i = s.index('/* "All games" is a wooden cabinet'); j = s.index('@keyframes cart-drop'); assert j - i < 6000
s = s[:i] + '''/* "All games" is a rendered wooden cabinet: a top board, one picture per shelf (cut in nine, so
   the board keeps its height and the back wall stretches) and the foot; the cartridges drop in */
.grid { display: block; padding: 0; border-radius: 4px; background: #140b07; box-shadow: 0 12px 34px rgba(0,0,0,.6); }
.cab-top, .cab-foot { border: 0 solid transparent; box-sizing: border-box; }
.cab-top { height: 55px; border-width: 0 47px; border-image: url("%s") 0 120 fill / 0 47px stretch; }
.cab-foot { height: 46px; border-width: 0 47px; border-image: url("%s") 0 120 fill / 0 47px stretch; }
.shelf { position: relative; z-index: var(--z); }
.shelf::before { content: ""; position: absolute; inset: 0; z-index: -1; box-sizing: border-box; border: 0 solid transparent; border-width: 43px 47px 56px;
  border-image: url("%s") 110 120 143 fill / 43px 47px 56px stretch; }
.shelf:nth-child(odd)::before { border-image-source: url("%s"); }
.shelf .slots, .shelf .plank { display: grid; grid-template-columns: repeat(var(--cols), 1fr); gap: 0 14px; padding: 0 28px; }
.shelf .slots { align-items: end; padding-top: 20px; }
.grid .shelf button { position: relative; isolation: isolate; border: 0; padding: 0 4px; display: block; animation: cart-drop .55s cubic-bezier(.3,.7,.4,1.25) both; animation-delay: var(--d); }
.grid .shelf button::after { content: ""; position: absolute; left: 3%%; right: 3%%; bottom: -5px; height: 11px; z-index: -1; background: radial-gradient(closest-side, rgba(0,0,0,.75), transparent); }
.shelf .plank { height: 28px; margin-top: 9px; align-items: center; }   /* the board's front edge; the cartridges stand in the middle of its top */
/* paper card in a brass holder */
.shelf .plank span { justify-self: center; box-sizing: border-box; max-width: 100%%; padding: 0 9px; border-radius: 3px; border: 2px solid transparent; line-height: 17px;
  background: linear-gradient(#efe6cf, #d9cba9) padding-box, linear-gradient(170deg, #f3d98f, #a87a2c 38%%, #6d4a16 60%%, #d2a64e) border-box;
  box-shadow: 0 1px 2px rgba(0,0,0,.7), inset 0 1px 2px rgba(60,35,5,.55);
  text-align: center; font-family: var(--font-ui); font-weight: 700; font-size: 13px; color: #2b1a08;
  white-space: nowrap; overflow: hidden; text-overflow: ellipsis;
  animation: label-in .3s ease both; animation-delay: var(--d); }
''' % (top, foot, a, b) + s[j:]
def sub(o, n):
    global s
    assert s.count(o) == 1, (s.count(o), o); s = s.replace(o, n)
sub('.grid .shelf button, .shelf .plank, .shelf .plank span { animation: none; }', '.grid .shelf button, .shelf .plank span { animation: none; }')
sub('(($("grid").clientWidth - 44 + 14) / (150 + 14))', '(($("grid").clientWidth - 56 + 14) / (150 + 14))')
sub('  let html = "";\n  for (let r = 0; r * cols < games.length; ++r) {', '  let html = `<div class="cab-top"></div>`;\n  for (let r = 0; r * cols < games.length; ++r) {')
sub('  $("grid").innerHTML = html;', '  $("grid").innerHTML = html + `<div class="cab-foot"></div>`;')
open(p, 'w', encoding='utf-8').write(s)
