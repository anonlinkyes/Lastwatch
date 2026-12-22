"""Pip's in-place Blender performances. X forward, Y right, Z up, cm.

The actor owns world travel. Paw contacts run backwards by that same
distance or arc during the loaded part of a step. The two hind limbs
have separate hocks, including a folded posture under the sleeping fox.
"""
from functools import lru_cache
from math import asin, atan2, cos, degrees, sin, sqrt, tau

from mathutils import Matrix, Vector as V

if __package__:
    from . import Pip, MotionScene
    from .FoeMotion import angles, compress, hinge, segment
    from .Motion import I, X, Y, Z, ease, pivot, spline, turn, window
else:
    import Pip, MotionScene
    from FoeMotion import angles, compress, hinge, segment
    from Motion import I, X, Y, Z, ease, pivot, spline, turn, window


LAST = dict(Idle=120, Walk=96, Trot=96, Run=96, Guard=120, Sniff=96,
            Sit=120, Lie=120, Attend=96, Bond=96, Pant=72, TurnLeft=96,
            TurnRight=96, LookLeft=96, LookRight=96)
SECONDS = dict(Idle=5.2, Walk=.72, Trot=.34, Run=.26, Guard=4.3, Sniff=2.42,
               Sit=4.94, Lie=6., Attend=3.8, Bond=3.56, Pant=1.34, TurnLeft=.69,
               TurnRight=.69, LookLeft=3.2, LookRight=3.2)
STRIDE = dict(Walk=43., Trot=76., Run=131.)
TURN = dict(TurnLeft=-72., TurnRight=72.)
LOOK = dict(LookLeft=-46., LookRight=46.)
MOVING = {**STRIDE,**TURN}


def duration(kind, clip):
    return SECONDS[clip]


def markers(clip):
    if clip in MOVING:
        beats = {}
        for i, name in enumerate(Pip.PAW):
            f = round((-delay(clip,i))%1.*LAST[clip])
            beats[f] = (beats[f]+' + ' if f in beats else '')+name
        return beats
    return {
        'Sniff':{0:'Take scent',21:'Nose down',48:'Cross trail',77:'Test air'},
        'Guard':{0:'Hear',24:'Left verge',61:'Far treeline',111:'Settle'},
        'Attend':{0:'Prick ears',28:'Head cant',61:'Listen'},
        'Bond':{0:'Meet eyes',33:'Lean in',67:'Answer'},
        'Lie':{0:'Exhale',30:'Dream',76:'Ear twitch'},
    }.get(clip,{})


def delay(clip, i):
    # Four-beat walk, opposite diagonals at a trot, staggered landings
    # before and after suspension in the faster bound.
    front, right = i<2, i%2
    if clip == 'Run':
        return right*.153+(.5 if not front else 0.)
    if clip == 'Trot':
        return right*.5+(.5 if not front else 0.)
    return right*.5+(.282 if not front else 0.)


def contact(clip):
    if clip in TURN:
        return .59
    return dict(Walk=.61,Trot=.465,Run=.239)[clip]


def floor(kind, i, q):
    # Treat each digit and heel pad separately so a turned or rolled paw
    # clears the floor without hovering on a circular collision proxy.
    down = q.inverted() @ -Z
    level = 0.
    for x,y,w,d,h,yaw in Pip.sole(kind,i):
        local = turn(Z,-yaw) @ down
        r = .5*sqrt((w*local.x)**2+(d*local.y)**2)
        level = max(level,down.x*x+down.y*y+max(0.,down.z*h)+r)
    return level


# Flight, toe pitch, pad height, lateral clearance. A forepaw curls
# quickly after unloading. The hind foot finishes the push first.
FORE = ((0.,0.,0.,0.), (.14,-23.,1.4,.36), (.32,-42.,5.7,1.),
        (.54,-22.,7.6,1.3), (.73,-4.,5.,.8), (.88,9.,1.4,.24), (1.,0.,0.,0.))
HIND = ((0.,0.,0.,0.), (.16,-14.,1.1,.46), (.39,-29.,4.6,1.8),
        (.58,-21.,5.6,2.1), (.8,4.,3.1,1.2), (.93,6.,.6,.36), (1.,0.,0.,0.))


def plant(kind, clip, i, t):
    _,_,_,ankle,paw = Pip.limb(kind,i)
    front, sign = i<2, 1. if i%2 else -1.
    x,y,z = paw
    pitch, yaw, roll, air = 0.,sign*3.,0.,0.
    if clip in MOVING:
        phase = (t+delay(clip,i))%1.
        duty = contact(clip)
        air = max(0.,(phase-duty)/(1.-duty))
        travel = duty*.5-phase+ease(0.,1.,air)
        toe, lift, arc = spline(FORE if front else HIND,air)
        gain = dict(Walk=.56,Trot=.83,Run=1.16).get(clip,.47)
        pitch = toe*gain
        roll = -sign*arc*gain*3.
        yaw += sign*gain*2.7*arc
        # On a fast pass each hind foot overtakes the foreleg on
        # its own side. Give the rear pastern an outside track.
        if clip in ('Trot','Run'):
            y += sign*(-2.2-.6*arc if front else 4.6+1.08*arc)
        else:
            y += sign*arc*gain
        z = gain*lift
        if clip in TURN:
            sweep = TURN[clip]*travel
            yaw += sweep
            x,y,_ = turn(Z,sweep) @ V((x,y,0.))
        else:
            x += STRIDE[clip]*travel
            if front and clip == 'Run':
                x -= .96
            if not front:
                x += 4.8 if clip == 'Run' else 1.6 if clip == 'Trot' else 0.
    elif clip == 'Sit':
        x += -1. if front else 10.
        y += sign*(.7 if front else 3.6)
        yaw += sign*(2. if front else 14.)
    elif clip == 'Lie':
        x = 45.8 if front else -11.6
        y += sign*(1.4 if front else 5.2)
        yaw += sign*(-6. if front else 16.)
    elif clip == 'Guard':
        x += sign*(3.4 if front else -2.6)
        y += sign*1.9
    elif clip == 'Sniff':
        x += 2.4+3.1*sign if front else 0.
        y += sign*1.22
    elif clip == 'Bond' and i == 1:
        z = 6.4*window(t,.13,.28,.42,.53)+3.2*window(t,.531,.607,.652,.723)
        x += .73*z
        pitch -= 4.*z
    q = angles(pitch,yaw,roll)
    z += floor(kind,i,q)
    f = pivot(paw,q,V((x,y,z)))
    joint = f @ ankle
    if not front:
        # The heel rises under the flank during recovery. Extending it
        # on the push keeps the hock behind the hind foot at touchdown.
        d = (Pip.limb(kind,i)[2]-ankle).length
        dx = -4.7-.29*(joint.x-paw.x)-1.6*sin(air*tau*.5)**2
        dx = compress(-compress(-dx,8.45,.92),2.26,1.2)
        if clip == 'Sit':
            dx = -7.63
        elif clip == 'Lie':
            dx = -8.77
        joint += V((dx,.56*sign,sqrt(d*d-dx*dx-.56**2)))
    return f,joint


def body(kind, clip, t, h, targets, filtered=True):
    a = tau*t
    x,y,z = 0.,0.,34.+.32*sin(2.*a)
    pitch,yaw,roll = .42*sin(2.*a-.21),0.,0.
    if clip in MOVING:
        strength = dict(Walk=.65,Trot=1.,Run=1.26).get(clip,.59)
        x = .86*strength*sin(2.*a-.41)
        y = -(.48 if clip=='Trot' else 1.25)*sin(a-.34)
        z = 32.4+1.22*strength*cos(2.*a-.19)
        yaw = 1.7*cos(a-.2)
        roll = -1.96*sin(a-.48)
        pitch = 1.3*strength*sin(2.*a-.4)
        if clip == 'Run':
            z = 31.24+.88*cos(2.*a-.19)
            pitch = -4.4*cos(a-.05)
            yaw *= .4
            x = 1.6*cos(a+.52)
            y *= .4
            roll *= .62
        if clip in TURN:
            roll -= TURN[clip]*.046
    elif clip == 'Sit':
        x,z,pitch = -2.8,23.9+.29*sin(2.*a),17.1+.32*sin(2.*a-.24)
        y = .47*sin(a)
    elif clip == 'Lie':
        z,pitch = 15.6+.29*sin(2.*a),.31*sin(2.*a-.25)
    elif clip == 'Sniff':
        x,y,z = 2.5+1.7*sin(2.*a),1.12*sin(a),28.6+.51*cos(3.*a)
        pitch,yaw = -7.8+.7*cos(2.*a-.26),4.2*sin(a)
    elif clip == 'Guard':
        x,z,roll = 1.61,31.7+.27*sin(3.*a),-.83*sin(a)
    elif clip == 'Bond':
        lean = window(t,.044,.21,.65,.86)
        x,y,z = 1.75*lean,-1.87*lean,32.8-1.42*lean+.26*sin(4.*a)
        roll = -2.3*lean
    elif clip == 'Pant':
        z,pitch = 33.2+.32*sin(3.*a),.68*sin(3.*a-.39)
    elif clip in LOOK:
        yaw = LOOK[clip]*.112
        y = LOOK[clip]*.018
    tilt = angles(pitch,yaw,roll)
    # Preserve the length of all eight upper and lower segments. Lower
    # the shoulders and pelvis together before either knee locks out.
    for i,goal in enumerate(targets):
        hip,knee,hock,_,_ = Pip.limb(kind,i)
        span = (knee-hip).length+(hock-knee).length-.26
        v = goal-tilt @ (hip-h['Body'])
        rise = sqrt(max(0.,span*span-(x-v.x)**2-(y-v.y)**2))
        z = compress(z,v.z+rise,1.8)
    if filtered and clip in MOVING:
        trace = heights(kind,clip)
        frame = t*len(trace)
        i = int(frame)
        h0,h1 = trace[i%len(trace)],trace[(i+1)%len(trace)]
        z = min(z,h0+(h1-h0)*(frame-i))
    return pivot(h['Body'],tilt,V((x,y,z)))


@lru_cache(maxsize=5)
def heights(kind, clip):
    # Anticipate each compression over several frames. Smoothing the
    # vertical motion after solving the legs would make the pads slide.
    h = Pip.landmarks(kind)
    n = LAST[clip]*2
    raw = []
    for i in range(n):
        t = i/n
        ends = [plant(kind,clip,j,t)[1] for j in range(4)]
        raw.append((body(kind,clip,t,h,ends,False) @ h['Body']).z)
    envelope = [min(raw[(i+j)%n]+.011*j*j for j in range(-24,25)) for i in range(n)]
    return [min(raw[i],sum(envelope[(i+j)%n]*(7-abs(j)) for j in range(-6,7))/49.-.102)
            for i in range(n)]


def limbs(kind, clip, t, h, p):
    feet, targets = zip(*(plant(kind,clip,i,t) for i in range(4)))
    centre = p['Body'] = body(kind,clip,t,h,targets)
    for i, (f,goal) in enumerate(zip(feet,targets)):
        front, sign = i<2, 1. if i%2 else -1.
        hip,knee,hock,ankle,paw = Pip.limb(kind,i)
        start = centre @ hip
        spread = (.16 if front else .34) if clip in ('Lie','Sit') else .084
        pole = V((-1. if front else 1.,spread*sign,0.))
        joint = hinge(start,goal,pole,knee-hip,hock-knee)
        p[Pip.UPPER[i]] = segment(hip,knee,start,joint)
        p[Pip.SHIN[i]] = segment(knee,hock,joint,goal)
        if not front:
            p[Pip.HOCK[i-2]] = segment(hock,ankle,goal,f @ ankle)
        p[Pip.PAW[i]] = f


def listen(clip, t, h, p):
    a = tau*t
    moving = clip in MOVING
    tired, trail, rest = clip=='Pant',clip=='Sniff',clip=='Lie'
    run = clip=='Run'
    breath = sin((3. if tired else 2.)*a)
    look = 4.3*sin(a)+1.2*sin(2.*a-.32)
    lean, lift, cant = 0.,5.3+1.14*breath,0.
    throat = 0.
    glance = .18*cos(a+.24)
    blink = window(t,.171,.186,.205,.235)
    if moving:
        lift = -5.7 if run else .16
        lift += 1.8*sin((1. if run else 2.)*a-.23)
        throat = -16. if run else -6.1
        look = .24*TURN.get(clip,0.)+1.28*sin(a-.3)
        cant = .12*TURN.get(clip,0.)
        blink,glance = 0.,.012*look
    elif clip == 'Guard':
        look,lift,cant = spline(((0.,0.,-.4,0.),(.112,-3.,2.,-3.),(.184,-27.,4.,-4.),
            (.36,-24.,1.,-1.),(.506,21.,2.,.4),(.73,17.,.6,2.),(.92,0.,-.4,0.),(1.,0.,-.4,0.)),t)
        throat = 3.4
        glance = -.25*window(t,.096,.137,.24,.328)+.24*window(t,.36,.415,.57,.64)
        blink = window(t,.763,.774,.783,.801)
    elif trail:
        # Two low tests of the trail, followed by a more tentative lift.
        sweep = window(t,.12,.22,.34,.435)+window(t,.456,.52,.67,.748)
        look = 11.*sin(a-.12)+3.*sin(2.*a+.28)
        throat = -45.-2.8*sweep+1.24*cos(4.*a)
        lift = -57.-6.*sweep+8.*window(t,.72,.81,.88,.98)+1.4*cos(5.*a)
        cant, blink = 2.*sin(a),0.
    elif rest:
        throat,look,lift,cant = -45.,5.8+.59*sin(a),-39.8+.58*breath,7.1
        blink = 1.-.34*window(t,.576,.61,.65,.719)
    elif clip == 'Sit':
        throat,lift = -11.,8.64+.8*breath
        look += -12.*window(t,.15,.28,.49,.68)
        cant = -4.6*window(t,.232,.313,.48,.6)
    elif clip == 'Attend':
        throat,lift = 4.,20.1+1.8*breath
        cant = -13.2*window(t,.113,.274,.39,.55)+7.2*window(t,.544,.652,.718,.88)
        look *= .7
        blink = window(t,.455,.472,.495,.53)
    elif clip == 'Bond':
        lift = 14.+5.*sin(2.*a)-6.2*window(t,.165,.288,.366,.49)
        cant = 9.*window(t,.49,.62,.783,.964)
        lean = 4.6*sin(a)
        blink = window(t,.253,.286,.321,.361)
    elif clip in LOOK:
        look = LOOK[clip]
        lift += 2.4
        cant = .088*look
        glance = .003*look+.034*sin(a)
    elif tired:
        throat,lift,blink = -8.,-4.2+1.21*breath,0.
    neck = p['Neck'] = p['Body'] @ pivot(h['Neck'],angles(throat+.81*breath,.28*look,lean))
    # Counter the shoulder pitch to keep the horizon stable in pursuit.
    head = p['Head'] = pivot(h['Head'],angles(lift,look,cant),neck @ h['Head'])
    p['Eyes'] = head @ Matrix.Translation((-4.7*blink,0.,-.16*blink))
    p['Pupil'] = p['Eyes'] @ Matrix.Translation((0.,glance*(1.-blink),-.13*float(trail)))
    twitch = .036*breath+.135*float(trail)*(sin(7.*a)+.34*sin(11.*a))
    p['Muzzle'] = head @ pivot(h['Muzzle'],angles(twitch*4.8,twitch*1.8),h['Muzzle']+X*twitch)
    gape = .56*(1.+breath)
    if tired:
        gape = 11.4+2.4*sin(3.*a-.42)
    elif moving:
        gape = (7.6 if run else 2.1)+1.2*sin(a)
    elif clip == 'Bond':
        gape = 4.7+3.5*window(t,.123,.224,.393,.62)
    elif rest or trail:
        gape = 0.
    p['Jaw'] = head @ pivot(h['Jaw'],turn(Y,gape))
    for i,name in enumerate(('LeftEar','RightEar')):
        sign = 2.*i-1.
        flick = window(t,.599+i*.061,.636+i*.061,.657+i*.061,.729+i*.061)
        tilt = 2.+16.*flick+1.61*sin(2.*a-.87*i)
        if moving:
            flick = 0.
            tilt = (34. if run else 17.)+3.4*sin(2.*a-.91*i)
        elif clip == 'Guard':
            tilt -= 9.2
        elif rest:
            tilt += 23.2
        yaw = .13*look+sign*(12.*flick+3.6*cos(a-.19*i))
        roll = sign*(14.*float(rest)+7.1*flick)
        p[name] = head @ pivot(h[name],angles(tilt,yaw,roll))
    swing = (12.6 if moving else .82 if rest else 3.7)*sin(2.*a-.64)
    p['Bell'] = pivot(h['Bell'],angles(swing-29.*float(trail)-79.*float(rest),.27*look,
                                        6.4*sin(a-.95)),neck @ h['Bell'])
    p['ChestTuft'] = neck @ pivot(h['ChestTuft'],angles(.5*swing-42.*float(rest),0.,-.06*look))
    p['Satchel'] = p['Body'] @ pivot(h['Satchel'],angles(.6*swing,0.,.22*swing))


def orient(v):
    return angles(degrees(asin(v.z/v.length)),degrees(atan2(v.y,v.x)))


def tail(kind, clip, t, h, p):
    # The root follows the pelvis. The heavier outer plume trails the
    # turn and settles around the paws instead of pitching into the floor.
    a = tau*t
    folded = clip in ('Sit','Lie')
    socket = p['Body'] @ h['Tail']
    reach = h['Tip']-h['Tail']
    plume = Pip.ends(kind)['Tip']-h['Tip']
    yaw,pitch = -166.+9.*sin(2.*a),-23.6+2.5*sin(2.*a-.32)
    end,lift = -147.+13.*sin(2.*a-.84),15.+5.*sin(2.*a-1.1)
    if folded:
        yaw = -99.+2.3*sin(a)
        pitch = degrees(asin((15.6-socket.z)/reach.length))
        end,lift = -7.8+2.8*sin(a-.59),-.2+1.6*sin(2.*a-.53)
    elif clip in MOVING:
        yaw = -177.+7.7*sin(a-.5)-.22*TURN.get(clip,0.)
        pitch = (-4. if clip=='Run' else -15.)+2.9*sin(2.*a-.67)
        end = -174.+12.*sin(a-1.14)-.42*TURN.get(clip,0.)
        lift = 5.+6.1*sin(2.*a-1.72)
    elif clip == 'Bond':
        yaw,pitch = -177.+24.*sin(4.*a),-11.+5.4*sin(4.*a-.35)
        end,lift = -172.+34.*sin(4.*a-.76),21.+6.*sin(4.*a-1.)
    elif clip == 'Guard':
        yaw,pitch,end,lift = -170.+1.7*sin(a),-25.,-154.+2.4*sin(a-.54),-2.+1.2*sin(2.*a)
    elif clip in LOOK:
        yaw -= .27*LOOK[clip]
        end -= .42*LOOK[clip]
    elif clip == 'Sniff':
        pitch,lift = -8.+3.*sin(a),18.+2.1*cos(2.*a)
    q = angles(pitch,yaw) @ orient(reach).inverted()
    r = angles(lift,end) @ orient(plume).inverted()
    p['Tail'] = pivot(h['Tail'],q,socket)
    p['Tip'] = pivot(h['Tip'],r,p['Tail'] @ h['Tip'])


def pose(kind, clip, t, landmarks=None):
    h = Pip.landmarks(kind) if landmarks is None else landmarks
    p = {'root':I}
    limbs(kind,clip,t,h,p)
    listen(clip,t,h,p)
    tail(kind,clip,t,h,p)
    return p


def build(kind, rig):
    h = Pip.landmarks(kind)
    actions = {}
    for clip,last in LAST.items():
        samples = [pose(kind,clip,i/last,h) for i in range(last+1)]
        actions[clip] = MotionScene.bake(
            rig,samples,clip,duration(kind,clip),markers(clip),title=Pip.NAMES[kind],
            translating={'Body','Muzzle','Pupil','Eyes',*Pip.PAW})
    return actions
