"""Performances for the Runner, Drowned and Warden visitor rigs.

All transforms are in unscaled centimetres. The root is stationary. The
simulator owns travel, ground height, burial, attack events and knockback.
Its phase, rather than time, clocks both feet. A take spans frame 0..LAST
inclusive, so the last pose of a loop must equal its first.
"""
from functools import lru_cache
from math import cos, sin, sqrt, tau

from mathutils import Matrix, Quaternion, Vector as V

if __package__:
    from . import Foes, MotionScene
    from .Motion import I, X, Y, Z, ease, pivot, spline, turn, window
else:
    import Foes
    import MotionScene
    from Motion import I, X, Y, Z, ease, pivot, spline, turn, window


LAST = dict(Idle=120, Walk=96, Run=96, Swing=120, SwingR=120, Stagger=48,
            Limp=96, Rise=84, Fall=134)
STRIDE = dict(Walk=.28, Run=1., Limp=.36)
CYCLE = (152., 116., 172.)
STANCE = (.505, .62, .59)
SIDES = (('L', -1.), ('R', 1.))


def angles(pitch=0., yaw=0., roll=0.):
    # Positive pitch lifts the nose; positive yaw turns to actor right.
    return turn(Z, yaw) @ turn(Y, -pitch) @ turn(X, roll)


def floor(kind, side, q):
    """Exact support height for a rolling toe or heel, including yaw."""
    down = q.inverted() @ -Z
    sole = Foes.SOLE_HEIGHT[kind]
    z = 0.
    for x, y, w, d, h, yaw in Foes.sole(kind, side):
        local = turn(Z, -yaw) @ down
        pad = .5*sqrt((w*local.x)**2+(d*local.y)**2)
        z = max(z, down.x*x+down.y*y-down.z*sole+pad)
    return z


def contact(kind, side, clip):
    delta = (-.035 if side == 'L' else .035) if kind == 1 else 0.
    return STANCE[kind]+delta-(.085 if clip == 'Limp' and side == 'R' else 0.)


def compress(a, b, margin):
    # Smooth transition as one or both legs approach their reach limit.
    return min(a, b)-max(0., margin-abs(a-b))**2/(4.*margin)


def hinge(start, end, pole, upper, lower):
    """Solve the plane of a knee or an elbow without changing bone lengths."""
    length = (end-start).length
    axis = (end-start)/length
    bend = (pole-axis*pole.dot(axis)).normalized()
    a, b = upper.length, lower.length
    along = .5*(length+(a*a-b*b)/length)
    return start+axis*along+bend*sqrt(max(0., a*a-along*along))


def segment(a, b, start, end):
    return pivot(a, (b-a).rotation_difference(end-start), start)


def duration(kind, clip):
    if clip in STRIDE:
        speed = (245.,182.,164.)[kind]*dict(Run=1., Walk=.28, Limp=.21)[clip]
        return STRIDE[clip]*CYCLE[kind]/speed
    if clip.startswith('Swing'):
        return 1.05
    return dict(Idle=tau/(3.7,2.2,1.7)[kind], Stagger=.4, Rise=1.2, Fall=1.12)[clip]


# The heel pulls up before the knee comes through. The Warden has to turn
# the split hoof outward to clear it. The Drowned scarcely lifts the left
# foot and throws it forward late, as if fighting the weight of water.
# swing phase, sole pitch, lift, lateral arc
ROLL = (
    ((0., 0., 0., 0.), (.13, -16., 2.1, .9), (.31, -36., 11., 2.5),
     (.49, -27., 20., 3.7), (.69, -3., 15., 2.6), (.85, 13., 4., 1.), (1., 0., 0., 0.)),
    ((0., 0., 0., 0.), (.18, -7., .8, 1.3), (.42, -11., 5., 4.7),
     (.64, -3., 8., 5.8), (.84, 6., 2., 2.7), (1., 0., 0., 0.)),
    ((0., 0., 0., 0.), (.17, -9., 1.8, 2.3), (.39, -17., 10., 5.4),
     (.54, -12., 15., 6.1), (.75, 5., 9., 3.8), (.86, 8., 3., 1.9), (1., 0., 0., 0.)),
)


def footpath(kind, clip, t, side, sign):
    _, _, ankle, boot, *_ = Foes.limb(kind, side)
    ahead = boot.x-ankle.x
    x, y, z = ahead, boot.y, 0.
    q = Quaternion()
    if clip in STRIDE:
        phase = (t+(.5 if sign > 0 else 0.)) % 1.
        stance = contact(kind, side, clip)
        injured = clip == 'Limp' and sign > 0.
        swing = max(0., (phase-stance)/(1.-stance))
        pickup = ease(0., 1., swing)
        # While planted, speed in model space is exactly the negative of
        # travel. The swing recovers one stride with continuous velocity.
        travel = CYCLE[kind]*STRIDE[clip]
        x += travel*(.5*(stance+(.085 if injured else 0.))-phase+pickup)
        pitch, lift, arc = spline(ROLL[kind], swing)
        power = 1. if clip == 'Run' else (.19 if injured else .45)
        if kind == 1 and sign < 0:
            power *= .58
        if injured:
            pitch = min(0., pitch)*1.45
            arc *= 3.
        y += sign*power*arc
        z = power*lift
        q = angles(pitch*power, sign*arc*power, -.56*arc*power*sign)
    elif clip == 'Fall':
        # The first heel scuffs, the other loses purchase once the knee
        # buckles. Both toes settle separately after the shoulders land.
        slip = ease(.08+.056*sign,.62+.05*sign,t)
        toes = ease(.27+.066*sign,.68+.037*sign,t)
        weight = window(t,.11,.28,.35,.59)
        spring = window(t,.63,.7,.72,.84)
        x += Foes.HIP[kind]*(.23+.084*sign)*slip*(.61 if kind==1 else 1.)
        y += (8.+3.*kind)*sign*slip
        z += (3.6+1.9*sign)*weight+1.2*spring
        q = angles(53.*toes+14.*weight-6.*spring,sign*33.*slip,sign*26.*toes)
    elif clip == 'Rise':
        land = window(t,.58,.714,.748,.827) if sign>0 else window(t,.52,.64,.66,.777)
        x += 6.1*sign*land
        z += (3.1+2.6*kind)*land
        q = angles(-13.*land,sign*7.*land)
    return pivot(boot, q, V((x, y, z+floor(kind, side, q))))


def lower_body(kind, clip, t, pose, drift, rotation, filtered=True):
    centre = V((0., 0., Foes.HIP[kind]))
    destination = centre+drift
    # Carry weight on the reaching leg. Lower the hips enough that the
    # knee retains a natural bend, even at full extension.
    for side, sign in SIDES:
        hip, knee, ankle, *_ = Foes.limb(kind, side)
        foot = footpath(kind, clip, t, side, sign)
        pose['Foot'+side] = foot
        reach = (knee-hip).length+(ankle-knee).length-.84
        gap = foot @ ankle-rotation @ (hip-centre)
        rise = sqrt(max(0., reach*reach-(gap.x-destination.x)**2-(gap.y-destination.y)**2))
        destination.z = compress(destination.z, gap.z+rise, 4.5)
    if filtered and clip in STRIDE:
        # Don't let the pelvis inherit a sudden jerk when the rear heel
        # rolls over. Anticipate the low point without ever straightening
        # the knee or pulling the foot off its mark.
        trace = hip_trace(kind, clip)
        position = (t%1.)*len(trace)
        i = int(position)
        a, b = trace[i], trace[(i+1)%len(trace)]
        destination.z = min(destination.z,a+(b-a)*(position-i))
    pose['Pelvis'] = pivot(centre, rotation, destination)
    for side, sign in SIDES:
        hip, knee, ankle, *_ = Foes.limb(kind, side)
        start, end = pose['Pelvis'] @ hip, pose['Foot'+side] @ ankle
        pole = V((1., (.09,.2,.27)[kind]*sign, 0.))
        if clip == 'Fall':
            pole = pole.lerp(V((.08,.62*sign,1.)),ease(.16,.53,t))
        joint = hinge(start, end, pole, knee-hip, ankle-knee)
        pose['Thigh'+side] = segment(hip, knee, start, joint)
        pose['Shin'+side] = segment(knee, ankle, joint, end)


@lru_cache(maxsize=9)
def hip_trace(kind, clip):
    """Round each minimum before contact, retaining the reach constraint."""
    raw = []
    n = LAST[clip]
    for i in range(n):
        t = i/n
        drift, rotation = balance(kind,clip,t)[:2]
        p = {}
        lower_body(kind,clip,t,p,drift,rotation,filtered=False)
        raw.append((p['Pelvis'] @ V((0.,0.,Foes.HIP[kind]))).z)

    def rolled(track, width):
        offsets = range(-width,width+1)
        weights = [1.+cos(.5*tau*i/(width+1)) for i in offsets]
        return [sum(track[(j+i)%n]*w for i,w in zip(offsets,weights))/sum(weights)
                for j in range(n)]

    soft = rolled(raw, 12 if clip == 'Run' else 5)
    excess = [max(0.,y-cap) for y,cap in zip(soft,raw)]
    spread = [max(excess[(j+i)%n]-.006*i*i for i in range(-30,31)) for j in range(n)]
    return [z-extra-.045 for z,extra in zip(soft,rolled(spread,6))]


# phase, hips (XYZ), hips yaw and bank, ribcage pitch/yaw/bank, face pitch,
# jaw aperture, loose strap swing. In the strike the shoulders travel before
# the elbows. Marker 48 is the contact, not the follow-through.
SWING = (
    (0.,    0., 0., 0.,   0., 0.,  0.,   0., 0.,   0.,  0.,  0.),
    (.09,  -.7, 1., -.9,  2., 1.,  1.,   3., 2.,  -2.,  3., -1.),
    (.205, -3., 3., -4.,  6., 3.,  5.,  14., 5.,   4., 10., -4.),
    (.26,  -3., 2., -4.,  6., 3.,  4.,  15., 6.,   5., 13., -8.),
    (.335,  2.,-1.,  1., -4.,-2., -2.,   4., 0.,  -1., 18., -3.),
    (.4,    5.,-3., -.7, -7.,-4., -8., -16.,-6.,  -6.,  3., 11.),
    (.505,  4.,-4., -4., -9.,-5.,-10., -19.,-7.,  -8.,  0.,  8.),
    (.615,  2.,-3., -3., -5.,-3., -7., -11.,-4.,  -3.,  6., -8.),
    (.82,  -.5, .5,  .4,  1., .6,  2.,   2., 1.,   2.,  2.,  4.),
    (.94,   0., 0., 0.,   0., 0.,  0.,   0., 0.,   0.,  0.,  0.),
    (1.,    0., 0., 0.,   0., 0.,  0.,   0., 0.,   0.,  0.,  0.),
)


def balance(kind, clip, t):
    # The hip, ribs, gaze and hanging cloth use separate clocks. Phase zero
    # of all one-shots matches the zero crossing of the idle breath.
    a = tau*t
    d = (1., 1.14, 1.39)[kind]
    x, y, z = 0., 0., (-2.4, -4.4, -2.7)[kind]
    yaw = bank = twist = roll = face = look = tilt = lag = 0.
    pitch, mouth = (-2., -4., -1.5)[kind], (3., 2., 1.)[kind]
    if clip == 'Idle':
        breath, turn_head = sin(a), 1.-cos(a)
        listen = window(t, .24, .43, .64, .87)
        x += .53*breath
        y += (1.25, 2.5, 1.3)[kind]*sin(a)
        z += .74*breath
        yaw, bank = 1.5*breath, -1.3*breath
        pitch += 2.2*breath
        twist, roll = -1.6*breath, 1.2*breath
        face = 1.5*breath-3.8*listen
        look = (-5., 6., -4.)[kind]*turn_head
        tilt = (6., -7., 2.5)[kind]*listen
        mouth += 2.1*turn_head
        lag = 1.8*sin(a*2)
    elif clip in STRIDE:
        power = dict(Run=1., Walk=.42, Limp=.55)[clip]
        shift = -sin(a-.17)
        twist_step = cos(a-.21)
        down = .5+.5*cos(2.*a-(.46, .89, .67)[kind])
        y += (2.7, 5.4, 4.9)[kind]*shift*power
        z -= (6.7, 7.2, 7.9)[kind]*down*power
        x += 1.2*power*sin(2.*a-.37)
        yaw = (8., 8., 9.)[kind]*twist_step*power
        bank = (3.3, 6., 4.)[kind]*shift*power
        pitch += (-4.1, -1.9, -4.7)[kind]*power+1.8*power*sin(2.*a-.8)
        twist = -(11., 7.8, 9.)[kind]*power*cos(a-.34)
        roll = (-2.1, 4.5, -3.)[kind]*power*sin(a-.44)
        face = 2.*power*sin(2.*a-1.6)
        look = -2.8*power*cos(a-.57)
        tilt = (1.8, 6.2, 2.8)[kind]*power*sin(a-.31)
        mouth += power*(3.+2.4*sin(2.*a-1.4))
        lag = (7., 8., 11.)[kind]*power*sin(a-1.)
        if clip == 'Limp':
            # The right knee folds early. Lift the right shoulder against
            # the weight before the drag foot comes through.
            load = (.5+.5*cos(a-tau*.605))**2
            y -= 1.8+1.6*load
            z -= 6.8*load
            bank -= 7.*load
            roll += 8.4*load
            pitch -= 3.8*load
            tilt -= 6.8*load
            mouth += 5.6*load
    elif clip.startswith('Swing'):
        sign = 1. if clip == 'SwingR' else -1.
        dx, dy, dz, yaw, bank, p, twist, roll, face, m, lag = spline(SWING, t)
        torque = (1.11, .83, .41)[kind]*sign
        x += dx*d
        y += dy*torque
        z += dz*d
        yaw *= torque
        bank *= torque
        twist *= torque
        roll *= torque
        pitch += p*(1., .72, 1.14)[kind]
        tilt = -.6*roll
        look = .27*twist
        mouth += m
    elif clip == 'Stagger':
        # The face checks first. The chest arches, the knees absorb, and
        # the jaw rattles shut before the gaze returns to the target.
        hit = window(t,0.,.094,.125,.38)
        shock = window(t,.026,.164,.206,.46+.085*kind)
        fold = window(t,.148,.388,.457,.811+.066*kind)
        recover = window(t,.54,.736,.79,1.)
        x += -4.2*shock+1.4*fold
        y += -2.8*shock+1.5*fold
        z += .4*hit-5.9*fold-.84*shock
        yaw = -4.6*shock+1.8*fold
        bank = 2.6*fold
        pitch += 9.1*shock-8.3*fold+1.1*recover
        twist = 9.8*shock-4.8*fold
        roll = 5.1*shock-3.3*fold
        face = 12.8*hit-10.1*fold+3.8*recover
        look = -10.3*hit+3.9*fold
        tilt = -11.2*hit+6.4*fold
        lag = -6.1*shock+9.9*fold-5.8*recover
        mouth += 22.*hit+5.2*fold
    elif clip == 'Rise':
        # Only local anticipation, jump and impact. World burial is the
        # renderer's job, so the same pose can also play at ground level.
        buried = 1.-ease(.29,.67,t)
        spring = window(t,.362,.565,.591,.778)
        load = window(t,.65,.811,.826,1.)
        x += (4.6*buried-3.2*spring+3.3*load)*d
        y += 3.6*buried-1.3*spring
        z += (-17.*buried+1.5*spring-9.8*load)*d
        yaw = -11.*buried+4.1*spring
        bank = 3.3*buried+1.8*load
        pitch += -21.*buried+14.*spring-13.*load
        twist = 13.*buried-6.3*spring
        roll = 6.*buried-2.5*load
        face = -25.*buried+29.*spring-9.*load
        look = 17.*buried-4.8*spring
        tilt = 11.*buried+3.2*load
        lag = 5.6*buried-12.6*spring+7.5*load
        mouth += 20.*spring+6.6*load
    elif clip == 'Fall':
        recoil = window(t,0.,.075,.088,.31)
        drop = ease(.025,.3,t)
        tumble = ease(.16,.62,t)
        impact = ease(.25,.63,t)
        bounce = window(t,.61,.70,.718,.871)
        settle = ease(.45,.73,t)
        # The back of the skull, ironwork and shoulder plates have
        # different depths. Brace on the exposed part of the back.
        x -= Foes.HIP[kind]*(.055*recoil+.12*drop+(.41,.33,.32)[kind]*tumble)
        y += 4.7*drop
        z = (z-.34*Foes.HIP[kind]*drop)*(1.-impact)
        z += ((21.65,49.2,53.86)[kind]-Foes.HIP[kind])*impact+3.*bounce
        yaw = -9.*tumble
        bank = 8.5*tumble
        pitch += 11.*recoil+13.*drop+(78.,78.,70.)[kind]*tumble-7.8*bounce
        twist = -10.*tumble
        roll = 6.9*tumble
        face = 13.*recoil+10.*drop+61.*tumble-5.*bounce
        look = -4.2*tumble+13.*settle
        tilt = 15.*settle
        mouth += 11.*recoil+4.*bounce+4.*tumble
        lag = -11.*recoil+5.*drop-6.*bounce
        pelvis = angles(12.*drop+(65.,52.,40.)[kind]*tumble-3.*bounce,yaw,bank)
        return V((x,y,z)), pelvis, angles(pitch,twist,roll), angles(face,look,tilt), mouth, lag
    return V((x,y,z)), angles(0.,yaw,bank), angles(pitch,twist,roll), angles(face,look,tilt), mouth, lag


# Shoulder-relative reach in arm lengths. Positive lateral values are out
# from the body. The Runner sweeps a hook across the eye line. The Drowned
# grabs and tries to hold. Both arms of the Warden land a crushing blow.
# phase, reach, lateral, height, wrist pitch, wrist yaw, flexion of claw
RIP = (
    ((0., .54, .11, -.57,  2.,  0.,  4.),
     (.11,.33, .24, -.52,  5., 14., -2.),
     (.224,.03,.75,  .13, 27., 26.,-17.),
     (.286,.43,.78,  .31, 39., 11.,-23.),
     (.4, .95,-.23, -.06, 49.,-24., -6.),
     (.47,.68,-.54, -.31, 28.,-42., 16.),
     (.59,.44,-.31, -.53,-11.,-33., 19.),
     (.82,.45, .16, -.66, -6.,  4., 12.),
     (1., .54, .11, -.57,  2.,  0.,  4.)),
    ((0., .56, .07, -.53,  7., -4.,  5.),
     (.16,.33, .34, -.36, 15.,  3., -1.),
     (.25,.37, .49, -.12, 41., 18.,-21.),
     (.32,.63, .17, -.02, 58.,  4.,-25.),
     (.4, .92,-.32, -.13, 54., -8., -8.),
     (.49,.91,-.32, -.15, 36.,-18., 19.),
     (.64,.69,-.24, -.29, 21.,-21., 26.),
     (.86,.49, .03, -.63, -3.,  1., 13.),
     (1., .56, .07, -.53,  7., -4.,  5.)),
    ((0., .41, .05, -.74, -4., -3.,  3.),
     (.085,.47,.32, -.42, 13.,  7., -7.),
     (.194,.29,.21,  .69, 49.,  3.,-19.),
     (.245,.48,.02,  .77, 65., -9.,-13.),
     (.316,.86,-.14, .36, 68.,-11.,  2.),
     (.4, .84,-.31, -.42, 29.,-19., 21.),
     (.49,.69,-.28, -.59, -8.,-12., 26.),
     (.63,.57,-.09, -.66,-14., -3., 14.),
     (.81,.42, .13, -.79, -2.,  2.,  6.),
     (1., .41, .05, -.74, -4., -3.,  3.)),
)


def armshape(kind, clip, t, sign):
    x, y, z, wrist, yaw, claw = RIP[kind][0][1:]
    a = tau*t
    if clip == 'Idle':
        breath = sin(a)
        offset = window(t,.18,.39,.47,.72)
        x += .034*breath-.045*sign*offset
        y += .015*offset
        z += .041*breath+.052*sign*offset
        yaw += 3.6*sign*breath
        wrist += 6.8*breath-4.1*offset
        claw += (12.,7.,4.)[kind]*offset
    elif clip in STRIDE:
        # The shoulder changes direction before the wrist. Even the hand
        # hanging limp on the Drowned has a delayed pendulum.
        pump = sign*cos(a-.24)
        drag = sign*cos(a-.61)
        lag = sign*cos(a-.84)
        energy = 1. if clip=='Run' else (.51 if clip=='Walk' else .62)
        if kind == 0:
            x += energy*(-.17+.49*pump)
            y += energy*(.066-.076*drag)
            z += energy*(.012+.29*drag)
            wrist += energy*(3.+23.*lag)
            yaw -= 12.*energy*pump
            claw += 11.*energy*sin(a-.44)
        elif kind == 1:
            dead = 1. if sign < 0 else 0.
            x += energy*(.19*pump-.31*dead)
            y += energy*(.017+.054*drag)
            z += energy*(-.24*dead+.12*drag)
            wrist -= energy*(18.*dead-12.*lag)
            yaw += energy*(7.6*lag-6.*dead)
            claw += energy*(4.2*lag+9.2*dead)
        else:
            x += energy*(.27*pump-.064)
            y += energy*(.041-.08*pump)
            z += energy*(.11*drag+.02)
            wrist += energy*(14.*lag-4.)
            yaw += energy*(11.*drag-5.)
            claw += 10.*energy*sin(a-.67)
        if clip == 'Limp':
            pain = .5+.5*cos(a-tau*.605)
            x += (.094 if sign < 0 else -.17)*pain
            y += (.08 if sign < 0 else .13)*pain
            z += (.18 if sign < 0 else -.065)*pain
            wrist += 13.*sign*pain
    elif clip.startswith('Swing'):
        main = (sign > 0) == (clip == 'SwingR')
        if main or kind == 2:
            score = RIP[kind]
            if not main:
                t -= .017*window(t, .01, .22, .73, .91)
            return spline(score, t)
        gather = window(t, .023, .218, .25, .432)
        throw = window(t, .22, .411, .48, .86)
        x += .21*gather-.45*throw
        y += .27*throw
        z += .27*gather-.17*throw
        wrist += 23.*gather-21.*throw
        yaw += 19.*throw
        claw += -14.*gather+11.*throw
    elif clip == 'Stagger':
        throw = window(t,.044,.201,.264,.49+.062*kind)
        recoil = window(t,.275,.491,.574,.849+.05*kind)
        x += -.24*throw+.081*recoil
        y += (.34-.076*sign)*throw
        z += (.14+.17*sign)*throw-.16*recoil
        wrist += 13.*throw-18.*recoil
        yaw += 12.*throw
        claw += 18.*recoil-15.*throw
    elif clip == 'Rise':
        fold = 1.-ease(.21,.52,t)
        clear = window(t,.21+.032*sign,.51+.06*sign,.59,.79)
        impact = window(t,.64,.794,.839,1.)
        x += .16*fold-.21*clear+.094*impact
        y += -.32*fold+.49*clear+.074*impact
        z += .37*fold+.69*clear-.18*impact
        wrist += 42.*fold+59.*clear-16.*impact
        yaw -= 29.*fold-17.*clear
        claw += -18.*clear+14.*impact
    elif clip == 'Fall':
        release = window(t,.027,.14,.19,.46)
        x += -.09*release
        y += .18*release
        z += .42*release
        wrist += 17.*release
        yaw += 9.*release
        claw -= 11.*release
    return x, y, z, wrist, yaw, claw


def arms(kind, clip, t, pose, h):
    for side, sign in SIDES:
        _,_,_,_,shoulder,elbow,palm = Foes.limb(kind,side)
        start = pose['Torso'] @ shoulder
        a = elbow-shoulder
        b = palm-elbow
        span = a.length+b.length
        x,y,z,wrist,yaw,claw = armshape(kind,clip,t,sign)
        reach = V((x,y*sign,z))
        pole = V((-.79,.46*sign,-.86))
        twist = -7.*sign
        if clip == 'Fall':
            drop = ease(.169+.017*sign,.654+.035*sign,t)
            settle = ease(.452,.93,t)
            bounce = window(t,.62+.033*sign,.696+.03*sign,.726,.86)
            level = (4.6,8.1,17.8)[kind]+4.6*bounce
            level -= (.7-.3*sign,0.,4.31)[kind]*ease(.735,.932,t)
            dz = -compress((start.z-level)/span,.948,.05)
            # Spend reach on the fall first. The remaining length sets
            # how far the palms can splay without stretching the arm.
            arm = sqrt(max(0.,.965**2-dz*dz))
            finish = V((.38-.097*sign,sign*(.68+.13*settle),0.))
            finish = finish.normalized()*compress(finish.length,arm,.055)
            finish.z = dz
            reach = reach.lerp(finish,drop)
            pole = pole.lerp(V((-.76,.49*sign,.26)),ease(.32,.69,t))
            wrist += (79.-wrist-6.*bounce)*drop
            yaw += (-24.-yaw)*drop
            twist -= 16.*sign*settle
            claw += (-14.-claw)*drop
        length = compress(reach.length,.981,.113)
        reach = reach.normalized()*length
        end = start+span*reach
        hand_q = angles(wrist,yaw*sign,twist)
        finger_q = turn(Y,claw)
        if clip == 'Fall':
            # Wrist and forearm contact the earth before the second bounce.
            contact = (4.5,9.13,13.96)[kind]
            contact -= (.72-.30*sign,-.25+.25*sign,.91)[kind]*ease(.745,.916,t)
            end.z = -compress(-end.z,-contact,2.8-2.2*ease(.758,.926,t))
            for i in (-1,0,1):
                root, bend, tip = Foes.finger(kind,i)
                for tip_or_joint in (bend,tip):
                    joint = hand_q @ (root+finger_q @ (tip_or_joint-root))
                    end.z = -compress(-end.z,joint.z-(1.4,2.1,3.4)[kind],1.7)
        joint = hinge(start,end,pole,a,b)
        pose['UpperArm'+side] = segment(shoulder,elbow,start,joint)
        pose['Forearm'+side] = segment(elbow,palm,joint,end)
        hand = pivot(palm,hand_q,end)
        pose['Wrist'+side] = hand
        pose['Claw'+side] = hand @ pivot(h['Claw'+side],finger_q)


def cloth(kind, clip, t, pose, h, lag):
    phase = t*tau
    lively = 1. if clip in STRIDE else .22 if clip == 'Idle' else 0.
    swing = sin(phase-.82)*lively
    hit = sin(phase*2.-.52)*lively
    if clip == 'Idle':
        swing += sin(.82)*lively
        hit += sin(.52)*lively
        lively = 0.
    for name, parent, q in (
        ('Drape','Torso',angles(-lag-7.*lively+2.4*hit,4.7*swing,2.*swing)),
        ('Hem','Pelvis',angles(lag+5.1*lively,2.8*swing,-1.8*hit)),
        ('Tassel','Pelvis',angles(1.5*lag+5.5*hit,-4.6*swing,3.3*hit))):
        base = pose[parent]
        world = base.to_quaternion() @ q
        pin = base @ h[name]
        if clip == 'Fall' and name == 'Hem' and kind == 1:
            world = world @ angles(21.*window(t,.16,.33,.61,.93))
        if clip == 'Fall' and name != 'Hem':
            # Gravity takes the loose end after the body has started to
            # roll. Let it spread along the ground, clear of the ribcage.
            table = Foes.MANTLE if name=='Drape' else Foes.TRINKET
            root, bend, tip, radius = table[kind]
            edge = V(tip)-V(root)
            pin.z = -compress(-pin.z,-radius-.34,1.5)
            sign = 1. if tip[1] > 0 else -1.
            fall = ease(.142,.732,t)
            end = V((-.85,sign*.56,0.)).normalized()*edge.length
            end.z = max(-.98*edge.length, radius+.46-pin.z)
            qend = edge.rotation_difference(end)
            world = world.slerp(qend,fall)
            for pt in (V(bend)-V(root),edge):
                down = world @ pt
                low = radius+.26-pin.z
                if down.z < low:
                    raised = V((down.x,down.y,0.)).normalized()
                    raised *= sqrt(max(0.,pt.length_squared-low**2))
                    raised.z = low
                    world = down.rotation_difference(raised) @ world
        pose[name] = pivot(h[name],world,pin)


def pose(kind, clip, t, landmarks=None):
    h = Foes.landmarks(kind) if landmarks is None else landmarks
    p = {'root':I}
    drift,pelvis,torso,face,mouth,lag = balance(kind,clip,t)
    lower_body(kind,clip,t,p,drift,pelvis)
    p['Torso'] = pivot(h['Torso'],torso,p['Pelvis'] @ h['Torso'])
    p['Head'] = pivot(h['Head'],face,p['Torso'] @ h['Head'])
    p['Jaw'] = p['Head'] @ pivot(h['Jaw'],turn(Y,mouth))
    arms(kind,clip,t,p,h)
    cloth(kind,clip,t,p,h,lag)
    return p


def markers(kind,clip):
    if clip in STRIDE:
        return {0:'Left foot',48:'Right foot'}
    if clip.startswith('Swing'):
        return {0:'Notice',25:'Load',38:'Commit',48:'Contact',59:'Follow through',112:'Reset'}
    return {'Stagger':{0:'Impact',6:'Recoil',19:'Fold',36:'Recover'},
            'Rise':{25:'Break crust',48:'Spring',67:'Absorb'},
            'Fall':{10:'Strike',40:'Buckle',83:'Impact',96:'Rebound',122:'Rest'}}.get(clip,{})


def build(kind,rig):
    h = Foes.landmarks(kind)
    actions = {}
    for clip, span in LAST.items():
        poses = [pose(kind,clip,i/span,h) for i in range(span+1)]
        actions[clip] = MotionScene.bake(rig,poses,clip,duration(kind,clip),
                                        markers(kind,clip),title=Foes.NAMES[kind],
                                        translating={'Pelvis','FootL','FootR','Drape','Tassel'})
    return actions
