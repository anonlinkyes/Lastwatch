"""Deform skeletons for the three visitors from the second sky.

The authored landmarks are the contact model in FoeMotion.h. Preserve them
when changing a silhouette. X forward, Y right, Z up, centimetres throughout.
"""
import bpy
from mathutils import Vector as V


NAMES = ('Runner', 'Drowned', 'Warden')
SOLE_HEIGHT = (6.75, 11.65, 12.8)
HIP = (89., 80., 121.)
NECK = (154., 159., 215.)
HINGE = ((11.,0.,162.), (12.,-9.,170.), (19.,0.,223.))
BELT = ((16.,4.,93.), (-17.,39.,94.), (35.,0.,116.))
MANTLE = (((-8,-19,149), (-27,-26,126), (-39,-27,96), 7),
          ((-17,41,138), (-29,43,102), (-48,31,72), 10),
          ((-45,31,200), (-57,40,160), (-58,41,103), 15))
TRINKET = (((7,-18,97), (3,-21,83), (-2,-23,70), 8),
           ((35,-21,94), (36,-23,85), (36,-23,75), 12),
           ((20,40,125), (15,46,104), (9,47,87), 9))

PARENT = {
    'root':None, 'Pelvis':'root', 'Torso':'Pelvis', 'Head':'Torso',
    'ThighL':'Pelvis', 'ThighR':'Pelvis', 'ShinL':'ThighL', 'ShinR':'ThighR',
    'FootL':'ShinL', 'FootR':'ShinR', 'UpperArmL':'Torso', 'UpperArmR':'Torso',
    'ForearmL':'UpperArmL', 'ForearmR':'UpperArmR', 'Jaw':'Head',
    'WristL':'ForearmL', 'WristR':'ForearmR', 'ClawL':'WristL', 'ClawR':'WristR',
    'Hem':'Pelvis', 'Drape':'Torso', 'Tassel':'Pelvis',
}


def _sign(side):
    if side in ('L','l',0):
        return -1.
    if side in ('R','r',1):
        return 1.
    raise ValueError('Unknown side')


def limb(kind, side):
    """Hip, knee, ankle, boot, shoulder, elbow and palm."""
    s = _sign(side)
    if kind == 0:
        pts = ((0,12*s,89), (17.6*s,16*s,48.2), (6.5*s-14,16*s,9.1),
               (6.5*s-7.4,16*s,9.1), (0,30.6*s,147), (-13*s,38.5*s,112),
               (20-13*s,39*s,109-6.2*s))
    elif kind == 1:
        pts = ((0,22*s,80), (7*s,24*s,44.5), (3.7*s,25*s,12.6),
               (7.1+3.7*s,25*s,12.6), (-7,47.7*s,137.8), (9.7,65*s,96.8),
               (45.2,65*s,93.2+6.1*s))
    elif kind == 2:
        pts = ((-7*s,29*s,121), (12*s,37*s,60), (-3.4*s,39.7*s,13.3),
               (11-3.4*s,39.7*s,13.3), (0,67.2*s,201.1), (7.6,87.8*s,130.9),
               (41.1,85.1*s,104.8))
    else:
        raise ValueError('Unknown creature')
    return tuple(map(V,pts))


def sole(kind, side):
    """Pad centre offsets, full XY extents, thickness and yaw at the boot."""
    s = _sign(side)
    if kind == 0:
        return [(-6.8,0,15.5,13.64,3.4,0), (3.1,.8*s,19.7,15.957,2.64,0)]
    if kind == 1:
        return [(-8,0,28,29.12,5.8,0), (7.5,s,34,32.64,5.2,0)]
    return [(-13,0,28,33.32,8,0)] + [
        (11,9.8*j+2*s,43,20,8.4,6*s+5*j) for j in (-1,1)]


def finger(kind, i):
    """Palm-relative root, joint and distal claw, i in {-1, 0, 1}."""
    square = i*i
    if kind == 0:
        a = V((3,3.5*i,-1))
        b = a + V((5.9-1.4*square,.68*i,-5.4))
        return a,b,b+V((-1.4-2*square,-.72*i,-10.+2*square))
    if kind == 1:
        a = V((5,6*i,-2))
        b = a + V((9-square,.7*i,-7-square))
        return a,b,b+V((-8,-i,-14+4*square))
    a = V((6,11*i,-5))
    b = a + V((11.-3*square,2*i,-12))
    return a,b,b+V((-5.-square,-2*i,-21.+4*square))


def landmarks(kind):
    points = {'root':V(), 'Pelvis':V((0.,0.,HIP[kind])),
              'Torso':V((0.,0.,(HIP[kind]+NECK[kind])*.5)),
              'Head':V((0.,0.,NECK[kind])), 'Jaw':V(HINGE[kind]),
              'Hem':V(BELT[kind]), 'Drape':V(MANTLE[kind][0]),
              'Tassel':V(TRINKET[kind][0])}
    for side in ('L', 'R'):
        hip,knee,ankle,boot,shoulder,elbow,palm = limb(kind,side)
        points.update({'Thigh'+side:hip, 'Shin'+side:knee, 'Foot'+side:boot,
                       'UpperArm'+side:shoulder,'Forearm'+side:elbow,
                       'Wrist'+side:palm,'Claw'+side:palm+finger(kind,0)[0]})
    return {key:points[key] for key in PARENT}


def ends(kind):
    h = landmarks(kind)
    points = {'root':V((0.,1.,0.)), 'Pelvis':h['Torso'], 'Torso':h['Head'],
              'Head':h['Head']+V((0.,0.,(28.,34.,45.)[kind])),
              'Jaw':h['Jaw']+V(((10.,16.,22.)[kind],0.,-7.)),
              'Hem':h['Hem']+V((0.,0.,-18.)), 'Drape':V(MANTLE[kind][2]),
              'Tassel':V(TRINKET[kind][2])}
    for side in ('L', 'R'):
        hip,knee,ankle,boot,shoulder,elbow,palm = limb(kind,side)
        points.update({'Thigh'+side:knee, 'Shin'+side:ankle,
                       'Foot'+side:boot+V(((12.,19.,28.)[kind],0.,0.)),
                       'UpperArm'+side:elbow, 'Forearm'+side:palm,
                       'Wrist'+side:h['Claw'+side],'Claw'+side:palm+finger(kind,0)[2]})
    return {key:points[key] for key in PARENT}


def build_armature(kind):
    """Build with independent segment offsets for ankle IK and head levelling."""
    return make_armature(NAMES[kind], PARENT, landmarks(kind), ends(kind))


def make_armature(label, parents, h, t):
    arm = bpy.data.armatures.new(label+' joints')
    ob = bpy.data.objects.new(label,arm)
    bpy.context.collection.objects.link(ob)
    bpy.context.view_layer.objects.active = ob
    ob.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    for name, parent in parents.items():
        b = arm.edit_bones.new(name)
        b.head, b.tail = h[name],t[name]
        if parent:
            b.parent = arm.edit_bones[parent]
            b.align_roll(V((0.,1.,0.)))
    bpy.ops.object.mode_set(mode='OBJECT')
    ob.select_set(False)
    arm.display_type='STICK'
    return ob


def build(kind):
    """One custom closed, weighted, UV-mapped surface collection per visitor."""
    if __package__:
        from . import FoesSculpt,FoesBody,FoesFaces
    else:
        import FoesSculpt,FoesBody,FoesFaces
    rig=build_armature(kind)
    art=FoesSculpt.Sculpt()
    FoesFaces.build(art,kind)
    FoesBody.build(art,kind)
    art.attach(rig)
    return rig
