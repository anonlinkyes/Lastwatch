"""The keepers of Alder Vale, in-place Blender performances.

All distances are centimetres, X forward, +Y to the actor's right. Tool,
Carry and Bolt carry the exact prop frames used to solve the hands. The
runtime owns world travel and the jump arc. A cycle includes both ends.
"""
from math import sin, cos, sqrt, tau

from mathutils import Matrix, Quaternion, Vector as V

if __package__:
    from . import Keepers, MotionScene
    from .Motion import I, X, Y, Z, ease, window, pivot, spline, turn
    from .FoeMotion import angles, compress, segment, hinge
else:
    import Keepers, MotionScene
    from Motion import I, X, Y, Z, ease, window, pivot, spline, turn
    from FoeMotion import angles, compress, segment, hinge


LAST = dict(Idle=120, Walk=96, Run=96, Work=120, Talk=120, Greet=90, Rifle=60,
            Aim=36, Fire=30, Reload=120, Jump=72, Crouch=30, CrouchWalk=96)
SIDES = (('L', -1.), ('R', 1.))
STRIDE = dict(Walk=129., Run=270., CrouchWalk=112.)
MIRA, ADA, JO, BRAM = 0, 5, 6, 7


def duration(kind, clip):
    if clip == 'Work':
        return {MIRA:5.6, ADA:tau/3.48, JO:tau/2.5, BRAM:tau/4.9}.get(kind, 3.)
    return dict(Idle=4.8, Walk=.96, Run=.43, Talk=3.4, Greet=1.8, Rifle=2.,
                Aim=.22, Fire=.25, Reload=1.65, Jump=.9, Crouch=.27, CrouchWalk=.56)[clip]


def markers(kind, clip):
    if clip == 'Work':
        return {MIRA:{0:'Look to ledger', 23:'Find entry', 54:'Next line', 98:'Check total'},
                ADA:{0:'Pick up cord', 29:'Over', 62:'Under', 94:'Draw taut'},
                JO:{0:'Far rim', 29:'Dip', 63:'Draw back', 98:'Check bowl'},
                BRAM:{0:'Set knife', 29:'Bite', 68:'Lift blade', 101:'Reset'}}.get(kind,{})
    if clip in STRIDE:
        return {0:'Left foot', 48:'Right foot'}
    return {'Reload':{12:'Release wood', 18:'Catch', 34:'Withdraw', 65:'Seat',
                      87:'Rack', 94:'Return bolt', 115:'Grip'},
            'Jump':{0:'Gather', 12:'Launch', 34:'Tuck', 56:'Contact', 62:'Absorb'},
            'Greet':{0:'Notice', 21:'Lift', 41:'Signal', 73:'Settle'},
            'Fire':{0:'Break', 4:'Kick', 11:'Overtravel', 27:'Sight picture'}}.get(clip,{})


def frame(v, q=Quaternion()):
    return Matrix.LocRotScale(V(v),q,None)


def blend(a, b, amount):
    return frame(a.translation.lerp(b.translation, amount), a.to_quaternion().slerp(b.to_quaternion(),amount))


def stride_contact(clip):
    return {'Walk':68.,'Run':74.,'CrouchWalk':61.}[clip]/STRIDE[clip]


def support_height(kind, side, foot):
    down = foot.inverted() @ -Z
    level = Keepers.SOLE_HEIGHT[kind]
    reach = 0.
    for x,y,w,d,_,yaw in Keepers.sole(kind,side):
        p = turn(Z,-yaw) @ down
        reach = max(reach, x*down.x+y*down.y-level*down.z+.5*sqrt((p.x*w)**2+(p.y*d)**2))
    return reach


ROLL = {
    'Walk':((0.,0.,0.), (.18,-11.,1.4), (.37,-19.,6.4), (.58,-7.,8.4),
            (.79,9.,4.7), (.91,6.,1.2), (1.,0.,0.)),
    'Run':((0.,0.,0.), (.13,-24.,5.), (.29,-49.,21.), (.43,-41.,28.),
           (.65,-8.,17.), (.84,13.,7.), (1.,0.,0.)),
    # Stay low. Roll through the ball and let the sole settle before
    # loading the knee. The opposing foot is down before toe-off.
    'CrouchWalk':((0.,0.,0.), (.15,-6.,.48), (.31,-12.,2.3), (.48,-8.,4.1),
                  (.68,.9,3.8), (.85,4.,1.25), (.94,2.,.38), (1.,0.,0.)),
}


def foot(kind, side, sign, clip, t):
    _,_,ankle,boot,*_ = Keepers.limb(kind,side)
    delta = boot.x-ankle.x
    x, y, lift = delta-4.2*sign, boot.y, 0.
    turn_foot = angles(0.,sign*5.)
    if clip in STRIDE:
        phase = (t+(.5 if sign > 0 else 0.)) % 1.
        contact = stride_contact(clip)
        swing = max(0., (phase-contact)/(1.-contact))
        x = delta + STRIDE[clip]*(contact*.5-phase+ease(0.,1.,swing))
        toe, lift = spline(ROLL[clip], swing)
        lateral = sin(swing*tau*.5)**2
        creep = float(clip=='CrouchWalk')
        y += sign*(3.1*creep+lateral*(2.4+1.2*creep))
        turn_foot = angles(toe, sign*(3.+6.*creep+4.*lateral), -2.1*sign*lateral)
    elif kind == ADA:
        x = delta+(39. if sign < 0 else 30.)
        y = 16.*sign
    elif kind == BRAM and sign < 0:
        x, y = 11.+delta, -24.8
    elif clip == 'Jump':
        tuck = window(t,.158,.441,.53,.777)
        x += (18. if sign < 0 else -15.)*tuck
        lift = (22. if sign < 0 else 14.)*tuck
        turn_foot = angles(-17.*tuck, sign*5.)
    return pivot(boot, turn_foot, V((x,y,lift+support_height(kind,side,turn_foot))))


def lower_body(actor, pose, hips, tilt):
    k, t, clip, h = actor.kind, actor.t, actor.clip, actor.h
    # A soft reach limit retains a small knee bend during both double
    # support and a long running stride. Do not stretch the wooden shank.
    for side, sign in SIDES:
        hip,knee,ankle,*_ = Keepers.limb(k,side)
        f = pose['Foot'+side] = foot(k,side,sign,clip,t)
        gap = f @ ankle-tilt @ (hip-h['Pelvis'])
        reach = (knee-hip).length+(ankle-knee).length-1.05
        max_z = gap.z+sqrt(max(0.,reach*reach-(gap.x-hips.x)**2-(gap.y-hips.y)**2))
        hips.z = compress(hips.z,max_z,3.5)
    pose['Pelvis'] = pivot(h['Pelvis'],tilt,hips)
    for side, sign in SIDES:
        hip,knee,ankle,*_ = Keepers.limb(k,side)
        a = pose['Pelvis'] @ hip
        b = pose['Foot'+side] @ ankle
        pole = V((1.,sign*(.3 if k == ADA else .13+.18*actor.crouch),0.))
        joint = hinge(a,b,pole,knee-hip,ankle-knee)
        pose['Thigh'+side] = segment(hip,knee,a,joint)
        pose['Shin'+side] = segment(knee,ankle,joint,b)


# Each line has two thoughts. Hold a vowel, set the lips for a consonant,
# then leave room for the listener. The eyes find the visitor first.
# phase, jaw opening, brow lift cm, head pitch, head yaw, head bank
SPEECH = (
    (0.,   0., 0.,   0.,  0.,  0.),
    (.047, 0., .55,  3., -2.,  1.),
    (.103, 9., .38,  2., -3.,  3.),
    (.138, 2., .22, -2., -4.,  4.),
    (.188,11., .18, -3., -3.,  3.),
    (.247, 0.,-.13,  0.,  0.,  1.),
    (.290, 7.,-.22, -4.,  2., -1.),
    (.37,  0.,-.14, -2.,  4., -3.),
    (.475, 0., .15,  1.,  3., -3.),
    (.541, 6., .32,  2.,  1., -1.),
    (.564, 2., .25,  1.,  0.,  0.),
    (.613,12., .15, -5., -2.,  1.),
    (.663, 4.,-.07, -1., -3.,  3.),
    (.692, 0.,-.13,  0., -2.,  2.),
    (.744, 8., .01, -1.,  0.,  1.),
    (.803, 2., .03, -1.,  0.,  0.),
    (.83,  5., .02, -2.,  1., -1.),
    (.902, 0., .02, -4.,  1., -1.),
    (1.,   0., 0.,   0.,  0.,  0.),
)

# phase, forward travel, height, tool pitch, yaw, torso weight. Lift on
# the return stroke; only the pull toward Bram cuts the timber.
PLANE = (
    (0., 11., 1.1, -2.,  1., .88),
    (.1, 13., 0.,  -1.,  1., 1.),
    (.23, 8., 0.,   0., -1., .58),
    (.48,-11.,0.,   1., -5.,-.85),
    (.57,-13.,.35,  2., -6.,-1.),
    (.72,-8., 6.9, -3., -5.,-.7),
    (.84, 1., 7.8, -5., -3., .16),
    (1., 11., 1.1, -2.,  1., .88),
)


class Beat:
    def __init__(self, kind, clip, t, h):
        self.kind, self.clip, self.t, self.h = kind,clip,t,h
        self.error = 0.
        self.armed = 1 <= kind <= 4
        self.angle = a = tau*t
        self.walk = clip in STRIDE
        self.run = clip == 'Run'
        self.voice = spline(SPEECH,t) if clip == 'Talk' else (0.,)*5
        self.hello = window(t,.07,.26,.68,.94) if clip == 'Greet' else 0.
        self.engage = (window(t,0.,.13,.87,1.) if clip == 'Talk' else
                       window(t,.025,.18,.8,.98) if clip == 'Greet' else 0.)
        self.work = float(clip == 'Work')
        self.grain = spline(PLANE,t) if self.work else (0.,4.,0.,-3.,0.)
        self.pull = self.grain[-1] if kind == BRAM else sin(a)*self.work
        self.breath = (sin(a)+.19*sin(2.*a-.21)+.04) if clip in ('Idle','Rifle','Talk') else .21*sin(a)
        self.crouch = ease(0.,1.,t) if clip == 'Crouch' else float(clip=='CrouchWalk')
        self.jump = window(t,.14,.42,.5,.79) if clip == 'Jump' else 0.
        self.land = (window(t,0.,.093,.106,.18)*.75+
                     window(t,.744,.848,.864,1.)) if clip == 'Jump' else 0.
        self.raised = ease(0.,1.,t) if clip == 'Aim' else float(clip == 'Fire')
        self.kick = spline(((0.,0.),(.13,1.),(.32,.26),(.5,-.1),(.74,.03),(1.,0.)),t)[0] if clip=='Fire' else 0.
        self.load = window(t,0.,.14,.84,1.) if clip == 'Reload' else 0.
        self.gait = 0. if not self.walk else 1. if self.run else .65-.25*self.crouch
        self.bob = 0.


def posture(b, p):
    k, a, t = b.kind, b.angle, b.t
    listen = b.engage
    reading = window(t,.01,.19,.81,.98)*b.work
    strain = .65*sin(a*2-.25)*b.gait
    x = .49*b.breath
    y = 1.05*b.breath
    z = -.75+.52*b.breath
    pitch, twist, roll = -2.+.82*b.breath, 0., 0.
    head, look, bank = -2.+1.4*b.breath, 0., 0.
    hip_yaw, hip_roll = .52*b.breath,-.45*b.breath
    if k == MIRA:
        head -= 7.+19.*reading-9.*listen
        look += 7.*reading*sin(a*2.-.5)
        bank = -3.*reading+1.5*b.hello
        pitch -= 3.6*reading
        twist += -3.5*reading+4.1*b.hello
    elif k == ADA and not b.walk:
        # Low stool at the fishing fly. Loosen the net before looking up.
        z = 46.-Keepers.HIP[k]+.38*b.breath
        y += .9*b.pull
        pitch = -8.+8.*listen-3.5*b.pull
        twist = -8.+8.*listen+5.2*b.pull
        roll = 2.*b.pull
        head += -23.+29.*listen-4.*b.pull
        look = (-7.+5.*b.pull)*(1.-listen)
        bank = 3.1*b.pull-4.5*b.hello
    elif k == JO:
        x += 1.2
        y += -3.+1.7*b.pull
        hip_yaw, hip_roll = -13.+3.*b.pull, 3.
        pitch = -9.+3.7*listen+1.8*b.pull
        twist = -30.+13.*listen+5.3*b.pull
        roll = 5.-1.3*b.pull
        head += -18.+20.*listen+1.3*b.pull
        look = -48.+47.*listen+2.5*b.pull
        bank = 3.4-7.*listen
    elif k == BRAM:
        weight = b.pull
        x += 1.5+2.*weight
        y -= 2.6+1.5*weight
        z -= .7-.82*weight
        hip_yaw, hip_roll = -5.+1.5*weight, 2.
        pitch = -13.-7.*weight+4.*listen
        twist = -7.+2.5*weight
        roll = -1.6*weight
        head += -18.+5.*weight+20.*listen
        look = -7.+6.5*listen+2.*weight
        bank = 2.2*weight
    elif b.armed:
        pitch -= 3.+5.*b.gait+3.*b.load-3.8*b.kick
        twist = -4.-7.*b.load-6.*float(b.run)
        head += -18.*b.load+2.5*b.kick+1.6*b.raised
        look = -11.*b.load
        bank = -5.*b.raised+4.*b.load
        if b.clip == 'Rifle':
            look += 13.*sin(a)
            twist += 5.*sin(a-.4)
    if b.walk:
        x += (.8-.35*b.crouch)*sin(2.*a-.11)
        y += (-2.1 if b.run else -3.2-.83*b.crouch)*sin(a-.14)
        z -= (6.5 if b.run else 4.2-2.15*b.crouch)*(.5+.5*cos(2.*a-.51))
        hip_yaw = (8.5 if b.run else 6.9-1.3*b.crouch)*cos(a-.09)
        hip_roll = -3.1*sin(a-.1)
        twist -= (5.8 if b.armed else 9.)*cos(a-.34)
        roll += 2.4*sin(a-.39)
        head += .8*strain
    x -= 10.3*b.crouch+3.*b.land
    z -= 36.*b.crouch+11.*b.land+2.2*b.jump
    pitch -= 12.*b.crouch+9.*b.land+6.*b.jump
    head -= 2.*b.crouch+3.8*b.land
    if b.clip == 'Idle':
        glance = window(t,.20,.36,.56,.75)
        look += (9.,-7.,13.,5.,-12.,11.,17.,-6.)[k]*glance
        bank += (.7+1.1*(k%3))*glance
    _,_,nod,aside,cant = b.voice
    head += nod+2.8*b.hello
    look += aside
    bank += cant
    pitch += .25*nod
    lower_body(b,p,b.h['Pelvis']+V((x,y,z)),angles(0.,hip_yaw,hip_roll))
    chest = b.h['Torso']
    p['Torso'] = pivot(chest,angles(pitch,twist,roll),p['Pelvis'] @ chest)
    neck = b.h['Head']
    p['Head'] = pivot(neck,angles(head,look,bank),p['Torso'] @ neck)
    flutter = sin(a-.7)*b.gait
    trail = .64*b.breath+3.8*flutter+7.*b.land-3.6*b.jump
    for name, parent, q in (
        ('Drape','Torso',angles(2.*trail+2.3*b.pull,-1.9*trail,2.*b.breath)),
        ('Braid','Head',angles(1.7*trail-.24*head,-.26*look,3.3*flutter-.41*bank)),
        ('Hem','Pelvis',angles(2.4*trail+6.*b.gait,1.4*trail,-1.1*b.pull)),
        ('Tassel','Pelvis',angles(2.1*trail,-2.3*flutter,-2.1*trail))):
        p[name] = p[parent] @ pivot(b.h[name],q)


def expression(b, p):
    # Saccades precede a larger turn. Sliding the lid back into the face
    # leaves the painted lash visible without scaling the character rig.
    jaw, brow, nod, side, _ = b.voice
    t, k = b.t, b.kind
    blink = gaze = 0.
    if b.clip in ('Idle','Talk','Work','Greet'):
        start = .211+.067*(k%5)
        length = .158/duration(k,b.clip)
        blink = window(t,start,start+length*.28,start+length*.59,start+length)
        if b.clip == 'Talk':
            blink = max(blink,window(t,.842,.855,.864,.892))
        gaze = (.21 if k%2 else -.2)*window(t,.146,.179,.604,.65)
    focus = gaze+.038*side-.15*b.pull
    up = -.4*b.load+.15*b.engage+.015*nod
    smile = (.31 if k in (MIRA,JO) else .14)*b.hello+.08*b.engage
    q = p['Head']
    p['Eyes'] = q @ Matrix.Translation((-2.3*blink,0.,-.21*blink))
    p['Focus'] = p['Eyes'] @ Matrix.Translation((0.,focus,up))
    p['Brows'] = q @ Matrix.Translation((0.,0.,brow+.51*b.hello-.27*b.load-.17*b.kick))
    p['InnerBrows'] = p['Brows'] @ Matrix.Translation((0.,0.,.36*brow+.17*b.hello-.11*b.pull))
    p['Jaw'] = q @ pivot(b.h['Jaw'],turn(Y,jaw+2.1*b.hello))
    p['LipCorners'] = q @ Matrix.Translation((0.,0.,smile-.036*jaw))


def hand(b,p,side,goal,q,curl=55.,thumb=22.):
    # The requested prop centre is defined by the closed fingers. Account
    # for the wrist-to-grip distance before solving the two arm segments.
    k = b.kind
    s = 1. if side == 'R' else -1.
    _,_,_,_,shoulder,elbow,wrist = Keepers.limb(k,side)
    start = p['Torso'] @ shoulder
    offset = Keepers.grip(k,side)-wrist
    reach = (elbow-shoulder).length+(wrist-elbow).length-.52
    pole = V((-.38,s*.86,-1.3))
    if k == JO and side == 'L':
        pole = V((-.81,-.26,-1.4))
    if k == JO and side == 'R':
        pole = V((-1.18,1.43,-.49))
    if k == MIRA and side == 'R':
        # Raise the elbow before crossing the near corner of the ledger.
        pole += V((-.56,1.36,1.22))*(b.work*window(b.t,.055,.185,.795,.925))
    if k == BRAM:
        pole.y = s*.56
    if k == ADA:
        pole = V((-.49,s*.31,-1.27))
    # Keep the fist on the handle and the wrist aligned with the forearm.
    # Re-evaluate the elbow after each correction about the contact point.
    for i in range(5):
        end = goal-q @ offset
        goal_line = end-start
        if goal_line.length > reach:
            end = start+goal_line.normalized()*reach
        joint = hinge(start,end,pole,elbow-shoulder,wrist-elbow)
        if i == 4:
            break
        target = (q @ X).rotation_difference((end-joint).normalized())
        if target.angle <= .575:
            break
        q = Quaternion().slerp(target,1.-.575/target.angle) @ q
    b.error = max(b.error,(end+q @ offset-goal).length)
    p['UpperArm'+side] = segment(shoulder,elbow,start,joint)
    p['Forearm'+side] = segment(elbow,wrist,joint,end)
    p['Wrist'+side] = pivot(wrist,q,end)
    for part, degrees in (('Finger',curl),('Thumb',thumb)):
        name = part+side
        p[name] = p['Wrist'+side] @ pivot(b.h[name],turn(Z,-s*degrees))


def ledger(b,p):
    t, a = b.t,b.angle
    search = window(t,.022,.22,.769,.954)*b.work
    hello = window(t,.012,.329,.67,.966)*float(b.clip=='Greet')
    speak = window(t,.015,.207,.69,.928)*float(b.clip=='Talk')
    free = hello+speak
    page = frame((33.-2.*free,-6.*free,117.+7.*search-3.*free+b.breath),
                 angles(12.+21.*search+b.breath,2.2*b.breath,-4.*search+4.*free))
    origin = V((33.,0.,117.))
    # Let the book follow the shoulder, preserving the position of the
    # hand under its binding as the other hand turns a page.
    centre = p['Torso'] @ origin
    page.translation += centre-origin
    p['Tool'] = page
    grip = page.to_quaternion()
    # Rest the cover on the pads of four bent fingers. The thumb cups
    # the outside edge while the opposite hand leaves the book.
    hand(b,p,'L',page @ V((-1.,-17.56,-3.05)),grip @ angles(-28.,38.,91.4),15.7,19.2)
    across = spline(((0.,0.),(.22,0.),(.42,1.),(.467,1.),(.54,0.),
                     (.585,0.),(.74,1.),(.86,.68),(1.,0.)),t)[0]*b.work
    line = ease(.45,.535,t)*b.work
    release = free+search
    guide = ease(.09,1.,search)
    reach = ease(.13,1.,free)
    # Slide outward first. Only turn the palm over once the fingertips
    # have cleared the binding, then trace the entry and drop one line.
    arc = spline(((0.,-1.,17.56,-3.05),(.23,-3.,23.,-4.),(.49,-2.,25.,1.),
                  (.74,0.,21.,7.),(1.,0.,17.,8.)),release)
    trace = V((4.6-4.8*line,4.7+8.*across,6.02-.64*line))
    trace.z += 4.5*window(t,.427,.465,.493,.553)*b.work
    hold = page @ V(arc).lerp(trace,ease(.54,1.,search))
    q = grip @ angles(-28.,-38.,-91.4).slerp(angles(-30.,-40.,67.),guide)
    raised = V((23.+speak*10.,35.+5.5*sin(2.*a)*hello,154.-25.*speak+2.8*sin(2.*a)))
    hold = hold.lerp(raised,reach)+V((8.,13.,7.))*reach*(1.-reach)
    wave = angles(58.-45.*speak,6.+22.*sin(2.*a),-15.+15.*sin(3.*a))
    hand(b,p,'R',hold,q.slerp(wave,reach),15.7-7.*release,19.2-7.*release)


def needle(b,p):
    t = b.t
    # Carry the shuttle around the free end of the selvage. The wrist
    # stays outside the mesh while the fingers pull the return loop taut.
    dx, dy, dz, angle = spline((
        (0., 5.,22.,4.,-4.), (.13,4.,20.,7.,-7.), (.27,6.,21.,2.,-3.),
        (.43,6.,22.,-2.,3.), (.55,5.,25.,-4.,5.), (.67,2.,29.,-4.,-4.),
        (.78,-2.,30.,-1.,-17.), (.89,0.,26.,4.,-12.), (1.,5.,22.,4.,-4.)),t*b.work)
    net = frame((34.3-3.1*b.engage,-2.1,75.2+2.4*b.pull-6.*b.engage),
                angles(0.,6.+7.*b.pull,-4.*b.pull))
    net.translation.z += (p['Pelvis'] @ b.h['Pelvis']).z-46.
    shuttle = net @ frame((dx,dy,dz),angles(0.,angle,6.*b.pull))
    p['Tool'],p['Carry'] = net,shuttle
    hand(b,p,'L',net @ V((.49,-16.41,-.04)),net.to_quaternion() @ angles(3.6,-.8,91.),56.3,18.)
    hand(b,p,'R',shuttle @ V((-.19,.91,-.8)),shuttle.to_quaternion() @ angles(3.,-2.,-90.),32.,34.)


def spoon(b,p):
    # The bowl stays upright while the tip of the spoon circles the
    # cauldron. The stroke follows TownLife's existing pot centre.
    arc = cos(b.angle)*b.work
    lift = 1.-b.work
    tip = V((47.5+4.8*b.pull,-86.7+7.*arc,111.5+8.6*lift))
    through = V((-13.8,17.9+5.2*b.pull,23.2+2.6*b.pull))
    q = Z.rotation_difference(through.normalized())
    spoon = frame(tip+q @ (Z*30.8),q)
    bowl = frame((36.9,24.3-13.5*lift,130.5+8.*lift+.81*b.breath+3.7*b.hello),
                 angles(1.1*b.breath,4.*b.pull,1.2*b.pull))
    if b.walk or b.clip in ('Jump','Crouch'):
        shift = p['Pelvis'] @ b.h['Pelvis']-b.h['Pelvis']
        spoon.translation += shift
        bowl.translation += shift
    p['Tool'],p['Carry'] = spoon,bowl
    # Brace the near side of the spoon and balance the bowl on its
    # flat underside even as the elbow swings forward to offer a serving.
    hand(b,p,'L',spoon @ V((-.55,.14,0.)),q @ turn(Z,-47.),42.,27.)
    hand(b,p,'R',bowl @ V((-3.4,0.,-3.76)),bowl.to_quaternion() @ angles(16.,-29.-12.*lift,-90.),19.,27.)


def drawknife(b,p):
    dx, dz, pitch, yaw, tension = b.grain
    knife = frame((52.5+dx,-5.9,97.4+dz+4.8*b.engage),angles(pitch,yaw))
    knife.translation -= Z*(28.*b.crouch+6.2*b.land+2.3*b.jump)
    p['Tool'] = knife
    for side,sign in SIDES:
        # Place the pads under the wooden handle, clear of the ferrules.
        hold = knife @ V((-.19,22.1*sign,7.85))
        palm = knife.to_quaternion() @ angles(-9.1+1.1*tension,2.2*sign,-90.8*sign)
        hand(b,p,side,hold,palm,31.8+1.3*tension,35.7)


WORKERS = {MIRA:ledger, ADA:needle, JO:spoon, BRAM:drawknife}


def repeater(b,p):
    # Match VillagerMotion's stock, well and slide coordinate systems. The
    # player can carry a different model without changing the arm solve.
    a, t = b.angle, b.t
    low = (1.-b.raised)*(1.-b.load)
    sprint = float(b.run)
    swing = sin(a+.93)*b.gait
    twist = 4.6*sin(a-.4) if b.clip == 'Rifle' else 0.
    pitch = -7.*low-17.*b.load+5.*b.kick+.46*b.breath-4.*b.land-sprint*(13.+swing*4.)
    yaw = -19.*b.load-2.9*b.gait*cos(a)-sprint*(34.-swing*4.)+twist
    roll = -32.*b.load-2.1*swing-sprint*26.
    butt = p['Torso'] @ V((12.-3.*b.kick,12.+5.*b.load+3.*sprint-2.*b.raised,
                           141.-5.*b.load+5.*b.raised-9.*sprint))
    q = angles(pitch,yaw,roll)
    gun = p['Tool'] = frame(butt,q)
    left = gun @ V((43.,-4.,-5.))
    right = gun @ V((24.,1.,-10.))
    left_q = q @ angles(7.,11.,59.)
    catch = release = rack = drag = extract = seat = 0.
    if b.clip == 'Reload':
        extract = window(t,.12,.28,.39,.54)
        catch = window(t,.01,.12,.56,.66)
        rack = window(t,.55,.73,.82,.97)
        drag = window(t,.71,.78,.79,.84)
        seat = window(t,.47,.53,.531,.56)
        release = window(t,.54,.615,.62,.72)
    pocket = p['Pelvis'] @ V((29.,0.,100.))
    mag = gun @ V((34.,0.,-5.+seat))
    mag = mag.lerp(pocket,extract)+V((12.,-8.,-47.))*(extract*(1.-extract))
    magazine = p['Carry'] = frame(mag,q @ angles(-20.*extract,0.,18.*extract))
    bolt = p['Bolt'] = gun @ frame((29.-drag*10.-b.kick*6.,-5.,1.))
    left = left.lerp(magazine @ V((2.,-5.,-10.)),catch)
    left = left.lerp(bolt.translation+V((0.,-5.,0.)),rack)+V((1.,-7.,-5.))*release
    left_q = left_q.slerp(magazine.to_quaternion() @ angles(-8.,14.,4.),catch)
    left_q = left_q.slerp(q @ angles(8.,-7.,-27.),rack)
    hand(b,p,'L',left,left_q,54.-34.*release,21.-13.*release)
    hand(b,p,'R',right,q @ angles(-8.,-8.,-4.),54.+3.*b.kick,22.)


def pose(kind, clip, t, landmarks=None):
    h = Keepers.landmarks(kind) if landmarks is None else landmarks
    b = Beat(kind, clip, t, h)
    p = {'root':I,'Tool':I,'Carry':I,'Bolt':I}
    posture(b,p)
    expression(b,p)
    WORKERS.get(kind,repeater)(b,p)
    return p,b.error


def build(kind, rig):
    h = Keepers.landmarks(kind)
    actions = {}
    for clip, span in LAST.items():
        samples = [pose(kind,clip,i/span,h) for i in range(span+1)]
        action = MotionScene.bake(rig,[p for p,_ in samples],clip,duration(kind,clip),
                                  markers(kind,clip),title=Keepers.NAMES[kind],
                                  translating={'Pelvis','Tool','Carry','Bolt','Eyes',
                                               'Focus','Brows','InnerBrows','LipCorners'})
        action['reach_error_cm'] = max(error for _,error in samples)
        actions[clip] = action
    return actions
