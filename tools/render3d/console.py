# The Famicom of NES Hub's menu: out pct samples angles(comma) closed|open[,..]
import os; B = os.path.dirname(os.path.abspath(__file__)); S = os.path.dirname(B)
exec(open(B + '/lib.py').read()); from mathutils import Matrix
import bmesh
out, pct, samples, angles, want = argv[0], int(argv[1]), int(argv[2]), [float(a) for a in argv[3].split(',')], argv[4].split(','); W, H = 1500, 1200; U = 10/28
cream = plastic('cream', (.74,.685,.56), .42, .2); red = plastic('red', (.21,.010,.018), .42, .22); lever = plastic('lever', (.24,.012,.02), .3, .15); black = plastic('bk', (.004,.004,.005), .7, 0)
OBJ, flap, power = [], [], []
def finish(o, m):
    o.data.materials.clear(); o.data.materials.append(m); bpy.context.view_layer.objects.active = o
    for q in sc.objects: q.select_set(q == o)
    bpy.ops.object.shade_smooth_by_angle(angle=math.radians(30)); OBJ.append(o); return o
def part(n, m, mirror=False):
    bpy.ops.wm.stl_import(filepath='%s/fc/%s.stl' % (S, n)); o = bpy.context.object
    o.data.transform(Matrix.Diagonal((U if mirror else -U, -U, U, 1)))           # front towards -y
    if mirror: o.data.flip_normals()
    return finish(o, m)
part('body_top', cream); part('body_bottom', red); part('cap', red); part('handle', lever); part('controller', red); part('controller', red, True)
def mm(*v): return tuple(x*U for x in v)
SL = [(-8.92,5.0),(9.0,5.0),(9.0,2.75),(7.75,.8),(-7.7,.8),(-8.92,2.75)]          # the slot's outline, mm
def plate(n, k, z0, z1, m, bevel=0):
    cx, cy = .04, 2.9; q = [((cx+(x-cx)*k[0])*U, (cy+(y-cy)*k[1])*U) for x, y in SL]; q.reverse(); return prism(n, q, z0*U, z1*U, m, bevel=bevel)
plate('dark', (1.0, 1.0), 1.0, 3.9, black)
bpy.ops.wm.stl_import(filepath=S + '/fc/door.stl'); o = bpy.context.object; k = 17.85/122.8*U      # a real console's door, hinge to the back
o.data.transform(Matrix(((0,-k,0,.04*U), (k,0,0,5.0*U-5.5*k), (0,0,k,4.45*U), (0,0,0,1)))); flap.append(finish(o, red)); OBJ.pop()
bpy.context.view_layer.update(); dg = bpy.context.evaluated_depsgraph_get()
def decal(png, w, h, rot=0, alpha=False, tint=None, rough=.38):
    im = bpy.data.images.load('%s/fc/s_%s.png' % (S, png)); m = bpy.data.materials.new(png); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; p = N['Principled BSDF']; t = N.new('ShaderNodeTexImage'); t.image = im; p.inputs['Roughness'].default_value = rough
    if tint:                                  # printed on the console's own plastic: white paper = bare shell
        mx = N.new('ShaderNodeMix'); mx.data_type = 'RGBA'; mx.blend_type = 'MULTIPLY'; mx.inputs['Factor'].default_value = 1; mx.inputs['B'].default_value = (*tint, 1); L.new(t.outputs['Color'], mx.inputs['A']); L.new(mx.outputs['Result'], p.inputs['Base Color'])
    else: L.new(t.outputs['Color'], p.inputs['Base Color'])
    if alpha: L.new(t.outputs['Alpha'], p.inputs['Alpha'])
    me = bpy.data.meshes.new(png); a, b = w*U/2, h*U/2; me.from_pydata([(-a,-b,0),(a,-b,0),(a,b,0),(-a,b,0)], [], [(0,1,2,3)]); uv = me.uv_layers.new(); c = [(0,0),(1,0),(1,1),(0,1)]; c = c[rot:] + c[:rot]
    for i in range(4): uv.data[i].uv = c[i]
    me.materials.append(m); o = bpy.data.objects.new(png, me); sc.collection.objects.link(o); return o
def on(x, y): ok, p, n, *_ = sc.ray_cast(dg, Vector((x*U, y*U, 9)), Vector((0,0,-1))); return p, n if n.z > 0 else -n
def put(o, x, y, up=.012):
    p, n = on(x, y); X = Vector((1,0,0)); Y = n.cross(X).normalized(); m = Matrix((X, Y, n)).transposed().to_4x4(); m.translation = p + n*up; o.matrix_world = m; return o
for x, n, w, h in ((-7.55, 'power', 4.61, 11.01), (7.6, 'reset', 4.94, 11.29)):
    put(decal(n, w, h, 3, tint=(.80,.75,.64)), x, -5.75, .006)
    for q in [box('btn', 3.0*U, 3.5*U, 4.7*U, 5.75*U, lever, mm(x, -5.75-h/2+1.85, 0), r=.05, bevel=.04)] + [box('g', 2.2*U, .2*U, 5.7*U, 5.95*U, lever, mm(x, -5.75-h/2+1.85+d, 0), r=.01, bevel=.01) for d in (-.6, 0, .6)]:
        if n == 'power': power.append(q)
box('pit', 3.0*U, 3.5*U, 4.9*U, 5.04*U, black, mm(-7.55, -5.75-11.01/2+1.85, 0), r=.05, bevel=0)
put(decal('own', 23.4, 2.9, rough=.5), 0, -16.6)
PX = max(v.co.x for v in OBJ[-1].data.vertices)
for s, n in ((1, 'pad1'), (-1, 'pad2')):
    o = decal(n, 20.6, 7.8, alpha=True, rough=.3); m = Matrix(((0,0,s,0),(s,0,0,0),(0,1,0,0),(0,0,0,1))); m.translation = Vector((s*(PX+.006), 5*U, 4.45*U)); o.matrix_world = m
C = Vector((0, 0, .6))
area((-4,-4,12), (0,0,.5), 4, 1150, (1,.955,.89)); area((10,-7,6), (0,0,0), 6, 260, (.85,.9,1)); area((0,11,7), (0,2,1), 9, 170, (.9,.94,1), 2.5); area((-1,-15,4), (0,-4,0), 7, 260)
cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); sc.collection.objects.link(cam); sc.camera = cam
e = math.radians(23); cam.location = C + Vector((0, -math.cos(e), math.sin(e)))*30; cam.rotation_euler = (C-cam.location).to_track_quat('-Z','Y').to_euler(); cam.data.lens = 80
setup(W, H, pct, samples)
piv = bpy.data.objects.new('piv', None); sc.collection.objects.link(piv); piv.location = C; bpy.context.view_layer.update()
for o in list(sc.objects):
    if o.type in ('MESH', 'FONT') and o.parent is None: m = o.matrix_world.copy(); o.parent = piv; o.matrix_parent_inverse = piv.matrix_world.inverted(); o.matrix_world = m
VS = {o: list(o.data.vertices)[::2] for o in OBJ}
def frame():
    bpy.context.view_layer.update(); q = [world_to_camera_view(sc, cam, o.matrix_world @ v.co) for o in OBJ for v in VS[o]]; return min(v.x for v in q), max(v.x for v in q), min(v.y for v in q), max(v.y for v in q)
def fit(width, bottom):
    for _ in range(2):
        b = frame(); cam.data.lens *= width/(b[1]-b[0]); b = frame(); cam.data.shift_x += (b[0]+b[1])/2-.5; cam.data.shift_y += (b[2]-bottom)*H/W
FRONT, SIDE, BOT = .86, .98, .03
fit(FRONT, BOT); lens0 = cam.data.lens
print('PROJ', json.dumps(proj(cam, {'L': mm(-8.92,.8,5), 'R': mm(9.0,.8,5), 'FL': mm(-7.7,.8,5), 'FR': mm(7.75,.8,5), 'BL': mm(-8.92,5,5), 'BR': mm(9,5,5), 'KL': mm(-8.92,2.75,5), 'KR': mm(9,2.75,5), 'P0': mm(-9.2,-9.6,5), 'P1': mm(-5.9,-5.4,6)}, W, H)))
LV = next(o for o in OBJ if o.name.startswith('handle')); print('LEVER', json.dumps(list(proj(cam, {str(i): LV.matrix_world @ v.co for i, v in enumerate(LV.data.vertices)}, W, H).values())))
def swing(g):   # past upright the pin rides up to the slot's edge, so at 180 the door lies flat on the housing
    p = Matrix.Translation(mm(0, 4.84, 4.45)); return Matrix.Translation(mm(0, 0, .72*max(0, g-90)/90)) @ p @ Matrix.Rotation(-math.radians(g), 4, 'X') @ p.inverted()
info = {}; DOOR = 0
for a in angles:
    piv.rotation_euler = (0, 0, math.radians(a)); cam.data.lens = lens0; b = frame(); k = abs(a)/27; fit(min(b[1]-b[0], FRONT + (SIDE-FRONT)*min(1, k*2)), BOT); info['%g' % a] = [round(v, 4) for v in frame()]
    for v in want:
        for o in flap + power: o.hide_render = v == 'open'
        if v[:4] == 'door':                             # doorN: swung N degrees up and back on its rear hinge, switch gone
            g = float(v[4:]); flap[0].data.transform(swing(g) @ swing(DOOR).inverted()); flap[0].data.update(); DOOR = g; flap[0].hide_render = False
            for o in power: o.hide_render = True
        r = sc.render; r.use_border = v != 'closed'       # the open slot and the switch are all that differs
        r.border_min_x, r.border_max_x, r.border_min_y, r.border_max_y = 330/W, 1130/W, 1-700/H, 1-280/H
        shoot('%s_%s_%g.png' % (out, v, a))
print('INFO', json.dumps(info))
