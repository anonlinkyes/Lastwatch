"""Mercy cast. Original wearable art in centimetres, X forward, Y right.

Tool, Carry and Bolt are world-space attachment frames. The four civilians
bring their own work tools. Each militia member carries the player's actual
equipment supplied by Lastwatch.
"""
from math import sqrt
from collections import namedtuple

import bpy
from mathutils import Vector as V

if __package__:
    from . import Foes, FoesSculpt
else:
    import Foes, FoesSculpt


NAMES = ('Mira', 'Cooper', 'Linesman', 'Fisher', 'Ranger', 'Ada', 'Jo', 'Bram')
# Retain the established work colours and equipment. Soft accents differ
# between the older net mender, the younger cook and the travelling militia.
Look = namedtuple('Look', 'skin shadow flush lip hair lock coat hem scarf iris hat')
LOOK = (
    Look('DA9369','B16B51','E09C7B','A14B45','40292A','84513C','B73F2D','803726','EDA23F','247B7B','58372E'),
    Look('BE7753','92533C','CB805D','824238','472721','855638','1D5E68','192F40','E49C38','906032','202F45'),
    Look('995B40','714237','A66449','70342F','2F2028','603636','737B48','573932','C34432','A57442','BD3A30'),
    Look('DA9369','A96045','D0886E','874139','4D515B','C4BEB0','AD6336','633D2D','213048','38878D','1B5761'),
    Look('BE7753','8E503B','C97A60','8F4544','251F28','58403D','1C3447','224D59','31919A','A16E3B','63704C'),
    Look('BC7B58','8F4F3D','C58468','8E4540','565461','D2C6AC','1B6872','204159','E8AD46','588880','B3392F'),
    Look('9C5C41','70382E','AF6B50','893B3F','291E26','624144','C94732','942F29','F6DCAB','B77638','F4E3C9'),
    Look('DA9369','A55D40','DB8A70','9E5346','844026','C87C45','67734A','343E39','78432F','477F78','203449'),
)
HIP = (89.,)*len(NAMES)
NECK = (150.,)*len(NAMES)
SOLE_HEIGHT = (8.,)*len(NAMES)
EYE = 163.2
PARENT = {name.replace('Claw','Finger'): parent for name,parent in Foes.PARENT.items()}
PARENT.update({
    'ThumbL':'WristL', 'ThumbR':'WristR', 'Braid':'Head',
    'Eyes':'Head', 'Focus':'Eyes', 'Brows':'Head', 'InnerBrows':'Brows',
    'LipCorners':'Head', 'Tool':'root', 'Carry':'root', 'Bolt':'root',
})
_sign = Foes._sign


def limb(kind, side):
    """Hip, knee, ankle, boot, shoulder, elbow and wrist.

    The left leg Bram's mother made has a fixed 42.6 cm willow shank.
    Otherwise the lengths match VillagerMotion's two-link constraints.
    """
    s = _sign(side)
    armed = 1 <= kind <= 4
    hip = V((0.,11.*s,HIP[kind]))
    boot = V(((2. if armed else 5.)*s, (14. if armed else 11.)*s, SOLE_HEIGHT[kind]))
    shin = 42.6 if kind==7 and s<0. else 41.
    span = (boot-hip).length
    direction = (boot-hip).normalized()
    pole = V((1.,.22*s,0.))
    bend = (pole-direction*direction.dot(pole)).normalized()
    out = (42.**2-shin**2+span**2)/(2.*span)
    knee = hip+direction*out+bend*sqrt(42.**2-out**2)
    shoulder = V((1.,s*(26. if armed else 21.),135.))
    elbow = shoulder+V((-5.,5.*s,-sqrt(33.5**2-50.)))
    wrist = elbow+V((30.,-4.*s,sqrt(31.**2-916.)))
    return hip,knee,boot.copy(),boot,shoulder,elbow,wrist


def sole(kind, side):
    """Contact pads aligned with the original boot and heel at -8 cm."""
    return [(-1.8,0.,12.6,12.6,5.,0.),(8.3,0.,22.5,13.2,3.8,0.)]


def grip(kind, side):
    """Rest-space contact for a 3.5 cm handle with 55 degrees of curl."""
    return limb(kind,side)[-1]+V((6.45,-2.72*_sign(side),0.))


def landmarks(kind):
    h = {'root':V(), 'Pelvis':V((0.,0.,HIP[kind])), 'Torso':V((0.,0.,110.)),
         'Head':V((1.,0.,NECK[kind])), 'Jaw':V((4.,0.,158.)),
         'Hem':V((-8.,0.,93.)), 'Drape':V((9.,7.,142.)),
         'Tassel':V((8.,-18.,99.)), 'Braid':V((-9.,-5.,157.)),
         'Eyes':V((12.,0.,EYE)), 'Focus':V((13.,0.,EYE)),
         'Brows':V((12.3,0.,EYE+2.2)), 'InnerBrows':V((12.5,0.,EYE+2.2)),
         'LipCorners':V((12.,0.,EYE-7.32)), 'Tool':V(), 'Carry':V(), 'Bolt':V()}
    for side in ('L','R'):
        hip,knee,ankle,boot,shoulder,elbow,wrist = limb(kind,side)
        h.update({'Thigh'+side:hip,'Shin'+side:knee,'Foot'+side:boot,
                  'UpperArm'+side:shoulder,'Forearm'+side:elbow,'Wrist'+side:wrist,
                  'Finger'+side:wrist+V((7.15,0.,0.)),
                  'Thumb'+side:wrist+V((2.1,-1.12*_sign(side),2.4))})
    return {name:h[name] for name in PARENT}


def ends(kind):
    h = landmarks(kind)
    t = {'root':V((0.,1.,0.)), 'Pelvis':h['Torso'], 'Torso':h['Head'],
         'Head':h['Head']+V((1.,0.,24.)), 'Jaw':h['Jaw']+V((8.,0.,-5.)),
         'Hem':h['Hem']+V((-5.,0.,-18.)), 'Drape':h['Drape']+V((6.,3.,-23.)),
         'Tassel':h['Tassel']+V((4.,-3.,-12.)), 'Braid':h['Braid']+V((-6.,-4.,-22.))}
    for name in ('Eyes','Focus','Brows','InnerBrows','LipCorners'):
        t[name] = h[name]+V((2.,0.,0.))
    for name in ('Tool','Carry','Bolt'):
        t[name] = V((10.,0.,0.))
    for side in ('L','R'):
        t.update({'Thigh'+side:h['Shin'+side],'Shin'+side:h['Foot'+side],
                  'Foot'+side:h['Foot'+side]+V((15.,0.,0.)),
                  'UpperArm'+side:h['Forearm'+side],'Forearm'+side:h['Wrist'+side],
                  'Wrist'+side:h['Finger'+side],
                  'Finger'+side:h['Finger'+side]+V((6.,-2.*_sign(side),0.)),
                  'Thumb'+side:h['Thumb'+side]+V((4.,-3.*_sign(side),1.))})
    return {name:t[name] for name in PARENT}


def build_armature(kind):
    return Foes.make_armature(NAMES[kind], PARENT, landmarks(kind), ends(kind))


def build(kind):
    """One textured skin per character. All poses use the same skeleton."""
    if __package__:
        from . import KeepersDress, KeepersPortrait
    else:
        import KeepersDress, KeepersPortrait
    rig=build_armature(kind)
    art=FoesSculpt.Sculpt()
    KeepersPortrait.build(art,kind,LOOK[kind])
    KeepersDress.build(art,kind,LOOK[kind])
    art.attach(rig)
    return rig
