"""Run with Blender 4.5 in background mode, from the Lastwatch project root."""
import math
from pathlib import Path
import bpy
import bmesh
from mathutils import Vector

out = Path.cwd() / "Saved" / "Workshop"
out.mkdir(exist_ok=True, parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
scene.unit_settings.scale_length = .01  # centimetres
sin, cos, tau = math.sin, math.cos, math.tau


def begin(name):
    global group
    group = bpy.data.collections.new(name)
    scene.collection.children.link(group)


def mesh(name, color, points, faces, smooth=True):
    data = bpy.data.meshes.new(name)
    data.from_pydata(points, [], faces)
    buf = bmesh.new()
    buf.from_mesh(data)
    assert all(edge.is_manifold for edge in buf.edges), name
    bmesh.ops.recalc_face_normals(buf, faces=list(buf.faces))
    buf.to_mesh(data)
    buf.free()
    for f in data.polygons:
        f.use_smooth = smooth
    obj = bpy.data.objects.new(name, data)
    group.objects.link(obj)
    mat = bpy.data.materials.get(color) or bpy.data.materials.new(color)
    mat.diffuse_color = [pow(i / 255., 2.2) for i in bytes.fromhex(color)] + [1]
    data.materials.append(mat)
    return obj


def loft(name, color, rows, loop=False, smooth=True):
    n = len(rows[0])
    points = [p for row in rows for p in row]
    quad = []
    for j in range(len(rows) if loop else len(rows) - 1):
        a, b = j * n, ((j + 1) % len(rows)) * n
        for i in range(n):
            k = (i + 1) % n
            quad.append((a + i, a + k, b + k, b + i))
    if not loop:
        quad += [tuple(reversed(range(n))), tuple(range(len(points) - n, len(points)))]
    return mesh(name, color, points, quad, smooth)


def link(name, color, a, b, radius, sides=8, flat=False):
    axis = (Vector(b) - Vector(a)).normalized()
    x = axis.orthogonal().normalized()
    y = axis.cross(x)
    return loft(name, color, [[Vector(p) + radius * (x * cos(tau*i/sides) + y * sin(tau*i/sides))
                               for i in range(sides)] for p in (a, b)], smooth=not flat)


def beam(name, color, a, b, width, depth, bevel=1.8):
    # Gable members lie in YZ, the bell faces along positive X.
    d = Vector(b) - Vector(a)
    across = d.cross(Vector((1, 0, 0))).normalized() * (width / 2)
    front = Vector((depth / 2, 0, 0))
    obj = loft(name, color, [[Vector(p) + across*u + front*v for u, v in
                              ((1,1),(-1,1),(-1,-1),(1,-1))] for p in (a, b)], smooth=False)
    if bevel:
        mod = obj.modifiers.new('Planed edges', 'BEVEL')
        mod.width, mod.segments = bevel, 1


def turn(name, color, profile, count=40):
    loft(name, color, [[(r*cos(tau*i/count), r*sin(tau*i/count), z) for i in range(count)]
                       for r, z in profile], loop=True)


def bell():
    begin('SM_WestBell')
    oak, dark, iron, brass, green, cord = '895638', '512C25', '26353A', 'D79C50', '417774', 'B88658'
    for side in (-1, 1):
        y = side * 151
        beam('Scarfed pile', oak, (0,y*1.07,-25), (0,y,613), 33, 49)
        for z in (37, 139, 483, 552):
            beam('Iron strap', iron, (0,y*(1+.07*(1-z/613)),z), (0,y*(1+.07*(1-z/613)),z+16), 39, 55)
            link('Peened nail', brass, (27,y*(1+.07*(1-z/613)),z+8), (31,y*(1+.07*(1-z/613)),z+8), 4)
        beam('Knee', dark, (0,y,359), (0,y*.40,516), 19, 30)
        beam('Rafter', dark, (0,0,711), (0,side*219,583), 18, 160)
        for i in range(6):
            beam('Overlapping copper', green, (0,side*(36*i),727-21*i),
                 (0,side*(36*i+46),704-21*i), 10, 171)
        beam('Bargeboard', oak, (88,0,720), (88,side*225,588), 25, 11)
        beam('Drip edge', brass, (95,0,734), (95,side*225,602), 4, 4, .6)
        link('Haul', cord, (4,side*131,519), (5,side*138,112), 3)
        link('Pull', dark, (5,side*138,121), (5,side*138,90), 6)
        for i in range(4):
            beam('Weathered lath', oak if i%2 else dark, (-28,0,600+i*24),
                 (-28,side*(165-i*41),600+i*24), 21.6, 8, 1)
    beam('Lintel', dark, (0,-195,580), (0,195,580), 26, 46)
    beam('Headstock', oak, (0,-166,518), (0,166,518), 35, 47)
    link('Spindle', iron, (0,0,274), (0,0,572), 9, 12)
    link('Clapper', brass, (0,0,262), (0,0,302), 19, 12)
    turn('Cast bronze', '9F6133', [(114,302),(116,306),(112,315),(91,332),(79,356),(69,406),
         (66,449),(62,465),(47,475),(29,479),(27,503),(8,503),(8,461),(52,448),
         (54,427),(57,398),(67,351),(79,318),(95,303)])
    for radius,z,w in ((115,304,5),(92,330,3),(67,443,4),(66,454,2),(25,489,5)):
        turn('Chased rim', brass, [(radius+w*cos(tau*i/8),z+w*sin(tau*i/8)) for i in range(8)])
    for i in range(16):
        angle = tau*i/16
        pts = [(r*cos(angle+a),r*sin(angle+a),z) for r,a,z in
               ((81,0,355),(74,.114,382),(70,0,407),(74,-.114,382))]
        for a,b in zip(pts, pts[1:]+pts[:1]):
            link('Lozenge', brass, a,b,1.75,6)
    # Offset circles represent the two skies above the ferry.
    for s in (-1,1):
        for i in range(18):
            def rim(t):
                return (12*s,23*s+41*cos(t),782+41*sin(t))
            link('Conjunction', brass, rim(tau*i/18), rim(tau*(i+1)/18), 5, 6)
    link('Weather spike', iron, (0,0,680), (0,0,855), 5)


def gauntlet():
    begin('SM_MercyGuard')
    # Match the repeater's moving palm socket. Keep the thumb and all
    # four flexion lines independent, even when the cassette is released.
    origin = Vector((43.3, 9.8, -26.4))
    wrist = Vector((5.8, 2.8, 6.7))
    y = wrist.cross(Vector((-.09, -1, .13))).normalized()
    x = y.cross(wrist).normalized()
    def cut(t, a, lift=0):
        ridge = sin(math.pi*t)**.64
        thick = 1.52 + .94*ridge + .22*t
        width = 2.55 + 1.04*ridge + .64*t
        fold = .095*sin(47*t+1.4*sin(a))*max(0,1-2.1*t)
        h = thick*math.copysign(abs(cos(a))**.71, cos(a)) + lift + fold
        return origin + wrist*t + x*h + y*(width*math.copysign(abs(sin(a))**.79,sin(a)))
    loft('Glove last', '69402E', [[cut(i/22, tau*j/32) for j in range(32)] for i in range(23)])
    def flap(t, a, lift):
        return cut(t, a, lift + .32 + .10*cos(3*a))
    def hem(i):
        return .21+.14*abs(sin(i)), .83-.08*abs(sin(i))
    def board(t, a, lift):
        lo, hi = hem(a)
        return flap(lo + t*(hi-lo), a, lift)
    # Closed patch, rolled seams and two hand-sewn repairs.
    loop = [(i/10, 0.) for i in range(11)] + [(i/10,-.34) for i in reversed(range(11))]
    loft('Oiled leather', '532C23', [[board(t, -1.14+2.28*j/24,z) for t,z in loop]
                                    for j in range(25)])
    for side in (-1,1):
        for i in range(8):
            link('Waxed thread', 'B9A57E', board(.04+i*.117, side*.87, .03),
                 board(.105+i*.117, side*.87, .04), .067, 6)
        for i in range(11):
            link('Raised welt', '824934', board(i/11,side*.68,.03),
                 board((i+1)/11,side*.68,.03), .099, 6)
    for j in range(2):
        for i in range(12):
            def edge(k):
                return board(j, -.99+1.98*k/12, .038)
            link('Edge binding', '824934', edge(i), edge(i+1), .091, 6)
    for s in (-1,1):
        for i in range(16):
            def stud(t):
                return board(.49+.152*cos(t), .095*s+.158*sin(t), .10+.035*s)
            link('Two skies badge', 'C99252', stud(tau*i/16), stud(tau*(i+1)/16), .062, 6)


def export():
    # Bake evaluated modifiers and split normals. Only the resulting
    # static meshes are shipped. No file parsing or Blender at runtime.
    bpy.context.view_layer.update()
    graph = bpy.context.evaluated_depsgraph_get()
    total = 0
    with (out / (group.name+'.mesh')).open('w', encoding='ascii', newline='\n') as f:
        for obj in group.objects:
            ev = obj.evaluated_get(graph)
            model = ev.to_mesh()
            model.calc_loop_triangles()
            f.write('m '+model.materials[0].name+'\n')
            normals = model.corner_normals
            for tri in model.loop_triangles:
                for idx in tri.loops:
                    p = model.vertices[model.loops[idx].vertex_index].co
                    n = normals[idx].vector
                    f.write(' '.join(f'{v:.6f}' for v in (*p, *n))+'\n')
                total += 1
            ev.to_mesh_clear()
    print(f'WORKSHOP {group.name} objects={len(group.objects)} triangles={total}')


bell()
export()
gauntlet()
export()
bpy.ops.wm.save_as_mainfile(filepath=str(out / 'Mercy.blend'))
