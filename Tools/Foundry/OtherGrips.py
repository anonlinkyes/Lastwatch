"""Edit the remaining gun, tool and blade performances on the Mercy skeleton.

Run from the project root after Lastwatch.Foundry.OtherReference. The source
drawings, shaft turns, hinges and magazine tracks all come from the game.
All animation below stays local to the moving weapon. Durations are review
durations only. The game owns the normalized shot, draw and reload clocks.
"""
import json
import math
from pathlib import Path
import struct
import sys

import bpy
from mathutils import Matrix, Quaternion, Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
import Arms
import Export
import Motion
import MotionScene
from Motion import I, X, Y, Z, chain, ease, frame, pivot, turn, window

OUT = Path.cwd()/'Saved/Foundry'
# Centres of pressure measured between the palm and closed fingertips.
L = Vector((49.03, 16., -16.61))
R = Vector((20.50, 15.88, -21.03))
FINGERS = ('index', 'middle', 'ring', 'pinky')
DIGITS = {side: Arms.chains(side) for side in ('l', 'r')}

# Grip centre offset from the animated tab, palm angles, then flexion
# of the three finger joints and opposition of the thumb.
LATCH = {
    1: ((.42,.48,-1.54), (21.8,-2.,-4.2), (16.,42.5,19.), (23.4,6.,1.)),
    2: ((-.51,.91,-2.15), (25.,-3.2,-.2), (22.,44.6,30.4), (27.2,1.15,-29.)),
    3: ((-.11,2.41,-1.32), (24.5,-.8,-.85), (21.8,38.,9.3), (24.5,2.5,-22.)),
    9: ((1.49,.83,-1.99), (29.,-3.,6.), (21.9,42.4,25.6), (20.4,5.6,-27.)),
}

# On each haft the right thumb closes over the curled index. Fit
# them together so the two leather pads stay distinct on impact.
# Index curl, thumb opposition (yaw, tilt), and the amount to
# open the other three fingers for each distinct handle profile.
HAFT = {
    12: ((-90.8,-16.,-37.5), ((-6.4,2.8),(-13.6,11.2),(10.3,2.3)), (0.,0.,.55)),
    13: ((-92.5,-15.5,-37.), ((-6.3,3.2),(-14.,8.8),(7.3,.7)), (-.25,-.65,-1.75)),
    14: ((-87.45,-22.5,-28.5), ((-7.6,2.5),(-11.4,13.3),(10.9,4.1)), (.77,-1.3,-2.5)),
    15: ((-87.5,-22.,-30.), ((-25.,16.),(11.,1.),(6.5,1.)), (.72,.75,1.35)),
}

# Centre, finger bends and thumb angle at each real fore-end. The strips
# and bands on these stocks change the contact height by several mm.
STOCK = {
    1: ((0.,.09,-.185), -1.7, (8.,15.,15.,17.), -10.),
    2: ((-.34,.26,-.005), -2., (22.,20.,25.,28.), -18.),
    6: ((0.,.092,.12), -5., (0.,0.,0.,1.), -18.),
    7: ((0.,.04,.115), -.8, (4.,3.,1.,2.), -20.),
    8: ((0.,.04,.115), -.8, (4.,3.,1.,2.), -22.),
    9: ((0.,-.06,.29), 2., (.4,-.8,0.,4.), -4.),
    10: ((0.,.465,.178), -4.6, (29.,28.,34.,37.), -13.5),
    11: ((0.,-.144,.428), 1., (.4,-.9,-2.5,.7), -3.5),
}


def free_hand(clip, t):
    # Match the saber's finger spread to its travel through the knuckle bow.
    if clip == 'Draw':
        return 1.-t
    if clip == 'Cast':
        return t
    return window(t,.002,.095,.85,.996)


def drum_open(t):
    # Follow the Icehouse hinge in ArsenalRig.reloadPose. The firing hand
    # braces against the frame while the thumb clears the incoming rounds.
    return window(t,.053,.172,.708,.838)


def follow(side, hand, weapon, clip, t, intensity, tool=False):
    """Point an unscaled sleeve down and away from the local wrist.

    Share pronation with the forearm instead of kinking the wrist or
    stretching the fingers when the stock passes over the chest. The
    coat continues past the elbow to stay outside the camera frustum.
    """
    wrist = Arms.WRIST[side]
    natural = (wrist-Arms.ELBOW[side]).normalized()
    left = side == 'l'
    pos = hand @ wrist
    view = weapon @ pos
    if left:
        pole = Vector((.39*view.x, -19.+.19*view.y, -39.+.12*(view.z+20.)))
    else:
        pole = Vector((.43*view.x, 31.+.17*view.y, -42.+.12*(view.z+22.)))
        if tool:
            pole = Vector((8.,55.,-37.))
    if tool==13:
        # A low opposing pair keeps both sleeves below the target while
        # the short hilt sweeps from the right shoulder to the left hip.
        pole = Vector((4.,-31.,-57.) if left else (8.,55.,-57.))
    if clip == 'Sprint':
        pole += Vector((2., -2.1 if left else 1.3, 1.4))*math.cos(math.tau*t-.57)
    if clip == 'Inspect':
        pole += Vector((1., -5.4 if left else 6.1, 2.4))*window(t,.07,.26,.74,.97)
    if clip == 'Reload' and left:
        pole.y -= 6.*window(t,.017,.136,.74,.933)
        pole.z -= 11.*window(t,.235,.384,.472,.563)
    if clip == 'Fire':
        pole += Vector((-1.3, -2.2 if left else 2.1, 1.9))*intensity
    direct = (pos-weapon.inverted() @ pole).normalized()
    grip = hand.to_quaternion()
    lead = (grip @ (Motion.MCP-wrist)).normalized() if left else grip @ natural
    # Limit axial deviation when the cuff reaches round the heel of a
    # pistol, and follow the weapon more closely when the trigger fires.
    limit = math.radians(46. if tool==13 else 38. if left else 40. if tool else 24.)
    bent = lead.angle(direct, 0.)
    direct = direct.slerp(lead, max(.065, 1.-limit/max(.00001, bent)), lead)
    if tool and not left:
        # Keep the coat outboard of the fingertips on the low station,
        # including the whole cross-body carry during a sprint.
        local = grip.inverted() @ direct
        outboard = -.35 if tool==13 else -.32
        if local.y > outboard:
            scale = math.sqrt((1.-outboard*outboard)/max(.0001,1.-local.y*local.y))
            direct = grip @ Vector((local.x*scale,outboard,local.z*scale))
    swing = natural.rotation_difference(direct)
    relative = swing.inverted() @ grip
    if relative.w < 0:
        relative.negate()
    twist = 2.*math.atan2(Vector((relative.x,relative.y,relative.z)).dot(natural),relative.w)
    return pivot(wrist, swing @ Quaternion(natural, twist*.72), pos)


def aligned(target, origin, offset=(0., 0., 0.), rotation=None):
    q = target.to_quaternion()
    return pivot(origin, q if rotation is None else q @ rotation,
                 target.translation + q @ Vector(offset))


class Grip:
    def __init__(self, weapon, samples):
        self.id = weapon
        self.source = samples
        self.tool = weapon >= 12
        self.pistol = 3 <= weapon <= 5
        self.hinge = 6 <= weapon <= 8
        self.box = not (self.tool or self.hinge or weapon == 5)
        self.front = frame(samples, 'Front')
        self.rear = frame(samples, 'Rear')
        self.feed = frame(samples, 'Feed')
        self.latch = LATCH[3 if self.pistol else 9 if self.id>=9 else self.id] if self.box else None
        self.duration = dict(Motion.SECONDS)
        self.duration.update(Reload=samples['load'], Fire=samples['delay'] if self.tool else
                             .45 if weapon == 1 else .25)
        self.clips = [name for name in Motion.LAST if name != 'Reload' or not self.tool]

    def rows(self, clip):
        if clip in self.source:
            return self.source[clip]
        return [self.source['Rest'][0]]*(Motion.LAST[clip]+1)

    def impulse(self, clip, t):
        if clip != 'Fire':
            return 0.
        if self.tool:
            impact = .13/self.source['delay']
            return window(t,.18*impact,.96*impact,1.06*impact,1.96*impact)
        return 1.-ease(.034,.115,t*self.duration[clip])

    def primary(self, clip, t, pulse):
        if self.id==5 and clip=='Reload':
            brace = drum_open(t)
            return aligned(self.rear,R,(.12*brace,.22*brace,0.),
                           turn(Z,-5.*brace) @ turn(Y,-3.*brace))
        if not self.tool:
            return aligned(self.rear, R)
        # The saber's original first socket is the high one. Use the high
        # station for the right hand on all four tools, including the saber.
        target = self.front if self.id == 13 else self.rear
        origin = Vector((20.55 if self.id==15 else 20.67, 15.90, -21.49 if self.id==13 else -22.41))
        twist = {12:-4.,13:32.,14:11.,15:-3.}[self.id]+1.6*pulse
        if clip=='Sprint' and self.id!=13:
            twist = {12:25.,14:25.,15:19.}[self.id]+1.7*math.cos(math.tau*t-.6)
        # Choke up on the pike, preserving room for the sliding guide.
        choke = -7. if self.id==14 else .21 if self.id==13 else 0.
        return aligned(target, origin, (choke,0.,0.), turn(X,twist) @ turn(Y,90.))

    def reach(self, clip, t):
        """Return weight on the feed, weight on the tab and free-finger spread."""
        if clip == 'Reload':
            late = self.id in (1,5)
            at = .193 if late else .159
            feed = ease(.037, at, t)
            leave = window(t,.002,.045,.085,at)
            if not self.box:
                home = window(t,.603,.654,.755,.807)
                return feed*(1.-ease(.621,.767,t)), 0., max(leave,home)
            rack_at = .68 if self.id==1 else .688
            free_at = .817 if self.id==1 else .763
            rack = ease(.619,rack_at,t)
            release = window(t,.591,.632,.662,rack_at)
            home = window(t,free_at-.008,free_at+.038,.88,.934)
            return feed*(1.-rack),rack*(1.-ease(free_at,.894,t)),max(leave,release,home)
        if clip == 'Fire' and self.id == 1:
            age = t*self.duration[clip]
            tab = window(age,.033,.123,.322,.402)
            spread = max(window(age,.002,.034,.061,.122),window(age,.32,.36,.392,.43))
            return 0.,tab,spread
        if clip == 'Draw':
            return 0.,0.,1.-ease(.387,.857,t)
        if clip == 'Cast':
            return 0.,0.,ease(.02,.417,t)
        return 0.,0.,0.

    def foregrip(self,row,clip,t):
        base = self.rear if self.id==13 else self.front
        if self.hinge:
            base = frame(row,'Bolt') @ base
        elif self.id==14:
            base = frame(row,'Palm') @ base
        if self.tool:
            roll = {12:29.,13:-12.,14:21.,15:23.}[self.id]
            if clip=='Inspect' and self.id!=13:
                roll += (69.-roll)*window(t,.065,.264,.37,.538)
            local = (-1.05 if self.id==13 else 0.,.15,-.26 if self.id==15 else -.06)
            return aligned(base,L,local,turn(X,roll))
        if self.pistol:
            return aligned(base,L,(-.31,2.43,-1.12),turn(Y,22.))
        return aligned(base,L,STOCK[self.id][0])

    def withdrawn(self,t):
        start,free = (.228,.289) if self.id in (1,5) else (.172,.272)
        return ease(start,free,t)*(1.-ease(.514,.59,t))

    def cradle(self,t):
        # Start to wrap as soon as the rims clear the cylinder's rear face.
        return ease(.05,.90,self.withdrawn(t))

    def loader(self,t,row):
        # The exposed ends of the shells are far too shallow for a full
        # fist. Put the pads on their rims, then close around the sides
        # only once the withdrawn portion can clear the fingers.
        if self.id==5:
            # Grip the rear faces, then cup the six cold cores as a unit.
            # Keep this grip fixed in carrier space through both belt arcs.
            curl = self.cradle(t)
            at = Vector((40.88,14.82,-14.10)).lerp(Vector((41.75,16.21,-14.60)),curl)
            at += Vector((-.39,.14,0.))*4.*curl*(1.-curl)
            base = pivot(L,turn(Y,90.+2.*curl),at)
        elif not self.box:
            x,y,z,a,b,c = {
                6:(35.65,12.15,-13.14,56.,84.,54.5),
                7:(35.24,12.03,-13.04,60.,84.,60.6),
                8:(35.46,11.98,-12.41,79.,77.,76.4),
            }[self.id]
            cap = turn(Z,c) @ turn(Y,b) @ turn(X,a)
            palm = {6:(37.41,16.78,-13.7),
                    7:(37.14,16.24,-13.62),8:(37.24,16.48,-13.69)}[self.id]
            curl = ease(.32,.92,self.withdrawn(t))
            at = Vector((x,y,z)).lerp(Vector(palm),curl)
            at.x -= (1.6 if self.id==6 else .99)*4.*curl*(1.-curl)
            q = cap.slerp(turn(Y,90.),curl)
            base = pivot(L,q,at)
        elif self.id==11:
            # Carry the drum underneath, follow its lower rim through
            # the full exchange and let the thumb ride the outer face.
            base = aligned(self.feed,L,(-5.32,4.45,0.),turn(Y,90.))
        elif self.pistol:
            drop = 1.-ease(.02,.45,self.withdrawn(t))
            base = aligned(self.feed,L,(-.86-3.14*drop,-.11,-.35),turn(Y,5.*drop))
        else:
            base = aligned(self.feed,L,(0.,0.,-1.17))
        return frame(row,'Pack') @ base

    def support(self,clip,t,row,feed,tab,release):
        front = self.foregrip(row,clip,t)
        down = front.to_quaternion() @ Vector((0.,0.,-7.2))
        if self.pistol:
            down = Vector((.5,-.4,-7.4))
        if clip in ('Draw','Cast') or (clip=='Inspect' and self.id==13):
            withdraw = free_hand(clip,t)
            arc = ease(.12,.88,withdraw)
            lead = ease(.25,1.,withdraw)
            open_hand = turn(Z,-14.*lead) @ turn(X,-11.*lead)
            offset = down*arc+Vector((-8.2,-12.7,-10.1))*lead
            if self.id==11:
                offset.x += 10.*window(withdraw,.23,.54,.63,.98)
            if self.id==13:
                # Draw the open fingers flat between the grip and the
                # knuckle bow, then let the hand fall outside the guard.
                off = ease(.14,.65,withdraw)
                flat = ease(.085,.312,withdraw)
                offset = front.to_quaternion() @ Vector((.86*flat,-12.*off,-.82*flat))
                offset += Vector((-6.,-3.,-13.))*ease(.55,1.,withdraw)
            free = pivot(L,open_hand @ front.to_quaternion(),front @ L+offset)
            if clip=='Inspect':
                # Let the blade turn in the leading hand. The empty glove
                # drops out of the sight line and meets the returning hilt.
                weight = window(t,.068,.189,.756,.892)
                rest = frame(row,'Grip').inverted() @ pivot(L,turn(X,17.) @ turn(Z,-19.),Vector((31.,-19.,-40.)))
                # As the guard turns up, lower the loose hand in camera
                # space. A straight slide off the turning hilt sweeps the
                # sleeve across the player's eyes before the regrip.
                away = window(t,.043,.074,.897,.94)
                shift = frame(row,'Grip').to_quaternion().inverted() @ Vector((0.,-5.,-12.7))
                return pivot(L,free.to_quaternion().slerp(rest.to_quaternion(),weight),
                             (free @ L+shift*away).lerp(rest @ L,weight))
            return free
        if not feed and not tab and not release:
            return front
        load = self.loader(t,row) if feed else front
        catch = front
        if tab:
            ref = self.source['Reload'][174]
            local = frame(ref,'Bolt').inverted() @ frame(ref,'Palm') @ self.front
            pad,(a,b,c),_,_ = self.latch
            pinch = turn(Z,c) @ turn(Y,b) @ turn(X,a)
            centre = local.translation+Vector(pad)
            if self.id==9:
                # Slide the index knuckle behind the Stitcher's raised
                # brass boss as the pinch catches the moving tab.
                centre.x -= .66*window(t,.64,.684,.703,.734)
            catch = frame(row,'Bolt') @ pivot(L,pinch,centre)
        # Travel outside the silhouette. Drop clear of the wood before
        # turning the palm; touch a magazine with the heel first.
        if self.hinge:
            gap = Vector((-3.8,-8.4,3.2))
        elif self.id==5:
            gap = Vector((-4.,-7.,-1.3))
        elif self.pistol or self.id==11:
            gap = Vector((0.,-.3,-7.1))
        else:
            gap = Vector((6.7,0.,-3.1))
        outside = Vector((0.,-5.3,-1.25))
        if feed and tab:
            a,b,w = load,catch,tab
            clearance = gap.lerp(outside,w)
            route = Vector((.2,-10.6,-1.2))
        elif feed:
            a,b,w = front,load,feed
            clearance = down.lerp(gap,w)
            route = Vector((1.,-11.,.7 if self.hinge else -3.))
        else:
            a,b,w = front,catch,tab
            clearance = down.lerp(outside,w)
            route = Vector((1.,-9.,-.7))
        arc = 4.*w*(1.-w)
        if feed and not tab and self.box and not self.pistol and self.id!=11:
            arc *= 2.*(1.-w)
        pos = (a @ L).lerp(b @ L,w)+clearance*release+route*arc
        return pivot(L,a.to_quaternion().slerp(b.to_quaternion(),w),pos)

    def firing_hand(self, m, clip, t, pulse):
        fingers = DIGITS['r']
        if self.tool:
            relax = window(t, .21,.37,.51,.77) if clip=='Inspect' else 0.
            flex = 1.17*pulse-.87*relax
            bend, opposition, pads = HAFT[self.id]
            index = [turn(Z,v-.45*flex) for v in bend]
            thumb = [turn(Z,a) @ turn(X,b) for a,b in opposition]
        else:
            safe = 0.
            if clip=='Reload': safe=window(t,.003,.084,.88,.979)
            if clip=='Inspect': safe=window(t,.01,.16,.83,.98)
            if clip=='Sprint': safe=1.
            if clip=='Draw': safe=1.-ease(.53,.96,t)
            if clip=='Cast': safe=ease(.01,.23,t)
            # A stepped path takes the pad off the shoe, clears the outside
            # of the guard, then lays the finger beside the receiver.
            if self.hinge:
                ready = (-17.2, 35., -88., -38.2, 1.)
            elif self.id==5:
                ready = (-14.8, 32.1, -80.4, -39.5, -5.4)
            elif self.pistol:
                ready = (-22.75, 32.1, -75.4, -39.5, -9.52)
            else:
                ready = (-16.8, 32.8, -85.5, -39.5, -10.)
            a,b,c,d,e = Motion.spline(((0.,*ready), (.30,-13.,57.,-72.,-46.,-7.),
                                       (.57,-9.,58.,-42.,-45.,-6.),
                                       (.74,-14.,46.,-18.,-36.,-4.),
                                       (1.,-15.,25.,-3.,27.,-.5)),safe)
            index = [turn(Y,a) @ turn(Z,b+.87*pulse) @ turn(X,e),
                     turn(Z,c-2.35*pulse), turn(Z,d-1.73*pulse)]
            thumb = [turn(X,tilt) @ turn(Z,a) for a,tilt in zip(
                (-62.,50.,7.),(52.,-9.,12.))]
            if self.id==5 and clip=='Reload':
                # Fold up against the frame instead of forcing the other
                # glove to roll off the cartridges to dodge this thumb.
                u = drum_open(t)
                thumb = [turn(X,52.-23.*u) @ turn(Y,-9.5*u) @ turn(Z,-62.-13.*u),
                         turn(X,-9.-4.*u) @ turn(Y,-24.*u) @ turn(Z,50.-3.5*u),
                         turn(X,12.+4.*u) @ turn(Y,-6.*u) @ turn(Z,7.+25.*u)]
            flex = .28*pulse
        chain(m,'r','index',fingers['index'],index)
        chain(m,'r','thumb',fingers['thumb'],thumb)
        for i,d in enumerate(FINGERS[1:]):
            if self.tool:
                angles = (2.,-3.,.6)
                offset = pads[i]
            else:
                angles = ((15.,-13.7,18.7),(14.9,-8.2,11.6),(11.2,-10.5,13.8))[i]
                offset = 0.
            squeeze = flex*(.55 if i==2 else .86)
            chain(m,'r',d,fingers[d],[turn(Z,a+offset-squeeze) for a in angles])

    def guide(self,m,clip,t,feed,tab,release,pulse):
        fingers = DIGITS['l']
        cradle = self.cradle(t) if self.id==5 and feed else 0.
        arc = 4.*cradle*(1.-cradle)
        for i,d in enumerate(FINGERS):
            tight = self.tool and self.id!=15
            setpoint = (2.5, 4.2, 2.2) if tight else (0.,0.,0.)
            flick = ((-13.,-28.,-17.),(-10.,-24.,-14.),(-9.,-23.,-13.),(-8.,-21.,-9.))[i]
            if clip=='Inspect':
                release = .12*window(t,.227+.013*i,.29+.017*i,.355+.013*i,.51+.014*i)
            if self.id==13 and clip in ('Draw','Cast','Inspect'):
                flick = (-6.4 if i==3 else -10.,-51.,-18.)
                release = ease(.002,.243,free_hand(clip,t))
            latch = self.latch[2] if self.latch else (0.,0.,0.)
            curl = [a+o*release+c*tab*(1.-release)+f*feed+p*pulse
                    for a,o,c,f,p in zip(setpoint,flick,latch,(-1.,1.,4.),(.4,.53,.4))]
            if self.id in STOCK:
                _, arch, tips, _ = STOCK[self.id]
                held = (1.-feed-tab)*(1.-release)
                curl[1] += arch*held
                curl[2] += tips[i]*held
            if self.id==5:
                # The index hooks around the lower rim. The other pads
                # keep the carrier level as it slides out of the breech.
                seat = (.45,0.,4.4,4.)[i]
                carry = (12.5,-2.25,4.,-4.)[i]
                bow = (-1.95,.05,-.53,0.)[i]
                curl[0] += feed*(seat+(carry-seat)*cradle+bow*arc)
                curl[1] += (0.,0.,6.,13.)[i]*feed
                curl[2] += (0.,0.,4.,10.)[i]*feed
            if self.id==11:
                for j,a in enumerate((-5.,-16.,-12.)):
                    curl[j]+=a*feed
            chain(m,'l',d,fingers[d],[turn(X,a) for a in curl])
        rest = 0. if self.tool or self.pistol else (1.-feed-tab)
        thumb = [turn(Z,a*release) @ turn(Y,b*feed+c*tab)
                 for a,b,c in zip((-14.,-9.,-3.), (2.,3.,5.), (6.,10.,7.))]
        flare = STOCK[self.id][3] if self.id in STOCK else 0.
        thumb[0]=turn(Z,flare*rest+(-23.*feed if self.id==11 else 0.)) @ thumb[0]
        if self.pistol:
            thumb[0]=turn(Z,10.*(1.-feed-tab)) @ thumb[0]
        if tab:
            contact = tab*(1.-release)
            u,v,w = self.latch[3]
            thumb[0] = turn(Z,u*contact) @ turn(X,w*contact) @ turn(Y,-2.*contact) @ thumb[0]
            thumb[1] = turn(Z,v*contact) @ turn(Y,-10.*contact) @ thumb[1]
            thumb[2] = turn(Z,9.*contact) @ turn(Y,-7.*contact) @ thumb[2]
        if feed and not self.box:
            closing = feed*ease(.32,.92,self.withdrawn(t))
            thumb[0]=turn(Z,{5:8.1,6:10.3,7:5.6,8:8.2}[self.id]*closing) @ thumb[0]
            if self.id==5:
                # Roll over the outer lip before pinching on the side.
                thumb[0] @= turn(X,feed*(-12.3*(1.-cradle)-1.7*arc))
                thumb[0] @= turn(Z,feed*(21.-24.2*cradle-3.45*arc))
        chain(m,'l','thumb',fingers['thumb'],thumb)

    def pose(self, clip, t, row):
        pulse = self.impulse(clip,t)
        feed, tab, release = self.reach(clip,t)
        prop = frame(row,'Grip')
        m = {'root': I, 'hand_r': self.primary(clip,t,pulse),
             'hand_l': self.support(clip,t,row,feed,tab,release)}
        for side in ('l','r'):
            m['forearm_'+side] = follow(side,m['hand_'+side],prop,clip,t,pulse,self.id if self.tool else 0)
        self.firing_hand(m,clip,t,pulse)
        self.guide(m,clip,t,feed,tab,release,pulse)
        return m

    def cues(self, clip):
        if clip == 'Reload':
            start = 55 if self.id in (1,5) else 41
            beats = {0: 'Release', start: 'Pull', 87: 'Exchange', 123: 'Align', 142: 'Seat'}
            if self.box:
                beats.update({164: 'Catch', 178: 'Rack', 197: 'Free', 222: 'Grip'})
            else:
                beats.update({168: 'Let go', 190: 'Grip', 202: 'Lock'})
            return beats
        if clip == 'Fire':
            if self.tool:
                return {0: 'Wind', 16: 'Contact', len(self.rows(clip))-1: 'Recover'}
            if self.id==1:
                return {0: 'Break', 15: 'Bolt', 28: 'Extract', 38: 'Release', 51: 'Settle'}
        if clip == 'Inspect':
            return {0: 'Raise', 48: 'Roll', 84: 'Regrip', 136: 'Return', 176: 'Settle'}
        return Motion.BEATS.get(clip, {})


def proxy(drawings):
    """Make an editor-only contact reference from the exported UE brushes."""
    prototypes = []
    for fn,settings in [
            (bpy.ops.mesh.primitive_cube_add, dict(size=1.)),
            (bpy.ops.mesh.primitive_cone_add, dict(vertices=16,radius1=.5,radius2=0.,depth=1.)),
            (bpy.ops.mesh.primitive_uv_sphere_add, dict(segments=14,ring_count=8,radius=.5)),
            (bpy.ops.mesh.primitive_cylinder_add, dict(vertices=16,radius=.5,depth=1.))]:
        fn(**settings)
        ob=bpy.context.object
        prototypes.append(([v.co.copy() for v in ob.data.vertices],
                           [tuple(p.vertices) for p in ob.data.polygons]))
        bpy.data.objects.remove(ob, do_unlink=True)
    result = {}
    for name in ('Body','Pack','Bolt','Loop'):
        src = drawings['fixed' if name=='Body' else name.lower()]
        if not src:
            continue
        mesh = bpy.data.meshes.new(name+' • grip study')
        verts, faces, colors, palette = [], [], [], {}
        for kind,x,y,z,l,w,h,rgb,yaw,pitch,roll,glow in src:
            q = turn(Z,yaw) @ turn(Y,-pitch) @ turn(X,-roll)
            m = Matrix.LocRotScale(Vector((x,y,z)),q,Vector((l,w,h)))
            pts, polys = prototypes[kind]
            offset = len(verts)
            verts.extend(m @ p for p in pts)
            faces.extend(tuple(i+offset for i in face) for face in polys)
            if rgb not in palette:
                mat = bpy.data.materials.get('%06X'%rgb)
                if not mat:
                    mat = bpy.data.materials.new('%06X'%rgb)
                    mat.diffuse_color = tuple((((rgb>>k)&255)/255.)**2.2 for k in (16,8,0))+(1.,)
                palette[rgb]=len(mesh.materials)
                mesh.materials.append(mat)
            colors.extend([palette[rgb]]*len(polys))
        mesh.from_pydata(verts,[],faces)
        mesh.polygons.foreach_set('material_index',colors)
        obj = bpy.data.objects.new(name,mesh)
        bpy.context.scene.collection.objects.link(obj)
        result[name]=[obj]
    return result


def write_clip(rig, action, count, dst):
    """Read evaluated action curves, so the exchange matches Blender playback."""
    scene = bpy.context.scene
    bones = list(rig.data.bones)
    poses = [rig.pose.bones[b.name] for b in bones]
    rig.animation_data.action = action
    if len(action.slots) == 1:
        rig.animation_data.action_slot = action.slots[0]
    tmp = dst.with_suffix('.tmp')
    with tmp.open('wb') as f:
        Export.header(f,bones)
        f.write(struct.pack('<I',count))
        for i in range(count):
            scene.frame_set(i)
            for pb in poses:
                local = pb.parent.matrix.inverted() @ pb.matrix if pb.parent else pb.matrix
                Export.matrix(f,local)
    tmp.replace(dst)


def build(review=12, name='Fire', study=False):
    """Bake every supported action. --review ID Clip builds only a local study."""
    samples = json.loads((OUT/'OtherReferences.json').read_text())
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = 'METRIC'
    scene.unit_settings.scale_length = .01
    rig = Arms.build()
    assert len(rig.data.bones)==35 and len(samples)==15
    meshes = [o for o in rig.children_recursive if o.type=='MESH']
    for ob in meshes:
        ob.hide_viewport=True
    focus = None
    count = frames = 0
    for idx in ([review] if study else range(1,16)):
        grip = Grip(idx, samples[str(idx)])
        title = 'W%02d'%idx
        for clip in ([name] if study else grip.clips):
            if clip not in grip.clips:
                raise ValueError(f'No {clip} action for weapon {idx}')
            rows = grip.rows(clip)
            if clip=='Sprint':
                rows=rows[:-1]+rows[:1]
            last = len(rows)-1
            poses = [grip.pose(clip,i/last,r) for i,r in enumerate(rows)]
            duration = grip.duration[clip]
            cues = grip.cues(clip)
            action = MotionScene.bake(rig,poses,clip,duration,cues,title=title)
            action['weapon'] = idx
            if not study:
                write_clip(rig, action, len(rows), OUT/(title+clip+'.lwpose'))
            if idx==review and clip==name:
                focus = (grip.source, action, rows, duration, cues)
            count += 1
            frames += len(rows)
        print('FOUNDRY',title,count,'actions,',frames,'frames',flush=True)
    for ob in meshes:
        ob.hide_viewport=False
    if not study:
        assert count==116
    drawings, action, rows, duration, cues = focus
    MotionScene.setup(rig,proxy(drawings),action,name,rows,duration,cues,frame,None)
    bpy.context.preferences.filepaths.save_version = 0
    filename = 'Study_W%02d_%s.blend'%(review,name) if study else 'MercyOtherGrips.blend'
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT/filename),compress=True)


if __name__=='__main__':
    if '--review' in sys.argv:
        key = sys.argv.index('--review')
        build(int(sys.argv[key+1]), sys.argv[key+2], True)
    else:
        build()
