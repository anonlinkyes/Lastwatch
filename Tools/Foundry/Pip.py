"""Pip the fox. Rest landmarks follow the companion contacts in PipMotion.h."""
from math import sqrt, cos, sin, tau, radians

from mathutils import Vector as V, Matrix

if __package__:
    from .Foes import make_armature
    from .FoesSculpt import Sculpt,X,Y,Z,blend,plane,signed,smooth
else:
    from Foes import make_armature
    from FoesSculpt import Sculpt,X,Y,Z,blend,plane,signed,smooth


NAMES=('Pip',)
UPPER=('FrontLeft','FrontRight','RearLeft','RearRight')
SHIN=('ShinFL','ShinFR','ShinRL','ShinRR')
HOCK=('HockLeft','HockRight')
PAW=('PawFL','PawFR','PawRL','PawRR')
PARENT={'root':None,'Body':'root','Neck':'Body','Head':'Neck','Eyes':'Head',
        'LeftEar':'Head','RightEar':'Head','Tail':'Body','Tip':'Tail',
        'Bell':'Neck','Satchel':'Body',
        **{b:'Body' for b in UPPER},**dict(zip(SHIN,UPPER)),
        **dict(zip(HOCK,SHIN[2:])),**dict(zip(PAW,SHIN[:2]+HOCK)),
        'Muzzle':'Head','Jaw':'Head','Pupil':'Eyes','ChestTuft':'Neck'}


def limb(kind,i):
    """Return hip, knee, hock, ankle and sole. Front legs have no separate hock."""
    if kind!=0 or i not in range(4):
        raise ValueError('Invalid companion or limb')
    s=1 if i%2 else -1
    fore=i<2
    hip=V((18. if fore else -18.,8.1*s,34.))
    paw=V((18.5 if fore else -23.4,8.1*s,0.))
    ankle=paw+V((0,0,3.7))
    hock=ankle if fore else ankle+V((-4.7,0,7.8))
    axis=hock-hip
    reach=15.9 if fore else 14.2
    bend=sqrt(max(.16,reach*reach-.25*axis.length_squared))
    pole=V((-axis.z,0.,axis.x)).normalized()
    knee=(hip+hock)*.5+pole*(-bend if fore else bend)
    return hip,knee,hock,ankle,paw


def sole(kind,i):
    """Centre, full pad extents, contact thickness and yaw at each paw."""
    return [(-.45,0.,6.32,6.08,1.52,0.)]+[
        (4.74-.45*digit*digit,2.03*digit,4.94,2.67,1.13,5.*digit)
        for digit in (-1,0,1)]


def landmarks(kind=0):
    points={'root':(0,0,0),'Body':(0,0,34),'Neck':(17,0,37),
            'Head':(22,0,51),'Eyes':(39,0,61.3),
            'LeftEar':(26,-10,66),'RightEar':(26,10,66),
            'Tail':(-23,0,39),'Tip':(-47,-8,27),
            'Bell':(37,0,40),'Satchel':(-3,-11,41),
            'Muzzle':(39,0,54),'Jaw':(35,0,51),'Pupil':(41,0,61.3),
            'ChestTuft':(25.6,0,40)}
    for i in range(4):
        hip,knee,hock,ankle,paw=limb(kind,i)
        points[UPPER[i]],points[SHIN[i]],points[PAW[i]]=hip,knee,paw
        if i>=2:
            points[HOCK[i-2]]=hock
    return {name:V(points[name]) for name in PARENT}


def ends(kind=0):
    p=landmarks(kind)
    points={'root':(0,1,0),'Body':p['Neck'],'Neck':p['Head'],
            'Head':p['Muzzle'],'Eyes':p['Pupil'],
            'LeftEar':(26,-15,83),'RightEar':(26,15,83),
            'Tail':p['Tip'],'Tip':(-82,-36,44),
            'Bell':(37.6,0,32.6),'Satchel':(-4,-14,30),
            'Muzzle':(51,0,53),'Jaw':(49,0,48),'Pupil':(45,0,61.3),
            'ChestTuft':(30.6,0,23.8)}
    for i in range(4):
        hip,knee,hock,ankle,paw=limb(kind,i)
        points[UPPER[i]],points[SHIN[i]]=knee,hock
        points[PAW[i]]=paw+V((6.5,0,1.))
        if i>=2:
            points[HOCK[i-2]]=ankle
    return {name:V(points[name]) for name in PARENT}


def build_armature(kind=0):
    return make_armature(NAMES[kind],PARENT,landmarks(kind),ends(kind))


# The pale stocking, russet saddle, black stockings and green collar make
# Pip identifiable even before the player earns the companion's bell.
RUSSET,COPPER,HONEY='D74518','F77321','FFA548'
SABLE,COAL,CHESTNUT='542D30','231C28','953322'
IVORY,BUFF,AMBER='FFEDD1','E9B27F','F4B349'
TEAL,BRASS,GLINT='136163','B6742C','6EE6CF'
JET,SUN,TONGUE='231C29','F4B34A','BD635D'
BODY,NECK,HEAD='Body','Neck','Head'


def lock(a,bone,dye,start,end,depth,width,normal=Z,lift=.11,n=7):
    """A curved cluster of guard hair, thick at its root, tapered at the tip."""
    p,q=V(start),V(end)
    out=plane(q-p,normal)[0]
    bow=out*lift*(q-p).length
    a.path(bone,dye,[p,p.lerp(q,.27)+bow*.73,p.lerp(q,.59)+bow,p.lerp(q,.86)+bow*.53,q],
           [(depth*.31,width*.32),(depth*.49,width*.53),(depth*.43,width*.449),
            (depth*.183,width*.21),(depth*.021,width*.026)],n,normal,.923)


def trunk(a):
    form=[(-29.1,34.7,3.1,4.),(-26.1,34.2,8.4,9.3),(-20.,34.4,11.26,11.42),
          (-12.,34.1,10.1,10.67),(-4.2,34.8,10.94,10.8),(5.,34.9,11.61,12.09),
          (13.4,35.2,12.92,13.83),(20.6,35.6,12.19,13.61),
          (25.,36.7,9.53,11.11),(28.7,37.8,4.2,6.67)]
    rows=[]
    for i,(x,z,ry,rz) in enumerate(form):
        row=[]
        for j in range(16):
            angle=tau*j/16
            row.append(V((x,ry*cos(angle),z+rz*sin(angle)+.26*sin(angle*4.+i*.53))))
        rows.append(row)
    weights=[BODY]*6+[blend(BODY,NECK,t) for t in (.07,.16,.24,.37)]
    def dye(j):
        c=sin(tau*(j+.5)/16)
        return BUFF if c<-.81 else CHESTNUT if c<-.59 else RUSSET if c<.05 else COPPER
    a.loft(weights,dye,rows)
    a.path([BODY,blend(BODY,NECK,.38),NECK,NECK,blend(NECK,HEAD,.24)],
           COPPER,[(14.,0.,30.),(16.,0.,39.),(21.5,0.,46.1),(25.,0.,53.2),(27.,0.,60.)],
           [(10.,10.),(13.,12.6),(12.3,11.6),(11.1,11.8),(9.,9.3)],13)
    a.path(NECK,IVORY,[(26.2,0.,49.8),(29.71,0.,41.),(29.,0.,32.6),(26.81,0.,25.)],
           [(6.2,9.4),(6.4,9.3),(4.78,7.29),(1.09,2.74)],11)
    lock(a,'ChestTuft',IVORY,(25.9,0.,42.5),(30.6,0.,23.8),12.2,13.1,X,.107,9)
    for s in (-1,1):
        out=V((0,s,.47))
        for p,q,d,w,color in [
            ((10.4,7.2,38.7),(-8.4,11.9,37.1),5.9,7.1,COPPER),
            ((6.7,7.8,35.6),(-9.9,11.2,31.2),4.2,6.2,RUSSET),
            ((12.9,5.1,43.6),(-4.9,9.7,41.6),3.8,4.8,COPPER),
            ((-11.9,6.4,40.5),(-26.2,10.9,36.2),5.6,7.3,COPPER),
            ((-9.4,7.76,37.62),(-25.74,12.38,30.08),4.16,5.9,RUSSET),
            ((4.43,7.,29.21),(-12.51,8.7,25.94),3.68,5.6,BUFF)]:
            lock(a,BODY,color,(p[0],p[1]*s,p[2]),(q[0],q[1]*s,q[2]),d,w,out,.06)
        for p,q,d,w,color in [
            ((20.3,6.4,46.8),(6.2,13.3,38.6),9.5,11.1,RUSSET),
            ((20.7,7.8,45.8),(9.7,13.2,41.1),4.7,4.7,COPPER),
            ((21.4,6.5,43.1),(14.8,14.3,33.4),7.5,9.3,BUFF),
            ((25.8,5.4,41.6),(17.4,13.9,31.5),9.,10.8,IVORY),
            ((24.8,7.8,41.8),(22.,13.8,30.6),6.8,7.4,BUFF)]:
            lock(a,NECK,color,(p[0],p[1]*s,p[2]),(q[0],q[1]*s,q[2]),d,w,out,.071)
        lock(a,'ChestTuft',IVORY,(27.7,4.7*s,40.3),(23.3,10.5*s,26.6),7.1,8.2,out)
        lock(a,'ChestTuft',BUFF,(29.6,4.2*s,37.8),(28.9,7.3*s,28.8),5.7,5.2,out)
        lock(a,'ChestTuft',IVORY,(31.4,1.9*s,35.8),(31.9,4.9*s,24.6),3.1,3.9,X,.04)


def brush(a):
    # One continuous volume across the bend. Extra locks sweep along
    # the fur, with an irregular change of colour across the white tip.
    path=[(-20.7,.9,38.4),(-24.,0.,38.43),(-31.7,-1.6,34.6),(-40.1,-5.,30.3),
          (-47.,-8.,27.),(-53.1,-11.7,26.74),(-59.9,-16.7,27.34),
          (-66.2,-22.46,29.7),(-72.1,-27.97,34.42),(-77.71,-32.41,39.17),
          (-82.,-36.,44.)]
    radius=[(5.2,5.3),(6.67,7.16),(8.1,7.41),(8.37,8.37),(8.58,8.56),
            (8.74,9.14),(9.1,9.55),(8.77,8.16),(7.03,6.99),(3.77,4.17),(.81,.91)]
    ws=[blend('Tail','Tip',t) for t in (0.,0.,0.,.13,.47,.79,.92,1.,1.,1.,1.)]
    a.path(ws,[CHESTNUT,CHESTNUT,RUSSET,RUSSET,COPPER,COPPER,COPPER,
               BUFF,IVORY,IVORY,IVORY],path,radius,12,Z)
    for root,tip,depth,width,color,axis in [
        ((-24.6,-.71,40.8),(-45.1,-10.9,35.4),7.3,8.1,COPPER,Z),
        ((-29.4,-4.16,32.9),(-48.8,-15.1,27.9),7.8,8.64,CHESTNUT,-Y),
        ((-29.6,.54,38.6),(-48.7,1.9,31.4),6.7,8.6,HONEY,Y),
        ((-31.8,-1.07,31.),(-46.69,-6.4,20.98),5.2,7.3,CHESTNUT,-Z)]:
        lock(a,'Tail',color,root,tip,depth,width,axis,.043)
    for root,tip,depth,width,color,axis in [
        ((-47.3,-11.8,30.5),(-65.1,-29.5,31.),10.2,9.3,RUSSET,-Y),
        ((-50.7,-13.4,22.1),(-68.4,-27.1,24.),6.9,10.5,BUFF,-Z),
        ((-48.8,-7.4,31.4),(-70.3,-22.6,36.7),9.9,10.8,HONEY,Z),
        ((-55.9,-14.5,25.4),(-64.6,-32.4,26.8),7.7,8.6,COPPER,-Y),
        ((-50.,-7.5,25.4),(-71.9,-13.2,26.6),5.2,12.2,RUSSET,Y),
        ((-67.6,-21.1,33.2),(-78.4,-35.,44.5),8.2,9.6,IVORY,Z),
        ((-65.4,-24.9,27.6),(-80.1,-35.7,35.3),9.1,10.2,BUFF,-Y),
        ((-68.1,-22.6,30.2),(-82.2,-28.4,37.3),6.4,8.5,IVORY,Y)]:
        lock(a,'Tip',color,root,tip,depth,width,axis,.058)


def legs(a,kind):
    for i in range(4):
        s=1 if i%2 else -1
        hip,knee,hock,ankle,paw=limb(kind,i)
        upper,lower,foot=UPPER[i],SHIN[i],PAW[i]
        out=Y*s
        # Skin the wrist to the foot, with a pale flash on the leading leg.
        coat=IVORY if not i else COAL
        toe=BUFF if not i else SABLE
        hind=i>=2
        if not hind:
            a.path([blend(BODY,upper,.46),upper,upper,upper,blend(upper,lower,.43)],
                   [COPPER,COPPER,RUSSET,CHESTNUT,SABLE],
                   [hip.lerp(knee,t)+X*x for t,x in [(-.44,.2),(-.06,.4),(.34,1.),(.7,.5),(1.,0.)]],
                   [(4.08,4.21),(6.64,5.11),(6.34,5.36),(4.92,4.66),(4.21,4.05)],10,X)
            lock(a,upper,RUSSET,hip+out*1.8,knee+out*4.-X*1.73+Z*2.66,5.6,6.6,out)
            a.path([blend(upper,lower,.41),lower,lower,lower,lower,blend(lower,foot,.44)],
                   [SABLE,SABLE,SABLE,COAL,coat,coat],
                   [knee.lerp(ankle,t) for t in (-.07,.16,.4,.61,.73,1.)],
                   [(3.87,3.93),(4.04,3.6),(3.42,3.28),(3.06,3.17),
                    (3.16,3.17),(3.42,3.16)],9,X)
            lock(a,lower,SABLE,knee+out*1.5,knee.lerp(ankle,.69)-X*2.1+out*2.13,
                 3.2,3.44,out,.04)
            if not i:
                lock(a,lower,IVORY,ankle+X*1.21+Z*1.03,knee.lerp(ankle,.49)-Y*2.1+X*1.46,
                     3.26,3.13,X,.052)
        else:
            rear=HOCK[i-2]
            a.path([blend(BODY,upper,.43),upper,upper,upper,blend(upper,lower,.37)],
                   [RUSSET,RUSSET,COPPER,COPPER,CHESTNUT],
                   [hip.lerp(knee,t)-X*x for t,x in [(-.43,1.4),(-.07,1.6),(.38,1.9),
                                                     (.67,.51),(1.,0.)]],
                   [(6.44,4.67),(9.61,6.87),(8.31,6.29),(6.97,5.82),(5.5,4.77)],11,X)
            lock(a,upper,COPPER,hip+out*3.41,hip.lerp(knee,.67)-X*5.34+out*6.3,
                 6.71,8.41,out,.027)
            lock(a,upper,CHESTNUT,hip-X*4.46,hip.lerp(knee,.91)-X*6.1+out*2.7,
                 5.47,5.28,-X,.021)
            a.path([blend(upper,lower,.55),lower,lower,blend(lower,rear,.39)],
                   [CHESTNUT,CHESTNUT,SABLE,SABLE],
                   [knee.lerp(hock,t) for t in (0.,.26,.7,1.)],
                   [4.71,5.01,4.18,3.81],9,Y)
            a.path([blend(lower,rear,.73),rear,rear,blend(rear,foot,.48)],COAL,
                   [hock.lerp(ankle,t) for t in (-.11,.24,.7,1.)],
                   [3.42,3.57,3.01,3.23],8,Y)
        # The contact ellipse is the actual pad. Toe tips ride above it.
        for j,(x,y,w,d,h,yaw) in enumerate(sole(kind,i)):
            p=paw+V((x,y,h*.5))
            guide=Matrix.Rotation(radians(yaw),3,'Z') @ X
            a.disk(foot,SABLE if not i else JET,p,Z,(w*.5,d*.5),h,10,guide)
            if j:
                a.ball(foot,toe,p+Z*1.64,(2.31,1.43,1.55),8,4,
                       Matrix.Rotation(radians(yaw),3,'Z'))
                lock(a,foot,SABLE if not i else CHESTNUT,p+X*.98+Z*1.77,
                     p+X*2.62+Z*.49,.81,.88,Z,.073,5)
        a.bands(foot,coat,[(1.14,.44,3.79,3.23),(2.88,1.26,4.86,3.68),
                           (4.47,.86,4.12,3.52),(6.1,-.1,2.89,2.71)],10,.868,
                lambda row,t,p:p+paw)


def ear(a,s):
    joint='LeftEar' if s<0 else 'RightEar'
    # The two walls of the pinna include a cupped front surface and a fine
    # black margin. Preserve volume when the tip turns towards a sound.
    form=[(63.3,26.4,9.1,4.49,5.96),(67.,26.6,10.37,5.21,7.66),
          (71.4,26.09,11.46,4.54,7.46),(75.6,25.91,12.66,3.92,6.),
          (79.5,25.61,13.98,2.73,4.17),(82.7,25.31,15.02,1.11,1.86),
          (83.91,25.33,15.59,.32,.36)]
    rows=[]
    for i,(z,x,y,r,w) in enumerate(form):
        row=[]
        for j in range(14):
            phi=tau*j/14
            u=cos(phi)
            cup=.46*u**3 if u>0 and 0<i<5 else 0.
            row.append(V((x+r*(u-cup)-s*sin(phi)*w*.24,y*s+w*sin(phi),z)))
        rows.append(row)
    a.loft([blend(HEAD,joint,.27),blend(HEAD,joint,.83)]+[joint]*5,
           [COPPER,RUSSET,CHESTNUT,COAL,COAL,COAL,COAL],rows)
    a.path(joint,SABLE,[(29.56,10.2*s,66.2),(28.88,11.67*s,70.78),
                        (28.23,12.9*s,75.52),(27.26,14.81*s,79.47)],
           [(1.36,4.62),(1.38,5.63),(1.16,3.53),(.21,.58)],9,X)
    for i in (-1,1):
        p=V((30.1-1.21*i,(10.61+5.36*i)*s,67.31))
        m=V((30.24-.92*i,(11.44+5.21*i)*s,71.62))
        q=V((26.81-.38*i,(14.68+1.8*i)*s,79.72))
        a.path(joint,CHESTNUT,[p,m,q],[1.35,1.18,.18],7,X)
        lock(a,joint,BUFF,p,m.lerp(q,.49)-Y*i*s*2.08,2.02,2.91,X,.087)
        lock(a,joint,IVORY,p+X*.73,m-Y*i*s*3.06+Z*.57,1.32,1.82,X,.082)
    lock(a,joint,IVORY,(29.96,10.14*s,65.33),(31.27,11.37*s,72.71),2.11,3.87,X,.09)
    lock(a,joint,BUFF,(29.71,9.12*s,66.67),(30.34,8.71*s,71.86),1.79,2.32,X)


def eye(a,s,brow):
    # A fixed lash remains on the face when the blink channels move all
    # exposed eye surfaces back into the socket. Iris glints track the pupil.
    center=V((42.87,7.73*s,61.41))
    turn=Matrix.Rotation(.473*s,3,'Z') @ Matrix.Rotation(.21*s,3,'X')
    def at(x,y,z):
        return center+turn @ V((x,y*s,z))
    a.ball('Eyes',JET,center,(1.74,3.62,2.13),14,7,turn,.851)
    a.ball('Pupil',SUN,at(1.32,-.09,-.019),(.84,2.25,1.93),12,6,turn)
    a.ball('Pupil',JET,at(1.81,-.39,.05),(.55,1.24,1.54),12,6,turn)
    a.ball('Pupil',IVORY,at(2.18,-.53*s-.26,.82),(.29,.38,.39),7,4)
    a.ball('Pupil',BUFF,at(2.17,.54*s-.23,-.78),(.16,.16,.21),6,3)
    # Lower lid folds towards a dark, tapered tear line.
    lash=[brow(s*y,z,.13) for y,z in [
        (4.37,60.89),(5.61,60.49),(6.93,60.32),(8.41,60.32),
        (9.88,60.64),(10.91,61.03),(11.46,61.56)]]
    a.path(HEAD,JET,lash,[.07,.19,.276,.29,.26,.18,.054],6,X)
    a.path(HEAD,HONEY,[brow(s*y,z,.11) for y,z in [(4.86,59.84),(6.4,59.16),
           (8.8,59.23),(10.36,60.03),(11.84,61.65)]],[.15,.37,.49,.36,.09],7,X)
    lock(a,HEAD,HONEY,brow(s*4.62,63.,-.27),brow(s*11.96,64.76,-.2),2.51,2.16,Z,.134)
    lock(a,HEAD,IVORY,brow(s*5.21,63.,.06),brow(s*10.52,64.01,.14),1.14,1.23,Z,.103)
    lock(a,HEAD,BUFF,brow(s*8.61,59.01),brow(s*13.4,59.61),1.15,1.24,X,.039)
    lock(a,HEAD,CHESTNUT,brow(s*4.81,60.22,.08),brow(s*5.67,57.39,.12),.51,.61,X,.031)


def mask(a):
    # Horizontal sections broaden quickly behind the muzzle then taper into
    # swept cheeks, leaving real jaw depth below the white whisker pads.
    sections=[(47.61,33.5,6.5,6.7),(49.23,33.94,10.73,9.84),
              (52.2,34.31,13.28,12.57),(55.61,33.31,15.12,14.42),
              (58.41,31.31,14.81,15.71),(61.26,30.69,14.84,15.33),
              (63.51,30.46,14.04,14.63),(66.39,29.64,11.9,12.58),
              (68.46,28.56,8.63,8.94),(69.93,28.51,3.36,4.49)]
    face=a.bands(HEAD,COPPER,sections,28,.91)
    def surface(y,z,lift=0.):
        # Interpolate across the actual skin, including the changes in
        # profile from the bridge of the nose to the outside of each eye.
        for i in range(len(sections)-1):
            if sections[i+1][0]>=z:
                break
        def across(ids):
            points=[a.points[j] for j in ids[:8]]
            for p,q in zip(points,points[1:]):
                if q.y>=abs(y):
                    break
            return p.x+(q.x-p.x)*(abs(y)-p.y)/(q.y-p.y)
        x0,x1=across(face[i]),across(face[i+1])
        t=(z-sections[i][0])/(sections[i+1][0]-sections[i][0])
        return V((x0+(x1-x0)*t+lift,y,z))
    a.path(HEAD,COPPER,[(43.7,0.,61.1),(46.1,0.,57.96),(48.79,0.,55.43)],
           [(1.91,3.07),(2.41,3.96),(1.53,3.14)],11,X)
    lock(a,HEAD,HONEY,(44.21,0.,63.47),(49.06,0.,56.93),1.01,2.24,X,.083)
    for i in (-1,0,1):
        lock(a,HEAD,RUSSET if i<0 else COPPER,(32.6+.73*i,2.8*i,67.27),
             (18.8+.39*i,4.26*i,70.13+.48*i),4.39,5.36,Z,.119)
    # Pale chin wrapping up onto both cheeks.
    a.ball(HEAD,IVORY,(35.91,0.,49.12),(9.31,9.04,3.19),13,7)
    a.path('Jaw',JET,[(34.,0.,50.13),(41.1,0.,49.88),(48.71,0.,50.01)],
           [(1.24,6.03),(1.24,7.66),(.63,4.71)],10,Z)
    a.path('Jaw',IVORY,[(33.1,0.,48.74),(40.1,0.,47.75),(46.21,0.,48.31),(48.82,0.,49.48)],
           [(1.84,5.97),(2.49,7.07),(1.78,5.34),(.57,3.41)],11,Z)
    a.ball('Jaw',TONGUE,(45.83,0.,50.29),(3.94,3.36,.74),10,5)
    a.path('Jaw',SABLE,[(44.7,0.,51.),(47.79,0.,50.76),(49.26,0.,50.47)],[.12,.16,.07],5,Y)
    for s in (-1,1):
        eye(a,s,surface)
        ear(a,s)
        out=V((.58,s,.14))
        for p,q,d,w,c in [
            ((33.4,10.72,59.37),(18.3,19.2,56.3),10.1,8.71,RUSSET),
            ((35.1,10.6,57.2),(21.5,17.2,58.7),7.71,6.1,COPPER),
            ((34.4,9.4,51.8),(17.,17.1,48.7),8.5,8.9,BUFF),
            ((42.7,5.5,52.4),(21.,17.,50.8),11.61,10.83,IVORY),
            ((38.8,9.07,56.71),(22.6,19.6,54.8),7.9,7.2,IVORY),
            ((37.5,9.3,52.5),(22.7,18.2,46.9),8.9,8.5,IVORY),
            ((31.8,9.8,50.1),(22.2,12.6,44.2),7.1,5.9,BUFF),
            ((30.6,10.2,58.86),(18.5,16.9,60.81),4.9,5.81,CHESTNUT)]:
            lock(a,HEAD,c,(p[0],p[1]*s,p[2]),(q[0],q[1]*s,q[2]),d*.9,w*.96,out,.074)
        pad=V((45.27,3.91*s,52.26))
        turn=Matrix.Rotation(-.19*s,3,'Z') @ Matrix.Rotation(.1,3,'Y')
        a.ball('Muzzle',IVORY,pad,(6.46,4.53,3.56),12,6,turn)
        a.path('Muzzle',SABLE,[pad+V(o) for o in [(4.66,-1.19*s,-1.94),(1.26,1.21*s,-2.89),
               (-2.9,3.11*s,-2.26),(-7.,4.71*s,-1.11)]],[.37,.47,.24,.06],6,Y)
        for i in range(3):
            root=pad+V((3.41-1.53*i,(3.38 if not i else 4.1)*s,.96-.91*i))
            a.ball('Muzzle',SABLE,root,(.34,.39,.37),6,3)
            lock(a,'Muzzle',BUFF,root,root+V((-3.2-2.1*i,(8.7+2.2*i)*s,1.1-1.8*i)),
                 .23,.24,Z,.052,5)
    nose=V((51.34,0.,54.87))
    a.path('Muzzle',JET,[nose+Z*z for z in (-2.39,-.98,.38,1.43,1.79)],
           [(1.21,1.26),(2.51,2.7),(2.66,3.61),(1.96,3.06),(.84,2.06)],11,X,.726)
    a.ball('Muzzle',BUFF,nose+V((1.27,-.73,1.58)),(.53,.87,.23),8,4)
    for s in (-1,1):
        a.ball('Muzzle',SABLE,nose+V((2.19,1.77*s,-.12)),(.53,.87,.61),8,4,
               Matrix.Rotation(.44*s,3,'Z'))


def field_kit(a):
    axis=V((.407,0.,.914)).normalized()
    anchor=V((23.5,0.,46.4))
    a.disk(NECK,TEAL,anchor,axis,(14.22,14.31),5.86,17,X)
    for j in (-1,1):
        a.hoop(NECK,BRASS if j<0 else CHESTNUT,anchor+axis*j*2.29,axis,
               (14.1,14.19),.367,18,5,X)
    turn=Matrix.Rotation(.42,3,'Y') @ Matrix.Rotation(.78,3,'X')
    a.block(NECK,BRASS,(35.6,0.,41.),(2.2,5.1,5.1),turn)
    a.block(NECK,AMBER,(36.7,0.,40.5),(1.1,3.2,3.2),turn)
    a.ball(NECK,TEAL,(37.3,0.,40.3),(.45,.71,.71),8,4)
    # Two optional rewards on rigid bones. No surrounding fur uses these
    # weights, so the game can hide them independently before acquisition.
    bell='Bell'
    a.hoop(bell,BRASS,(37.2,0.,38.54),Y,1.37,.47,12,5)
    a.path(bell,[BRASS,AMBER,GLINT,BRASS,BRASS],
           [(37.6,0.,z) for z in (32.91,33.68,34.83,36.34,37.31)],
           [3.61,3.44,3.27,2.93,1.38],13)
    a.hoop(bell,AMBER,(37.6,0.,33.3),Z,3.64,.41,14)
    a.ball(bell,BRASS,(37.6,0.,32.83),(1.16,1.21,1.22),8,5)
    a.block(bell,IVORY,(40.78,0.,35.42),(.61,1.81,1.81),Matrix.Rotation(.71,3,'X'))
    kit='Satchel'
    roll=Matrix.Rotation(.081,3,'X') @ Matrix.Rotation(.09,3,'Y')
    a.block(kit,CHESTNUT,(-3.36,-12.37,35.18),(15.11,5.2,11.7),roll,.213)
    a.block(kit,TEAL,(-3.03,-14.61,37.41),(15.53,2.3,6.73),roll,.21)
    for x in (-8.1,2.1):
        a.path(kit,BRASS,[(x,-9.8,42.1),(x,-14.7,41.4),(x,-16.1,38.49),
                           (x,-16.2,33.97),(x,-15.48,31.68)],(1.02,.41),7,X,.63)
        a.disk(kit,AMBER,(x,-16.56,35.11),-Y,.74,.57,8,X)
    a.hoop(kit,BRASS,(-3.39,-16.03,37.61),-Y,1.53,.28,10,4)
    a.hoop(kit,BRASS,(-1.97,-16.04,37.61),-Y,1.53,.28,10,4)


def build(kind=0):
    """One continuously weighted companion, attached in the current scene."""
    rig=build_armature(kind)
    art=Sculpt()
    trunk(art)
    brush(art)
    legs(art,kind)
    mask(art)
    field_kit(art)
    art.attach(rig)
    return rig
