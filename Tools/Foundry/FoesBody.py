"""Physical detail for the visitors. All contacts in camera centimetres.

The runner is held together with stolen rail pins. The Drowned carries
the stopped clock from the lock. The Warden still bears his timber load.
"""
from math import sin,cos,sqrt,tau,pi,radians

from mathutils import Matrix,Vector as V

if __package__:
    from . import Foes as F
    from .FoesSculpt import X,Y,Z,blend,plane,profile,smooth
    from .FoesFaces import (thorn,pin,shell,INK,BONE,WORN,SOOT,HIDE,FLAX,RAG,FOLD,
                            STEEL,EDGE,IRON,RUST,BRONZE,BRASS,OXIDE,PINE,TAR,
                            SAIL,WAX,BOG,SLATE,ASH,EMBER,COAL)
else:
    import Foes as F
    from FoesSculpt import X,Y,Z,blend,plane,profile,smooth
    from FoesFaces import (thorn,pin,shell,INK,BONE,WORN,SOOT,HIDE,FLAX,RAG,FOLD,
                           STEEL,EDGE,IRON,RUST,BRONZE,BRASS,OXIDE,PINE,TAR,
                           SAIL,WAX,BOG,SLATE,ASH,EMBER,COAL)


PELVIS,TORSO,HEAD='Pelvis','Torso','Head'
HEM,DRAPE,TASSEL='Hem','Drape','Tassel'


def wrap(a,bone,p,q,t,radius,depth,dye,guide=X,n=9):
    """A band tied perpendicular to an existing segment."""
    axis=(q-p).normalized()
    a.disk(bone,dye,p.lerp(q,t),axis,radius,depth,n,guide)


def fold(a,bone,dye,p,q,width,thick,normal=X,kink=None):
    """A crooked, ripped length of cloth with a curled free end."""
    p,q=V(p),V(q)
    normal=V(normal).normalized()
    axis,across=plane(q-p,normal)
    roll=across*width*.128 if kink is None else V(kink)
    rows=[p,p.lerp(q,.24)+roll+axis*thick*.42,p.lerp(q,.69)+roll*.65-axis*thick*.19,
          p.lerp(q,.89)-roll*.23,q-roll*.71]
    a.path(bone,dye,rows,[(thick*.37,width*.49),(thick*.51,width*.53),
                          (thick*.46,width*.42),(thick*.42,width*.31),
                          (thick*.23,width*.081)],6,normal,.654)


def mantle(a,k):
    p,m,t,r=F.MANTLE[k]
    p,m,t=map(V,(p,m,t))
    out=V((-1,-.71 if k==0 else .73,0)).normalized()
    edge=out.cross(t-p).normalized()
    lo,hi=((FOLD,RAG),(TAR,SAIL),(SOOT,EMBER))[k]
    # Roots are tightly pinned down. Ragged ends stream independently of the torso.
    skin=[blend(TORSO,DRAPE,t) for t in (.16,.76,1.,1.,1.)]
    fold(a,skin,lo,p,m.lerp(t,.28),1.72*r,.59*r,out)
    fold(a,skin,hi,p+out*r*.12,m+out*r*.17+edge*r*.35,1.06*r,.37*r,out)
    fold(a,DRAPE,lo,p.lerp(m,.63),t,1.65*r,.54*r,out)
    for i in (-1,1):
        start=m+edge*r*.41*i+out*r*.15
        fold(a,DRAPE,hi,start,m.lerp(t,.53+i*.24)+edge*r*.49*i,
             r*(.51+.19*i),r*.38,out)
    a.path([TORSO,DRAPE,DRAPE],HIDE,[p+out*r*.25,p.lerp(m,.44)+out*r*.46,
           m+out*r*.24],.086*r,5,out)
    pin(a,TORSO,p+out*.18*r,out,r*.36)


def fingers(a,k,side,p):
    """Three hooked digits and one opposing spur share the clasp hinge."""
    s=-1 if side=='L' else 1
    hand,claw='Wrist'+side,'Claw'+side
    hard=(BONE,WORN,SLATE)[k]
    skin=(WORN,BOG,ASH)[k]
    knuckle=(1.86,3.41,5.78)[k]
    for i in (-1,0,1):
        root,joint,tip=(p+off for off in F.finger(k,i))
        base=root-X*knuckle*1.39+Z*knuckle*.54
        r=knuckle*(1-.147*i*i)
        a.path([hand,blend(hand,claw,.48),claw,claw,claw],skin,
               [base,root,root.lerp(joint,.62)+Z*r*.39,joint,joint.lerp(tip,.41)],
               [r,r*1.08,r*.79,r*1.08,r*.65],7,Y,.839)
        a.path(claw,[hard,hard,hard,(BONE,FLAX,BRONZE)[k]],
               [joint.lerp(tip,.13),joint.lerp(tip,.34)+X*r*.19,
                joint.lerp(tip,.74)+X*r*.34,tip],[r*.84,r*.86,r*.43,r*.08],7,Y,.686)
        if k==2:
            a.disk(claw,IRON,joint+X*r*.84,X,(r*.77,r*.58),r*.39,8)
    spur=p+V((-.7,-2.08*s,-.17))*knuckle
    bend=p+V((.57,-2.79*s,-1.95))*knuckle
    end=p+V((1.97,-1.76*s,-3.7))*knuckle
    a.path(hand,skin,[spur+Y*s*knuckle,spur,bend,bend.lerp(end,.31)],
           [knuckle,knuckle*1.19,knuckle*.82,knuckle*.61],7,X)
    thorn(a,hand,hard,bend,end,knuckle*.81,Y)


def foot(a,k,side):
    """Keep the sole ellipses and yaw used by the rolling-foot solver."""
    sign=-1 if side=='L' else 1
    boot=F.limb(k,side)[3]
    bone='Foot'+side
    origin=boot-Z*F.SOLE_HEIGHT[k]
    for i,(x,y,l,w,t,yaw) in enumerate(F.sole(k,side)):
        axis=Matrix.Rotation(radians(yaw),3,'Z') @ X
        p=origin+V((x,y,t*.5))
        a.disk(bone,(SOOT,INK,IRON)[k],p,Z,(l*.5,w*.5),t,14,axis)
        if k==2 and i:
            # Split hooves, each scuffed with a line of worn metal.
            row=[p+Z*t*.42,p+Z*t*.71,p+Z*t*1.51-axis*4.,p+Z*t*1.98-axis*7.]
            a.path(bone,[SLATE,BRONZE,SLATE,IRON],row,
                   [(l*.501,w*.492),(l*.494,w*.507),(l*.374,w*.425),
                    (l*.231,w*.345)],10,axis,.826)
    if k==0:
        a.path(bone,[HIDE,SOOT,HIDE,FOLD,SOOT],
               [origin+V((x,0,z)) for z,x in [(2.,-1),(4.3,-.76),(7.1,-.87),
                                                (11.4,-4.5),(14.5,-6.1)]],
               [(12.91,7.38),(13.21,7.92),(12.47,7.23),(8.2,6.16),(5.6,5.41)],
               10,X,.816)
        for i in (-1,0,1):
            a.path(bone,WORN,[origin+V((7,i*3.8,7.14)),origin+V((10.6,i*4.1,6.09)),
                               origin+V((13.54-.91*i*i,i*4.41,3.66))],
                   [1.86,1.58,1.03],6,Y)
        a.path(bone,FLAX,[origin+V((3.63,-5.3,6.8)),origin+V((2.37,0,9.99)),
                          origin+V((.24,6.4,7.51))],.87,6,Z)
    elif k==1:
        a.path(bone,[SOOT,FOLD,SOOT,HIDE,SOOT,TAR],
               [origin+V((x,0,z)) for z,x in [(4.,1.3),(8.1,1.15),(11.4,.8),
                                                (15.1,-1.45),(20.7,-5.47),(23.4,-7.12)]],
               [(22.3,15.42),(22.78,16.05),(21.7,15.83),(18.88,14.74),
                (13.97,13.2),(12.31,12.12)],12,X,.738)
        a.path(bone,BRONZE,[origin+V((x,sign*dy,z)) for x,dy,z in [
            (12,-13,8.2),(13,-10,14.8),(15,0,16.45),(13,11,14.12),(13,14,8)]],
               [(1.21,3.),(1.17,3.3),(1.28,4.),(1.17,3.4),(1.2,3.26)],6,Z,.709)
        pin(a,bone,origin+V((12,14.4*sign,10.1)),Y*sign,1.73)
    else:
        a.path(bone,[SLATE,ASH,ASH,IRON],
               [origin+V((x,0,z)) for z,x in [(6.,-11.79),(13.4,-11.09),
                                               (24.8,-8.42),(31.7,-7.17)]],
               [(15.28,16.),(16.96,18.48),(15.81,16.72),(13.51,14.21)],11,X,.73)


def runner_chest(a):
    # The vertebrae remain visible in the gaps between uneven split ribs.
    points=[(0,0,90),(-2,0,103),(-5,0,114),(-7,0,129),(-7,0,144),(4,0,153),(9,0,166)]
    a.path([PELVIS,blend(PELVIS,TORSO,.58),TORSO,TORSO,TORSO,TORSO,blend(TORSO,HEAD,.67)],
           WORN,points,[6.,4.2,4.04,4.37,5.8,5.1,6.28],9)
    for j in range(9):
        z=103.+j*5.8
        x=-6.5+max(0.,120.-z)*.28+max(0.,z-141.)*.73
        b=blend(PELVIS,TORSO,(z-95.)*.0667)
        a.path(b,BONE,[(x+2.,0,z),(x-2,0,z+.7),(x-7,0,z+1.13)],
               [(2.31,5.42),(2.84,4.88),(.65,2.12)],6,Z)
    a.path(TORSO,WORN,[(9.,0.,150),(16.,0.,142),(17.9,0.,134.),
                        (16.83,.25,124.),(11.,.72,111.)],
           [(3.3,4.2),(2.94,4.1),(2.49,3.11),(2.54,2.66),(1.25,.84)],8)
    for s in (-1,1):
        a.path(TORSO,WORN,[(-5,0,146),(-6,10*s,148),(-1,27*s,145),(-2,30*s,148)],
               [4.65,4.,5.9,4.9],8,Z)
        a.path(TORSO,BONE,[(14,0,143),(11,12*s,148),(6,19*s,150),(1,30*s,146)],
               [3.05,2.25,2.13,3.71],7,Z)
        a.path(TORSO,WORN,[(-6,4*s,137),(-9,12*s,143),(-7,25*s,146)],
               [(6.38,1.7),(9.8,2.8),(6.91,2.9)],7,Z)
        for j in range(6):
            radius=22.-.853*(j-1.71)**2
            z=145.6-5.89*j
            depth=18.-max(0.,j-2.)**1.49
            pts=[(-6,2*s,z+1.),(-7,.59*radius*s,z),(-1,s*radius,z-2.13),
                 (8,.96*radius*s,z-3.79),(depth,.62*radius*s,z-6.2),
                 (depth+.5,.33*radius*s,z-6.9),(depth-.19,1.46*s,z-6.7)]
            broken=(s==1 and j in (2,5)) or (s==-1 and j==4)
            count=5 if broken else 7
            radii=[(2.19,1.83),(2.13,1.63),(1.92,1.54),(1.75,1.34),
                   (1.83,1.36),(1.66,1.23),(1.55,1.34)][:count]
            if broken:
                radii[-1]=(.94,.66)
                last=V(pts[count-1])
                thorn(a,TORSO,BONE,last-X*.59,last+V((2.1,-3.*s,-3.28)),1.13,Z)
            a.path(TORSO,BONE if j!=3 else WORN,pts[:count],radii,7,Z,.897)
    # Warped harness wraps over the left scapula and around the sternum.
    a.path(TORSO,FOLD,[(-10,-16,136),(-8,-19,149),(1,-19,154),
                       (12,-17,151),(18,-16,141),(18,-9,128),(16,2,111)],
           [(3.2,1.78),(3.8,1.32),(3.54,1.83),(3.6,1.32),(3.2,1.27),
            (3.45,1.43),(2.12,1.62)],7,Y,.65)
    pin(a,TORSO,(16.21,-16.63,148.6),V((.89,-.42,.27)),2.63)
    fold(a,TORSO,RAG,(4,-19,154),(-25,-32,132),10.,4.,Z)
    fold(a,TORSO,FOLD,(-6,11,149),(-14,21,121),9.,4.,-X)
    # Broken ribs are held to the brace by an uneven length of wire.
    for j in (0,1,3):
        p=V((17.43,-9.76+j*.38,139.-j*5.9))
        a.path(TORSO,IRON,[p+V((-.8,-1.1,2.1)),p+V((1.48,-.42,1.4)),
                            p+V((1.41,.49,-1.3)),p+V((-.91,1.1,-2.3))],.389,5,Y)
    for j in range(2):
        p=V((17.21,-15.91+j*4.4,136.7-j*8.7))
        a.path(TORSO,FLAX,[p-X*1.26,p+X*2.4,p+V((2.53,3.49,1.34)),
                          p+V((-1.39,4.51,1.71))],.49,5,Y)
    a.path(TORSO,WORN,[(-5,-16,147),(-12,-14,141),(-13,-11,136),(-10,-8,124)],
           [1.57,2.07,1.31,.39],7,Y)


def runner_belt(a):
    a.ball(PELVIS,SOOT,(-2,0,89),(10,16,8.5),9,4)
    for s in (-1,1):
        a.ball(PELVIS,WORN,(1,11*s,89.16),(9.62,8.84,10.5),9,4,
               Matrix.Rotation(radians(-32*s),3,'X'))
    a.disk(PELVIS,HIDE,(0,0,96),(0,.1,1),(14.5,23.2),10,18,X)
    a.disk(PELVIS,FOLD,(0,.35,99.5),(0,.1,1),(14.87,23.52),1.98,18,X)
    a.block(PELVIS,BRONZE,(14,1,96),(4,10,8))
    a.block(PELVIS,SOOT,(16.03,1,96),(1.23,6.96,5.34))
    fold(a,HEM,FOLD,(15,4,94),(19,9,65),14.,4.)
    fold(a,HEM,RAG,(16,1,93),(17,-1,56),6.1,3.7)
    fold(a,HEM,RUST,(17.26,9,93),(23,12,64),4.81,3.32)
    fold(a,HEM,HIDE,(18,5,89),(20,5,72),1.41,1.37)
    for i in range(3):
        anchor=V((13.98-i*1.89,-6.-i*4.1,95.91))
        a.disk(PELVIS,SOOT,anchor,V((1,-.34-i*.21,0)),.97,1.12,7)
    # Three actual ripped-out rail pins, lashed together at the head.
    top,mid,tip=map(V,F.TRINKET[0][:3])
    a.path(PELVIS,FLAX,[(12,-15,95),top],(2.3,1.42),7,Y)
    for i in (-1,0,1):
        start=top+V((i*3.97,.7*i,-.71*i))
        end=mid.lerp(tip,1.-.12*i*i)+V((i*4.55,.94*i,0))
        a.path(TASSEL,IRON,[start,start.lerp(end,.65),end],
               [1.71,1.48,.55],5,Y,.57)
        a.block(TASSEL,STEEL,start,(4.22,4.63,3.26),Matrix.Rotation(-.23,3,'Y'))
    wrap(a,TASSEL,top,tip,.22,(6.43,3.64),4.86,HIDE)


def runner_limb(a,side):
    s=-1 if side=='L' else 1
    hip,knee,ankle,boot,shoulder,elbow,palm=F.limb(0,side)
    upper,lower,hand='UpperArm'+side,'Forearm'+side,'Wrist'+side
    thigh,calf,sole='Thigh'+side,'Shin'+side,'Foot'+side
    for b,p,q,r in [(upper,shoulder,elbow,6.23),(thigh,hip,knee,7.6),(calf,knee,ankle,5.4)]:
        a.path(b,BONE,[p.lerp(q,t) for t in (-.07,.047,.25,.71,.91,1.059)],
               [r*.56,r,r*.63,r*.52,r*.93,r*.67],8,Y)
    a.ball(blend(TORSO,upper,.73),WORN,shoulder,(7.95,8.31,6.55),8,4)
    a.ball(blend(upper,lower,.53),WORN,elbow,(5.1,6.1,5.81),8,4)
    a.ball(blend(thigh,calf,.49),WORN,knee,(7.14,7.,6.41),9,4)
    a.ball(blend(lower,hand,.83),WORN,palm,(5.4,6.19,3.74),8,4)
    a.ball(blend(calf,sole,.68),SOOT,ankle,(5.09,5.25,5.86),8,4)
    for i in (-1,1):
        a.path(lower,BONE,[elbow+Y*2.5*i,elbow.lerp(palm,.4)+Y*3.57*i-Z,
                           elbow.lerp(palm,.79)+Y*2.71*i,palm+Y*2.81*i],
               [2.74,1.79,2.13,2.86],7,Y)
    a.path(calf,WORN,[knee+Y*s*3.,knee.lerp(ankle,.34)+Y*s*4.75-X*1.81,
                      ankle+Y*s*2.47],[2.14,1.49,1.91],6)
    for b,p,q,r,t in [(lower,elbow,palm,(5.96,4.11),.73),(calf,knee,ankle,(5.7,5.65),.77),
                      (thigh,hip,knee,(6.7,6.86),.32)]:
        wrap(a,b,p,q,t,r,6.4,FOLD,Y)
        wrap(a,b,p,q,t+.039,(r[0]*1.06,r[1]*1.07),1.46,FLAX,Y)
    if s==-1:
        a.path(upper,[FOLD,IRON,RUST,STEEL],
               [shoulder+V((0,s*9,-9)),shoulder+V((0,s*6,-4)),shoulder+Z*7,
                shoulder+V((0,-s*5,8.1))],[(8.,4.),(10.,6.),(8.7,5.8),(5.1,3.41)],8)
        pin(a,upper,shoulder+V((7.3,s*6,0)),X,1.7)
        a.path(upper,STEEL,[shoulder+V((x,s*y,z)) for x,y,z in
               [(7.3,1,8.4),(9.01,5,4.1),(9.14,7,-2.5),(6.42,10.3,-9.4)]],
               [.39,.71,.52,.36],6)
        for i in range(3):
            p=shoulder+V((-4.+i*4.03,-6.1,-5.47))
            fold(a,upper,HIDE if i==1 else FOLD,p,p+V((.94,-4.3,-10.+i*1.7)),4.9,2.41,-Y)
    else:
        wrap(a,upper,shoulder,elbow,.36,(6.3,6.45),8.,FOLD,Y)
        for i in range(2):
            wrap(a,upper,shoulder,elbow,.31+.11*i,(6.81,6.84),1.53,RAG,Y)
        thorn(a,upper,WORN,shoulder+V((-1,4,3)),shoulder+V((-5,13.84,7.8)),2.12,Y)
        fold(a,upper,FOLD,shoulder.lerp(elbow,.34)+5.*Y,elbow+V((-2,6.,9.2)),3.2,2.15,Y)
    # Linen ties are skewed so the seam never reads as regular stripes.
    axis=(knee-hip).normalized()
    a.disk(thigh,FLAX,hip.lerp(knee,.43),axis+X*.29,6.91,1.84,9,Y)
    a.path(calf,HIDE,[knee.lerp(ankle,t)+X*x+Y*y*s for t,x,y in
                      [(.666,2.,4.2),(.69,4.5,3.1),(.826,5.71,.9),(.89,3.2,-2.3)]],
           [.62,1.06,.91,.48],6)


def brine_belly(a,rows):
    """Unwrap the distended skin as two continuous, equal-area panels."""
    start,loop=len(a.polys),len(a.uv)
    a.loft(TORSO,WAX,rows)
    # The Brine shader repeats twice per UV unit. A broad 50 cm grain
    # angled across the sutures avoids horizontal bands between ribs.
    c,s=cos(.36)/100.,sin(.36)/100.
    for face in a.polys[start:]:
        # Keep the chart boundaries under the coat at the flanks.
        side=1. if sum(a.points[i].x-23. for i in face)>=0. else -1.
        for i in face:
            x,y,z=a.points[i]
            if len(face)==3:
                u,v=y+3.,x-23.  # flat caps beneath collar and belt
            else:
                scale=sqrt(2./(1.+side*(x-23.)/30.5))
                u,v=(y+3.)*scale,(z-120.)*scale*side
            a.uv[loop]=(c*u-s*v,s*u+c*v)
            loop+=1


def drowned_chest(a):
    coat=[(82.,-4.,29.,31.),(96.,-5.,41.,46.),(111.,-8.,46.,51.),
          (126.,-8.,47.,53.5),(137.,-9.,46.,53.),(148.,-9.,39.,48.),
          (160.,-10.,32.,33.),(165.,-10.,21.,16.)]
    a.bands([blend(PELVIS,TORSO,(row[0]-86.)/27.) for row in coat],
            TAR,coat,16,.894,lambda i,t,p:p+X*(1.3*sin(t*4.3+i*.48)))
    a.ball(TORSO,BOG,(10,-1,121),(35,43.5,37.5),13,8)
    a.ball(TORSO,BOG,(10,32,159),(18.5,17.,16.5),11,6)
    for pos,r in [((20,40,167),4.09),((22,33,171),3.21),((24,35,165),1.74)]:
        shell(a,TORSO,pos,(.81,.38,.59),r)
    for i in range(3):
        start=V((9.3+3.66*i,44.3,167.-3.1*i))
        a.path(TORSO,BOG,[start,start+V((2.,5.,-6.)),start+V((.4,6.,-18.+i*3.8))],
               [(2.1,1.96),(1.79,1.81),(.2,.86)],6,X)
    # Uneven, caught stitches follow the deformed surface of the water skin.
    def split(y):
        return 113.57+.36*y+.69*sin(.29*y)
    def swell(y,z):
        u=y/38.
        v=(z-120.)/32.
        slip=z-split(y)
        incision=2.4*max(0.,1.-abs(slip)/3.62)*max(0.,min(1.,(24.-abs(y))/3.))
        return 23.+30.5*sqrt(max(.001,1.-u*u-v*v))-incision
    def at(y,d=0.,lift=0.):
        z=split(y)+d
        return V((swell(y,z)+lift,y-3.,z))
    rows=[]
    for i in range(15):
        phi=(i+1)*pi/16-pi/2
        row=[]
        z=120.+32.*sin(phi)
        for j in range(22):
            t=tau*j/22
            y=38.*cos(phi)*sin(t)
            x=swell(y,z) if cos(t)>0 else 23.+30.5*cos(phi)*cos(t)
            row.append(V((x,y-3.,z)))
        rows.append(row)
    brine_belly(a,rows)
    stations=(-21.4,-15.3,-10.6,-4.7,-.1,4.1,9.8,14.6,19.3)
    a.path(TORSO,FOLD,[at(y,0.,1.52) for y in stations],
           [1.,1.76,1.92,2.71,2.84,2.41,2.,1.64,.65],7,Z)
    for j in (-1,1):
        a.path(TORSO,BOG,[at(y,j*(1.81+.29*sin(y)),.95) for y in stations],
               [.82,1.17,1.51,1.58,1.37,1.39,1.08,1.02,.74],6,Z)
    for i,(y1,y2) in enumerate(zip(stations,stations[1:])):
        y=(y1+y2)*.5
        if i==2:
            a.path(TORSO,SOOT,[at(y,-2.9),at(y+.86,-7.6,1.31),at(y+.73,-12.4,.93)],
                   [.69,.58,.33],6,Y)
            continue
        d=1.22 if i%2 else 1.87
        a.path(TORSO,SOOT,[at(y+d,-4.58),at(y+.62,-1.57,1.89),
                          at(y,0,4.31),at(y-.88,1.81,1.97),at(y-d,4.8)],.658,6,Y)
        if i in (1,5):
            a.path(TORSO,FLAX,[at(y-d,4.2),at(y-d-.4,5.1,2.46),at(y-.21,-1.87,4.66)],
                   [.73,.69,.24],5,Y)
    # Sloping brass neck ring, flayed oilcloth lapels and salt-stiff ties.
    axis=V((.26,-.11,1)).normalized()
    anchor=V((-6,-5,153))
    for level,r,h,dye in [(-2.,35.,12.,OXIDE),(4.81,35.7,4.28,BRONZE),(7.6,33.7,2.37,BRASS)]:
        a.disk(TORSO,dye,anchor+axis*level,axis,(r,r*1.06),h,17,X)
    # A broken hook caught on a cord drawn between the two lapels.
    cord=[]
    for j in range(19):
        y=-23.4+2.6*j
        z=129.71+.017*y*y
        cord.append(V((swell(y,z)+1.17,y-3.,z)))
    a.path(TORSO,FOLD,[(35.,-32.,142.)]+cord+[(34.,29.,142.)],.91,6,X)
    loop=cord[9]+V((.74,0.,-.99))
    a.hoop(TORSO,BRONZE,loop,X,1.91,.58,10,5,Y)
    a.path(TORSO,IRON,[loop+V(o) for o in [
        (0.,0.,-1.69),(.72,0.,-6.47),(1.41,1.2,-8.14),(1.53,3.11,-8.47),
        (1.09,4.38,-7.),(.51,4.1,-4.65)]],[.81,.78,.71,.62,.58,.14],6)
    for s in (-1,1):
        top,mid,hem=V((19,23*s,153+2*s)),V((35,28*s,139)),V((36,30*s,107))
        out=V((1.,.67*s,0.)).normalized()
        a.path(TORSO,[TAR,SAIL,TAR,TAR,SAIL],
               [top,mid,mid.lerp(hem,.41)+out*2.8,hem,hem+V((-9,4*s,-17+s*7))],
               [(4.,8.95),(5.61,9.25),(5.4,8.86),(6.14,8.49),(3.26,4.44)],
               9,out,.764)
        fold(a,TORSO,SAIL,mid+out*3.,hem+V((5,9*s,-8-s*10)),11.27,6.24,out)
        a.path(TORSO,HIDE,[mid+V((4,-6*s,1)),mid.lerp(hem,.54)+V((8,-4*s,0)),
                            hem+V((6,-5*s,-6))],1.41,6,out)
        for i in range(3):
            p=mid.lerp(hem,.18+.37*i)+out*(7.94+2.28*(i==1))
            pin(a,TORSO,p,out,1.94)
        fold(a,TORSO,TAR,hem+V((0,4*s,1)),(26,39*s,80-s*7),5.9,3.68,out)
    # Copper tank, saddle and ribbed breathing line on the left shoulder.
    base,top=V((-48,-18,95)),V((-37,-27,173))
    a.path(TORSO,OXIDE,[base.lerp(top,t) for t in (-.06,.03,.92,1.,1.06)],
           [14.3,18.,18.,15.91,8.2],13,X)
    for t,r,h,dye in [(.15,19.,8.,HIDE),(.64,19.,8.,HIDE),(.96,19.5,6.,BRONZE),
                      (1.07,8.,9.,IRON)]:
        wrap(a,TORSO,base,top,t,r,h,dye,X,13)
    hose=smooth([top+V((2,-2,5)),(-32,-41,181),(-26,-49,179),(-8,-52,172),
                 (1,-48,164),(10,-32,149)],3)
    a.path(TORSO,IRON,hose,4.41,9,Z)
    for i in range(1,len(hose)-1,2):
        a.disk(TORSO,BRONZE if i in (1,13) else STEEL,hose[i],
               hose[i+1]-hose[i-1],5.24,2.47,9)
    a.block(TORSO,IRON,(-52,10,122),(14,35,53),Matrix.Rotation(.12,3,'X'))
    a.block(TORSO,RUST,(-59,9,128),(7,27,28),Matrix.Rotation(.12,3,'X'))
    a.path(TORSO,STEEL,[(-62,-4,140),(-63,23,115)],(2.19,2.34),6,X,.61)
    for j in range(3):
        shell(a,TORSO,(-61.,-29.+j*7.,120.+4.*j),(-1,-.18,.21),3.25+j*.47)


def drowned_belt(a):
    a.ball(PELVIS,TAR,(-1,0,81),(38.5,45.5,24.5),13,7)
    a.disk(PELVIS,HIDE,(0,0,94),(.074,0,1),(43.,46.87),13.,18,X)
    a.disk(PELVIS,SOOT,(0,0,90),(.074,0,1),(43.5,47.85),2.9,18,X)
    for point,size,color in [((42,1,92),(6,16,11),BRONZE),((45,1,92),(2,9.1,5),HIDE),
                             ((46,5,92),(2,9.3,2.2),BRASS)]:
        a.block(PELVIS,color,point,size)
    p,m,t=map(V,F.TRINKET[1][:3])
    watch=m-Z*3.
    normal=V((.91,-.38,0.)).normalized()
    # UE uses +Y to the actor's right. Looking at the watch from +X,
    # increasing clock hours move toward -Y during the first quarter.
    right=normal.cross(Z)
    a.path(PELVIS,SOOT,[(41,-14,95),p],(3.,1.5),7,Y,.74)
    a.path(TASSEL,HIDE,[p,watch],(3.,1.5),7,Y,.74)
    # The flood stopped the hands at 02:16. The cracked glass and missing
    # eight o'clock marker carry the clue without a UI overlay.
    for j,r,h,color in [(0,10.5,7,OXIDE),(3.2,9.5,3.,BRONZE),(4.8,7.85,1.1,WORN)]:
        a.disk(TASSEL,color,watch+normal*j,normal,r,h,19)
    dial=watch+normal*5.49
    for i in range(12):
        if i!=8:
            d=Z*cos(tau*i/12.)+right*sin(tau*i/12.)
            a.path(TASSEL,SOOT,[dial+d*(6.23 if i%3==0 else 6.84),dial+d*7.57],
                   .26 if i%3==0 else .18,5,normal)
    for angle,l,r in [(tau*16/60.,6.49,.51),(tau*(2+16/60.)/12.,4.49,.68)]:
        line=Z*cos(angle)+right*sin(angle)
        a.path(TASSEL,INK,[dial-line*.79,dial+line*l],[(.46,r),(.38,r*.52)],6,normal)
    a.disk(TASSEL,BRASS,dial+normal*.37,normal,.91,.65,8)
    a.path(TASSEL,SOOT,[dial+right*x+Z*z for x,z in [(-6.37,-4.39),(-4.47,-3.62),
                            (-4.91,-2.63),(-2.78,-1.76)]],[.22,.16,.13,.065],5,normal)
    tilt=Matrix.Rotation(.58,3,'Z')
    a.block(PELVIS,SOOT,(35,28,83),(15,21,24),tilt)
    a.block(PELVIS,HIDE,(41,33,89),(5,23,10),tilt)
    pin(a,PELVIS,(43,35,86),V((.74,.54,0)),2.1)
    fold(a,HEM,SAIL,(-12,41,94),(-31,39,48),13.,4.8,Y)
    fold(a,HEM,TAR,(-23,36,94),(-36,31,57),9.,4.8,Y)
    fold(a,HEM,SAIL,(-23,41,69),(-42,38,43),6.3,3.94,Y)


def drowned_limb(a,side):
    s=-1 if side=='L' else 1
    hip,knee,ankle,boot,shoulder,elbow,palm=F.limb(1,side)
    upper,lower,hand='UpperArm'+side,'Forearm'+side,'Wrist'+side
    thigh,calf='Thigh'+side,'Shin'+side
    a.ball(blend(TORSO,upper,.71),SAIL,shoulder,(21.,18.5,21.5),11,6)
    # Construct the cuff and sleeve as one loft. A separate cap was cutting
    # through the fabric whenever the arm lifted to grab the defender.
    sleeve=[(-.12,15.,SAIL),(.13,20.6,SAIL),(.29,20.8,SAIL),(.35,17.46,SAIL),
            (.58,16.41,TAR),(.621,17.23,TAR),(.77,17.1,HIDE),(.81,17.3,BRONZE),
            (.86,16.77,BRONZE),(1.,11.08,BOG)]
    a.path(upper,[row[2] for row in sleeve],[shoulder.lerp(elbow,row[0]) for row in sleeve],
           [row[1] for row in sleeve],11,X,.872)
    a.ball(blend(upper,lower,.43),BOG,elbow,(13.25,14.,14.5),10,5)
    for i in range(3):
        begin=shoulder.lerp(elbow,.55)+V((-7+i*10,(12-i*i)*s,0))
        fold(a,upper,SAIL,begin,begin+V((5+i*3,8*s,-26+i*5)),8.42,6.32,Y*s)
    a.path(lower,IRON if s<0 else WAX,[elbow.lerp(palm,t) for t in (-.12,.21,.57,.87,1.07)],
           [(11.,11.1),(14.08,13.82),(12.8,12.4),(11.43,10.3),(8.4,7.56)],10,Z)
    wrap(a,lower,elbow,palm,.71,13.42,9.,OXIDE if s<0 else HIDE,Z,11)
    wrap(a,lower,elbow,palm,.56,13.9,3.5,BRONZE if s<0 else FLAX,Z,11)
    if s<0:
        wrap(a,lower,elbow,palm,.19,15.,3.2,STEEL)
        a.path(lower,OXIDE,[elbow+V((1,-11,9)),palm+V((-5,-9,8))],(2.73,3.2),6,Z,.694)
    else:
        for x,y,z,r in [(7,6,10.7,4.7),(15,6.9,10.27,3.9),(13,10.36,6.12,2.6),(10,1.41,13.9,2.3)]:
            shell(a,lower,elbow+V((x,y,z)),(.23,.37,.92),r)
    a.ball(blend(lower,hand,.84),TAR if s<0 else BOG,palm,(12.,11.5,12.5),
           10,6,Matrix.Rotation(.34*s,3,'X'))
    a.path(hand,IRON if s<0 else WAX,[palm+V((-7,4*s,7)),palm+V((2,9.1*s,8.61)),
           palm+V((6,7*s,4.1))],[(2.71,2.19),(2.1,1.87),(1.21,1.19)],7,Z)
    a.path(thigh,[TAR,TAR,SAIL,TAR,HIDE,TAR],
           [hip.lerp(knee,t) for t in (-.21,.24,.36,.64,.76,.91)],
           [16.,19.75,19.86,17.94,17.46,13.7],11,X)
    a.ball(blend(thigh,calf,.47),BOG if s>0 else TAR,knee,(15.5,16.,14.5),10,6)
    sock=blend(calf,'Foot'+side,.57)
    a.path([calf,calf,calf,sock],BOG if s>0 else SAIL,[knee.lerp(ankle,t) for t in (-.11,.27,.67,.91)],
           [13.21,15.3,14.58,12.46],10,X)
    for t,r,h,c in [(.49,16.45,16.9,OXIDE),(.31,17.15,5.4,STEEL),(.74,16.7,4.3,BRONZE)]:
        wrap(a,calf if t<.7 else blend(calf,'Foot'+side,.23),knee,ankle,t,r,h,c,X,11)
    a.path([calf,blend(calf,'Foot'+side,.22)],IRON,[knee.lerp(ankle,.29)+X*16.,knee.lerp(ankle,.71)+X*16.],
           (4.51,2.05),6,Y,.692)


def warden_chest(a):
    # Forged cuirass over a furnace-dark hide, with a bowed centre ridge.
    form=[(118.,1.,28.,36.),(128.,2.,35.,43.),(144.,4.,37.,49.),
          (165.,4.,40.,59.),(182.,3.,43.,63.),(201.,2.,41.,64.),
          (218.,-2.,33.,46.),(225.,-4.,25.,32.)]
    a.bands([blend(PELVIS,TORSO,(r[0]-117.)/34.) for r in form],IRON,
            form,18,.896)
    a.ball(TORSO,ASH,(-13,0,179),(39.,64.,49.),13,8)
    a.disk(TORSO,IRON,(0,0,214),(.22,0,1),(38.,38.5),23.,16,X)
    a.disk(TORSO,STEEL,(2,0,220),(.22,0,1),39.,4.,16,X)
    def front(y,z,lift=0.):
        x,r,w=profile(form,z)
        return V((x+r*max(.001,1.-(abs(y)/w)**2.23)**.448+lift,y,z))
    for s in (-1,1):
        a.path(TORSO,EMBER,[(3,s,209),(0,39*s,207),(-1,69*s,194)],
               [(26.,25.),(27.,29.),(25.,25.)],10,X)
        # Three plates per side. Their flared lower lips catch a brass rim.
        for j in range(3):
            z=176.-13.*j
            bent=s<0 and j==1
            def shape(u,v,d):
                y=(2.+u*(40.-j*2.))*s
                h=z+2.41*u+6.*u*u-13.27*v
                if bent:
                    h-=5.7*u**4
                return front(y,h,1.56+v*(4.1+.9*u)+2.2*sin(u*pi)+d)
            a.patch(TORSO,(IRON,SLATE,IRON)[j],shape,5,2,3.66)
            rail=[shape(i/5.,.97,.39) for i in range(6)]
            a.path(TORSO,BRONZE if bent else RUST if j==1 else STEEL,rail,
                   [(1.23,1.73)]*5+[(1.79,2.44)],6,X,.731)
            fork=shape(.71,.64,.41)
            thorn(a,TORSO,RUST if bent else SLATE,fork,
                  shape(1.,1.23,1.98)+V((3.,5.*s,-4.17)),5.71,Y)
        a.path(TORSO,IRON,[(40,9*s,201),(39,27*s,205),(25,54*s,214)],
               [(5.1,8.1),(5.3,8.59),(4.71,7.33)],8,X,.649)
        a.path(TORSO,BRONZE,[(44,9*s,195),(41,29*s,199),(28,54*s,208)],
               [3.1,2.93,2.11],7,X)
        pin(a,TORSO,(40,34*s,207),V((.91,.38*s,.17)),3.21)
        thorn(a,TORSO,SLATE,(36,18*s,202),(32,36*s,181),8.44,Y)
        thorn(a,TORSO,FOLD,(-29,29*s,213),(-62,47*s,179),15.,Y)
        thorn(a,TORSO,ASH,(-42,31*s,201),(-63,57*s,131+s*7),17.,Y)
        if s<0:
            fold(a,TORSO,FOLD,(-49,31*s,161),(-52,38*s,103),19.,6.,-X)
    a.path(TORSO,STEEL,[(45,0,199),(49,0,172),(46,0,154)],
           [(4.,5.67),(3.6,4.31),(3.29,2.87)],7,Y,.8)
    clasp=Matrix.Rotation(.76,3,'X')
    a.block(TORSO,BRONZE,(43,0,197),(9,20,20),clasp)
    a.block(TORSO,IRON,(48,0,197),(5,13,13),clasp)
    # Scuffed leather load strap, crossed at a worn toggle.
    a.path(TORSO,[RAG,RAG,HIDE,HIDE],[(32,-53,214),(44,-27,195),
                                       (54,3,174),(35,35,139)],
           [(3.61,6.43),(3.69,6.78),(3.43,6.37),(3.68,6.18)],8,X,.642)
    a.path(TORSO,FLAX,[(35,-54,218),(47,-26,200),(56,4,180),(39,35,144)],1.27,6)
    a.path(TORSO,BRONZE,[(54,-1,168),(54,9.8,180)],(2.51,3.),6,X,.54)
    # Three broken timbers in a shoulder cradle. The long grain follows the
    # cut, and each end carries its own split with exposed pale splinters.
    for i in range(3):
        base=V((-47-i*5,-35+i*19,107+11*i))
        top=V((-67-i*2,-15+i*17,242-15*i))
        a.path(TORSO,PINE,[base,base.lerp(top,.61),top],[(8.5,9.5),(8.,9.7),(8.46,8.89)],
               8,X,.41)
        for j in (-1,0,1):
            p=top+V((-3.9+3.1*j,4.1*j,-9.))
            thorn(a,TORSO,FLAX if j else SOOT,p,p+V((-2.+j,1,19.-i*2.-3.17*j)),3.45,Y)
            a.path(TORSO,SOOT,[base+V((-8.,j*3.8,1.)),base.lerp(top,.47)+V((-8.15,j*3.94,0.)),
                               top+V((-8.34,j*4.7,-3.6))],[.39,.68,.24],5,X)
        wrap(a,TORSO,base,top,.25,12.3,7.41,HIDE)
        wrap(a,TORSO,base,top,.71,12.1,6.47,HIDE)
    for p,q in [((-76,-34,204),(-78,25,193)),((-65,-41,146),(-71,25,137))]:
        a.path(TORSO,FOLD,[p,q],(3.9,4.29),6,X,.72)
        for j in range(6):
            anchor=V(p).lerp(V(q),.13+j*.145)-X*4.7
            a.hoop(TORSO,STEEL if j%3 else RUST,anchor,X if j%2 else Z,
                   (6.17,3.71),1.28,8,4,Y)


def warden_belt(a):
    a.ball(PELVIS,ASH,(1,0,118),(35.,45.5,29.),13,7)
    a.disk(PELVIS,HIDE,(0,0,127),(0,.063,1),(39.,49.53),20.,17,X)
    a.disk(PELVIS,BRONZE,(0,0,134),(0,.063,1),(39.5,50.17),5.,17,X)
    turn=Matrix.Rotation(-.12,3,'Z')
    for x,w,h,d,c in [(38,14,35,22,IRON),(45,6,26,17,STEEL),(48,4,16,10,SOOT)]:
        a.block(PELVIS,c,(x,0,125),(w,h,d),turn,.24)
    a.path(PELVIS,FOLD,[(39,-19,116),(40,0,116),(35,17,117)],(4.,5.),7,X,.76)
    for i in range(-2,3):
        top=V((36-2.*i*i,10*i,116))
        hem=V((34-2.*i*i,12.*i+4,67+6*i*i+4*i))
        fold(a,HEM,FOLD if i%2 else RAG,top,hem,13.7,6.4)
        if i%2:
            fold(a,HEM,RUST,top+V((3,5,0)),hem+V((2,6,-11)),3.4,3.73)
    for s in (-1,1):
        a.path(PELVIS,IRON,[(22,39*s,130),(19,44*s,119),(3,43*s,101)],
               [(6.,8.),(6.5,8.61),(4.7,7.18)],8,Y,.69)
        pin(a,PELVIS,(25,45*s,121),V((.43,s,0)).normalized(),3.41)
    p,m,t=map(V,F.TRINKET[2][:3])
    out=V((.43,1.,0.)).normalized()
    fold(a,TASSEL,FOLD,p,t,13.2,4.8,Y)
    fold(a,TASSEL,RAG,p+3.*X,m.lerp(t,.78)+V((4,2,0)),6.4,3.6,Y)
    a.disk(TASSEL,BRONZE,m,out,7.5,6.3,11)
    a.disk(TASSEL,IRON,m+out*3.71,out,5.,2.,10)
    a.block(TASSEL,STEEL,m+out*5.16,(4.8,4.4,4.8),Matrix.Rotation(.72,3,'Y'))


def warden_limb(a,side):
    s=-1 if side=='L' else 1
    hip,knee,ankle,boot,shoulder,elbow,palm=F.limb(2,side)
    upper,lower,hand='UpperArm'+side,'Forearm'+side,'Wrist'+side
    thigh,calf='Thigh'+side,'Shin'+side
    a.ball(blend(TORSO,upper,.82),IRON if s>0 else EMBER,shoulder,
           (30.5,30.5,31.),12,7)
    a.path(upper,EMBER,[shoulder.lerp(elbow,t) for t in (-.11,.34,.59,.86,1.1)],
           [21.,24.67,23.74,18.23,16.77],11,X)
    a.path(upper,ASH if s>0 else EMBER,[shoulder.lerp(elbow,t)+X*x for t,x
           in [(.12,14.),(.48,16.),(.81,12.),(1.,10.)]],
           [(13.3,15.),(16.,17.),(9.5,10.9),(7.,10.38)],10,Y)
    wrap(a,upper,shoulder,elbow,.76,23.3,12.,IRON)
    wrap(a,upper,shoulder,elbow,.69,24.1,4.,STEEL)
    a.ball(blend(upper,lower,.41),ASH,elbow,(20.,21.,20.5),10,6)
    if s>0:
        # One reinforced mining pauldron, rim broken outward at the rivets.
        a.ball(upper,IRON,shoulder+V((0,4,7)),(36.5,37.5,23.),12,6,
               Matrix.Rotation(.3,3,'X'),.736)
        for start,stop,width,c in [((0,13,8),(-14,37,45),15.,SLATE),
                                   ((17,8,18),(11,34,48),11.,STEEL),
                                   ((-3,20,4),(-10,57,16),13.1,STEEL),
                                   ((0,-4,18),(-9,9,43),12.5,SLATE),
                                   ((34,13,3),(31,26,-15),4.,SLATE)]:
            thorn(a,upper,c,shoulder+V(start),shoulder+V(stop),width,Y)
        a.path(upper,BRONZE,[shoulder+V(d) for d in [
            (29,-19,5),(36,2,4),(33,22,1),(22,32,4),(6,41,7)]],
               [3.2,4.17,3.31,2.67,1.79],7,X)
        pin(a,upper,shoulder+V((36,3,4)),V((1.,.26,.27)).normalized(),4.35)
    else:
        # Claw marks left across the exposed deltoid.
        for i in (-1,0,1):
            crest=shoulder+V((30,-2+4*i,4-6*i))
            for j in (-1,1):
                end=shoulder+V((22.,j*17.+3.*i,3.+j*11.-4.*i))
                a.path(upper,FOLD,[crest,crest.lerp(end,.5)+X*2.36,end],
                       [1.79,1.42,.39],6,Y)
        thorn(a,upper,ASH,shoulder+V((-8,-13,6)),shoulder+V((-22,-38,34)),13.8)
        thorn(a,upper,SLATE,shoulder+V((7,-19,10)),shoulder+V((3,-43,21)),9.84)
    ridge=(X+Z).normalized()
    a.path(lower,IRON,[elbow.lerp(palm,t) for t in (-.15,.14,.64,.87,1.)],
           [19.5,23.1,22.36,20.69,17.85],12,ridge,.711)
    for t,r,h,c in [(.12,25.21,9.,STEEL),(.67,23.7,12.,RUST if s>0 else BRONZE),
                    (.82,24.1,4.,STEEL)]:
        wrap(a,lower,elbow,palm,t,r,h,c,Y,12)
    a.path(lower,SLATE,[elbow+V((16,0,14)),elbow.lerp(palm,.58)+ridge*23.,
                         palm+V((9,0,16))],[(8.51,4.66),(9.71,5.39),(5.2,2.6)],7,Y,.73)
    for i in (-1,1):
        point=elbow.lerp(palm,.44)+Y*i*20.9+ridge*8.57
        pin(a,lower,point,V((.34,i,.41)).normalized(),2.63)
    a.ball(blend(lower,hand,.78),ASH,palm,(18.5,21.,18.5),10,6,
           Matrix.Rotation(.23*s,3,'X'))
    a.path(hand,ASH,[palm+V((-5,13*s,10)),palm+V((6,15.37*s,12.54)),
           palm+V((13,7*s,4))],[(3.55,3.1),(3.17,2.83),(.96,1.1)],7,Z)
    a.path(thigh,ASH,[hip.lerp(knee,t) for t in (-.24,.19,.56,.86,1.19)],
           [16.94,24.38,23.45,20.07,16.32],11,Y)
    a.path(thigh,ASH,[hip+V((11,6*s,7)),hip.lerp(knee,.39)+V((12,5*s,0)),
                         hip.lerp(knee,.67)+V((7,4*s,4))],[14.8,15.1,9.6],9,Y)
    wrap(a,thigh,hip,knee,.65,25.41,11.,HIDE,Y,12)
    wrap(a,thigh,hip,knee,.73,25.57,3.2,BRONZE,Y,12)
    a.ball(blend(thigh,calf,.54),ASH,knee,(19.,20.,18.5),11,5)
    # The lower flap of the greave overlaps the instep and rolls with the
    # hoof. Letting it pivot rigidly about the knee drove it through ground.
    cuff=blend(calf,'Foot'+side,.49)
    a.path([calf,calf,blend(calf,'Foot'+side,.18),cuff],IRON,
           [knee.lerp(ankle,t) for t in (-.11,.28,.71,.94)],
           [17.1,19.33,18.69,16.51],11,X,.74)
    for t,r,h,c in [(.32,20.9,17.,SLATE),(.5,21.12,5.,STEEL),(.81,20.46,8.,BRONZE)]:
        wrap(a,calf if t<.7 else cuff,knee,ankle,t,r,h,c,X,11)
    a.ball(calf,STEEL,knee+X*14.,(9.,15.5,17.),9,5,Matrix.Rotation(.12*s,3,'Z'),.749)
    thorn(a,calf,IRON,knee+V((21.,0.,10.)),knee+V((21.,0.,-18.)),8.83,Y)
    a.path([calf,blend(calf,'Foot'+side,.23),cuff],STEEL,
           [knee+V((21,0,-8)),knee.lerp(ankle,.55)+X*20.,ankle+V((18,0,7.6))],
           [(5.71,7.98),(4.85,6.8),(3.91,4.82)],7,X,.698)
    thorn(a,calf,SLATE,knee+Y*s*13.,knee+V((0,29*s,13)),7.08)


def build(a,kind):
    mantle(a,kind)
    (runner_chest,drowned_chest,warden_chest)[kind](a)
    (runner_belt,drowned_belt,warden_belt)[kind](a)
    for side in ('L','R'):
        fingers(a,kind,side,F.limb(kind,side)[6])
        foot(a,kind,side)
        (runner_limb,drowned_limb,warden_limb)[kind](a,side)
