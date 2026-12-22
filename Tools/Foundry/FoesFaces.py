"""The visitors. Split skull, broken diving cowl and the burdened warden.

No attack cue is painted into these sculptures. The eye catches are simply
coloured material behind an overhang, with the same lighting as the rest.
"""
from math import sin,cos,sqrt,tau,pi,radians
from mathutils import Matrix,Vector as V

if __package__:
    from .FoesSculpt import X,Y,Z,blend,fade,plane,profile,smooth
else:
    from FoesSculpt import X,Y,Z,blend,fade,plane,profile,smooth


HEAD,JAW='Head','Jaw'
INK,BONE,WORN,SOOT='160F19','D1B488','A4876F','34211F'
HIDE,FLAX,RAG,FOLD='69402E','9F6040','824934','4B2B22'
STEEL,EDGE,IRON,RUST='53636A','91A3A4','303E48','964833'
BRONZE,BRASS,OXIDE,PINE='926C49','D2A359','376063','92532F'
TAR,SAIL,WAX,BOG='28424C','3D575C','989968','68704B'
SLATE,ASH,EMBER,COAL='47454A','48303C','87413C','E37437'


def thorn(a,bone,color,start,stop,r,guide=X,bend=None):
    """Ragged wedge, off-axis at the root and thinner near the point."""
    p,q=V(start),V(stop)
    bone_axis=(q-p).normalized()
    toward=plane(bone_axis,guide)[0]*r*.216 if bend is None else V(bend)
    a.path(bone,color,[p,p.lerp(q,.31)+toward,p.lerp(q,.76)+toward*.71,q],
           [(r,r*.76),(r*.954,r*.846),(r*.49,r*.4),(.067*r,.092*r)],7,guide,.772)


def shell(a,bone,p,axis,r):
    """A small limpet crust, with a dark hollow inside a broken shell."""
    n=V(axis).normalized()
    p=V(p)
    a.path(bone,[WORN,WAX,WORN,INK],[p-n*r*.34,p+n*r*.24,p+n*r*.77,p+n*r*.67],
           [r,r*.86,r*.59,r*.46],7,Y,.827)


def pin(a,bone,p,n,r):
    a.disk(bone,IRON,p,n,r*1.34,r*.84,8)
    a.disk(bone,BRONZE,V(p)+V(n)*r*.61,n,r,r*.82,7)


def _runner(a):
    # The orbital sockets are carved into the same skin as the skull.
    # Its flatter, broken right brow sits under the fence-wire repair.
    form=[(161.,17.,8.7,8.),(163.,15.4,12.4,9.76),(166.71,12.87,14.11,12.54),
          (169.,10.91,16.73,15.88),(171.6,10.26,17.86,16.62),
          (174.,10.01,18.54,17.28),(176.78,9.87,18.42,17.58),(179.71,9.53,18.19,17.44),
          (184.04,9.42,17.2,16.92),(187.92,9.61,14.78,14.32),
          (190.6,9.64,11.12,10.04),(192.75,9.21,6.26,5.71),(193.21,9.13,2.03,2.04)]
    def sink(y,z):
        eyes=fade(abs(y)-7.78,4.96)*fade(z-173.82-.19*(abs(y)-7.7),3.3)
        nose=fade(y,1.79)*fade(z-168.48,3.71)
        return 5.37*eyes+2.54*nose+.341*sin(.46*y+z*.43)
    def at(y,z,lift=.07):
        x,rx,ry=profile(form,z)
        return V((x+sqrt(max(.001,1.-(y/ry)**2))*(rx-sink(y,z))+lift,y,z))
    rings=[]
    for z,x,rx,ry in form:
        row=[]
        for j in range(38):
            u=tau*j/38
            y=ry*sin(u)
            row.append(V((x+cos(u)*(rx-(sink(y,z) if cos(u)>0. else 0.)),y,z)))
        rings.append(row)
    a.loft(HEAD,BONE,rings)
    # Recessed black nasal aperture and ragged vanes.
    a.path(HEAD,INK,[at(0.,z,lift) for z,lift in
           ((165.26,.18),(166.89,.29),(169.92,.38),(172.7,.12))],
           [(.82,2.71),(1.24,2.49),(1.21,1.53),(.443,.56)],8,X,.752)
    a.ball(HEAD,INK,(19.,0.,160.31),(9.34,10.02,7.43),12,6)
    a.path(HEAD,WORN,[(23.24,-9.,163.37),(26.81,-4.34,162.21),
            (27.22,1.64,162.46),(24.67,8.17,162.2)],[(2.34,2.34),(2.69,2.76),
            (2.68,2.4),(2.12,1.87)],9,X)
    a.path(JAW,WORN,[(12.,-10.31,163.61),(17.42,-10.47,155.64),
            (23.77,-8.72,153.54),(27.51,-3.4,153.14),(27.26,2.84,152.8),
            (23.21,8.,153.67),(17.52,10.15,156.41),(12.,10.35,164.)],
           [(1.73,2.45),(2.26,2.56),(2.84,2.87),(2.81,3.36),
            (2.94,3.23),(2.78,2.47),(2.18,2.67),(1.77,2.22)],9,X,.84)
    for s in (-1.,1.):
        c=at(s*7.46,173.87-.38*s,.97)
        turn=Matrix.Rotation(.213*s,3,'Z') @ Matrix.Rotation(.23*s,3,'X')
        a.ball(HEAD,INK,c,(2.86,6.4,4.87),12,6,turn,.83)
        brow=[at(y*s,z,.56) for y,z in
              ((1.27,174.12),(3.58,176.66),(7.24,178.31),(11.72,179.2),(15.33,178.62))]
        a.path(HEAD,BONE,brow,[1.79,2.18,2.41,1.87,1.1],8,X)
        thorn(a,HEAD,WORN,brow[1],at(11.86*s,177.22 if s>0 else 178.19,1.18),1.47)
        a.path(HEAD,BONE,[at(y*s,z,.377) for y,z in
               ((2.17,169.41),(5.27,168.52),(10.32,168.91),(14.22,171.4),(15.96,175.14))],
               [1.12,1.94,2.24,2.17,1.38],8,X)
        a.path(HEAD,WORN,[at(12.08*s,170.23),(19.5,s*13.5,166.71),(14.58,13.55*s,162.3)],
               [(2.41,2.83),(1.78,1.88),(2.81,2.11)],7,X)
        thorn(a,HEAD,BONE,at(14.31*s,170.41),(19.1,s*14.66,162.5+s*1.8),2.38)
        a.path([HEAD,blend(HEAD,JAW,.26),JAW],FOLD,
               [(16.1,s*13.23,167.86),(15.69,s*11.88,161.61),(19.56,s*10.34,155.88)],
               [1.41,1.07,.82],6)
        for i in range(2):
            p=V((27.43-2.91*i,s*(2.29+4.07*i),153.82))
            thorn(a,JAW,BONE,p,p+V((1.39,s*.23,4.76+.87*i+.49*s)),1.54)
    for i in (-3,-2,-1,0,2,3):
        p=V((27.32-.29*i*i,i*2.78,162.93-.19*i))
        thorn(a,HEAD,BONE if i!=3 else WORN,p,p+V((1.16,.3*i,-(7.4 if i==-2 else 4.72+.29*i))),1.59)
    cracks=[(.43,177.84),(-.72,179.63),(-.15,181.27),(-2.26,182.32),
            (-1.1,184.71),(.48,185.41),(-1.87,186.78),(-1.6,188.76),(-3.46,190.19)]
    a.path(HEAD,SOOT,[at(y,z,.09) for y,z in cracks],[.23,.26,.21,.24,.17,.194,.14,.11,.052],5,X)
    a.path(HEAD,SOOT,[at(y,z,.087) for y,z in (cracks[3],(-4.47,183.61),(-6.08,183.46),(-7.88,185.66))],
           [.221,.15,.184,.037],5)
    for i in range(2):
        p=at(-3.47+i*.72,181.32+4.45*i)
        q=at(1.97+i*.74,182.61+4.07*i)
        n=V((.94,0.,.48+.31*i))
        a.path(HEAD,IRON,[p-X,p+n,p.lerp(q,.51)+n*1.39,q+n,q-X],.457,6)
    # A salvage tag, torn from a harness. Bury the anchor inside the
    # temple and bend the strip outwards where its buckle has come loose.
    a.path(HEAD,HIDE,[(17.,-12.1,181.42),(12.1,-16.93,179.8),(4.,-17.4,175.81),
           (1.31,-17.8,167.84),(2.31,-18.7,157.79)],[(.79,2.23),(.91,2.12),(.81,2.33),
           (.93,2.08),(.24,1.62)],6,-Y,.62)
    pin(a,HEAD,(10.7,-17.91,179.26),-Y,1.53)
    # Forking hairline fractures and orbital chips catch the light even
    # where the face is viewed obliquely, over a shoulder.
    for chain in [[(10.93,183.1),(11.35,181.77),(9.92,181.12),(10.36,179.67)],
                  [(11.35,181.77),(13.35,181.21),(14.2,179.6)],
                  [(-11.84,170.2),(-11.62,167.66),(-9.72,167.04),(-8.49,165.73)]]:
        a.path(HEAD,SOOT,[at(y,z,.274) for y,z in chain],
               [.062]+[.23]*(len(chain)-2)+[.054],5,X)
    for s in (-1.,1.):
        p=at(s*12.9,175.97,.41)
        q=at(s*14.9,178.12,.24)
        a.path(HEAD,WORN,[p,p.lerp(q,.55)+X*1.04,q],
               [1.49,1.03,.23],6)
        a.path(JAW,SOOT,[(20.91,s*10.31,152.64),(23.13,s*10.48,153.16),
                         (24.71,s*8.8,152.24)],[.13,.21,.04],5,Y)
        # Scoured caps on the jaw hinges rather than floating fangs.
        a.disk(HEAD,WORN,(14.65,13.33*s,163.32),Y*s,(2.13,2.36),1.99,8,X)
        a.disk(HEAD,SOOT,(14.65,14.4*s,163.32),Y*s,1.07,.49,8,X)


def _drowned(a):
    # A copper lens offset to the actor's left. On the other side a
    # milky eye watches over the dangling, waterlogged folds of the gill.
    ring=[(157.,3.7,14.15,14.78),(162.,6.71,16.73,18.57),
          (168.,5.98,18.47,20.04),(171.,6.61,19.05,21.31),(176.,7.46,23.1,23.37),
          (180.71,8.27,24.87,25.6),(185.,8.36,24.24,25.91),
          (192.81,7.44,22.63,24.09),(199.31,6.54,17.63,19.74),
          (203.15,6.31,11.78,12.91),(204.82,6.31,3.71,4.23)]
    def vary(i,t,p):
        p.y-=9.2
        p.z+=1.3*sin(t)+.63*cos(3*t)
        p.x+=.93*sin(t*4.+.316*p.z)+1.75*cos(t)
        return p
    a.bands(HEAD,BOG,ring,21,.931,vary)
    a.ball(HEAD,INK,(25.,-9.,168.91),(10.62,16.39,8.81),12,6,power=.84)
    a.path(JAW,BOG,[(13.,-21.,171.),(22.,-23.,165.2),(28.,-16.,163.14),
           (29.,-7.,161.57),(26.,1.,161.31),(20.,6.4,164.21),(10.,4.,170.)],
           [5.7,5.37,6.81,7.54,6.36,5.48,4.15],9)
    a.path(JAW,WAX,[(29.,-23.,167.1),(33.,-17.,164.),(34.26,-8.,161.7),(31.,2.68,161.18)],
           [1.91,3.31,3.24,1.63],7)
    for j in (-3,-2,-1,0,2,3):
        p=V((32.61-.37*j*j,-9.+j*3.4,176.93-.74*j))
        thorn(a,HEAD,WORN,p,p+V((1.46,.14*j,-(9.47 if j==-2 else 6.57+j*.53))),2.12)
    for j in (-1.,1.):
        p=V((32.08,-9.+6.41*j,163.84-j*.63))
        thorn(a,JAW,WORN,p,p+V((2.91,1.61*j,6.66-j)),2.11)
    a.path(HEAD,BOG,[(31.,-22.,179.),(35.,-12.,177.4),(33.7,-2.1,175.71),(30.,6.3,174.41)],
           [2.94,3.77,3.31,2.43],7)
    a.path(HEAD,WAX,[(30.,-9.1,189.73),(33.5,-8.,183.),(35.7,-7.,178.1)],
           [2.74,4.51,4.84],8,Y)
    a.ball(HEAD,INK,(39.,-8.,178.8),(.82,1.69,2.11),8,4)
    eye=V((31.03,2.07,186.38))
    a.ball(HEAD,INK,eye,(4.41,7.29,4.66),10,6,Matrix.Rotation(.37,3,'X'))
    a.ball(HEAD,WAX,eye+V((2.86,.18,-.18)),(3.64,4.73,3.21),10,6,Matrix.Rotation(.34,3,'X'))
    a.disk(HEAD,INK,eye+V((6.35,-.44,-.74)),X,(1.43,2.12),.75,9,Y)
    a.ball(HEAD,BONE,eye+V((6.77,.05,.49)),(.37,.37,.37),6,3)
    a.path(HEAD,BOG,[(32.91,1.23,192.13),(28.47,7.21,196.49),(21.,10.6,196.72),
                     (17.,12.8,191.67)],[.78,1.38,1.32,.44],7)
    a.path(HEAD,WAX,[(34.16,-1.41,181.17),(33.1,3.41,180.19),
                     (30.,7.,181.54),(28.,8.4,185.)],[.58,1.27,1.21,.43],7)
    a.path(HEAD,BOG,[(35.,-3.,188.),(34.6,2.,190.57),(29.71,9.91,194.14),(22.,13.,189.37)],
           [2.31,3.94,4.61,2.04],8,X)
    a.path(HEAD,WAX,[(34.,-1.4,182.),(33.72,2.,181.7),(30.,7.21,184.),(28.,9.71,188.)],
           [1.84,2.48,2.44,1.33],8)
    for i in range(4):
        p=V((29.15-3.36*i,7.42+i*2.72,181.69-1.54*i))
        q=p+V((-2.17-1.79*i,4.09-.47*i,-15.67+1.78*i))
        a.path(HEAD,WAX if i==1 else BOG,[p,p.lerp(q,.46)+V((1.71,1.31,.21)),q],
               [(2.38,3.07),(2.37,2.81),(.77,1.37)],7)
        thorn(a,HEAD,FOLD,p+X*1.91,q+V((.13,-2.05,2.)),1.12)
    lens=V((31.24,-19.34,187.18))
    n=V((1.,-.27,.141)).normalized()
    x,y=plane(n,Y)
    a.disk(HEAD,OXIDE,lens-n*1.7,n,13.66,7.94,18)
    a.disk(HEAD,BRONZE,lens+n*1.2,n,12.72,3.7,18)
    a.disk(HEAD,TAR,lens+n*2.91,n,9.61,1.76,16)
    a.hoop(HEAD,BRASS,lens+n*3.27,n,10.06,.98,15)
    for j in range(7):
        t=tau*j/7
        pin(a,HEAD,lens+n*3.09+(x*cos(t)+y*sin(t))*11.62,n,.748)
    arc=[lens+n*4.01+x*r+y*t for r,t in ((-7.71,4.36),(-3.1,2.86),(-1.,-.97),
                                                              (2.67,.23),(1.66,-3.93),(4.07,-7.41))]
    a.path(HEAD,SAIL,arc,[.15,.319,.58,.42,.243,.157],5,n)
    a.path(HEAD,SAIL,[arc[2],arc[2]+x*4.11+y*4.42,arc[2]+x*6.71+y*6.14],[.27,.281,.119],5,n)
    for u,v,r in ((-.86,-.51,2.54),(-.36,-1.,1.91),(-.14,-.94,1.61),(-.96,-.15,2.86)):
        shell(a,HEAD,lens+n*3.61+11.13*(x*u+y*v),n,r)
    cap=[(-13.,-24.06,175.),(-11.13,-28.33,188.),(0.,-25.19,201.82),
         (16.44,-21.18,201.31),(27.,-20.,196.)]
    a.path(HEAD,OXIDE,cap,[(4.1,6.71),(4.43,6.71),(3.42,5.81),(3.01,5.08),(2.14,4.21)],8,-Y)
    for p in ((9.,-18.,203.71),(4.,-15.2,204.41),(10.4,-12.43,204.41)):
        shell(a,HEAD,p,Z,2.61)
    # Stranded reeds caught on the crown. A corroded washer lies against
    # the hinge where the rubber has split beneath the copper housing.
    a.hoop(HEAD,BRONZE,(2.9,-28.,196.1),-Y,4.31,.94,11,5,X)
    for i in range(4):
        p=V((2.+3.3*i,-28.6,196.39+.93*i))
        m=p+V((-9.-2.4*i,-6.1,-6.-.61*i))
        t=m+V((-11.-i,2.47*i,-18.74+3.21*i))
        a.path(HEAD,BOG if i%2 else WAX,
               [p,p.lerp(m,.56)+Z*2.1,m,m.lerp(t,.48)-Y*2.31,t],
               [(1.81,.74),(2.21,.91),(1.79,.78),(1.16,.54),(.2,.09)],6,X)
    a.path(HEAD,FOLD,[(27.44,-28.3,179.61),(28.78,-26.6,175.77),
           (27.41,-25.23,171.69),(25.1,-23.07,166.44)],
           [1.05,1.47,.63,.21],6)


def _horn(a,s):
    path=smooth([(11.,26.*s,254.),(14.,43.*s,260.),(3.+5.*s,64.*s,264.+3.*s),
                 (-10.+5.*s,75.*s,284.+4.*s),(-4.+6.*s,(65.+3.*s)*s,310.+5.*s)],3)
    radii=[16.46,16.84,15.91,14.23,12.66,11.21,10.14,8.73,7.18,6.17,4.4,2.66,.78]
    if s<0:
        path=path[:-1]
        radii=radii[:-1]
        radii[-1]=3.61
    a.path(HEAD,SLATE,path,[(r*.88,r) for r in radii],12,X,.82)
    for j in (2,3,5,7,9):
        n=(path[j+1]-path[j-1]).normalized()
        c=BRONZE if j in (2,3) else ASH
        r=radii[j]
        a.path(HEAD,c,[path[j]+n*t for t in (-1.54,-.48,.62,1.16)],
               [(r*.86,r*.96),(r*.97,r*1.105),(r*.97,r*1.096),(r*.81,r*.98)],11,X)
    a.path(HEAD,IRON,[v+X*r*.863 for v,r in zip(path,radii)],
           [.098*r for r in radii],5,Y)
    if s<0:
        axis=(path[-1]-path[-2]).normalized()
        a.disk(HEAD,WORN,path[-1],axis,(2.79,3.24),.873,10,X)
        thorn(a,HEAD,SLATE,path[-1]-X*1.9,path[-1]-X*2.1+axis*5.4,1.57)


def _warden(a):
    rows=[(216.,16.,21.11,22.1),(224.,16.44,25.38,26.74),(231.,14.88,31.86,30.76),
          (238.21,13.63,33.71,33.16),(246.13,13.67,32.17,34.46),
          (256.,12.64,32.1,32.37),(263.,10.93,29.72,28.82),
          (271.97,9.13,18.21,16.43),(274.,8.93,7.11,6.91)]
    a.bands(HEAD,ASH,rows,21,.834)
    a.ball(HEAD,INK,(39.31,0.,222.46),(11.84,21.08,10.89),14,7,power=.761)
    a.path(JAW,SLATE,[(18.,-17.,224.),(34.63,-17.,213.81),(44.87,-8.71,210.16),
           (44.23,6.71,209.38),(34.1,17.8,213.81),(18.,17.21,224.97)],
           [7.62,9.02,8.62,8.06,8.81,7.49],10,X,.72)
    thorn(a,JAW,ASH,(41.,0.,213.),(32.81,1.,193.21),10.78)
    a.path(HEAD,SLATE,[(41.,-14.,233.41),(47.,0.,231.71),(41.,14.,233.41)],
           [6.71,8.14,6.71],11,X,.678)
    for s in (-1.,1.):
        _horn(a,s)
        p=V((46.83,5.9*s,240.86))
        q=V((35.14,25.1*s,250.36))
        a.path(HEAD,INK,[p,p.lerp(q,.47)+X*2.13,q],[4.2,6.45,5.2],8,X)
        a.ball(HEAD,COAL,(47.37,14.77*s,243.49),(3.21,5.71,2.21),
               10,5,Matrix.Rotation(-.34*s,3,'Z') @ Matrix.Rotation(.409*s,3,'X'),.819)
        a.disk(HEAD,INK,(50.04,14.41*s,243.79),X,(.73,1.95),.98,7,Y)
        a.path(HEAD,IRON,[(46.84,2.7*s,244.1),(47.79,11.66*s,249.36),
               (41.41,21.41*s,253.84),(27.33,38.43*s,263.91)],
               [(6.41,4.13),(5.69,5.87),(6.14,5.83),(1.13,1.58)],8,X,.633)
        a.path(HEAD,STEEL,[(52.11,6.*s,244.91),(53.41,13.1*s,247.61),
               (47.54,21.97*s,252.05),(36.,31.*s,258.81)],[1.13,1.2,.81,.18],6,X)
        a.path(HEAD,SLATE,[(46.4,9.4*s,237.86),(45.91,17.03*s,238.9),
               (41.74,23.1*s,243.1),(36.2,26.18*s,247.68)],[.43,2.89,2.47,.24],6,X)
        for i in range(3):
            p=V((40.16-4.21*i,(19.42+3.76*i)*s,238.79+3.77*i))
            q=p+V((-7.12,10.91*s,-17.36+i*1.43))
            thorn(a,HEAD,IRON if i!=1 else SLATE,p,q,5.26,V((1.,s*.53,0.)))
        fang=V((44.53,15.42*s,214.14))
        a.path(JAW,WORN,[fang,fang+V((7.56,1.1*s,4.16)),fang+V((12.68,2.16*s,12.86)),
               fang+V((11.51,2.51*s,22.61+4.71*s))],[5.82,5.16,3.12,.496],9,Y)
        a.disk(JAW,BRONZE,fang+V((3.1,.28*s,1.41)),V((1.,0.,.6)),6.59,2.41,9)
        # Broken lower tusk and uneven gold repairs at the mouth.
        if s<0:
            a.hoop(JAW,BRONZE,fang+V((7.59,1.12*s,4.51)),
                   V((.65,0.,.86)),5.32,.78,10,5)
        thorn(a,JAW,WORN,(46.,8.21*s,213.),(51.87,8.19*s,220.37+1.78*s),2.32)
        for j in range(2):
            thorn(a,HEAD,WORN,(49.,(4.+j*5.)*s,229.),(51.14,(3.7+j*5.)*s,221.8-3.22*j),2.82)
        a.ball(HEAD,INK,(53.21,6.21*s,232.41),(1.33,3.21,2.68),8,5,Matrix.Rotation(.47*s,3,'X'))
    # A chipped central keel breaks into overlapping iron scales.
    a.path(HEAD,SLATE,[(24.,0.,271.41),(37.11,0.,264.93),(45.87,0.,253.78),
           (49.81,0.,241.44),(51.81,0.,235.81)],
           [(4.14,8.71),(6.74,7.49),(5.17,6.67),(4.68,4.03),(2.84,2.26)],8,X,.63)
    a.path(HEAD,STEEL,[(25.,1.,275.4),(41.,.26,268.31),(50.,-.81,256.),
           (51.91,.54,250.8),(53.66,-1.,243.4)],[.56,1.23,.74,.96,.341],5,X)
    # A smith's repair to the crushed iron bridge.
    for i in (-1,1):
        pin(a,HEAD,(45.8,5.3*i,262.16),V((.82,.11*i,.57)),1.31)
    a.path(HEAD,IRON,[(46.,-5.1,262.64),(48.,0.,263.47),(46.,5.1,262.64)],.68,6)


def build(art,kind):
    (_runner,_drowned,_warden)[kind](art)
