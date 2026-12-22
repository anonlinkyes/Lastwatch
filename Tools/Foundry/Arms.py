"""Mercy No. 7 first-person gloves, sleeves and deform skeleton.

All dimensions are centimetres in the same rest space as the game view.
X is down the barrel, +Y is the trigger side, Z is up. Both sets of
knuckles start at the actual grip, allowing motion and art to share the
same contact points without an intermediate neutral pose.
"""
import math

import bpy
import bmesh
from mathutils import Vector


WRIST = {'l': Vector((47.10, 5.05, -17.45)), 'r': Vector((18.7, 21.4, -26.7))}
ELBOW = {'l': Vector((25., -25., -23.)), 'r': Vector((0., 32., -40.))}
ORDER = ('pinky', 'ring', 'middle', 'index')


def chains(side):
    """Metacarpophalangeal, proximal, distal and tip centres by finger."""
    if side == 'l':
        points = {
            'thumb': ((49.14, 5.79, -15.82), (51.41, 8.87, -14.48),
                      (52.64, 10.78, -14.09), (52.90, 13.10, -14.11)),
            'index': ((51.78, 13.42, -20.30), (51.975, 18.115, -19.75),
                      (52.07, 19.57, -17.15), (52.23, 19.37, -15.47)),
            'middle': ((49.925, 13.42, -20.30), (49.99, 18.225, -19.75),
                       (50.01, 19.60, -17.2), (50.07, 19.38, -15.45)),
            'ring': ((48.07, 13.42, -20.30), (48.005, 18.225, -19.75),
                     (47.98, 19.49, -17.20), (47.93, 19.31, -15.88)),
            'pinky': ((46.215, 13.42, -20.30), (46.02, 17.885, -19.75),
                      (45.93, 19.45, -17.54), (45.77, 19.28, -16.30)),
        }
    elif side == 'r':
        points = {
            'thumb': ((17.47, 19.20, -23.67), (17.21, 15.44, -22.36),
                      (18.89, 12.30, -20.02), (21.99, 12.33, -18.60)),
            'index': ((24.2, 19.2, -20.1), (28.18, 19.07, -19.51),
                      (31.83, 18.32, -19.37), (33.49, 15.99, -19.35)),
            'middle': ((22.48, 19.56, -22.04), (24.22, 16.92, -21.99),
                       (23.96, 14.04, -21.90), (21.49, 12.84, -21.79)),
            'ring': ((22.18, 19.53, -23.98), (24.27, 16.94, -24.02),
                     (23.76, 13.98, -23.92), (21.65, 12.87, -23.84)),
            'pinky': ((21.96, 19.56, -25.84), (24.18, 17.09, -25.91),
                      (23.85, 14.35, -25.86), (22.17, 12.98, -25.73)),
        }
    else:
        raise ValueError('Unknown arm')
    return {key: tuple(map(Vector, row)) for key, row in points.items()}


def build_armature():
    """One root. Local Y follows the finger, local Z is the curl axis."""
    arm = bpy.data.armatures.new('Mercy glove bones')
    ob = bpy.data.objects.new('Mercy hands', arm)
    bpy.context.collection.objects.link(ob)
    bpy.context.view_layer.objects.active = ob
    ob.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')

    def bone(name, start, stop, parent=None, axis=(0., 0., 1.)):
        b = arm.edit_bones.new(name)
        b.head, b.tail = start, stop
        b.align_roll(Vector(axis))
        if parent:
            b.parent = parent
        return b

    root = bone('root', (0., 0., 0.), (0., 1., 0.))
    for side in ('l', 'r'):
        chain = chains(side)
        forearm = bone('forearm_' + side, ELBOW[side], WRIST[side], root)
        hand = bone('hand_' + side, WRIST[side], chain['middle'][0], forearm)
        for digit, path in chain.items():
            parent = hand
            axis = (1., 0., 0.) if side == 'l' else (0., 0., 1.)
            if digit == 'thumb' and side == 'l':
                axis = (0., 1., 0.)
            for i in range(3):
                parent = bone(f'{digit}_0{i+1}_{side}', path[i], path[i+1], parent, axis)

    bpy.ops.object.mode_set(mode='OBJECT')
    ob.select_set(False)
    arm.display_type = 'STICK'
    return ob


# IDs are shared with the rifle's weathered stock and oilskins. Keep worn
# highlights warm even at dusk, when most of the glove is in shadow.
HIDE = '754431'
WRAP = '583326'
OIL = '3C2521'
WELT = '492C26'
BRUISE = '62392B'
EDGE = '9C6444'
TACK = 'C0A77A'
COPPER = 'B5834A'
GILT = 'D3A365'
IRON = '435053'
SLEEVE = '2C4853'
HEM = '243A44'
DENIM = '42636B'
CORD = '678081'

V = Vector
PI = math.pi
TAU = math.tau
sin, cos = math.sin, math.cos
UV_UNIT = 16.


def _ease(t):
    return max(0., min(1., t)) ** 2 * (3. - 2. * max(0., min(1., t)))


def _weights(a, b, u):
    if a == b or u <= .0001:
        return {a: 1.}
    if u >= .9999:
        return {b: 1.}
    return {a: 1.-u, b: u}


def _blend(a, b, t):
    weights = {}
    for u, row in ((1.-t, a), (t, b)):
        for key, value in row.items():
            weights[key] = weights.get(key, 0.) + u * value
    return {key: w for key, w in weights.items() if w > 1e-6}


def _smooth_square(x, power):
    return math.copysign(abs(x) ** power, x)


def _project(axis, tangent):
    return (axis - tangent * axis.dot(tangent)).normalized()


def _triad(tangent, lateral, side):
    direction = tangent.normalized()
    across = _project(lateral, direction)
    depth = direction.cross(across)
    return across, depth if side == 'l' else -depth


class _Pattern:
    """Closed material panels with armature weights and grain-coherent UVs."""

    def __init__(self):
        self.points = []
        self.weights = []
        self.polys = []
        self.layers = []
        self.uv = []

    def vert(self, point, weights):
        index = len(self.points)
        self.points.append(point.copy())
        self.weights.append(weights.copy())
        return index

    def face(self, indices, material, coords):
        self.polys.append(indices)
        self.layers.append(material)
        self.uv.extend((u / UV_UNIT, v / UV_UNIT) for u, v in coords)

    def sew(self, a, b, color, t, skip=()):
        """Close a strip, unwrapping measured distances around the section."""
        n = len(a)
        assert n == len(b)
        points = self.points
        ds = sum((points[a[i]] - points[b[i]]).length for i in range(n)) / n
        u = 0.
        for i in range(n):
            j = (i + 1) % n
            step = ((points[a[i]] - points[a[j]]).length +
                    (points[b[i]] - points[b[j]]).length) * .5
            mat = color(i) if callable(color) else color
            if i not in skip:
                self.face((a[i], a[j], b[j], b[i]), mat, (
                    (u, t), (u+step, t), (u+step, t+ds), (u, t+ds)))
            u += step
        return t + ds

    def end(self, ring, material, center, weights):
        cap = self.vert(center, weights)
        for i, point in enumerate(ring):
            f = ring[(i + 1) % len(ring)]
            u, v = self.points[point] - center, self.points[f] - center
            self.face((cap, point, f), material,
                      ((0., 0.), (u.length, 0.), (v.dot(u.normalized()), v.cross(u.normalized()).length)))

    def attach(self, ob):
        palette = list(dict.fromkeys(self.layers))
        mesh = bpy.data.meshes.new('Mercy | field gloves and rolled sleeves')
        # Omit the unused palm grid under the continuous thumb web.
        used = sorted({index for poly in self.polys for index in poly})
        remap = {i:j for j,i in enumerate(used)}
        mesh.from_pydata([self.points[i] for i in used], [],
                         [tuple(remap[i] for i in face) for face in self.polys])
        for color in palette:
            material = bpy.data.materials.get(color) or bpy.data.materials.new(color)
            material.diffuse_color = [pow(i / 255., 2.2) for i in bytes.fromhex(color)] + [1.]
            material.roughness = .42 if color in (IRON, COPPER, GILT) else .74
            mesh.materials.append(material)

        for face, color in zip(mesh.polygons, self.layers):
            face.material_index = palette.index(color)
            face.use_smooth = True

        uv = mesh.uv_layers.new(name='Leather')
        for idx, coord in enumerate(self.uv):
            uv.data[idx].uv = coord

        edit = bmesh.new()
        edit.from_mesh(mesh)
        assert all(e.is_manifold for e in edit.edges)
        bmesh.ops.recalc_face_normals(edit, faces=list(edit.faces))
        edit.to_mesh(mesh)
        edit.free()
        mesh.update()

        obj = bpy.data.objects.new('Mercy | weighted hands', mesh)
        bpy.context.collection.objects.link(obj)
        obj.parent = ob
        groups = {bone.name: obj.vertex_groups.new(name=bone.name) for bone in ob.data.bones}
        for i, source in enumerate(used):
            influences = self.weights[source]
            total = sum(influences.values())
            assert 1 <= len(influences) <= 4 and abs(total - 1.) < .0001
            for group, amount in influences.items():
                groups[group].add([i], amount / total, 'REPLACE')
        skin = obj.modifiers.new('Mercy | low strain', 'ARMATURE')
        skin.object = ob
        return obj


def _palm_band(side, t):
    """Transition from the round gauntlet to the flattened four finger webs."""
    lt = side == 'l'
    w, e = WRIST[side], ELBOW[side]
    bones = chains(side)
    d = (w - e).normalized()
    end = (bones['pinky'][0] + bones['index'][0]) * .5
    u = max(0., t)
    aim = V((0., 1., .11)) if lt else V((.89, -.41, .02))
    guide = V((.39,.81,-.26)).normalized() if lt else d
    a = w + (3.02 if lt else 2.5)*guide
    b = end - 1.85*aim
    center = (w + guide*t*7. if t < 0 else
              (1-u)**3*w + 3*u*(1-u)**2*a + 3*u*u*(1-u)*b + u**3*end)
    width0 = (V((.85, -.42, .21)) if lt else V((-.55, .11, .86)))
    width1 = (bones['index'][0] - bones['pinky'][0]).normalized()
    width = _project(width0, guide).lerp(width1, _ease(u)).normalized()
    outer0 = guide.cross(_project(width0, guide)) * (1 if lt else -1)
    outer1 = V((0., .1, -1.)) if lt else V((.20, 1., -.05))
    normal = outer0.lerp(outer1, _ease(u)).normalized()
    # Along the radial edge, the pad of the thumb blends into the
    # thenar volume instead of producing a mirror of the ulnar edge.
    half = 2.87 + .76 * _ease(u*1.4) + .14 * sin(PI*u)
    layer = 1.81 + (.47 if lt else .19) * sin(PI*u) - .71 * _ease((u-.33)/.67)
    return center, width, normal, half, layer


def _palm_coords(side, t, index):
    """40-vertex perimeter, four dorsal and four palmar edges per digit."""
    lt = side == 'l'
    if 0 <= index <= 16:
        u, v = (index-8)/8, 1.
    elif 20 <= index <= 36:
        u, v = (28-index)/8, -1.
    else:
        i = index - (18 if index < 20 else 38)
        u = 1.0 if index < 20 else -1.
        v = -i * u * .34

    center, width, normal, half, depth = _palm_band(side, t)
    v *= 1 - .435 * abs(u)**3.4
    if index in (17, 18, 19, 37, 38, 39):
        u *= 1.085 - .10 * abs(v)
    # Offset the dorsal tendons and soft inner pad under the thumb.
    crease = sin((u+1)*4*PI - PI*.5)*.074 * _ease((t-.38)*3.)
    tuft = math.exp(-((t-.46)/.28)**2) * math.exp(-((u-.41)/.42)**2)
    drift = sin(27*t + u*2.2)*.04*math.exp(-((t-.19)/.28)**2)
    p = center + width*u*half + normal*(depth+crease+drift+.26*tuft*(v < 0))*v

    # Independent knuckles give the first finger its longer reach forward
    # over the trigger, whereas the support glove lies across the stock.
    pos = max(0., min(4., (u+1.)*2))
    chord = min(3, max(0, int(pos)))
    local = pos - chord
    root = chains(side)[ORDER[chord]][0]
    across = V((1., 0., 0.)) if lt else V((.14, 0., 1.)).normalized()
    span = (1.855 if lt else 1.92)
    target = root + across * (local-.5) * span
    if not lt:
        q = root
        neighbor = min(3, chord+1) if local > .5 else max(0, chord-1)
        adj = chains(side)[ORDER[neighbor]][0]
        target = q.lerp((q+adj)*.5, 2.*abs(local-.5))
        target.x -= .87 * max(0., 1. - abs(pos-3.)*2.)
        if neighbor == chord:
            target += across*(local-.5)*span
    if index in (17, 18, 19, 37, 38, 39):
        target += across * math.copysign(.12*span, u)
    depth_at_web = V((0., .105, -1.)) if lt else V((.61, .825, 0.)).lerp(
        V((.04, 1., 0.)), _ease((pos-2.6)/.9))
    saddle = (1.04-.39*abs((local-.5)*2)**2) if abs(v) > .40 else abs(v)*1.65
    target += depth_at_web * math.copysign(saddle, v) if v else V()
    approach = V((0., 1., .09)) if lt else V((.91, -.46, .02))
    target -= approach * (1.-t) * 4.7
    if not lt:
        target.y += .43 * sin(PI*t)
    return p.lerp(target, _ease((t-.39)/.61))


def _glove(pattern, side):
    hand, fore = 'hand_'+side, 'forearm_'+side
    rings = []
    distance = 0.
    for t in (-.24, -.15, -.08, -.04, 0., .065, .13, .185, .245, .35,
              .47, .60, .70, .79, .86, .92, .965, 1.):
        row = []
        for i in range(40):
            skin = _weights(fore, hand, _ease((t+.31)/.64))
            if t > .86:
                u = (i/4 if i <= 16 else (36-i)/4 if 20 <= i <= 36 else
                     (4. if i < 20 else 0.))
                a = max(0, int(u - .5))
                b = min(3, a+1)
                finger = _weights(ORDER[a]+'_01_'+side, ORDER[b]+'_01_'+side,
                                  max(0., min(1.,u-a-.5)))
                skin = _blend(skin, finger, .46*_ease((t-.86)/.14))
            row.append(pattern.vert(_palm_coords(side, t, i), skin))
        if rings:
            skip = range(16,26) if side=='l' and 5 < len(rings) <= 11 else ()
            distance = pattern.sew(rings[-1], row, HIDE if t > .01 else WRAP, distance, skip)
        else:
            pattern.end(row, WRAP, _palm_band(side, t)[0], {fore: 1.})
        rings.append(row)
    final = rings[-1]
    # The shared sides of adjacent finger rings *are* the webbing. Their
    # vertices blend both first joints and the palm at the finger roots.
    sep = [[final[j] for j in (0,39,38,37,36)]]
    for i in range(1, 4):
        a, b = final[4*i], final[36-4*i]
        direction = V((0., 1., 0.)) if side == 'l' else V((.84, -.54, 0.))
        if side == 'r' and i == 3:
            direction = V((.37, .61, .9))
        sep.append([a]+[pattern.vert(pattern.points[a].lerp(pattern.points[b], j/4) +
                                     direction*(.18*sin(PI*j/4)),
                                     _blend(pattern.weights[a],pattern.weights[b],j/4))
                        for j in (1, 2, 3)] + [b])
    sep.append([final[j] for j in (16,17,18,19,20)])
    for i, digit in enumerate(ORDER):
        root = [sep[i][2], sep[i][1]] + final[4*i:4*i+5] + sep[i+1][1:4]
        root += final[32-4*i:37-4*i] + [sep[i][3]]
        assert len(root) == 16
        _finger(pattern, side, digit, root)
    _finger(pattern, side, 'thumb', None, rings)
    _tailor_palm(pattern, side, rings)


def _finger(pattern, side, digit, root, palm=None):
    thumb = digit == 'thumb'
    left = side == 'l'
    path = chains(side)[digit]
    radius = {'thumb': 1.15, 'index': .912, 'middle': .949, 'ring': .907, 'pinky': .824}[digit]
    joints = [f'{digit}_0{i}_{side}' for i in (1, 2, 3)]
    vectors = [b-a for a, b in zip(path, path[1:])]
    axis = [v.normalized() for v in vectors]
    rows = []
    length = 0.
    if root:
        rows.append(root)

    def section(center, tangent, span, thick, skin, dye, phase, fold=None):
        nonlocal length
        direction = tangent.normalized()
        if thumb:
            target = (V((.00, -.66, .81)) if left else
                      V((-1., -.38, 0.)).lerp(V((0., -1., .13)), min(1., phase*1.68)))
            outer = _project(target, direction)
            width = outer.cross(direction) * (1. if left else -1.)
        else:
            lateral = V((1., 0., 0.)) if left else V((0., 0., 1.))
            width, outer = _triad(direction, lateral, side)
        row = []
        for j in range(16):
            angle = TAU * j / 16.
            u = _smooth_square(-cos(angle), .838)
            v = _smooth_square(sin(angle), .827)
            # Crescent of softer leather on the pad side. The small
            # asymmetry at the tip keeps a relaxed hand from reading as a
            # row of identical tubing as the weapon swings into view.
            pad = .062*sin(PI*phase) * max(0., -v)
            p = center + width*(u*span) + outer*v*(thick+pad)
            if thumb:
                # Raised knuckles and a wider fan of leather at the foot
                # of the thumb. Keep the contact side of the tip true.
                root_flare = math.exp(-((phase-.126)/.136)**2)
                saddle = math.exp(-((phase-.50)/.115)**2)
                bulge = math.exp(-((phase-.643)/.058)**2)
                seam = .065*sin(phase*47.+1.3*u)*max(0.,1.-phase/.5)
                if left:
                    p += width*(.44*min(0.,u)*root_flare + .064*bulge*u)
                p += outer*max(0.,v)*(.116*root_flare-.151*saddle+.102*bulge+seam)
            if fold is not None and v < 0.:
                # The inside of a knuckle folds into a pinched gusset while
                # its dorsal strip splays. Reserve the extra width of the
                # loaded curl before attaching the crease weights.
                knot, t = fold
                a, b = axis[knot-1], axis[knot]
                length0 = min(1.62*radius if knot == 1 else 1.09*radius,
                              .471*vectors[knot-1].length,
                              (.47 if knot == 1 else .61)*vectors[knot].length)
                line = path[knot] + (a if t < .5 else b) * (2.*t-1.) * length0
                crease = (line + width*u*span + outer*v*radius*(1.-.072*sin(PI*t)))
                p = p.lerp(crease, _ease(-v))
            if not thumb and phase < .12:
                p = pattern.points[root[j]].lerp(p, .57+phase*3.5)
            if left and not thumb and phase <= .221:
                # The hollow just above each finger crotch stretches into
                # an asymmetrical cushion. Do not raise the pressure face.
                belly = math.exp(-((phase-.108)/.056)**2)
                hollow = math.exp(-((phase-.042)/.027)**2)
                p += outer*(.061*belly*max(0.,v) - .076*v*hollow)
                p -= width*(.037*u*math.exp(-((phase-.181)/.064)**2))
            row.append(pattern.vert(p, skin))
        if rows:
            def shade(index):
                if dye == WELT or dye == EDGE:
                    return dye if index < 8 else WRAP
                if index in (0, 7, 8, 15):
                    return WRAP
                if left and not thumb and phase < .096:
                    return HIDE if phase < .063 else BRUISE
                return dye if index < 8 else BRUISE
            length = pattern.sew(rows[-1], row, shade, length)
        elif not (left and thumb):
            pattern.end(row, dye, center - .13*direction, skin)
        rows.append(row)

    if thumb and left:
        # Reserve the radial opening in the same continuous glove as the
        # four finger webs. Fan the metacarpal out into the palm instead
        # of plunging a tube through it.
        section(path[0]+vectors[0]*.58, axis[0], radius*1.27, radius*1.21,
                {joints[0]:1.}, WRAP, .58/3)
        rows = _web(pattern, palm, rows[0])
    elif thumb:
        for t, multiplier in ((-.105, .81), (.02, 1.31), (.19, 1.51), (.36, 1.54), (.57, 1.33)):
            web = V((.73, .57, -.55)) * (1.-_ease(t/.61))
            section(path[0] + vectors[0]*t + web, axis[0], radius*multiplier, radius*multiplier,
                    _weights('hand_'+side, joints[0], _ease((t+.16)/.60)), WRAP, t*.33)
    else:
        for t, height in ((.12, 1.02), (.24, 1.01), (.47, .98), (.64, .97)):
            section(path[0]+vectors[0]*t, axis[0], radius * .978, radius*height,
                    _weights('hand_'+side, joints[0], .48+.52*_ease(t/.32)), HIDE, t*.33)

    for knot in (1, 2):
        # Fan leather over the outside of each joint and compress it into
        # two creases on the inside. Each phalanx has its own weights.
        a, b = axis[knot-1], axis[knot]
        reach = min(.97*radius, vectors[knot-1].length*.31, vectors[knot].length*.45)
        peak = 1.1 if thumb and knot == 1 else 1.02 if knot == 1 else .96
        for t, height, color in ((0., .975, HIDE), (.22, .946, BRUISE), (.30, .921, WRAP),
                                 (.48, 1.018, HIDE), (.67, .968, HIDE), (.75, .925, BRUISE),
                                 (1., .952, HIDE)):
            center = path[knot] + reach * ((t*t)*b - (1.-t)**2*a)
            fraction = knot/3 + (t-.5)*.157
            section(center, a.lerp(b,t), radius*peak*.98, radius*peak*height,
                    _weights(joints[knot-1], joints[knot], .68*t+.32*_ease(t)),
                    color, fraction, (knot,t) if left and not thumb else None)
        if knot == 1:
            section(path[1]+vectors[1]*.5, b, radius*.944, radius*.975, {joints[1]:1.}, HIDE, .5)

    last = {joints[2]: 1.}
    tip = path[3]
    tip_width = radius * .854
    tip_height = 1.215 if thumb and left else 1.05 if thumb else radius*.876
    for t, height in ((-.47, .95), (0., 1.), (.35, .90), (.66, .69), (.85, .39)):
        section(tip+axis[2]*t*tip_width, axis[2], tip_width*height, tip_height*height,
                last, HIDE, 1.)
    pattern.end(rows[-1], HIDE, tip + axis[2]*tip_width*.933, last)
    _tailor_finger(pattern, side, digit, rows)
    return rows


def _web(pattern, palm, top):
    """Sweep a sixteen-sided thumb into a larger curved palmar opening."""
    grid = ([(16,v) for v in range(8,5,-1)] + [(u,5) for u in range(16,26)] +
            [(26,v) for v in range(5,11)] + [(u,11) for u in range(26,16,-1)] +
            [(16,v) for v in range(11,8,-1)])
    outer = [palm[v][u] for u,v in grid]
    assert len(outer) == 32
    # The short side of this skin fold cups the thenar eminence at the
    # wrist. The far side sweeps into a concave web beside the index.
    pattern_rows = []
    length = 0.
    for t in (.146, .343, .596, .792):
        ring = []
        for i,j in enumerate(top):
            a = outer[2*i]
            p = pattern.points[a]
            q = pattern.points[j]
            toward = p.lerp(q,t)
            a0 = i*TAU/16
            distal = max(0.,-sin(a0))
            ridge = max(0.,sin(a0))
            hollow = math.exp(-((i-9.)/1.25)**2)
            arch = V((.18*cos(a0)+.11*hollow, -.52*ridge-.61*distal-.28*hollow,
                      .36+.15*ridge-.31*hollow))
            point = toward + sin(PI*t)*arch
            blend = _blend(pattern.weights[a],pattern.weights[j],.68*t+.32*_ease(t))
            ring.append(pattern.vert(point, blend))
        if pattern_rows:
            length=pattern.sew(pattern_rows[-1], ring, HIDE, length)
        else:
            for i in range(16):
                a,b,c = [outer[(2*i+k)%32] for k in (0,1,2)]
                x,y = ring[i],ring[(i+1)%16]
                coords = ((0.,0.),(.45,0.),(.90,0.),(0.,.42),(.90,.42))
                for ix,face in (((0,1,3),(a,b,x)),((1,2,4),(b,c,y)),((1,4,3),(b,y,x))):
                    pattern.face(face,HIDE,[coords[k] for k in ix])
        pattern_rows.append(ring)
    pattern.sew(pattern_rows[-1],top,WRAP,length)
    return pattern_rows+[top]


def _thread(pattern, path, radius, color, n=5, closed=False):
    """Saddle stitch or narrow piping, transported over a weighted surface."""
    x = None
    row = first = None
    length = 0.
    for i, (point, weights) in enumerate(path):
        a = path[(i-1) % len(path) if closed else max(0, i-1)][0]
        b = path[(i+1) % len(path) if closed else min(len(path)-1, i+1)][0]
        tangent = (b-a).normalized()
        if x is None or abs(x.dot(tangent)) > .95:
            x = tangent.orthogonal().normalized()
        x = _project(x, tangent)
        y = tangent.cross(x)
        # Slightly rounded ends of each length of thread.
        ring = [pattern.vert(point + radius*(x*cos(TAU*j/n)+y*sin(TAU*j/n)), weights)
                for j in range(n)]
        if row:
            length = pattern.sew(row, ring, color, length)
        else:
            first = ring
            if not closed:
                pattern.end(ring, color, point-tangent*radius*.57, weights)
        row = ring
    if closed:
        pattern.sew(row, first, color, length)
    else:
        pattern.end(row, color, point+tangent*radius*.57, weights)


def _surface(pattern, rings):
    """Move stitches with the panel beneath, including joint blends."""
    centers = [sum((pattern.points[i] for i in row), V())/len(row) for row in rings]

    def sample(u, v, height=0.):
        i, j = math.floor(u), min(len(rings)-2, math.floor(v))
        a, b = u-i, v-j
        n = len(rings[0])
        a0, a1 = rings[j][i%n], rings[j][(i+1)%n]
        b0, b1 = rings[j+1][i%n], rings[j+1][(i+1)%n]
        p0, p1 = pattern.points[a0], pattern.points[a1]
        q0, q1 = pattern.points[b0], pattern.points[b1]
        pt, qt = p0.lerp(p1, a), q0.lerp(q1, a)
        pos = pt.lerp(qt, b)
        normal = (p1-p0).lerp(q1-q0, b).cross(qt-pt).normalized()
        if normal.dot(pos-centers[j].lerp(centers[j+1], b)) < 0.:
            normal = -normal
        weights = _blend(_blend(pattern.weights[a0],pattern.weights[a1],a),
                         _blend(pattern.weights[b0],pattern.weights[b1],a), b)
        if len(weights) > 4:
            weights = dict(sorted(weights.items(), key=lambda x:-x[1])[:4])
            total = sum(weights.values())
            weights = {name: amount/total for name,amount in weights.items()}
        return pos + height * normal, weights

    return sample


def _inset(pattern, surface, layout, color, thick=.086, m=10, n=8):
    """Closed cloth applique with a planed sloping lip."""
    strips = []
    distance = 0.
    for j in range(n+1):
        row = []
        for i in range(m+1):
            a,b = layout(i/m,j/n)
            layer = thick * (.68 if i in (0,m) or j in (0,n) else 1.)
            row.append(pattern.vert(*surface(a,b,layer)))
        for i in range(m,-1,-1):
            a,b = layout(i/m,j/n)
            row.append(pattern.vert(*surface(a,b,-.036)))
        if strips:
            distance = pattern.sew(strips[-1],row,color,distance)
        strips.append(row)
    for row in (strips[0],strips[-1]):
        for k in range(m):
            pattern.face((row[k],row[k+1],row[-2-k],row[-1-k]),color,
                         ((k,0.),(k+1,0.),(k+1,.1),(k,.1)))


def _tailor_palm(pattern, side, rings):
    surface = _surface(pattern,rings)

    def shield(u,v):
        if side == 'r':
            return 8.46+(u-.5)*(7.9-.57*(2*v-1.)**4), 5.93+4.7*v-.35*(2*u-1.)**2
        w = 5.81 - .82*(2*v-1)**4
        top = 11.94 - .96*(2*u-1)**2 + .17*cos(TAU*3*u)
        bottom = 6.25 + .94*(2*u-1)**4
        return 8.+(2*u-1)*w, bottom+(top-bottom)*v
    _inset(pattern,surface,shield,WRAP,.102 if side=='l' else .076,12,9)
    for edge in (.041,.959):
        _thread(pattern,[surface(*shield(edge,j/11),.102) for j in range(12)],.061,OIL)
        for j in range(7):
            u = .112 if edge < .5 else .888
            start = .10+.116*j
            _thread(pattern,[surface(*shield(u,t),.143) for t in (start,start+.059)], .037,TACK)
    _thread(pattern,[surface(*shield(j/16,.97),.085) for j in range(17)], .055,EDGE)

    # The three narrow ridges are worn into the leather by the tendons,
    # ending just shy of the articulation line.
    for i in range(3):
        u = .254+i*.246
        _thread(pattern,[surface(*shield(.5+(u-.5)*(.63+.37*t),.168+.68*t),.136)
                         for t in (0., .15, .34, .48, .67, .84, 1.)],.057,BRUISE)
    # Separate ulnar reinforcement. Neither its cord nor the crossed
    # repair passes over the contact patch on the inside of the grip.
    if side == 'l':
        def pad(u,v):
            x = 34.82 + (u-.5)*(6.16-1.46*(2*v-1)**4)+.19*v
            y = 6.9 + 6.21*v + .88*(2*u-1)**2*(1.-2*v)
            return x,y
        _inset(pattern,surface,pad,BRUISE,.12,8,8)
        _thread(pattern,[surface(*pad(.06,t/9), .127) for t in range(10)], .063, WELT)
        _thread(pattern,[surface(*pad(t/8,.97), .098) for t in range(9)], .064, EDGE)
        for i in range(7):
            t = .08+i*.12
            _thread(pattern,[surface(*pad(.17,k), .151) for k in (t,t+.067)],.046, TACK)
        for i in range(3):
            t = .26+.145*i
            _thread(pattern,[surface(*pad(u,s),.145) for u,s in ((.37,t),(.64,t+.12))],.048,OIL)
            _thread(pattern,[surface(*pad(u,s),.169) for u,s in ((.4,t+.12),(.64,t))],.044,TACK)
        # Curved palm creases and two angled bar tacks where the wrist
        # strap takes the pull of the stock.
        for u,v,start,stop in ((27.24,7.58,4.36,4.61),(29.47,11.02,3.06,2.38)):
            _thread(pattern,[surface(u+start*t,v+stop*t-.38*sin(t*PI),.014)
                             for t in (0.,.19,.37,.53,.69,.85,1.)],.045,BRUISE)
        for v in (6.24,6.9):
            _thread(pattern,[surface(u,v+.14*j,.032) for j,u in enumerate((31.3,32.1,32.8))],.041,WRAP)


def _tailor_finger(pattern, side, digit, rows):
    surface = _surface(pattern,rows)
    if digit == 'thumb':
        def thumb_piece(u,v):
            width = 6.07-1.30*(2*v-1)**4
            return 4.+width*(u-.5), 1.24+8.16*v+.73*(2*u-1)**2*(1.-2*v)
        _inset(pattern,surface,thumb_piece,BRUISE,.106,10,12)
        for edge in (.08,.92):
            _thread(pattern,[surface(*thumb_piece(edge,t/12),.117) for t in range(13)],.059,WELT)
        for i in range(5):
            a=.13 + .15*i
            _thread(pattern,[surface(*thumb_piece(.235,t),.143) for t in (a,a+.076)], .042,TACK)
        _thread(pattern,[surface(*thumb_piece(i/12,.951),.123) for i in range(13)],.051,EDGE)
        # No piping crosses the intermediate joint or opposing thumb pad.
        for edge in (1.46,6.49):
            _thread(pattern,[surface(edge,t,.022) for t in (10,11,12,13,15,16,18,20,21,22)],.039,WRAP)
        for i in range(3):
            _thread(pattern,[surface(5.85,t,.028) for t in (11.2+1.7*i,12.06+1.7*i)],.033,TACK)
        # Soft nail shield with a small leather half-moon at the tip.
        def tip(u,v):
            edge = 2*u-1.
            return 4.+edge*(2.59-.43*(2*v-1.)**4), 17.91+5.04*v-.97*v*edge*edge
        _inset(pattern,surface,tip,BRUISE,.055,6,5)
        _thread(pattern,[surface(*tip(a/8,.89),.061) for a in range(9)], .043, EDGE)
    else:
        for edge in (1.51,6.49):
            _thread(pattern,[surface(edge,t,.018) for t in (1,2,3,4,6,8,10,12,14,16,18,20,21)],.034,WELT)
        # The palm is frequently seen edge-on in the reload. A shallow
        # crown catches the sun as each curled finger clears the tray.
        _thread(pattern,[surface(t,3.49,.043) for t in (1.5,2,3,4,5,6,6.5)], .047,WRAP)
        for i in range(2):
            _thread(pattern,[surface(t,3.10,.031) for t in (2.19+2.*i,3.35+2.*i)],.037,TACK)
        if side == 'l':
            # Keep these out of the stock contact line. The palm face has
            # one shallow roll at each finger root, and diagonal wear on
            # either side of the flexing knuckle.
            for edge in (9.34,14.66):
                _thread(pattern,[surface(edge,t,.02) for t in (1.24,2.,3.,4.,5.1)],.033,WRAP)
            _thread(pattern,[surface(u,1.75+.22*sin((u-9.45)*.64),.021)
                             for u in (9.4,10.2,11.,12.,13.,13.8,14.6)],.036,WRAP)
            for edge in (10.0,14.0):
                _thread(pattern,[surface(edge,t,.025) for t in (2.18,2.68)],.032,EDGE)


def _sleeve(pattern, side):
    """Waxed twill gathered into a rolled sleeve with a fitted leather cuff."""
    w, e = WRIST[side], ELBOW[side]
    axis = (w-e).normalized()
    facing = _project(-w, axis)
    across = axis.cross(facing)
    length = (w-e).length
    hand, fore = 'hand_'+side, 'forearm_'+side
    left = side == 'l'
    phase = .17 if left else 2.73
    # Extended tools can pull the entire elbow into frame. Continue the
    # same weighted skin to the shoulder end of the first-person sleeve.
    extension = 25. if left else 42.
    hem = length + extension

    def skin(along):
        return _weights(fore, hand, .56*_ease((along+3.23)/3.6))

    def place(z, a, radius, offset=0., squeeze=.91):
        side_to_side = across * _smooth_square(sin(a), .936)
        up = facing * (_smooth_square(cos(a), .936) * squeeze)
        return (w + axis*z + (side_to_side + up)*(radius+offset), skin(z))

    def ruffle(z, a):
        drop = max(0., min(1., (-z-6.) / (length-6.)))
        # A hanging cloth fold is oblique. Its lower edge sits beneath
        # the highlight, and deep compression fans towards the seam.
        g = .58*sin(2.1*a+phase) + .33*sin(3.*a-1.8*phase)
        ridge = (-z-6.)*.69 + 1.54*g + .61*sin(.26*z+3.*a)
        grooves = .165*sin(5*a + phase + .13*z) + .123*sin(8*a-.17*z + phase)
        gather = .34*sin(ridge) + .123*sin(2*ridge+.45) + .093*sin(.83*z+3.4*g+phase)
        crease = -.28*math.exp(-((z+10.6+1.7*g)/.43)**2)
        return grooves + gather*(1.06-.77*drop) + crease

    def cloth(z, a, offset=0.):
        t = max(0., min(1., (-z-5.1) / (length-5.1)))
        gathered = _ease((-z-5.83)/2.97)
        outer = 4.01 + (1.22+.92*sin(t*2.62) + ruffle(z,a))*gathered
        shoulder = max(0.,-length-z)
        outer += _ease(shoulder/16.)*(1.35+.34*sin(a+phase+.13*z))
        outer += .42*math.exp(-((shoulder-3.8+1.33*cos(a))/.97)**2)
        return place(z, a, outer, offset, .887)

    def tube(profile, surface, panels):
        prev = None
        distance = 0.
        for z, offset, dye in profile:
            ring = [pattern.vert(*surface(z, TAU*j/panels, offset)) for j in range(panels)]
            if prev:
                distance = pattern.sew(prev, ring, dye, distance)
            else:
                pattern.end(ring, dye, w + axis*(z-.125), skin(z))
            prev = ring
        pattern.end(prev, dye, w + axis*(z+.125), skin(z))

    folds = [(-hem, -1., HEM), (-hem+.42, -.27, HEM)]
    for i in range(17):
        folds.append((-hem+.98+(extension-1.98)*i/17,0.,SLEEVE))
    for i in range(35):
        z = -length-1. + (length-5.05)*i/34
        folds.append((z, 0., SLEEVE))
    folds += [(-5.97, .215, HEM), (-5.68, .153, HEM), (-5.46, -.08, SLEEVE), (-5.35, -.74, HEM)]
    tube(folds, cloth, 32)

    seam = 1.15 if left else -.75
    seam_start=[-hem+1.4+(extension-1.4)*i/18 for i in range(18)]
    seam_z=seam_start+[-length+(length-7.9)*i/23 for i in range(24)]
    _thread(pattern, [cloth(z, seam-.052, .045) for z in seam_z], .118, HEM)
    _thread(pattern, [cloth(z, seam+.025, .083) for z in seam_z], .061, DENIM)
    for i in range(11):
        z = -7.99-.94*i
        _thread(pattern, [cloth(z, seam+.10, .085), cloth(z-.48, seam+.10, .085)], .05, CORD)

    # Edge of the oilskin folded back on itself and tucked behind the cuff.
    def band(z, a, offset=0.):
        bunch = .131*sin(4*a+phase) + .086*sin(7*a+.34*phase)
        return place(z+.19*sin(a+phase)+.088*sin(3*a), a, 4.38+bunch, offset)
    tube([(-7.73, -.20, HEM), (-7.62, .49, HEM), (-7.36, .68, DENIM),
          (-7.12, .64, SLEEVE), (-6.71, .43, SLEEVE), (-6.25, .19, SLEEVE),
          (-6.03, .145, HEM), (-5.73, .14, DENIM), (-5.47, -.04, SLEEVE),
          (-5.38, -.61, HEM)], band, 32)

    def boot(z, a, offset=0.):
        bulge = .14*sin(2.*a-.5)*sin(.54*z) + .063*sin(5.*a+phase+.76*z)
        return place(z, a, 3.79+bulge, offset, .884)
    tube([(-6.58, -.95, OIL), (-6.36, .104, OIL), (-5.84, .26, WRAP),
          (-5.49, .33, WRAP), (-5.235, .28, HIDE), (-5.06, .146, WELT),
          (-4.84, .101, HIDE), (-4.37, .024, HIDE), (-3.42, -.032, HIDE),
          (-2.21, -.017, HIDE), (-1.56, .023, HIDE), (-1.29, .103, OIL),
          (-1.08, .20, WRAP), (-.904, .165, HIDE), (-.733, .088, EDGE),
          (-.62, -.021, WRAP), (-.56, -.61, OIL)], boot, 32)

    # The oiled wrist wrap is grooved at both edges to protect its stitches.
    for z, height in ((-4.74, .118), (-1.41, .071)):
        _thread(pattern, [boot(z, TAU*i/32, height) for i in range(32)],
                .067, WELT, closed=True)
        for i in range(22):
            a = -1.72 + i*.15
            _thread(pattern, [boot(z, a, height+.064), boot(z, a+.082, height+.058)], .045, TACK)

    # The trigger arm has the strap on the other side. Use the same
    # leather binding but let the bright emergency repair identify the left.
    if left:
        for sign in (-1., 1.):
            def link(angle):
                return boot(-3.07+.803*sin(angle), (.469*sign+.802*cos(angle))/3.78, .112+.026*sign)
            _thread(pattern, [link(TAU*j/24) for j in range(24)], .08, COPPER, 6, True)
        _thread(pattern, [boot(-3.98, -.002, .073), boot(-2.97, -.002, .076)], .042, GILT)
    for j in (-1, 1) if left else (1,):
        a = .56*j if left else -.45
        p, weights = boot(-3.02, a, .045)
        q, _ = boot(-3.02, a, .205)
        _thread(pattern, [(p,weights),(q,weights)], .207, COPPER, 9)

    if not left:
        buckle = [(-4.14, -.19), (-4.31, -.085), (-4.31, .385), (-4.15, .49),
                  (-1.85, .49), (-1.65, .41), (-1.65, -.085), (-1.85, -.19)]
        _thread(pattern, [boot(z, a, .18) for z, a in buckle], .155, COPPER, 7, True)
        _thread(pattern, [boot(-3.02, a, .254) for a in (-.205, .12, .28)], .121, GILT, 7)
        p, wt = boot(-3.02, .28, .02)
        q, _ = boot(-3.02, .28, .254)
        _thread(pattern, [(p,wt),(q,wt)], .145, IRON, 8)


def build():
    """Author a skinned pair in the current collection, without clearing the scene."""
    armature = build_armature()
    pattern = _Pattern()
    for side in ('l', 'r'):
        _glove(pattern, side)
        _sleeve(pattern, side)
    pattern.attach(armature)
    return armature
