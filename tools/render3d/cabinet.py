# The cabinet of "All games": args out pct samples. Orthographic, 12 degrees from above, 1 unit = 100 css px
import os, random; B = os.path.dirname(os.path.abspath(__file__)); exec(open(B + '/lib.py').read())
out, pct, samples = argv[0], int(argv[1]), int(argv[2]); random.seed(4)
WD, UP, TH, PITCH, DEEP, TOP, FOOT, ROWS = 7.88, .20, .28, 1.72, 1.0, .34, .46, 3; EL = math.radians(12); C_, S_ = math.cos(EL), math.sin(EL)
def wood(name, dark, mid, light, axis, rough=.42, coat=.18, scale=1.0):
    m = bpy.data.materials.new(name); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; p = N['Principled BSDF']
    def n(t, **k):
        q = N.new(t)
        for a, v in k.items():
            if a in q.inputs: q.inputs[a].default_value = v
            else: setattr(q, a, v)
        return q
    tc = n('ShaderNodeTexCoord'); oi = n('ShaderNodeObjectInfo'); cm = n('ShaderNodeVectorMath', operation='SCALE'); cx = n('ShaderNodeCombineXYZ'); L.new(oi.outputs['Random'], cx.inputs[0]); L.new(oi.outputs['Random'], cx.inputs[1]); L.new(oi.outputs['Random'], cx.inputs[2]); L.new(cx.outputs[0], cm.inputs[0]); cm.inputs['Scale'].default_value = 57
    ad = n('ShaderNodeVectorMath', operation='ADD'); L.new(tc.outputs['Object'], ad.inputs[0]); L.new(cm.outputs[0], ad.inputs[1])
    def mapped(along, across):
        q = n('ShaderNodeMapping'); q.inputs['Scale'].default_value = tuple(along if i == axis else across for i in range(3)); L.new(ad.outputs[0], q.inputs['Vector']); return q.outputs[0]
    big = n('ShaderNodeTexNoise', Scale=1.0*scale, Detail=3.0, Roughness=.55, Distortion=.6); L.new(mapped(.15, 2.0), big.inputs['Vector'])
    mul = n('ShaderNodeMath', operation='MULTIPLY'); mul.inputs[1].default_value = 8; L.new(big.outputs[0], mul.inputs[0]); rings = n('ShaderNodeMath', operation='PINGPONG'); rings.inputs[1].default_value = 1; L.new(mul.outputs[0], rings.inputs[0])
    fine = n('ShaderNodeTexNoise', Scale=1.0*scale, Detail=6.0, Roughness=.7); L.new(mapped(1.1, 46), fine.inputs['Vector'])
    pore = n('ShaderNodeTexNoise', Scale=1.0*scale, Detail=2.0, Roughness=.5); L.new(mapped(3.0, 95), pore.inputs['Vector'])
    mx = n('ShaderNodeMix'); mx.inputs[0].default_value = .64; L.new(rings.outputs[0], mx.inputs[2]); L.new(fine.outputs[0], mx.inputs[3])
    r = n('ShaderNodeValToRGB'); e = r.color_ramp.elements; e[0].position = .22; e[0].color = (*dark, 1); e[1].position = .80; e[1].color = (*light, 1); k = e.new(.50); k.color = (*mid, 1); L.new(mx.outputs[0], r.inputs[0])
    pr = n('ShaderNodeValToRGB'); e = pr.color_ramp.elements; e[0].position = .30; e[0].color = (.45,.42,.40,1); e[1].position = .42; e[1].color = (1,1,1,1); L.new(pore.outputs[0], pr.inputs[0])
    tone = n('ShaderNodeMapRange'); tone.inputs['To Min'].default_value = .80; tone.inputs['To Max'].default_value = 1.14; L.new(oi.outputs['Random'], tone.inputs[0])
    m1 = n('ShaderNodeVectorMath', operation='MULTIPLY'); L.new(r.outputs[0], m1.inputs[0]); L.new(pr.outputs[0], m1.inputs[1]); m2 = n('ShaderNodeVectorMath', operation='SCALE'); L.new(m1.outputs[0], m2.inputs[0]); L.new(tone.outputs[0], m2.inputs['Scale']); L.new(m2.outputs[0], p.inputs['Base Color'])
    bp = n('ShaderNodeBump', Strength=.16, Distance=.02); L.new(fine.outputs[0], bp.inputs['Height']); L.new(bp.outputs[0], p.inputs['Normal'])
    p.inputs['Roughness'].default_value = rough; p.inputs['Coat Weight'].default_value = coat; p.inputs['Coat Roughness'].default_value = .28; return m
board = wood('board', (.085,.034,.013), (.235,.105,.042), (.40,.205,.092), 0)
post = wood('post', (.075,.030,.012), (.205,.090,.036), (.35,.175,.078), 2)
back = wood('back', (.026,.011,.006), (.064,.028,.013), (.105,.050,.025), 2, .6, .04, .9)
def slab(name, x0, x1, y0, y1, z0, z1, m, bevel=.02):
    bpy.ops.mesh.primitive_cube_add(size=1, location=((x0+x1)/2, (y0+y1)/2, (z0+z1)/2)); o = bpy.context.object; o.name = name; o.data.transform(__import__('mathutils').Matrix.Diagonal((x1-x0, y1-y0, z1-z0, 1)))
    b = o.modifiers.new('b', 'BEVEL'); b.width = bevel; b.segments = 3; b.limit_method = 'NONE'; o.data.materials.append(m)
    for f in o.data.polygons: f.use_smooth = True
    o.modifiers.new('w', 'WEIGHTED_NORMAL'); return o
X = WD/2; zt = 0.0; z_top = lambda k: -k*PITCH                      # top face of board k; board 0 = the cabinet's top
bottom = z_top(ROWS) - TH - FOOT
slab('top', -X, X, -.06, DEEP, -TOP, 0, board, .035)
for k in range(1, ROWS+1): slab('shelf%d' % k, -X+UP-.01, X-UP+.01, 0, DEEP, z_top(k)-TH, z_top(k), board, .022)
for s in (-1, 1): slab('post%d' % s, min(s*X, s*(X-UP)), max(s*X, s*(X-UP)), -.03, DEEP, bottom, -TOP+.01, post, .022)
slab('plinth', -X+UP-.01, X-UP+.01, .05, .2, bottom, z_top(ROWS)-TH+.01, board, .02)
x = -X+.05
while x < X-.05:
    w = random.uniform(.50, .78); w = min(w, X-.05-x); slab('bk', x, x+w-.004, DEEP-.05, DEEP+.05, bottom, -.05, back, .016); x += w
sun = bpy.data.objects.new('sun', bpy.data.lights.new('sun', 'SUN')); sc.collection.objects.link(sun); sun.data.energy = 3.4; sun.data.angle = math.radians(16); sun.data.color = (1,.93,.82); sun.rotation_euler = Vector((0, .80, -.62)).to_track_quat('-Z','Y').to_euler()
v0, v1 = bottom*C_ - .03*S_, DEEP*S_                                 # projected bottom and top of the cabinet
H = (v1 - v0); W_ = 2000; HP = round(W_*H/WD); setup(W_, HP, pct, samples, .42)
cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); sc.collection.objects.link(cam); sc.camera = cam; cam.data.type = 'ORTHO'; cam.data.ortho_scale = max(WD, HP*WD/W_)
d = Vector((0, C_, -S_)); up = Vector((0, S_, C_)); cam.location = up*((v0+v1)/2) - d*30; cam.rotation_euler = d.to_track_quat('-Z','Y').to_euler()
px = lambda y, z: round((v1 - (z*C_ + y*S_))*W_/WD, 1)
print('CUT', json.dumps(dict(w=W_, h=HP, post=UP*W_/WD, topFrontBottom=px(-.06, -TOP), topPostBottom=px(0,-TOP), rows=[dict(back=px(DEEP, z_top(k)), front=px(0, z_top(k)), end=px(0, z_top(k)-TH)) for k in range(1, ROWS+1)], bottom=px(-.03, bottom))))
shoot(out)
