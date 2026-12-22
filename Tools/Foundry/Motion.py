"""No. 7 first-person performance, authored against the animated game prop.

The camera and mechanisms come from Lastwatch.Foundry.Reference. All hand
keys stay in the receiver's frame. The local player can sprint, turn, change
attachments or speed up a reload without leaving the glove behind.
"""
import json
import math
from pathlib import Path
from mathutils import Matrix, Quaternion, Vector

if __package__:
    from . import Arms, MotionScene
else:
    import Arms
    import MotionScene


LAST = dict(Rest=1, Reload=240, Fire=30, Sprint=60, Aim=36, Inspect=180, Cast=30, Draw=40)
SECONDS = dict(Rest=1., Reload=1.65, Fire=.25, Sprint=4.34/8.5, Aim=.216,
               Inspect=2.36, Cast=.18, Draw=.38)
BEATS = {
    'Reload': {0: 'Loosen', 17: 'Clear wood', 35: 'Turn under', 50: 'Oppose thumb',
               53: 'Unlock', 71: 'Out of rail', 102: 'Exchange', 134: 'Aligned',
               149: 'Seated', 160: 'Thumb off', 180: 'Open hand', 207: 'Catch wood',
               230: 'Settle'},
    'Fire': {0: 'Break', 5: 'Recoil', 11: 'Lock', 15: 'Release'},
    'Sprint': {0: 'Outside foot', 30: 'Inside foot'},
    'Aim': {0: 'Shoulder', 27: 'Cheek contact', 36: 'Sight picture'},
    'Inspect': {0: 'Raise', 37: 'Ferry plate', 66: 'Change grip', 100: 'Bolt',
                141: 'Return', 174: 'Close'},
    'Cast': {0: 'Release', 16: 'Below stock', 30: 'Clear frame'},
    'Draw': {0: 'Low carry', 13: 'Support rises', 26: 'Contact', 34: 'Thumb closes'}
}

X, Y, Z = Vector((1, 0, 0)), Vector((0, 1, 0)), Vector((0, 0, 1))
I = Matrix.Identity(4)
MCP = Vector((49., 13.42, -20.30))

# The grasp closes in the cassette's local frame. On the reach, the radial
# side of the wrist leads. On release the thumb lifts first and the heel of
# the hand drops before the fingers pass under the fore-end.
# phase, metacarpal centre XYZ in cm, pronation, pitch, yaw in degrees
RELOAD = (
    (0., 49., 13.42, -20.30, 0., 0., 0.),
    (.022, 49., 13.38, -20.87, -.8, -1., .4),
    (.066, 48.65, 12.87, -25., -5., -3., 2.8),
    (.101, 44.86, 8.25, -26.42, -11., -1., 5.2),
    (.144, 36.89, 2.82, -23.67, -24., 4.4, 3.3),
    (.177, 35.08, 4.34, -21.33, -32.5, 1.3, -.9),
    (.207, 35.2, 6.35, -20.45, -30.5, 0., 0.),
    (.658, 35.2, 6.35, -20.45, -30.5, 0., 0.),
    (.701, 35.45, 5.54, -20.93, -29.6, -.85, 1.8),
    (.743, 36.09, 2.19, -22.19, -23.8, -2.2, 4.8),
    (.788, 39.26, 2.11, -23.64, -13., 2.1, 6.7),
    (.826, 45.62, 6.92, -25.4, -4.6, 4.4, 3.2),
    (.864, 49.44, 12.14, -24.74, -1.6, 1.9, -.1),
    (.902, 49.42, 13.47, -22.31, .3, .6, -.7),
    (.951, 48.95, 13.43, -20.34, 0., -.1, -.1),
    (.995, 49., 13.42, -20.30, 0., 0., 0.),
)

DRAW = (
    (0., 36.3, -1.8, -31.5, -18., -8., -11.),
    (.22, 42.4, 4., -28.4, -12., 1.4, -4.6),
    (.43, 47.93, 10.55, -25.4, -6.3, 4.4, 3.9),
    (.6, 49.38, 13.25, -22.68, -.8, .85, .35),
    (.74, 49.09, 13.47, -20.54, 0., .4, -.2),
    (.83, 48.93, 13.42, -20.31, 0., 0., 0.),
    (1., 49., 13.42, -20.30, 0., 0., 0.),
)

CAST = (
    (0., 49., 13.42, -20.30, 0., 0., 0.),
    (.23, 48.73, 13.08, -23.85, -3.6, -2., 1.),
    (.52, 43.33, 7.16, -28.6, -9., 3., -1.),
    (.82, 33., -1., -34., -21., 2., -9.),
    (1., 29., -5., -37., -26., 0., -14.)
)


def ease(a, b, t):
    u = min(1., max(0., (t-a)/(b-a)))
    return u*u*(3-2*u)


def window(t, a, b, c, d):
    return ease(a, b, t)*(1-ease(c, d, t))


def turn(axis, degrees):
    return Quaternion(axis, math.radians(degrees))


def pivot(point, rotation, destination=None):
    m = rotation.normalized().to_matrix().to_4x4()
    m.translation = (point if destination is None else destination) - m @ point
    return m


def frame(row, name):
    if name not in row:
        return I
    x, y, z, qx, qy, qz, qw = row[name]
    return Matrix.LocRotScale(Vector((x, y, z)), Quaternion((qw, qx, qy, qz)).normalized(), None)


def rows(samples, clip):
    if clip not in samples and clip in ('Draw', 'Cast'):
        return [samples['Rest'][0]]*(LAST[clip]+1)
    result = samples[clip]
    if len(result) != LAST[clip]+1:
        raise ValueError(f'{clip} has {len(result)} frames, expected {LAST[clip]+1}')
    return result


def spline(keys, t):
    # Monotonic Hermite tangents permit a moving contact without imposing a
    # stop on every key. A run of equal positions stays absolutely locked.
    if t <= keys[0][0]:
        return keys[0][1:]
    if t >= keys[-1][0]:
        return keys[-1][1:]
    k = next(i for i in range(len(keys)-1) if t <= keys[i+1][0])
    a, b = keys[k], keys[k+1]
    span = b[0]-a[0]
    u = (t-a[0])/span

    def tangent(index, column):
        if index == 0 or index == len(keys)-1:
            return 0.
        p, x, n = keys[index-1:index+2]
        sa = (x[column]-p[column])/(x[0]-p[0])
        sb = (n[column]-x[column])/(n[0]-x[0])
        return 0. if sa*sb <= 0. else 2*sa*sb/(sa+sb)

    return tuple(a[j]+(b[j]-a[j])*u*u*(3-2*u)
                 +span*u*(1-u)*((1-u)*tangent(k, j)-u*tangent(k+1, j))
                 for j in range(1, len(a)))


def support(clip, t, row):
    if clip not in ('Reload', 'Draw', 'Cast'):
        return I
    path = {'Reload': RELOAD, 'Draw': DRAW, 'Cast': CAST}[clip]
    x, y, z, roll, pitch, yaw = spline(path, t)
    r = turn(Z, yaw) @ turn(Y, -pitch) @ turn(X, roll)
    palm = pivot(MCP, r, Vector((x, y, z)))
    return frame(row, 'Pack') @ palm if clip == 'Reload' else palm


def forearm(side, hand, prop, home, clip, t):
    """Steer the elbow toward a trailing pole without scaling the sleeve.

    The wrist is anchored by the prop. The arm rotates from that wrist
    using its measured length. The roll is shared by wrist and forearm.
    """
    wrist, elbow = Arms.WRIST[side], Arms.ELBOW[side]
    left = side == 'l'
    local = hand @ wrist
    world = prop @ local
    pole = home @ elbow + (world-home @ wrist)*(.28 if left else .16)
    if clip == 'Reload' and left:
        open_hand = window(t, .014, .168, .719, .946)
        reach = window(t, .317, .445, .458, .581)
        pole += Vector((1.3*open_hand, -7.4*open_hand-3.2*reach, -10.6*reach))
    if clip == 'Sprint':
        swing = math.cos(math.tau*t-.57)
        pole += Vector((2.15*swing, -3.8 if left else 1.1, 1.25*swing))
    if clip == 'Inspect':
        look = window(t, .06, .31, .71, .95)
        pole += Vector((1., -3.8 if left else 6.5, 3.1))*look
    natural = wrist-elbow
    direction = (local-prop.inverted() @ pole).normalized()
    lead = (hand.to_quaternion() @ natural).normalized()
    # Keep a highly turned grip from forcing the wrist into a kink.
    angle = lead.angle(direction, 0.)
    follow = max(.12, 1.-math.radians(44)/max(.0001, angle))
    direction = direction.slerp(lead, follow, lead)
    q = natural.normalized().rotation_difference(direction)
    relative = q.inverted() @ hand.to_quaternion()
    if relative.w < 0:
        relative.negate()
    roll = 2*math.atan2(relative.axis.dot(natural.normalized())*math.sin(relative.angle*.5),
                        relative.w)
    q = q @ Quaternion(natural.normalized(), roll*.66)
    if clip in ('Reload', 'Inspect'):
        q = Quaternion().slerp(q, window(t, 0., .04, .95, 1.))
    if clip == 'Fire':
        q = Quaternion().slerp(q, 1.-ease(.34, .61, t))
    return pivot(wrist, q, local)


# Finger flexion offsets at the proximal, middle and distal joint. The
# loaded pads sit flat beneath the tray. The short finger carries the
# heel. Index and thumb take up the load before the others close.
CLASP = ((37.68, 46.55, 27.51), (37.82, 42.81, 30.70),
         (38.12, 39.27, 31.35), (43.18, 46.63, 19.89))
OPEN = ((-8., -31., -17.), (-7., -25.5, -14.), (-6., -20., -11.), (-5., -17., -9.))


def gesture(clip, t, digit):
    """Return opening, opposition, retention and index clearance."""
    lag = digit*.0044
    if clip == 'Reload':
        leave = window(t, .002+lag, .062+lag, .087+lag, .158+lag)
        return_arc = window(t, .706+lag, .803+lag, .858+lag, .96+lag)
        load = window(t, .094+lag, .187+lag, .674+lag, .777+lag)
        safe = window(t, .015, .109, .821, .976)
        return leave+return_arc, load, 0., safe
    if clip == 'Draw':
        return 1.-ease(.43+lag*5, .79+lag*6, t), 0., 0., 1.-ease(.62, .96, t)
    if clip == 'Cast':
        return ease(.01+lag*2, .4+lag*2, t), 0., 0., ease(.03, .53, t)
    if clip == 'Fire':
        return 0., 0., window(t, .015, .18, .21, .61), 0.
    if clip == 'Aim':
        return 0., 0., .48*ease(.08, .91, t), 0.
    if clip == 'Sprint':
        return 0., 0., .47+.34*math.cos(math.tau*t-.65), 1.
    if clip == 'Inspect':
        loose = window(t, .24+lag, .348+lag, .43+lag, .545+lag)
        return (.34 if digit == 0 else .057)*loose, 0., 0., window(t, 0., .16, .756, .98)
    return 0., 0., 0., 0.


def thumb_clasp(points):
    # The pad bears against the painted outer plate. Solve the two shorter
    # links to that point while keeping the bend outside the plate.
    palm = support('Reload', .211, {})
    _, start, bend, tip = points
    target = palm.inverted() @ Vector((34.73, 7.02, -14.12))
    n = (target-start).normalized()
    pole = palm.to_quaternion().inverted() @ Vector((-.54, -1., .07))
    radial = (pole-n*pole.dot(n)).normalized()
    a, b, c = (bend-start).length, (tip-bend).length, (target-start).length
    if not abs(a-b) <= c <= a+b:
        raise ValueError('Thumb can no longer reach the outer tray')
    d = (a*a+c*c-b*b)/(2*c)
    joint = start+n*d+radial*math.sqrt(max(0., a*a-d*d))
    qa = (bend-start).rotation_difference(joint-start)
    qb = (tip-bend).rotation_difference(qa.inverted() @ (target-joint))
    return Quaternion(), qa, qb


def chain(deltas, side, name, points, turns):
    m = deltas['hand_'+side]
    for i, q in enumerate(turns):
        m = m @ pivot(points[i], q)
        deltas[f'{name}_0{i+1}_{side}'] = m


def squeeze(clip, t):
    return 1.-ease(.034, .115, t*SECONDS['Fire']) if clip == 'Fire' else 0.


class Performance:
    def __init__(self, samples):
        self.home = frame(samples['Rest'][0], 'Grip')
        self.hands = {s: Arms.chains(s) for s in ('l', 'r')}
        self.clasp = thumb_clasp(self.hands['l']['thumb'])

    def pose(self, clip, t, row):
        prop = frame(row, 'Grip')
        m = {'root': I, 'hand_r': I, 'hand_l': support(clip, t, row)}
        for side in ('l', 'r'):
            m['forearm_'+side] = forearm(side, m['hand_'+side], prop, self.home, clip, t)
        left, right = self.hands['l'], self.hands['r']
        opened, load, pressure, safe = gesture(clip, t, 0)
        # Lift the thumb before extending the fingers. Keep the far edge of
        # the thumb on the rail for the last fraction of the seat.
        if clip == 'Reload':
            load = window(t, .119, .206, .657, .742)
            opened = (window(t, .001, .052, .111, .184)
                      +window(t, .664, .749, .878, .968))
        if clip == 'Inspect':
            opened = .76*window(t, .17, .31, .433, .576)
        slip = (-8.8*opened+1.1*pressure, -6.*opened, -4.*opened)
        thumb = [turn(Z, a) @ Quaternion().slerp(q, load)
                 for a, q in zip(slip, self.clasp)]
        chain(m, 'l', 'thumb', left['thumb'], thumb)
        for d, name in enumerate(('index', 'middle', 'ring', 'pinky')):
            opened, load, pressure, _ = gesture(clip, t, d)
            angles = [open_angle*opened+clasp_angle*load+tight*pressure
                      for open_angle, clasp_angle, tight in zip(OPEN[d], CLASP[d], (.45, .48, .21))]
            q = [turn(X, a) for a in angles]
            q[0] = turn(Z, (-3.4, -1., 1.3, 3.7)[d]*opened) @ q[0]
            chain(m, 'l', name, left[name], q)
        # Keep the trigger finger out of the guard during a change of grip.
        fire = squeeze(clip, t)
        q = [turn(Y, -7.2*safe) @ turn(Z, 12.4*safe), turn(Z, 8.8*safe-1.15*fire),
             turn(Z, 24.*safe-2.65*fire)]
        chain(m, 'r', 'index', right['index'], q)
        for name, scale in (('thumb', .56), ('middle', 1.), ('ring', .84), ('pinky', .62)):
            hold = scale*(pressure+.44*safe)
            q = [turn(Z, angle*hold) for angle in (-.27, -.41, -.18)]
            chain(m, 'r', name, right[name], q)
        return m


def build(armature, parts, samples=None):
    """Return editable actions, preserving the original object transforms."""
    if samples is None:
        samples = json.loads((Path.cwd()/'Saved/Foundry/References.json').read_text())
    play = Performance(samples)
    actions = {}
    for name, end in LAST.items():
        ref = rows(samples, name)
        poses = [play.pose(name, i/end, ref[i if name != 'Sprint' or i < end else 0])
                 for i in range(end+1)]
        actions[name] = MotionScene.bake(armature, poses, name, SECONDS[name], BEATS.get(name, {}))
    return actions


def preview(armature, parts, samples, actions, action='Reload'):
    """Parent preview controls after exporting the UE-space rest models."""
    MotionScene.setup(armature, parts, actions[action], action, rows(samples, action),
                      SECONDS[action], BEATS.get(action, {}), frame, squeeze)
