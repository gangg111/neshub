import bpy, math, sys, json
from mathutils import Vector
from bpy_extras.object_utils import world_to_camera_view
argv = sys.argv[sys.argv.index('--')+1:]
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
def outline(w, d, r, seg=14, rt=None):          # rounded rectangle, counter-clockwise; rt=(rx,ry) for the +y corners
    rt = rt or (r, r); P = []
    for cx, cy, rx, ry, a0 in ((w/2, -d/2, r, r, -90), (w/2, d/2, *rt, 0), (-w/2, d/2, *rt, 90), (-w/2, -d/2, r, r, 180)):
        ox, oy = cx - math.copysign(rx, cx), cy - math.copysign(ry, cy)
        for i in range(seg+1):
            a = math.radians(a0 + 90*i/seg); P.append((ox + rx*math.cos(a), oy + ry*math.sin(a)))
    return P
def prism(name, pts, z0, z1, mat, loc=(0,0,0), bevel=0, seg=4, taper=1.0):
    n = len(pts); v = [(x, y, z0) for x, y in pts] + [(x*taper, y*taper, z1) for x, y in pts]
    f = [tuple(reversed(range(n))), tuple(range(n, 2*n))] + [(i, (i+1) % n, n+(i+1) % n, n+i) for i in range(n)]
    m = bpy.data.meshes.new(name); m.from_pydata(v, [], f); m.update()
    o = bpy.data.objects.new(name, m); sc.collection.objects.link(o); o.location = loc
    if mat: m.materials.append(mat)
    if bevel:
        b = o.modifiers.new('b', 'BEVEL'); b.width = bevel; b.segments = seg; b.limit_method = 'ANGLE'; b.angle_limit = math.radians(40)
    for p in m.polygons: p.use_smooth = True
    m.set_sharp_from_angle(angle=math.radians(35))
    return o
def box(name, w, d, z0, z1, mat, loc=(0,0,0), r=.08, bevel=.04, **k): return prism(name, outline(w, d, r, 6), z0, z1, mat, loc, bevel, 3, **k)
def cut(o, c):
    c.hide_render = True; c.display_type = 'WIRE'
    b = o.modifiers.new('c', 'BOOLEAN'); b.operation = 'DIFFERENCE'; b.object = c; b.solver = 'EXACT'
def plastic(name, col, rough=.42, grain=.35, coat=0, radius=.035):
    m = bpy.data.materials.new(name); m.use_nodes = True; N = m.node_tree.nodes; L = m.node_tree.links; p = N['Principled BSDF']
    p.inputs['Base Color'].default_value = (*col, 1); p.inputs['Roughness'].default_value = rough; p.inputs['Coat Weight'].default_value = coat; p.inputs['Coat Roughness'].default_value = .12
    be = N.new('ShaderNodeBevel'); be.inputs['Radius'].default_value = radius; be.samples = 4
    tc = N.new('ShaderNodeTexCoord'); no = N.new('ShaderNodeTexNoise'); no.inputs['Scale'].default_value = 38; no.inputs['Detail'].default_value = 3
    bu = N.new('ShaderNodeBump'); bu.inputs['Strength'].default_value = grain; bu.inputs['Distance'].default_value = .012
    L.new(tc.outputs['Object'], no.inputs['Vector']); L.new(no.outputs['Fac'], bu.inputs['Height']); L.new(be.outputs['Normal'], bu.inputs['Normal']); L.new(bu.outputs['Normal'], p.inputs['Normal'])
    n2 = N.new('ShaderNodeTexNoise'); n2.inputs['Scale'].default_value = .55; n2.inputs['Detail'].default_value = 5          # faint uneven ageing
    mx = N.new('ShaderNodeMix'); mx.data_type = 'RGBA'; mx.inputs['A'].default_value = (*[c*.94 for c in col], 1); mx.inputs['B'].default_value = (col[0]*1.05, col[1]*1.04, col[2]*.97, 1)
    L.new(tc.outputs['Object'], n2.inputs['Vector']); L.new(n2.outputs['Fac'], mx.inputs['Factor']); L.new(mx.outputs['Result'], p.inputs['Base Color'])
    return m
def area(loc, at, size, power, col=(1,1,1), sy=None):
    l = bpy.data.lights.new('a', 'AREA'); l.energy = power; l.size = size; l.color = col
    if sy: l.shape = 'RECTANGLE'; l.size_y = sy
    o = bpy.data.objects.new('a', l); sc.collection.objects.link(o); o.location = loc; o.rotation_euler = (Vector(at)-Vector(loc)).to_track_quat('-Z', 'Y').to_euler(); return o
def text(s, size, loc, mat, spacing=1.1):
    c = bpy.data.curves.new(s, 'FONT'); c.body = s; c.size = size; c.align_x = 'CENTER'; c.align_y = 'CENTER'; c.space_character = spacing; c.extrude = .004
    try: c.font = bpy.data.fonts.load(FONT)
    except Exception as e: print('font', e)
    c.materials.append(mat); o = bpy.data.objects.new(s, c); sc.collection.objects.link(o); o.location = loc; return o
def setup(W, H, pct, samples, amb=.10):
    sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = samples; sc.cycles.max_bounces = 5; sc.cycles.use_adaptive_sampling = True
    try: sc.cycles.use_denoising = True; sc.cycles.denoiser = 'OPENIMAGEDENOISE'
    except Exception as e: sc.cycles.use_denoising = False; print('denoise', e)
    sc.render.threads_mode = 'FIXED'; sc.render.threads = 7
    sc.render.resolution_x = W; sc.render.resolution_y = H; sc.render.resolution_percentage = pct
    sc.render.film_transparent = True; sc.render.image_settings.file_format = 'PNG'; sc.render.image_settings.color_mode = 'RGBA'
    sc.view_settings.view_transform = 'AgX'; sc.view_settings.look = 'AgX - Medium High Contrast'
    for o in sc.objects:      # flat faces keep flat shading after the bevels and cuts
        if o.type == 'MESH' and any(m.type == 'BOOLEAN' or m.type == 'BEVEL' for m in o.modifiers):
            n = o.modifiers.new('n', 'WEIGHTED_NORMAL'); n.mode = 'FACE_AREA'; n.weight = 100; n.keep_sharp = True
    w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.75,.8,1,1); w.node_tree.nodes['Background'].inputs[1].default_value = amb
def shoot(path): sc.render.filepath = path; bpy.ops.render.render(write_still=True)
def proj(cam, pts, W, H):
    bpy.context.view_layer.update(); return {k: [round(world_to_camera_view(sc, cam, Vector(p)).x*W, 1), round((1-world_to_camera_view(sc, cam, Vector(p)).y)*H, 1)] for k, p in pts.items()}
