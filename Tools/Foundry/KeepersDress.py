"""The watch's field dress, travelling gear and Mercy's everyday tools."""
from math import sin, cos, sqrt, tau, pi, exp, radians
from mathutils import Vector as V, Matrix

if __package__:
    from . import Keepers as K
    from .FoesSculpt import X,Y,Z,profile,ease,fade,plane,blend,smooth
else:
    import Keepers as K
    from FoesSculpt import X,Y,Z,profile,ease,fade,plane,blend,smooth

BLACK,INK,STEEL = '30232A','1E3043','516674'
OIL,HIDE,BRASS,GOLD = '422725','603927','B36A3E','EAB358'
FLAX,LINEN,TEAL,RED = 'C69A68','F8DFB9','286674','AF302C'
WILLOW,BLUE,OAK = 'CC9053','336E8F','8E4E31'
TORSO,PELVIS='Torso','Pelvis'


def _buckle(a,bone,center,normal,h,span,depth,color=BRASS):
    """A four-cornered buckle with a central pin."""
    x=V(normal).normalized()
    z=V(h).normalized()
    y=z.cross(x).normalized()
    corners=[center+y*i*span+z*j*depth for i,j in ((-1,-1),(1,-1),(1,1),(-1,1))]
    a.path(bone,color,corners,.307,5,x,closed=True)
    a.path(bone,color,[center-z*depth,center+z*depth],.239,5,x)
    a.path(bone,color,[center,center+y*(span+.372)+x*.32],.236,5,z)


def _stud(a,bone,p,axis=X,r=.75):
    a.disk(bone,BRASS,p-axis*.16,axis,r*1.18,.76,7)
    a.disk(bone,GOLD,p+axis*.285,axis,r,.25,7)


def _band(a,bone,p,axis,radius,thick,color,guide=X,n=12):
    p,axis=V(p),V(axis).normalized()
    rx,ry=(radius,radius) if isinstance(radius,(int,float)) else radius
    a.path(bone,color,[p+axis*thick*t for t in (-.50,-.42,.42,.5)],
           [(rx*s,ry*s) for s in (.913,1.,1.,.933)],n,guide,.944)


def _cord(a,bone,points,radius,color):
    a.path(bone,color,points,radius,5)


def _cross(a,bone,p,u,v,color):
    """Linen X, sunk through the cloth at the four needle holes."""
    out=u.cross(v).normalized()
    for s in (-1.,1.):
        step=u+v*s
        a.path(bone,color,[p-step-out*.24,p+out*(.11+.061*s),p+step-out*.24],
               [.121,.189,.121],4)


def _pouch(a,bone,p,turn,w,h,color=HIDE):
    p=V(p)
    a.block(bone,color,p,(5.51,w,h),turn,.39)
    a.block(bone,OIL,p+turn @ V((2.43,0.,h*.214)),(1.52,w*1.035,h*.56),turn,.2)
    a.block(bone,HIDE,p+turn @ V((3.45,0.,h*.002)),(.76,w*.294,h*.66),turn)
    _stud(a,bone,p+turn @ V((3.9,0.,-.14*h)),turn @ X,.681)


class Garment:
    def __init__(self,a,kind,dye):
        self.a,self.k,self.d=a,kind,dye
        self.militia=1<=kind<=4
        # The apron, travelling coat and waders each have their own cut.
        chest=(19.63,23.06,21.9,24.61,21.05,20.24,21.78,23.12)[kind]
        waist=(15.79,18.32,16.91,20.69,16.2,18.93,18.74,18.32)[kind]
        belly=(1.,1.06,.99,1.138,.952,1.06,1.105,1.09)[kind]
        self.profile=[
            (81.4,-.96,11.86*belly,waist+2.31),(83.3,-.86,12.55*belly,waist+3.11),
            (86.9,-.43,12.16*belly,waist+3.03),(92.7,-.41,11.74*belly,waist+1.94),
            (97.9,.13,11.07*belly,waist+.91),(101.4,.31,11.11*belly,waist+.13),
            (104.02,.21,11.03*belly,waist+.34),(105.33,.26,11.86*belly,waist+.78),
            (107.41,.23,11.55*belly,waist+.81),(111.16,.34,11.91*belly,waist+1.79),
            (115.4,.06,12.42*belly,chest-1.53),(120.88,.37,13.68,chest-.64),
            (126.4,.89,14.24,chest),(130.86,.4,13.82,chest+.78),(135.12,.17,12.52,chest+1.48),
            (138.54,.12,11.82,chest+1.05),(140.73,-.26,10.31,chest-1.81),
            (143.5,-.29,9.18,chest-6.98),(144.41,.22,7.94,8.1)]

    def fit(self,z):
        return blend(PELVIS,TORSO,ease((z-91.)/22.))

    def fold(self,t,z):
        return (.38*sin(7*t+z*.13)+.22*sin(13*t+.84*sin(z*.64)))*fade(z-107.,13.) + \
               .39*sin(.856*z+t*1.167)*fade(z-108.,7.)+.20*sin(.38*z+3*t)

    def front(self,y,z,lift=0.):
        x,a,b=profile(self.profile,z)
        f=min(.998,abs(y)/b)
        front=(1.-f**2.38)**(1./2.38)
        return V((x+(a+.23)*front+lift,y,z))

    def body(self):
        a,k,d=self.a,self.k,self.d
        def cut(i,t,p):
            offset=self.fold(t,p.z)
            if i<4:
                # Tuck the jacket into the belt through the crouched stride.
                p.x*=.917+.083*(i/3.)
                p.y*=.942+.058*(i/3.)
            p.x+=cos(t)*offset
            p.y+=sin(t)*offset
            if i<3:
                p.z+=.57*sin(3*t+.11*k)
            return p
        # Let the trousers own the fork of the stride. A full rigid coat
        # extending below this belt would saw through each advancing leg.
        jacket=[(95.02,0.,11.04,16.)]+self.profile[4:]
        a.bands([self.fit(r[0]) for r in jacket],d.coat,jacket,24,.84,cut)
        hue=TEAL if k==3 else d.hem if k==5 else INK
        a.bands(PELVIS,hue,[(79.1,-1.51,7.82,11.04),(81.9,-1.19,9.66,15.71),
                (86.3,-.62,11.33,18.01),(90.1,-.58,11.69,18.18),
                (94.41,-.45,11.17,17.22),(97.12,-.29,10.91,16.12)],16,.81)
        # Neck narrows toward the skull; the scarf moves with the shoulders.
        a.bands([TORSO,TORSO,blend(TORSO,'Head',.34),blend(TORSO,'Head',.81),'Head'],d.skin,
                [(139.,.6,8.,7.4),(144.,.62,6.76,6.37),(149.,1.,5.81,5.33),
                 (154.,1.21,5.97,5.84),(158.2,1.3,6.,6.16)],14)
        self.lapels()
        self.belt()
        self.collar()
        self.uniform()
        if self.militia:
            self.load()

    def lapels(self):
        a,k,d=self.a,self.k,self.d
        # Running placket and the opposing turned edges of a weatherproof coat.
        if k not in (6,7):
            line=[self.front(.61,z,.38) for z in (99.,103.,105.,107.,113.,119.,125.,132.,138.)]
            a.path([self.fit(p.z) for p in line],d.hem,line,(.51,1.08),6,X,.63)
            for z in (107.92,114.83,121.13,127.72):
                _stud(a,self.fit(z),self.front(.71,z,.943),X,.751)
        for s in (-1.,1.):
            def collar(u,v,h):
                z=117.62+21.2*v+u*(2.-3.*v)
                width=1.6+4.38*sin(pi*v)
                y=s*(1.8+v*10.+(u-.5)*width)
                return self.front(y,z,.63+h-.16*u)
            if k in (0,1,2,4):
                a.patch(TORSO,d.hem,collar,4,6,.71)
                _cord(a,TORSO,[collar(.86,v/7.,.1) for v in range(8)],.139,d.scarf if k==4 else HIDE)
        # A roll of coat below the belt, opened at the front over the knees.
        if k in (0,1,3,4):
            length=30. if k==0 else 19. if k==4 else 16.
            for s in (-1.,1.):
                def tail(u,v,h):
                    if self.militia:
                        # The watch cuts away the front of the coat like
                        # a riding jacket to clear a raised thigh.
                        t=1.34+1.91*u+.57*v*(1.-u)
                        z=96.4-length*v*(.18+.89*ease(u/.45)+.032*sin(7.*u+k))
                        width=(20.01 if k==1 else 22.12 if k==3 else 18.44)
                        width+=4.78*ease(v/.53)
                        depth=12.18+3.66*ease(v/.39)
                    else:
                        t=.47+2.84*u+.14*v+.28*v*(1.-u)
                        z=94.1-length*v*(.76+.28*sin(3.*u)+.044*sin(7.*u+k))
                        width,depth=20.17*(1.+.117*v),13.78*(1.+.117*v)
                    r=1.+.027*sin(18*u+v)
                    return V((cos(t)*(depth*r+h)-v*4.2,sin(t)*s*(width*r+h),z))
                bones=[blend(PELVIS,'Hem',ease(v/6.)) for v in range(7)]
                a.patch(bones,d.coat,tail,10,6,.87)
                _cord(a,'Hem',[tail(i/12,.938,.22) for i in range(13)],.306,d.hem)

    def belt(self):
        a,d,k=self.a,self.d,self.k
        _,depth,half=profile(self.profile,98.)
        _band(a,PELVIS,(.12,0.,98.),Z,(depth+1.19,half+1.04),6.74,OIL,X,18)
        _band(a,PELVIS,(.16,0.,98.2),Z,(depth+1.45,half+1.27),4.65,HIDE,X,18)
        a.block(PELVIS,OIL,(depth+1.51,0.,98.16),(1.02,9.42,5.66),bevel=.52)
        _buckle(a,PELVIS,V((depth+2.1,0.,98.16)),X,Z,3.98,2.81,GOLD if k==0 else BRASS)
        for side in (-1,1):
            turn=Matrix.Rotation(radians(side*42.),3,'Z')
            if side>0 or self.militia:
                p=V(((depth+1.5)*.86,(half+.83)*side*.702,95.3-1.46*side))
                _pouch(a,PELVIS,p,turn,10.4 if self.militia else 9.3,10.64,d.hem if k==4 else HIDE)
            if side<0:
                p=V((3.41,-26.24,91.11)) if self.militia else V((8.5,-half-1.72,91.14))
                _cord(a,[PELVIS,blend(PELVIS,'Tassel',.62),'Tassel'],
                      [V((5.98,-half+2.1,100.02)),p+Z*4.75,p],.62,HIDE)
                if k in (0,5):
                    _band(a,'Tassel',p,Z,2.67,8.5,RED if k==0 else FLAX)
                    for j in (-1.,1.):
                        a.disk('Tassel',BRASS,p+Z*j*4.43,Z,3.16,.75,9)
                    for i in range(3):
                        a.hoop('Tassel',RED if k==0 else FLAX,p+Z*(i*.79-1.),Z,2.65,.17,9,4)
                else:
                    a.hoop('Tassel',BRASS,p,V((1.,-.82,0.)),2.74,.434,11)
                    for i in (-1,1):
                        _cord(a,'Tassel',[p+V((i,i,-1.82)),p+V((i*1.37,i*1.26,-8.1))],.48,STEEL)
                        a.block('Tassel',STEEL,p+V((i*1.37+.52,i*1.26,-7.49)),(2.17,.91,1.63))

    def collar(self):
        a,k,d=self.a,self.k,self.d
        width=(15.06,14.93,15.37,15.24,15.79,15.11,14.59,14.41)[k]
        length=(22.,12.,17.,9.,22.,19.,12.,13.)[k]
        rings=[]
        for i,(z,r) in enumerate(((132.8,.82),(134.4,.94),(136.,1.),(137.7,.957),
                             (138.8,1.028),(141.1,1.008),(142.5,.874),(143.2,.96),
                             (145.3,.925),(146.9,.826),(147.11,.692),(146.41,.51))):
            row=[]
            for j in range(22):
                t=tau*j/22
                c=cos(t)
                wear=.28*sin(5.*t+.16*z)+.16*cos(7.*t+.5*z)
                x=1.28+(width*r+wear-.38)*c
                y=(width*r+wear+.97)*sin(t)
                sag=-1.63*c+.71*sin(2*t+.42*z)+.41*sin(t+.12*z)
                row.append(V((x,y,z+sag+1.17)))
            rings.append(row)
        a.loft(TORSO,d.scarf,rings)
        if k in (3,5,6,7):
            center=V((width+1.08,1.,138.17))
            if k==5:
                a.hoop('Drape',GOLD,center+X*.45,X,2.95,.386,15)
                for i in (-1.,1.):
                    _cord(a,'Drape',[center+V((.61,1.05*i,2.4)),center+V((.58,-1.05*i,-2.3))],.173,TEAL)
                _stud(a,'Drape',center+X*.79,X,.85)
            elif k==6:
                for s in (-1.,1.):
                    p=center+V((1.67,0.,0.))
                    a.path('Drape',RED,[p,p+V((-.777,2.41*s,.23)),p+V((-1.1,4.36*s,.36))],
                           [(1.17,1.36),(1.34,2.42),(.94,2.54)],6,X)
                _stud(a,'Drape',center+X*2.87,X,.92)
            else:
                a.block('Drape',OIL,center-X*.19,(1.83,8.47,3.99),bevel=.45)
                _buckle(a,'Drape',center+X*.68,X,Z,3.92,1.79,STEEL)
            return
        p=V((width*.98,6.2,138.04))
        a.ball(TORSO,d.scarf,p,(4.19,4.6,4.11),9,5,power=.84)
        for j in (-1.,1.):
            q=V((15.12,7.34+j*2.6,137.-length*(.86+.15*j)))
            a.path([TORSO,blend(TORSO,'Drape',.36),'Drape','Drape'],d.scarf,
                   [p,p.lerp(q,.27)+V((1.31,.45*j,0)),p.lerp(q,.72)+V((.74,j,0)),q],
                   [(1.52,2.86),(1.31,3.16),(1.06,2.56),(.83,2.84)],8,X,.66)
            _cord(a,'Drape',[q+V((.74,y,1.05+.12*j*y)) for y in (-2.,0.,2.)],.17,FLAX)
        if k in (0,2,4):
            turn=Matrix.Rotation(.51,3,'Z') @ Matrix.Rotation(.71,3,'X')
            center=p+turn @ V((3.97,0.,0.))
            a.block(TORSO,GOLD,center,(1.38,5.112,5.112),turn)
            a.block(TORSO,TEAL if k!=4 else d.coat,center+turn @ X*.843,(.67,3.87,3.87),turn)
            a.disk(TORSO,GOLD,center+turn @ X*1.278,turn @ X,.622,.31,9)

    def uniform(self):
        a,k,d=self.a,self.k,self.d
        if k in (0,1,2,4):
            # The satchel strap is shaped over the breast panels so it
            # can lift and settle during the walk without cutting the coat.
            line=[self.front(13.28-29.81*t,99.+39.73*t,1.27+.54*sin(pi*t))
                  for t in (0.,.12,.24,.34,.47,.6,.73,.84,.94,1.)]
            a.path([self.fit(p.z) for p in line],HIDE,line,(.633,2.157),8,X,.47)
            _cord(a,[self.fit(p.z) for p in line],[p+V((.597,-1.28,-.82)) for p in line],.116,OIL)
            direction=(line[7]-line[5]).normalized()
            _buckle(a,TORSO,line[6]+X*.76,X,direction,2.49,2.19)
            for p,q in zip(line[1:8],line[2:9]):
                for t in (.15,.53):
                    r=V((.63,1.17,.87))
                    u,v=p.lerp(q,t)+r,p.lerp(q,t+.18)+r
                    a.path([self.fit(x.z) for x in (u,v)],FLAX,[u-X*.23,v],.118,4)
            if k==0:
                for i in range(2):
                    p=line[5].lerp(line[4],.28+.44*i)
                    _stud(a,TORSO,p+X*.726,X,.54)
        if k in (3,5,6,7):
            # The fish vendor's oilskin, cook's linen and cobbler's hide
            # have different cuts. Keep a seated lap clear of the knee.
            short=k==5
            apron=TEAL if k==3 else HIDE if k in (5,7) else LINEN
            def work(u,v,h):
                z=132.42-v*(42.12 if short else 58.12)+.32*sin(16*u+v)
                width=9.71+5.28*ease((v-.26)/.46)
                y=(2.*u-1.)*width
                x,a0,b=profile(self.profile,z)
                lift=.43*sin(14.*u+v*.78)+1.71+2.4*ease((v-.3)/.16)
                if not short:
                    lift+=(3.4+4.*abs(2.*u-1.))*ease((v-.65)/.32)
                return V((x+a0*(1.-.53*(y/b)**2)+lift+h,y,z))
            weights=[self.fit(work(.5,i/10,0.).z) for i in range(11)]
            a.patch(weights,apron,work,8,10,1.01)
            for s in (-1.,1.):
                p=work(.5+.38*s,.03,.33)
                a.path(TORSO,apron,[p,V((13.43,10.31*s,137.15)),V((3.17,11.43*s,143.64))],
                       (.92,1.86),6,X)
                _stud(a,TORSO,p,X,.766)
            edge=RED if k==6 else OIL
            for v in (.89,.948):
                _cord(a,PELVIS,[work(i/12,v,.186) for i in range(13)],.293,edge)
            for u in (.05,.95):
                _cord(a,weights,[work(u,i/10,.172) for i in range(11)],.238,edge)
            if k!=7:
                def pocket(u,v,h):
                    return work(.19+.62*u,.223+.194*v,h+.57+.36*sin(pi*u))
                a.patch(TORSO,apron,pocket,6,4,.973)
                _cord(a,TORSO,[pocket(i/8,.126,.286) for i in range(9)],.291,edge)
            if k==7:
                for j in range(3):
                    p=work(.52+j*.149,.249,.67)
                    _cord(a,TORSO,[p-Z*5.47,p+Z*2.7],.74,OAK if j!=1 else BLUE)
                    _cord(a,TORSO,[p+Z*2.7,p+V((.22,.32,7.46))],.391,STEEL)
                _cord(a,TORSO,[work(u,.26,1.59) for u in (.44,.61,.72,.91)],.704,OIL)
        if k==5:
            for i in range(3):
                p=V((16.71-i*.194,2.43+i*1.61,122.37+.34*i))
                a.disk(TORSO,FLAX,p,Y,1.83,1.71,9)

    def load(self):
        a,k,d=self.a,self.k,self.d
        a.block(TORSO,d.hem,(-16.,0.,121.),(11.8,32.3,34.6),bevel=.34)
        a.block(TORSO,HIDE,(-21.1,0.,127.82),(5.21,33.5,12.93),bevel=.48)
        a.path(TORSO,d.coat,[(-18.,-20.,136.),(-18.,-17.,136.),(-18.,17.,136.),(-18.,20.,136.)],
               [5.11,6.26,6.36,5.21],12,X)
        for s in (-1.,1.):
            _band(a,TORSO,(-18.,10.81*s,136.),Y,6.59,3.32,HIDE)
            a.block(TORSO,OIL,(-23.24,10.84*s,120.86),(2.36,3.36,30.51))
            _buckle(a,TORSO,V((-24.57,10.84*s,122.36)),-X,Z,2.04,2.36)
            # The roll is stitched through the tab, then riveted at the toe.
            _cross(a,TORSO,V((-24.42,10.84*s,128.49)),-Y*.84,Z*1.01,FLAX)
            _stud(a,TORSO,V((-24.52,10.84*s,107.88)),-X,.49)
            for i in range(3):
                p=V((-23.72,s*(1.61+2.44*i),122.07))
                a.path(TORSO,FLAX,[p+X*.06,p+Y*1.37*s],.104,4)
        if k==1:
            # Stave hammer through a split-hide frog. A spare barrel hoop
            # is bent around the head where its wooden wedge came loose.
            top=V((-26.1,-9.37,129.))
            toe=V((-26.1,-12.61,106.))
            a.path(TORSO,OAK,[toe,toe.lerp(top,.16),top],(1.51,1.74),8)
            a.block(TORSO,STEEL,(-26.1,-8.58,129.5),(6.3,13.11,5.91),bevel=.42)
            a.block(TORSO,BRASS,(-26.1,-9.37,129.5),(6.54,2.31,6.21),bevel=.52)
            _stud(a,TORSO,top-X*3.23,-X,.83)
            for i in (-1.,1.):
                a.disk(TORSO,INK,(-26.1,-8.58+6.63*i,129.5),Y,(3.16,2.96),1.19,8,X)
            loop=toe.lerp(top,.49)
            a.path(TORSO,HIDE,[loop+V((x,y,0.)) for x,y in
                   ((5.13,-3.11),(-1.11,-2.47),(-2.31,0.),(-1.11,2.47),(5.13,3.11))],
                   (.57,2.46),6,X,.68)
            _cross(a,TORSO,loop-X*2.86,-Y*.71,Z*1.06,FLAX)
            p=V((-22.14,2.71,113.41))
            a.block(TORSO,HIDE,p,(1.27,8.43,8.43),Matrix.Rotation(.41,3,'X'))
            for i in (-1.,0.,1.):
                _cross(a,TORSO,p+V((-.63,1.87*i,.77*i)),-Y*.57,Z*1.29,d.scarf)
        elif k==2:
            # Nested copper turns. Tie them through both load straps so
            # even under a head-on view this reads as a coil of line.
            for i in range(3):
                wire=[]
                for j in range(22):
                    t=tau*j/22
                    r=6.37+1.74*i+.22*cos(3.*t+.84*i)
                    wire.append(V((-25.34-.29*sin(t*2.+.31*i),r*1.16*cos(t),115.88+r*sin(t))))
                a.path(TORSO,[BRASS,OAK,BRASS][i],wire,.841,5,X,closed=True)
            for s in (-1.,1.):
                p=V((-24.79,s*9.58,116.34+1.11*s))
                a.block(TORSO,d.scarf,p,(4.63,6.59,3.41),bevel=.34)
                for sign in (-1.,1.):
                    a.block(TORSO,HIDE,p+Y*(sign*2.04),(4.96,.76,3.87),bevel=.49)
                _cross(a,TORSO,p-X*2.31,-Y*1.01,Z*.93,LINEN)
            _cord(a,TORSO,[(-25.,-1.8,109.71),(-25.4,3.92,111.13),
                           (-25.7,4.44,114.82),(-25.3,3.16,116.61)],.74,BRASS)
            a.disk(TORSO,STEEL,(-25.28,2.86,116.91),V((0.,-.51,1.)),1.23,2.71,7)
        elif k==3:
            # A strip of broken net, with the one red cork nearest the catch.
            def line(y):
                return V((-25.07,y,113.18+.039*y+.024*y*y))
            _cord(a,TORSO,[V((-21.,-14.1,121.))]+[line(i*4.89) for i in range(-3,4)]+
                  [V((-21.,14.1,121.))],.47,FLAX)
            for s in (-1.,1.):
                for j in range(3):
                    y=s*(j*6.21-9.48)
                    _cord(a,TORSO,[line(y),line(y+3.11*s)+V((1.,0.,-4.)),
                                  V((-21.42,y+6.24*s,105.72))],.24,FLAX)
            for i in range(5):
                p=line((i-2)*6.31)
                z=V((0.,1.,.039+.048*p.y))
                a.ball(TORSO,RED if i==2 else GOLD,p,(2.28,2.83,3.15),8,5,
                       Matrix.Rotation(.36*sin(i*2.),3,'X'))
                a.disk(TORSO,LINEN,p+z*.36,z,(2.32,3.19),.77,9,X)
        else:
            # Waxed folio, folded chart and the matching compass rose
            # worn on the watch cap. The map stays inside its flap.
            a.block(TORSO,TEAL,(-24.48,0.,116.11),(5.81,15.17,18.36))
            a.block(TORSO,LINEN,(-25.52,0.,124.12),(1.79,13.41,7.38),Matrix.Rotation(.08,3,'X'))
            for i in (-1.,1.):
                a.block(TORSO,FLAX,(-26.37,3.74*i,126.43),(.47,1.32,3.11),Matrix.Rotation(.08,3,'X'))
            a.block(TORSO,d.coat,(-27.12,0.,120.11),(2.63,15.91,8.77),bevel=.48)
            a.block(TORSO,HIDE,(-28.43,0.,116.93),(.97,3.82,8.71))
            a.disk(TORSO,GOLD,(-29.08,0.,115.04),-X,2.71,1.11,8)
            a.disk(TORSO,TEAL,(-29.68,0.,115.04),-X,2.12,.37,12)
            a.block(TORSO,LINEN,(-29.88,0.,115.04),(.31,1.73,1.73),Matrix.Rotation(.78,3,'X'))
            for s in (-1.,1.):
                _cross(a,TORSO,V((-28.47,s*5.36,117.62)),-Y*.87,Z*.91,FLAX)

    def arm(self,side):
        """Model both halves against the measured arm solver. The elbow
        lining joins at the hinge so extreme work poses retain their volume."""
        a,k,d,s=self.a,self.k,self.d,K._sign(side)
        shoulder,elbow,wrist=K.limb(k,side)[4:]
        upper,fore='UpperArm'+side,'Forearm'+side
        u=(elbow-shoulder).normalized()
        v=(wrist-elbow).normalized()
        scale=(.935,1.084,.965,1.078,.934,.984,.95,1.096)[k]
        def sleeve(joint,p,q,rings,guide,fill):
            axis=(q-p).normalized()
            x,y=plane(axis,guide)
            path=[]
            colors=[]
            for i,(h,r,c) in enumerate(rings):
                ring=[]
                for j in range(12):
                    t=tau*j/12
                    offset=(.28*sin(t*3.+h*.23)+.19*sin(5.*t+h*.38))*fade(h-20.,11.)
                    drag=.84*sin(t+.31*h)*fade(h-21.,9.)
                    ring.append(p+axis*(h+drag)+(x*cos(t)+y*sin(t))*(r*scale+offset))
                colors.append(c or fill)
                path.append(ring)
            a.loft(joint,colors,path)
        sleeve(upper,shoulder,elbow,
               ((-8.,2.26,None),(-6.89,5.25,None),(-4.18,8.42,None),
                (-.23,9.52,None),(4.23,9.27,None),(9.74,8.53,None),(15.5,8.14,None),
                (18.91,8.34,None),(20.47,7.39,None),(21.88,7.83,None),(23.32,7.41,None),
                (26.91,7.79,None),(30.47,7.22,d.hem),(34.61,6.31,d.hem),(37.49,4.27,d.hem)),
               X,d.coat)
        a.ball(blend(upper,fore,.52),d.hem,elbow,(6.52*scale,6.65*scale,6.74*scale),10,5)
        # The two bands on the coat mark service at the bell.
        _band(a,upper,shoulder+u*12.73,u,8.95*scale,3.7,d.hem)
        if k in (0,1,2,3,4):
            front,across=plane(u)
            across=-across  # u descends, so the epaulette faces away from the chest
            for j in (0.,1.):
                _cord(a,upper,[shoulder+u*(11.95+1.63*j)+(front*cos(t)+across*s*sin(t))*9.05*scale
                    for t in (.52,.77,1.06,1.41,1.72)],.368,GOLD if k==0 else d.scarf)
            # The pad is cut on the same bias as the sleeve. A line of
            # brass tacks and an offset seam show the edge of the lining.
            cap=HIDE if k in (1,3) else d.hem
            a.path(upper,[cap]*5+[OIL,cap],
                   [shoulder+u*x for x in (-8.34,-7.2,-4.14,-.27,3.27,4.13,4.46)],
                   [r*scale for r in (2.34,5.48,8.97,9.99,9.92,9.77,8.74)],14,X)
            for q in (front*.949+across*.307*s,across*.946*s-front*.31):
                _stud(a,upper,shoulder+u*.32+q*9.98*scale,q,.713)
            def pad(t,h):
                r=9.94*cos(pi/14)/cos(t%(tau/14)-pi/14)
                return shoulder+u*h+(front*cos(t)+across*s*sin(t))*r*scale
            for i in range(7):
                t=.07+i*.298
                _cord(a,upper,[pad(t,2.36),pad(t+.168,2.39)],.135,FLAX)
            if self.militia and s>0.:
                # Old split along the front shoulder, held with uneven
                # saddle stitches. The lower edge runs into a double seam.
                t=.84+.09*k
                scar=[pad(t+.063*sin(j*1.7),2.53-j*1.16) for j in range(5)]
                _cord(a,upper,scar,.218,OIL)
                for i,p in enumerate(scar[1:4]):
                    v0=p-shoulder
                    n=(v0-u*v0.dot(u)).normalized()
                    across1=u.cross(n)
                    a.path(upper,FLAX,[p-across1*1.19-n*.52-u*.21,p+n*.16,
                           p+across1*.93-n*.49+u*.24],.153,4)
        if k in (6,7):
            # Jo's sleeves and Bram's sleeves are rolled away from their tools.
            sleeve(fore,elbow,wrist,((-.33,5.01,None),(3.7,6.59,None),(9.21,6.39,None),
                   (14.19,5.43,None),(21.81,4.39,None),(28.14,3.49,None),(32.,3.24,None)),Y,d.skin)
            _band(a,fore,elbow+v*5.11,v,7.19*scale,8.4,d.hem,Y)
            _band(a,fore,elbow+v*8.99,v,7.58*scale,2.99,d.coat,Y)
            _band(a,fore,elbow+v*26.66,v,4.25*scale,3.15,HIDE,Y)
            if k==7:
                a.path([fore,fore,blend(fore,'Wrist'+side,.53)],HIDE,
                       [wrist-v*4.,wrist-v*.76,wrist+v*2.67],
                       [(4.26,4.47),(4.15,4.37),(3.27,3.74)],9,Y)
        else:
            fit=.871 if k==0 else 1.
            sleeve(fore,elbow,wrist,
                   ((-1.74,5.11,None),(3.04,6.44,None),(6.68,6.99,None),(9.89,6.77,None),
                    (15.4,6.45,None),(18.19,6.78*fit,None),(19.48,6.11*fit,None),
                    (22.,5.79*fit,d.hem),(24.19,5.44*fit,d.hem),
                    (29.94,4.62*fit,d.hem),(31.4,3.91*fit,d.hem)),Y,
                   d.hem if k==0 else d.coat)
            _band(a,fore,elbow+v*24.6,v,5.88*scale*fit,7.81,HIDE,Y)
            _band(a,fore,elbow+v*21.17,v,6.37*scale*fit,1.66,d.scarf,Y)
            if k==0 and side=='R':
                out=plane(v,Z)[0]
                for i in range(3):
                    a.hoop(fore,RED,elbow+v*(24.+i*1.16),v,4.94,.389,12)
                p=elbow+v*25.38+out*5.07
                a.ball(fore,RED,p,(1.38,1.54,1.24),8,4)
                _cord(a,fore,[p,p-v*2.86+out*1.49,p-v*4.84+out*.98],.34,RED)
                _stud(a,fore,p-v*4.84+out*.98,out,.736)
        self.hand(side,wrist,v)

    def hand(self,side,p,v):
        a,k,d,s=self.a,self.k,self.d,K._sign(side)
        glove=self.militia or k==7
        color=HIDE if glove else d.skin
        wrist,fingers,thumb='Wrist'+side,'Finger'+side,'Thumb'+side
        palm=[p+X*x for x in (-1.67,.18,2.69,4.18,6.11,7.22,7.89)]
        a.path([blend('Forearm'+side,wrist,.57),wrist,wrist,wrist,wrist,
                blend(wrist,fingers,.16),blend(wrist,fingers,.24)],color,palm,
               [(1.96,2.87),(2.01,3.1),(2.16,3.71),(2.06,4.08),(1.88,4.14),
                (1.55,3.77),(.88,3.25)],10,Y,.712)
        # Model the phalanges around a 35 mm handle, then unwind the
        # metacarpals to the rig's neutral handshake position.
        hinge=K.landmarks(k)[fingers]
        unwind=Matrix.Rotation(radians(55.*s),3,'Z')
        for i in range(4):
            z=(1.5-i)*1.89
            short=(.08,0.,.11,.54)[i]
            root=V((7.15-short,.14,z))
            coords=(root,root+V((.91,.86,0.)),V((9.19-short,2.54,z)),
                    V((9.14-short,3.22,z)),V((8.2-short,4.69,z*.97)),
                    V((7.55-short,5.07,z*.94)),V((5.96+short,5.31-short,z*.935)),
                    V((5.34+short,5.14-short,z*.927)))
            path=[hinge+unwind @ (p+V((q.x,-s*q.y,q.z))-hinge) for q in coords]
            size=1.-.154*short
            a.path([blend(wrist,fingers,.37),blend(wrist,fingers,.87)]+[fingers]*6,
                   color,path,[r*size for r in (.97,.944,.869,.932,.819,.841,.779,.35)],7,Z)
        path=[p+V((x,-s*y,z)) for x,y,z in
              ((1.18,.62,1.72),(2.3,1.47,2.66),(3.7,2.04,3.34),(5.35,2.82,3.42),
               (6.19,3.01,3.15),(7.24,3.18,2.57),(7.66,3.1,2.25))]
        a.path([wrist,blend(wrist,thumb,.44),thumb,thumb,thumb,thumb,thumb],color,path,
               [1.59,1.94,1.41,1.19,1.14,1.,.57],8,Z)
        if glove:
            a.ball(wrist,OIL,p+V((4.35,1.87*s,.06)),(2.89,.49,3.21),9,4,power=.71)

    def leg(self,side):
        a,k,d,s=self.a,self.k,self.d,K._sign(side)
        hip,knee,ankle,boot=K.limb(k,side)[:4]
        thigh,shin,shoe='Thigh'+side,'Shin'+side,'Foot'+side
        u=(knee-hip).normalized()
        v=(ankle-knee).normalized()
        scale=(.94,1.062,.973,1.13,.98,1.018,1.,1.091)[k]
        hue=TEAL if k==3 else d.hem if k==5 else INK
        path=[hip+u*t for t in (-5.,-1.,9.,18.,26.,27.8,29.3,34.3,38.,41.,44.5)]
        a.path([blend(PELVIS,thigh,.62),blend(PELVIS,thigh,.86)]+[thigh]*9,
               hue,path,[(r*scale,r*.94*scale) for r in (8.32,10.9,10.45,9.79,8.54,8.77,
               8.13,8.59,8.17,7.87,5.86)],12,X,.894)
        a.ball(blend(thigh,shin,.52),hue,knee,(7.43,7.18,7.67),10,5)
        _band(a,thigh,hip+u*35.,u,8.79*scale,4.12,HIDE)
        if self.militia or (k==0 and s<0.) or k==7:
            p=knee+X*6.39-u*1.61
            a.ball(thigh,OIL,p,(3.77,7.15,8.4),10,5,power=.662)
            a.ball(thigh,STEEL if self.militia else HIDE,p+X*2.46,(2.07,5.81,6.47),9,5,power=.674)
            _stud(a,thigh,p+X*4.47,X,.826)
        if s>0 and k in (0,1,2,4):
            p=hip+u*17.6+Y*(9.1*scale)
            _band(a,thigh,hip+u*17.81,u,10.41*scale,4.27,HIDE)
            _pouch(a,thigh,p,Matrix.Rotation(1.31,3,'Z'),10.3,13.1,d.hem)
        if k in (0,5,7):
            out=plane(u,X*.8+Y*.6*s)[0]
            lateral=out.cross(u)
            p=hip+u*24.04+out*8.77*scale
            turn=Matrix((out,lateral,-u)).transposed()
            a.block(thigh,HIDE if k==7 else d.hem,p,(1.13,5.33,6.03),turn,.62)
            for i in range(3):
                r=p+u*(i-1.)*1.27+out*.567
                _cross(a,thigh,r,lateral*1.32,-u*.53,BLUE if k==7 else FLAX)
        willow=k==7 and s<0.
        if willow:
            a.path(shin,WILLOW,[knee+v*t for t in (0.,4.76,9.23,18.59,28.33,38.61,42.6)],
                   [7.77,8.21,6.11,4.14,3.11,3.41,3.57],10)
            for i in (-1.,1.):
                line=[knee+v*t+Y*i*r+X*.94 for t,r in ((4.,7.4),(11.,5.51),(22.,4.12),(36.,3.69),(42.,3.86))]
                a.path(shin,BRASS,line,(1.31,.724),7,X,.63)
                _stud(a,shin,line[-1],Y*i,1.33)
            _band(a,shin,knee+v*10.3,v,6.85,5.9,BLUE)
            _band(a,shin,knee+v*32.91,v,4.42,4.1,BLUE)
            _buckle(a,shin,knee+v*10.2+X*6.85,X,v,2.69,2.2)
        else:
            a.path(shin,hue,[knee+v*t for t in (-2.,3.7,8.36,11.77,13.6,18.16)],
                   [6.,7.53,7.86,7.34,7.88,6.94],11)
            a.path(shin,HIDE,[knee+v*t for t in (12.1,12.88,14.58,20.1,28.46,35.6,39.32,42.3)],
                   [7.05,8.03,7.83,7.2,6.2,6.14,6.3,5.26],11)
            _band(a,shin,knee+v*14.41,v,8.53,4.91,OIL)
            _band(a,shin,knee+v*34.51,v,6.82,3.32,OIL)
            for i in range(3):
                pos=knee+v*(21.66+3.45*i)+X*(7.16-i*.23)
                _cord(a,shin,[pos+Y*y-v*(.48*y*(-1)**i) for y in (-2.87,2.88)],.392,
                      BLUE if k==7 else BRASS)
                _cord(a,shin,[pos+Y*y+v*(.48*y*(-1)**i)+X*.204 for y in (-2.87,2.88)],.284,
                      BLUE if k==7 else HIDE)
                for sign in (-1.,1.):
                    a.disk(shin,BRASS,pos+Y*sign*2.89-v*(.48*sign*2.89*(-1)**i),X,.584,.431,7)
        for x,y,w,h,thick,yaw in K.sole(k,side):
            p=boot+V((x,y,-K.SOLE_HEIGHT[k]+thick*.5))
            a.disk(shoe,BLACK,p,Z,(w*.5,h*.5),thick,14,X)
        # Keep all bulk above the heel and toe contact envelope.
        a.path(shoe,HIDE,[boot+V((x,0.,z)) for x,z in
               ((-7.33,1.),(-5.,1.4),(0.,1.86),(6.,1.03),(12.9,.12),(17.28,-.69),(18.88,-.73))],
               [(3.37,4.39),(5.99,6.94),(6.83,7.68),(6.49,6.55),(6.48,5.29),
                (5.53,4.41),(2.65,2.92)],10,Y,.81)
        a.path(shoe,BLUE if willow else OIL,[boot+V((x,0.,z)) for x,z in
               ((11.78,.42),(13.3,.21),(17.52,-.61),(19.28,-.77))],
               [(6.62,5.27),(6.79,5.45),(5.68,4.41),(2.81,2.94)],10,Y,.758)


def _tools(a,k):
    tool,carry='Tool','Carry'
    if k==0:
        # A wet ledger, a marked-out entry and a thread from the ferry.
        a.block(tool,TEAL,(0.,0.,-1.27),(23.9,35.8,1.21))
        a.disk(tool,HIDE,(0.,0.,-.093),X,1.54,23.97,10)
        for s in (-1.,1.):
            roll=Matrix.Rotation(radians(-s*4.),3,'X')
            a.block(tool,FLAX,(0.,8.97*s,-.18),(22.5,16.18,1.62),roll)
            a.block(tool,LINEN,(0.,8.94*s,.63),(22.12,15.88,.68),roll)
            for j in range(6):
                u=1.72+4.43*((j*7)%5)/6.
                a.block(tool,INK,(7.96-2.7*j,(u+5.06)*s,1.58-.071*u),(.31,9.87,.123),roll)
            a.block(tool,RED,(-2.98,s*8.71,1.12),(.413,11.73,.176),roll)
        a.block(tool,LINEN,(-5.3,11.18,1.37),(7.46,6.67,.339),Matrix.Rotation(.26,3,'Z'))
        a.disk(tool,RED,(-6.37,11.41,1.82),Z,1.63,.56,9)
        _cord(a,tool,[(-3.,.1,1.54),(-10.1,.28,1.61),(-12.31,.36,1.18),(-12.91,1.41,-4.13)],.322,RED)
    elif k==5:
        # Knot centres move as one net. The red shuttle passes under the
        # far edge independently, as the motion's second attachment frame.
        _cord(a,tool,[(0.,-18.77,0.),(0.,18.77,0.)],.791,FLAX)
        _cord(a,tool,[(-4.,-18.77,-17.6),(-4.,18.77,-17.6)],.611,FLAX)
        for i in range(5):
            y=(i-2)*5.88
            for s in (-1.,1.):
                _cord(a,tool,[(0.,y-3.1*s,0.),(-4.,y+3.1*s,-17.61)],.304,FLAX)
            a.ball(tool,RED if i==2 else GOLD,(.48,y,0.),(1.86,2.46,1.65),8,4)
            a.ball(tool,HIDE,(-2.12,y,-8.81),(.68,.79,.71),6,3)
        a.path(carry,RED,[(0.,y,0.) for y in (-9.71,-7.99,-5.,4.12,8.4,9.67)],
               [.33,1.66,1.41,1.63,1.56,.49],8)
        _band(a,carry,(0.,-6.46,0.),Y,1.89,3.21,FLAX)
    elif k==6:
        # Blue bowl and the second spoon. The little worn marks on the
        # lip are the short, short, long, short rhythm of Jo's song.
        a.path(tool,OAK,[(0.,0.,z) for z in (-33.,-29.,-22.,-12.,4.,9.)],
               [1.08,1.41,1.11,1.34,1.42,1.76],8)
        a.ball(tool,OAK,(-.2,0.,-31.32),(4.27,2.07,6.66),10,5)
        a.ball(tool,HIDE,(-.14,1.42,-31.79),(3.24,.96,5.34),9,5)
        a.bands(carry,[BLUE]*5+[LINEN]*3+[BLUE]*3,
                [(0.,0.,4.35,4.35),(.53,0.,4.99,4.99),(1.6,0.,6.2,6.2),
                 (3.82,0.,7.87,7.87),(5.39,0.,8.22,8.22),(6.16,0.,8.55,8.55),
                 (6.67,0.,8.36,8.36),(6.52,0.,7.81,7.81),(5.92,0.,7.73,7.73),
                 (3.62,0.,6.93,6.93),(1.16,0.,3.63,3.63)],18)
        a.disk(carry,GOLD,(0.,0.,5.23),Z,7.68,.21,16)
        for j in range(4):
            t=.21*j+.1
            length=1.61 if j==2 else .73
            _cord(a,carry,[(8.42*cos(t),8.42*sin(t),z) for z in (5.98,5.98-length)],.174,FLAX)
    elif k==7:
        # The two-handle drawknife rests on the gate timber between strokes.
        a.block(tool,STEEL,(0.,0.,0.),(8.62,35.9,2.51),bevel=.28)
        a.block(tool,'A4ADB0',(-3.84,0.,.184),(1.94,33.24,1.14),Matrix.Rotation(-.33,3,'Y'))
        for s in (-1.,1.):
            a.path(tool,STEEL,[(0.,15.1*s,0.),(0.,16.3*s,7.1),(0.,17.4*s,8.6),(0.,21.1*s,8.6)],
                   1.631,8)
            _band(a,tool,(0.,22.1*s,8.6),Y,1.68,14.4,HIDE)
            for i in (-1.,1.):
                a.disk(tool,BRASS,(0.,22.1*s+i*5.7,8.6),Y,2.16,.99,8)


def build(art,kind,dye):
    coat=Garment(art,kind,dye)
    coat.body()
    for side in ('L','R'):
        coat.arm(side)
        coat.leg(side)
    _tools(art,kind)
