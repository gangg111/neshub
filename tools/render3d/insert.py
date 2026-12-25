# NES Hub: the rendered Famicom (tools/render3d/console.py) into hub/menu.html
import io, base64, re, json, glob
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
S = '/tmp/claude-0/s/588001861741/scratchpad'
def uri(i, q, aq=90):
    b = io.BytesIO(); i.save(b, 'webp', quality=q, method=6, alpha_quality=aq); return 'data:image/webp;base64,' + base64.b64encode(b.getvalue()).decode()
log = open(S + '/bl/fz.log').read().splitlines(); get = lambda k: json.loads(next(l for l in log if l.startswith(k + ' '))[len(k)+1:]); P, LV = get('PROJ'), get('LEVER')
cl = Image.open(S + '/bl/fz_closed_0.png').convert('RGBA'); DOOR = [Image.open(S + '/bl/fd_door%d_0.png' % a).convert('RGBA') for a in (30, 60, 90, 120, 150, 180)]; on = DOOR[-1]; W, H = cl.size; assert (W, H) == (1500, 1200)
R = (334, 284, 1126, 696); op = cl.copy(); op.paste(on.crop(R), R[:2])          # rendered without the door and the switch
def tag(i, bb, id=''): return '<image%s x="%d" y="%d" width="%d" height="%d" href="%s"/>' % (id and ' id="%s"' % id, bb[0], bb[1], bb[2]-bb[0], bb[3]-bb[1], uri(i, 86))
def cut(im, m):
    a = Image.fromarray(np.minimum(np.array(m), np.array(im.getchannel('A')))); r = im.copy(); r.putalpha(a); bb = a.getbbox(); return r.crop(bb), bb
def poly(*ps):
    m = Image.new('L', (W*3, H*3), 0)
    for p in ps: ImageDraw.Draw(m).polygon([(x*3, y*3) for x, y in p], fill=255)
    return m.resize((W, H), Image.LANCZOS)
def hull(p):
    p = sorted(map(tuple, p)); c = lambda o, a, b: (a[0]-o[0])*(b[1]-o[1])-(a[1]-o[1])*(b[0]-o[0])
    def half(q):
        h = []
        for x in q:
            while len(h) > 1 and c(h[-2], h[-1], x) <= 0: h.pop()
            h.append(x)
        return h[:-1]
    return half(p) + half(p[::-1])
d = np.abs(np.array(cl).astype(int) - np.array(op))[..., :3].max(2)
def moved(x0, y0, x1, y1, th):
    m = np.zeros((H, W), np.uint8); m[y0:y1, x0:x1] = (d[y0:y1, x0:x1] > th) * 255
    return Image.fromarray(m).filter(ImageFilter.MedianFilter(7)).filter(ImageFilter.MaxFilter(9)).filter(ImageFilter.MinFilter(9)).filter(ImageFilter.GaussianBlur(.7))
power = moved(345, 560, 520, 690, 30); print('power', power.getbbox())
y = P['FL'][1]; front_m = poly([(0, P['KL'][1]), P['KL'], P['FL'], P['FR'], P['KR'], (W, P['KR'][1]), (W, H), (0, H)], hull(LV))   # slot front edge, plus the eject lever before it
ob = cl.getbbox(); D = (336, 286, 1124, int(P['FL'][1]) + 6)
back = tag(cl.crop(ob), ob) + '<g id="flap">' + ''.join(tag(d.crop(D), D).replace('<image', '<image style="--k:%d"' % k) for k, d in enumerate(DOOR)) + '</g>'; front = tag(*cut(op, front_m)) + tag(*cut(cl, power), 'power')
F = [uri(Image.open(S + '/bl/fi_closed_-27.png').convert('RGBA'), 86)] + [uri(Image.open(f).convert('RGBA'), 74) for f in sorted(glob.glob(S + '/bl/fr_closed_-*.png'), key=lambda f: float(f.rsplit('_', 1)[1][:-4]))]
print(len(F), 'klatek; KB tyl %d przod %d obrot %d' % (len(back)//1024, len(front)//1024, sum(map(len, F))//1024)); assert len(F) == 15
p = 'hub/menu.html'; s = open(p, encoding='utf-8').read()
def sub(o, n, c=1):
    global s
    assert s.count(o) == c, (s.count(o), o[:90]); s = s.replace(o, n)
def one(pat, new):
    global s
    s, n = re.subn(pat, lambda m: new, s, flags=re.S | re.M); assert n == 1, (pat, n)
one(r'^const CONSOLE_BACK = .*?;$', 'const CONSOLE_BACK = %s;' % json.dumps(back)); one(r'^const CONSOLE_FRONT = .*?;$', 'const CONSOLE_FRONT = %s;' % json.dumps(front))
i = s.index('const CONSOLE_BACK'); a = s.rindex('/*', 0, i); assert i - a < 1500, i - a
s = s[:a] + """/* The console is a 3D render (webp, Blender) in the frame "0 150 1500 1030". BACK: the body with
   its door shut, and the door swinging up and back onto the housing, one picture per step. FRONT: everything before the slot's front
   edge, the eject lever and the POWER switch. The cartridge sinks between the two layers, in
   front of the open door. */
""" + s[i:]
one(r'left: 23\.5%; width: 52\.2%; top: 31\.6%; height: 0; \}   /\*.*?\*/', 'left: 28.9%; width: 42.4%; top: 32.5%; height: 0; }   /* the slot: x 434-1070, front edge y 485 */')
sub('(41 / 700);   // band: back edge y 257, front edge y 298', '(44 / 1030);   // slot: back edge y 441, front edge y 485')
sub('viewBox="50 80 1250 700"', 'viewBox="0 150 1500 1030"', 2)
sub('width: min(820px, 100%, 70vh); margin-inline: auto; aspect-ratio: 1250 / 700;', 'width: min(700px, 100%, 57vh); margin-inline: auto; aspect-ratio: 1500 / 1030;')
sub('width: min(100%, 62vh); margin-bottom: 10vh;', 'width: min(100%, 52vh); margin-bottom: 10vh;'); sub('width: min(100%, 74vh); margin-bottom: 0;', 'width: min(100%, 60vh); margin-bottom: 0;')
one(r'^#flapL, #flapR \{.*?\}$', '#flap image { opacity: 0; transition: opacity 0s calc((5 - var(--k)) * 45ms); }   /* the door swings back onto the housing: each step covers the one before */')
one(r'^\.console-wrap\.open :is\(#flapL, #flapR\) \{.*?\}$', '.console-wrap.open #flap image { opacity: 1; transition-delay: calc(var(--k) * 45ms); }'); print('flapL zostalo:', re.findall(r'[^\n]{0,80}flap[LR][^\n]{0,60}', s))
sub('.console-wrap.on #power { transform: translateY(5px);', '.console-wrap.on #power { transform: translateY(-5px);')
sub('.console-wrap svg { position: absolute;', '.console-wrap.flying { z-index: 30; }   /* the cartridge travels inside it: above the title, the chips and A */\n.console-wrap svg { position: absolute;')
sub('.flycart { position: absolute;', """/* the console seen from the side while it waits (class turned): rows 0-1200 of the render */
.console-wrap .turn { position: absolute; left: 0; top: -14.56%; width: 100%; height: 116.5%; z-index: 1; pointer-events: none; display: none; }   /* under the flying cartridge (2) */
.console-wrap.turned .turn { display: block; }
.console-wrap.turned svg { visibility: hidden; }
.flycart { position: absolute;""")
sub('      <div class="slotmark" id="slotmark"></div>', '      <canvas class="turn" id="turn" width="1500" height="1200" aria-hidden="true"></canvas>\n      <div class="slotmark" id="slotmark"></div>')
JS = r"""/* The console stands half in profile; choosing a cartridge turns it to face the player, where
   the svg layers (slot, flap, POWER) take over. Frame 0 = 27 degrees, frame N = the front. */
const TURN = %s;
const turn = { pics: null, at: TURN.length, raf: 0 };
function drawTurn(k) {
  turn.at = k;
  const con = $("console"), side = !!turn.pics && k < TURN.length;
  if (side) { const c = $("turn").getContext("2d"); c.clearRect(0, 0, 1500, 1200); c.drawImage(turn.pics[k], 0, 0, 1500, 1200); }
  con.classList.toggle("turned", side);
}
function turnTo(to, ms) {
  cancelAnimationFrame(turn.raf);
  const from = turn.at;
  if (!turn.pics || from === to) return;
  if (matchMedia("(prefers-reduced-motion: reduce)").matches) { drawTurn(to); return; }
  let t0 = 0;
  const step = now => {
    t0 = t0 || now;
    const x = Math.min(1, (now - t0) / ms), k = Math.round(from + (to - from) * x * x * (3 - 2 * x));
    if (k !== turn.at) drawTurn(k);
    if (x < 1) turn.raf = requestAnimationFrame(step);
  };
  turn.raf = requestAnimationFrame(step);
}
// without the frames the console simply stays facing the player
Promise.all(TURN.map(async src => { const i = new Image(); i.src = src; await i.decode(); return createImageBitmap(i); }))
  .then(p => { turn.pics = p; if (!busy) drawTurn(0); }).catch(e => console.warn("turn", e));"""
sub('\ndrawConsole();\n', '\ndrawConsole();\n' + JS.replace('%s', json.dumps(F)) + '\n')
sub('  const T = 1500, tHover = .45,', '  turnTo(TURN.length, 620);                          // faces the player before the cartridge arrives (T * tHover)\n  const T = 1500, tHover = .45,')
sub('classList.remove("on", "shake", "open");', 'classList.remove("on", "shake", "open", "flying"); turnTo(0, 620);')
sub('const A = app.getBoundingClientRect(), r =', 'const A = con.getBoundingClientRect(), r ='); sub('con = $("console"), app = $("app");', 'con = $("console");'); sub('app.appendChild(fly);', 'con.classList.add("flying"); con.appendChild(fly);')
open(p, 'w', encoding='utf-8').write(s)
