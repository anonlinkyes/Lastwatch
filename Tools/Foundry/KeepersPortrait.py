"""Face studies, hair and signature headwear for the eight Mercy rigs."""
from math import cos, sin, sqrt, exp, pi, tau, radians
from mathutils import Vector as V, Matrix

if __package__:
    from .FoesSculpt import X, Y, Z, fade, ease, sat, blend, profile, smooth
else:
    from FoesSculpt import X, Y, Z, fade, ease, sat, blend, profile, smooth


EYE = 163.2
INK,LINEN,GOLD,COPPER = '271C25','F8DFB9','EAB358','B36A3E'
STEEL,SEA,RED,LEATHER = '516674','286674','AF302C','603927'
SCLERA,WHITE = 'DBC7B4','FFF7DB'
HEAD = 'Head'

# Each row is the vertical offset from the eye, the cranial centre and
# the section's forward and lateral radii. The nose bridge, orbital rim,
# temples, malar arch, jaw and lip roll are shaped within the same skin.
FACE = (
    (-12.37,7.7,1.78,1.89),(-11.98,7.33,3.76,3.2),(-11.24,6.32,5.67,4.49),
    (-10.51,5.38,6.88,5.46),(-9.64,4.53,7.56,6.15),(-8.76,3.87,8.46,6.83),
    (-8.11,3.34,9.18,7.28),(-7.62,2.91,9.69,7.54),(-7.3,2.8,9.81,7.67),
    (-6.82,2.61,10.06,7.83),(-6.11,2.44,10.22,8.07),(-5.4,2.31,10.3,8.26),
    (-5.08,2.24,10.39,8.36),(-4.76,2.2,10.44,8.44),(-4.37,2.17,10.5,8.53),
    (-3.95,2.14,10.56,8.62),(-3.4,2.08,10.65,8.77),(-2.75,2.0,10.79,8.88),
    (-1.96,1.94,10.96,8.96),(-1.26,1.9,11.04,8.93),(-.72,1.9,11.04,8.83),
    (0.,1.9,11.12,8.72),(.63,1.89,11.13,8.67),(1.19,1.85,11.14,8.66),
    (1.95,1.83,11.12,8.63),(2.83,1.82,11.02,8.61),(4.31,1.68,10.95,8.56),
    (5.9,1.53,10.64,8.36),(7.57,1.39,10.17,8.03),(8.83,1.21,9.58,7.54),
    (10.6,1.,7.98,6.7),(11.92,.86,6.14,5.1),(12.89,.8,3.91,3.2),(13.27,.82,2.1,1.7))

# Skull width, jaw, chin, nose length and breadth, cheekbones, relative eye
# spacing, visible aperture, cant and resting brow. No two masks coincide.
CAST = (
    (.994,.884,.24,1.84,.946,.91,3.43,.682,.27,1.96),
    (1.071,1.13,.34,2.06,1.28,.55,3.58,.624,.03,1.58),
    (.983,1.042,.61,1.62,1.26,.77,3.43,.643,.51,2.07),
    (1.024,.912,.28,2.63,1.21,.38,3.41,.513,-.14,1.54),
    (.965,1.075,.37,2.28,.87,.941,3.24,.598,.41,1.64),
    (.992,1.094,-.27,2.27,1.012,.47,3.21,.518,-.32,1.72),
    (1.075,1.013,.021,1.39,1.356,1.089,3.61,.78,.122,2.19),
    (1.087,1.118,.54,2.36,1.181,.54,3.71,.701,.19,1.54))

# Chin length, cheek breadth, hollow below the cheek, tip position,
# opening width, lip roll, upper-lip level, resting expression and bias.
FEATURE = (
    ( .16, .058,-.029, .09,2.49,.96,-7.23, .226,-.126),
    (-.31,-.012, .031,-.17,2.69,.91,-7.35,-.077, .087),
    (1.23, .069,-.094, .19,3.04,1.22,-7.32,.123,-.042),
    ( .94,-.023,-.065,-.64,2.91,.87,-7.76,-.201,-.076),
    ( .59, .011,-.082,-.04,2.46,.83,-7.48,-.118, .219),
    (1.14, .015, .057,-.55,2.26,.82,-7.73,-.235,-.142),
    (-1.03,.056, .036, .42,2.81,1.32,-6.94,.45, .167),
    ( .48, .027, .031,-.17,2.93,1.07,-7.45,.29, .203))


class Mask:
    def __init__(self, art, kind, dye):
        self.art,self.kind,self.dye=art,kind,dye
        (self.width,jaw,self.chin,self.nose,self.bridge,self.cheek,self.separation,
         self.aperture,self.cant,self.brow)=CAST[kind]
        self.old=kind in (3,5)
        self.beard=kind in (1,3,7)
        length,cheek,hollow,self.tip,*_=FEATURE[kind]
        self.rows=[]
        for z,x,a,b in FACE:
            low=ease((-z-1.4)/8.8)
            width=b*self.width*(1.+(jaw-1.)*low+cheek*fade(z+2.46,2.18)+hollow*fade(z+6.16,1.91))
            self.rows.append((z-length*ease((-z-7.6)/4.87),x,a,width))

    def relief(self,y,z):
        cheek=abs(y)
        delta=cheek-self.separation
        socket=fade(delta,2.12)*fade(z-.1,1.25)
        brow=fade(delta,2.54)*fade(z-1.67-.12*delta,.86)
        # Slight asymmetry from a healed bend in the bridge.
        drift=(-.16,.19,.04,.32,.10,-.14,.04,-.17)[self.kind]
        dy=(y-drift*fade(z+3.5,2.8))/self.bridge
        nose=self.nose*(.81*fade(z+2.41-self.tip*.41,3.6)*fade(dy,1.13)+
                        .802*fade(z+4.01-self.tip,1.009)*fade(dy,1.25))
        wing=1.23*fade(abs(dy)-1.24,.67)*fade(z+4.55-self.tip,.677)
        philtrum=.145*fade(abs(y)-.42,.24)*fade(z+5.91,.92)
        lip=.18*fade(y,2.4)*fade(z+7.07,1.04)
        ridge=fade(cheek-4.35,2.44)*fade(z+2.4+(.79 if self.kind==6 else 0.),1.98)
        fold=fade(cheek-3.-.34*(-z-6.),.63)*fade(z+6.77,1.53)
        return (-1.32*socket+.66*brow+nose+wing+philtrum+lip+self.cheek*ridge+
                (.68 if self.kind==5 else .28 if self.kind==1 else 0.)*fade(cheek-4.51,2.7)*fade(z+8.64,1.56)+
                self.chin*fade(z+10.6,1.65)*fade(y,3.)-(.245 if self.old else .128)*fold)

    def point(self,y,z,lift=0.):
        x,depth,half=profile(self.rows,z)
        reach=sqrt(max(0.,1.-(y/half)**2))
        return V((x+depth*reach+reach*self.relief(y,z)+lift,y,z+EYE))

    def sculpt(self):
        art,dye=self.art,self.dye
        # Concentrate loops around the central nose and eyes and save the
        # remaining density for the silhouette behind the hairline.
        angles=[i*pi/64 for i in range(-16,16)]
        angles += [pi/4+i*pi/16 for i in range(24)]
        rows=[]
        bones=[]
        for z,x,depth,half in self.rows:
            row=[]
            for t in angles:
                y=sin(t)*half
                p=V((x+depth*cos(t),y,EYE+z))
                if cos(t)>0.:
                    p.x+=cos(t)*self.relief(y,z)
                row.append(p)
            rows.append(row)
            def joint(j,p,h=z):
                jaw=ease((-h-6.9)/1.46)*ease((p.x-2.8)/7.2)
                return blend(HEAD,'Jaw',jaw)
            bones.append(joint)
        # Carry a continuous pore pattern down the face. A cylindrical
        # chart has a single seam on the nape, hidden under the hair.
        first,loop=len(art.polys),len(art.uv)
        sections=art.loft(bones,dye.skin,rows)
        longitude={v:(t if t<=pi else t-tau)
                   for section in sections for v,t in zip(section,angles)}
        for face in art.polys[first:]:
            if len(face)==4:
                rear=max(longitude[i] for i in face)-min(longitude[i] for i in face)>pi
                for j,i in enumerate(face):
                    t=longitude[i]
                    art.uv[loop+j]=((t%tau if rear else t)*9.13/16.,(art.points[i].z-EYE)/16.)
            loop+=len(face)
        for s in (-1.,1.):
            self.orbit(s)
            self.ear(s)
            nostril=[self.point(s*self.bridge*u,z+self.tip,.091) for u,z in
                     ((.49,-4.84),(.76,-4.74),(1.14,-4.74),(1.39,-4.83),(1.6,-4.99))]
            art.path(HEAD,dye.shadow,nostril,[.036,.134,.187,.147,.031],5,Z)
            art.path(HEAD,INK,[p+X*.121 for p in nostril[1:4]],[.052,.099,.047],5,Z)
        self.mouth()
        self.marks()

    def orbit(self,s):
        art,dye=self.art,self.dye
        center=self.separation
        width=(1.64,1.71,1.62,1.69,1.69,1.56,1.72,1.74)[self.kind]
        aperture=self.aperture*(1.+s*.025)
        def edge(u,side):
            t=u*2.-1.
            arc=max(.036,1.-t*t)**.72
            # The upper lid crosses the iris even with the gaze level.
            slope=(.073,-.068,.031,-.107,.058,-.038,.018,-.066)[self.kind]
            h=aperture*((.982 if side>0. else .815)*arc*side-.018+slope*t*arc)
            return s*(center+width*t),h+.5*t*self.cant
        base=self.point(s*center,0.).x
        def plane(y):
            return base-.25*(y*s-center)
        def lid(u,v,h):
            y,top=edge(u,1.)
            z0=edge(u,-1.)[1]
            z=z0+(top-z0)*v
            p=self.point(y,z,h+.144)
            back=plane(y)+h+.587-.129*(2.*u-1.)**2-.067*(2.*v-1.)**2
            p.x+=max(0.,back-p.x)*ease(1.42*sin(pi*u))
            return p
        # The blink leaves just the fine dark line inside the socket. The
        # coloured iris and its reflected sky are on a separate gaze bone.
        art.path(HEAD,dye.hair,[self.point(s*(center+width*t),-.106+.21*t*t+.5*t*self.cant,.071)
                               for t in (-.9,-.55,-.2,.15,.46,.76,.94)],
                 [.026,.07,.083,.085,.077,.054,.02],5,Z)
        art.patch('Eyes',SCLERA,lid,10,4,.24)
        dark=dye.hair if self.kind not in (3,5) else INK
        for n in (0,1):
            sign=1. if n else -1.
            def fold(u,v,h):
                y,z=edge(u,sign)
                q=sin(pi*u)**.79
                # The tarsal plate is fixed to the orbit. Its curled
                # lip masks the moving iris when the eyes look up or down.
                crest=self.point(y,z,.086+(.974 if n else .886)*q)
                crest.x=max(crest.x,plane(y)+.03+1.13*ease(q*1.43))
                root=self.point(y,z+sign*(.239+(.54 if n else 1.22)*q),-.216)
                p=crest.lerp(root,v)+X*(h+(.094 if n else -.057)*sin(pi*v)*q)
                if v<1.:
                    p.x=max(p.x,plane(y)+h+(1.134-.264*v)*ease(q*1.47))
                return p
            art.patch(HEAD,dye.skin,fold,10,3,.36)
            rim=[fold(i/12,0.,.01) for i in range(13)]
            art.path('Eyes',dark if n else dye.shadow,rim,
                     [(.023+(.091 if n else .033)*sin(pi*i/12)**.62) for i in range(13)],5,X)
            line=[fold(t,.59 if n else .57,.021) for t in (.076,.21,.37,.56,.73,.84,.96)]
            art.path(HEAD,dye.shadow if n else dye.flush,line,
                     [.014,.044,.057,.044,.033,.024,.012],5,X)
        eye=lid(.488,.522,0.)
        eye.x=plane(eye.y)+.708
        press=V((1.,.25*s,0.)).normalized()
        radius=(.76,.743,.749,.692,.736,.697,.81,.773)[self.kind]
        art.disk('Focus',INK,eye-.174*press,press,radius,.529,16)
        art.disk('Focus',dye.iris,eye+.087*press,press,radius*.861,.095,16)
        art.disk('Focus',INK,eye+.136*press,press,radius*.557,.069,12)
        art.ball('Focus',WHITE,eye+.16*press+V((0.,-.137,.193)),(.073,.098,.096),6,3)
        arch=[]
        thickness=(.176,.352,.247,.263,.227,.139,.238,.364)[self.kind]
        raised=(.184,-.159,-.142,.127,.22,-.09,.097,.064)[self.kind]*s
        for u in (0.,.09,.24,.43,.59,.77,.93,1.):
            y=s*(1.2+4.94*u)
            arch_height=(.61,.32,.739,.37,.46,.44,.925,.56)[self.kind]
            tilt=(.1,.27,.29,-.43,.87,-.65,.12,.4)[self.kind]
            z=self.brow-.29+arch_height*sin(pi*u)+raised+tilt*(u-.4)
            arch.append(self.point(y,z,.095))
        bones=['InnerBrows']*2+[blend('InnerBrows','Brows',.57)]+['Brows']*5
        art.path(bones,dark,arch,[(.148*r,thickness*r) for r in (.36,1.,1.17,1.,.96,.77,.41,.09)],7,X)
        for i in range(2 if self.old else (1 if self.beard else 0)):
            base=.3*i
            art.path(HEAD,dye.shadow,[self.point((5.47+t)*s,.015-base+t*(.39-.39*i),.049)
                                     for t in (0.,.33,.73,1.08)], [.012,.052,.038,.01],5,Z)

    def mouth(self):
        art,dye=self.art,self.dye
        width,roll,level,smile,cant=FEATURE[self.kind][4:]
        top,bottom,lower,upper=[],[],[],[]
        rings=[]
        for i in range(19):
            t=i/9.-1.
            y=width*t
            q=abs(t)
            cusp=.19*fade(q-.28,.27)
            z=level+smile*t*t+cusp*.25-.055*(1.-t*t)+cant*t
            top.append(self.point(y,z+.14+cusp*.31,.14*(1.-q)+.103))
            bottom.append(self.point(y,z-.186-.046*(1.-q),.177*(1.-q)+.097))
            rim=q**2.13
            upper.append(blend(HEAD,'LipCorners',rim))
            lower.append(blend('Jaw','LipCorners',rim))
            a=self.point(y,z+.088*(1.-.92*q**4),.12)
            b=self.point(y,z-.181*(1.-.92*q**4),.126)
            rings.append([a,b,b-X*.3,a-X*.3])
        weights=[lambda i,p,j=j: upper[j] if i in (0,3) else lower[j] for j in range(len(rings))]
        art.loft(weights,INK,rings)
        # A short arc of enamel follows the fixed upper lip. At rest the
        # folded lip hides it. The tongue moves with the lower jaw.
        for j in range(-2,3):
            y=j*.59
            start=level+.137+smile*(y/width)**2+cant*(y/width)
            a=self.point(y,start,.148)
            b=self.point(y,start-.057,.159)
            art.path([HEAD,blend(HEAD,'Jaw',.294-.015*abs(j))],'D3B69A',
                     [a,b],[(.064,.305),(.069,.288)],8,X,.586)
        tongue=[]
        for i in range(11):
            y=(i-5)*.337
            tongue.append(self.point(y,level-.22+.067*y*y,.192))
        art.path([blend('Jaw','LipCorners',.35*((i-5)/5.)**2) for i in range(11)],
                 '853E37',tongue,[(.109*t,.151*t) for t in
                 [.094+sin(pi*i/10) for i in range(11)]],7)
        art.path(upper,dye.lip,top,[(.17*r,.164*r*roll) for r in
                 [.28+.68*sin(pi*i/18)**.65+.31*fade(abs(i-9)-2.4,1.35) for i in range(19)]],8,X)
        art.path(lower,dye.lip,bottom,[(.186*r,.186*r*roll) for r in
                 [.16+sin(pi*i/18)**.79 for i in range(19)]],8,X)
        art.path('Jaw',dye.shadow,[self.point(t,level-1.01+.14*t*t,.021) for t in (-1.4,-.85,0.,.85,1.4)],
                 [.023,.078,.118,.078,.023],5,X)

    def ear(self,s):
        art,dye=self.art,self.dye
        h=(3.18,3.34,2.81,3.72,2.93,3.68,2.89,3.5)[self.kind]
        pos=V((2.54,s*8.98*self.width,EYE-2.16-.9*(h-2.8)))
        art.ball(HEAD,dye.skin,pos,(1.71,1.71,h),10,7)
        art.ball(HEAD,dye.shadow,pos+V((1.11,s*.76,.22)),(.59,.78,1.89),8,5)
        art.path(HEAD,dye.flush,[pos+V((1.21+sin(t)*.23,s*(.74+cos(t)*.61),.27+1.97*sin(t)))
                                for t in (-.84,-.12,.58,1.34,1.98,2.44,2.94)],.175,6)
        if (self.kind,s) in ((0,-1.),(2,1.),(3,-1.),(5,-1.),(6,1.),(4,1.)):
            hook=pos+V((.29,s*.44,-3.29))
            art.hoop(HEAD,GOLD,hook,X,(.85,1.16),.151,13)
            if self.kind in (0,2,6):
                art.ball(HEAD,SEA,hook-Z*1.35,(.38,.44,.58),8,5)

    def marks(self):
        art,dye=self.art,self.dye
        if self.kind in (0,4,7):
            for s in (-1.,1.):
                for i in range(11):
                    y=s*(1.61+4.36*((i*.618+.071*self.kind)%1.))
                    z=-2.64-.83*sin(i*1.54+s*.31+self.kind)+.12*(abs(y)-4.)
                    r=.038+.071*(.5+.5*cos(i*3.15))
                    art.ball(HEAD,dye.shadow,self.point(y,z,-.011),(.194,r,r),5,2)
        if self.kind==6:
            for s in (-1.,1.):
                art.path(HEAD,dye.shadow,[self.point(s*(3.03+t*.32),-6.25+t,.058)
                                          for t in (-.62,-.22,.19,.42)],[.01,.057,.081,.01],5)
                art.ball(HEAD,dye.shadow,self.point(4.2,-3.71,.056),(.131,.164,.146),7,4)
        if self.kind in (1,2,4,7):
            # A pale, crooked seam through one brow or cheek, unique to
            # this face. The interruption is small enough to catch side light.
            s=1. if self.kind in (1,4) else -1.
            z0=3.2 if self.kind in (1,2) else -1.75
            line=[self.point(s*(4.1+t*1.6+.12*sin(t*16)),z0-t*3.8,.063)
                  for t in (0.,.19,.32,.47,.52,.71,.91,1.)]
            art.path(HEAD,dye.flush,line,[.019,.074,.114,.085,.12,.114,.065,.026],6)
        if self.old:
            for s in (-1.,1.):
                for i in range(2):
                    art.path(HEAD,dye.shadow,[self.point(s*(1.89+1.15*t+.39*i+.4*sin(pi*t)),
                             -4.73+self.tip-t*3.31,.042) for t in (0.,.21,.42,.63,.84,1.)],
                             [.013,.045,.064,.052,.036,.01],5)
            for z in (3.72,4.45):
                art.path(HEAD,dye.shadow,[self.point(y,z+.09*cos(y),.046)
                         for y in (-4.,-3.,-2.,-1.,0.,1.,2.,3.,4.)],
                         [.008,.04,.04,.054,.055,.05,.046,.03,.009],5)


def _lock(a,bone,color,path,width,guide=X,highlight=None):
    """Tapered, flattened hair strand and a finer strand on its convex face."""
    points=smooth(path,2)
    n=len(points)-1
    radii=[((.08+.68*sin(pi*t)**.76+.43*(1.-t)**3)*width) for t in (i/n for i in range(n+1))]
    if bone=='Jaw':
        radii[0]*=.25
    a.path(bone,color,points,[(r*.58,r) for r in radii],7,guide)
    if highlight:
        # Short interrupted glints, swept with the growth of the hair.
        across=guide.cross(points[-1]-points[0]).normalized()
        strand=[p+(guide.normalized()*.547+across*(.24*cos(pi*i/n)))*r
                for i,(p,r) in enumerate(zip(points,radii))]
        a.path(bone,highlight,strand[:-1],
               [r*(.026+.063*sin(pi*i/(n-1))) for i,r in enumerate(radii[:-1])],5,guide)


def _hair(face):
    a,k,d=face.art,face.kind,face.dye
    # A swept fringe across a continuous scalp. The back extends well
    # down the nape so the braid never starts in empty space during a nod.
    rings=[]
    for v in (0.,.068,.23,.45,.65,.84,.974):
        row=[]
        for j in range(26):
            t=tau*j/26.
            f=cos(t)
            base=-.91+1.39*ease((f+.712)/1.624)+.054*sin(t*4.+k)
            phi=base+(pi*.5-base)*v
            depth=13.42+.31*cos(t*7.+v)+.44*max(0.,-f)
            row.append(V((1.32+depth*f*cos(phi),10.84*face.width*sin(t)*cos(phi),
                          EYE+14.97*sin(phi))))
        rings.append(row)
    a.loft(HEAD,d.hair,rings)
    if 1<=k<=4:
        # Clipped nape on the cooper, a swept undercut on the linesman,
        # and longer windblown silver hair escaping the fisher's cap.
        for i in range(6):
            t=(i-2.5)*.46
            guide=V((-cos(t),sin(t),0.))
            sweep=(.68,-1.44,-.61,1.09)[k-1]
            length=(6.43,7.86,11.84,8.45)[k-1]+.76*cos(i*2.+k)
            p=V((1.34-13.33*cos(t),10.33*face.width*sin(t),166.38))
            tangent=V((sin(t),cos(t),0.))
            a.path(HEAD,d.hair,[p-guide*.48,p+guide*.36+tangent*.34*sweep-Z*3.42,
                   p-guide*.26+tangent*sweep-Z*6.02,
                   p-guide*(1.94 if k!=3 else 2.44)+tangent*1.77*sweep-Z*length],
                   [(.27,1.13),(1.32,2.69),(1.41,2.48),(.21,.52)],7,guide)
    # Combed side locks and a single escaped fringe.
    for s in (-1.,1.):
        w=face.width*s
        sweep=1. if s<0. else -.36
        for i in range(2 if k in (5,6) else 3):
            p=[(9.-2.1*i,(5.44+i*.89)*w,171.+.71*i),
               (8.1-1.92*i,(7.79+i*.65)*w,168.+1.9*i),
               (6.69-2.09*i,(8.54+i*.43)*w,164.+1.15*i),
               (5.73-2.14*i,(8.88+i*.33)*w,161.+.21*i+sweep)]
            _lock(a,HEAD,d.hair,p,1.53-.13*i,V((.41,s,0.)),d.lock if i in (0,2) else None)
        if k in (0,4):
            wave=-2.64*sweep
            _lock(a,HEAD,d.hair,[(10.3,4.7*w,170.4),(10.06,6.9*w,168.7),
                    (9.35,7.66*w,165.2),(8.24,7.74*w,162.3),(8.51,7.44*w,158.+wave)],
                  .79,V((.76,s,0.)),d.lock)
        for i in range(1 if k in (5,6) else 2 if k in (1,2,4) else 3):
            _lock(a,HEAD,d.hair,[(-2.9-1.38*i,8.*w,167.),(-3.4-1.44*i,(9.26-.79*i)*w,160.),
                  (-3.7-1.48*i,8.21*w,155.),(-3.11-1.63*i,6.65*w,151.-1.44*i)],
                  2.01,V((-.38,s,0.)),d.lock if i==2 else None)
    if k in (1,2,3):
        # Differing partings, with the locks rooted under the binding.
        side=(1.,-1.,1.)[k-1]
        for i in range(2 if k!=2 else 3):
            z=169.88+i*.71
            path=[(10.23,1.86*side,z+1.81),(11.17,4.76*side,z-.47),
                  (10.49,6.64*side,z-2.21),(9.57,7.18*side,z-3.74),
                  (9.68-.41*i,6.09*side,z-4.19-.73*i)]
            if k==2:
                path=[(x+.42,y*.81,h-.48*i) for x,y,h in path]
            _lock(a,HEAD,d.hair,path,1.27-.191*i,V((1.,.42*side,0.)),
                  d.lock if i==1 else None)
    if k in (0,4):
        side=-1 if k in (0,6) else 1
        for i in range(3):
            _lock(a,HEAD,d.hair,[(9.46,-4.63*side,172.06+i),
                  (11.29,(.4-.98*i)*side,170.52-.61*i),
                  (11.57,(3.05-.87*i)*side,169.64-.62*i),
                  (10.34,5.88*side,169.-.61*i),(8.26,7.29*side,167.-.83*i)],1.76-.27*i,
                  V((1.,.14*side,.24)),d.lock if i==2 else None)
    if k==6:
        for i in range(7):
            t=i/6.
            root=V((8.15+3.51*sin(pi*t),12.43*t-6.21,171.76))
            strand=[root+V((.93*sin(q),1.02*cos(q),-q*.436)) for q in
                    (0.,.96,1.96,2.93,3.82,4.81,5.86,6.73)]
            a.path(HEAD,d.hair,strand,[1.18,1.24,1.31,1.15,1.12,.982,.692,.16],7)
        for s in (-1.,1.):
            strand=[V((7.55+.71*sin(q),s*(9.11+.67*cos(q)),168.66-q*.647))
                    for q in (j*.84 for j in range(15))]
            a.path(HEAD,d.hair,strand,[1.27-.061*j for j in range(15)],7)
    if k==5:
        # Salt-and-pepper fan pulled into the brick kerchief, with a
        # loose wave at the temple and a crescent of grey at each root.
        for s in (-1.,1.):
            for i in range(3):
                _lock(a,HEAD,d.lock if i!=1 else d.hair,[(11.31,s*1.09,170.25+i),
                    (11.52,s*4.21,169.19+i*.77),(9.76,s*6.82,168.21+i*.71),
                    (6.14,s*8.43,165.89+i*.43),(5.42,s*8.92,161.74)],
                    .996-.182*i,V((.86,s,0.)))
    if k in (0,4):
        root=V((-8.1,-5.,157.))
        direction=V((-.45,-.26,-1.)).normalized()
        length=26. if k==0 else 21.
        for i in range(3):
            path=[]
            radius=[]
            for j in range(24):
                t=j/23
                theta=2.84*tau*t+i*tau/3.
                offset=(.74*X*cos(theta)+Y*sin(theta))*(1.96-.7*t)
                path.append(root+direction*length*t+offset)
                radius.append(1.96-.96*t)
            a.path('Braid',d.hair if i!=1 else d.lock,path,radius,6,X)
        end=path[-1]-offset
        a.disk('Braid',RED if k==0 else GOLD,end,direction,2.46,2.22,10)
        a.hoop('Braid',GOLD,end-direction*.62,direction,2.37,.172,10)
        for s in (-1.,1.):
            _lock(a,'Braid',d.hair,[end,end+direction*2.61+Y*s,end+direction*6.41+Y*s*1.88],
                  1.92,Y)
    if face.beard:
        # Grow the beard in the hanging direction. The chin follows the
        # mandibular hinge, the moustache stays rooted on the upper lip.
        drop=(1.86,8.42,5.41)[(1,3,7).index(k)]
        a.ball('Jaw',d.hair,(5.74,0.,153.04-drop*.25),(6.28,6.34,3.04+.36*drop),12,6)
        def stubble(u,v,h):
            t=2.*u-1.
            y=6.63*t
            lip=-8.64+2.62*abs(t)**1.13+.12*sin(21.*t+k)
            return face.point(y,lip-1.86*v,h+.031+.67*sin(pi*v))
        a.patch('Jaw',d.hair,stubble,18,3,.28)
        for s in (-1.,1.):
            for i in range(5):
                y=(.76+i*1.36)*s
                q=abs(y)/7.
                wave=.47*sin(i*3.8+.71*s)
                _lock(a,'Jaw',d.hair,
                      [face.point(y,-8.67+2.08*q,-.29),
                       V((12.58-4.7*q*q,y*1.08+wave,153.1+2.15*q)),
                       V((11.49-4.14*q*q,y*.79+wave,150.69-.37*drop+2.76*q)),
                       V((8.92-3.45*q*q,y*(1.01 if k==7 else .56),151.-drop+3.11*q+.37*sin(i*4.)
                          +(2.4*fade(q,.31) if k==7 else 0.)))],
                      1.93-.26*q,V((1.,q*s,0.)),d.lock if i in (1,4) else None)
            for i in range(2):
                _lock(a,HEAD,d.hair,[(4.32+i*2.,8.67*s,162.4),(5.2+i*1.5,8.6*s,159.7),
                      (6.54+i*1.34,7.89*s,157.1),(7.29+i*1.58,7.51*s,154.2)],
                      2.06,V((.35,s,0.)),d.lock)
            for i in range(1 if k==1 else 2):
                _lock(a,HEAD,d.hair,[face.point(.22*s,-5.87-.54*i,.08),
                      face.point(1.17*s,-6.11-.51*i,.48),face.point(2.71*s,-6.51-.47*i,.64),
                      face.point(3.68*s,-7.07-.41*i,.75),face.point(4.25*s,-7.52-.37*i,.51)],
                      .942-.14*i,X,d.lock if i==1 else None)
            if k==3:
                _lock(a,HEAD,d.hair,[face.point(1.07*s,-6.7,.37),
                      face.point(3.22*s,-6.95,.74),face.point(4.12*s,-7.57,1.03),
                      face.point(4.43*s,-8.14,.96)],.84,X,d.lock)
        if k==3:
            for j in range(2):
                a.disk('Jaw',COPPER,(9.02-.36*j,0.,146.3-j*1.86),V((.29,0.,1.)),(3.6-.45*j,2.38),1.25,12)
            for s in (-1.,1.):
                _lock(a,'Jaw',d.hair,[(8.75,s*.85,144.91),(7.8,s*1.63,141.25),(7.1,s*.75,138.64)],
                      1.86,X,d.lock)


def _felt(face):
    a,k,d=face.art,face.kind,face.dye
    # Asymmetric binding, raised over the left eye. The courier's old
    # ferry ticket is caught below a small red quill in the hat band.
    wide=k in (0,7)
    crown=V((.08,0.,171.37 if wide else 170.09))
    tilt=Matrix.Rotation(radians((6.,-5.,0.,0.,-7.,0.,0.,2.)[k]),3,'X')
    turn=tilt @ Matrix.Rotation(radians(-3. if wide else 4.),3,'Y')
    def hat(x,y,z):
        return crown+turn @ V((x,y,z))
    rows=[]
    for z,r in ((-.8,.84),(0.,1.),(2.37,1.012),(5.48,.967),(9.,.944),(10.82,.8),
                (11.26,.67),(10.96,.49),(10.32,.26),(10.18,.081)):
        row=[]
        for j in range(26):
            t=tau*j/26.
            dent=.093*cos(2.12*sin(t)+.8)*ease(z/8.)
            q=r*(1.+.021*sin(4*t+.3*z)+.014*sin(8.*t)-dent)
            crease=.58*sin(t+.27*z)+.28*cos(t*4.+.14*z)
            row.append(hat(q*15.*cos(t)-.46*z*.21,q*13.05*sin(t),z+crease))
        rows.append(row)
    a.loft(HEAD,d.hat,rows)
    binding=[RED,LEATHER,None,None,INK,None,None,LEATHER][k]
    rows=[]
    for z,r in ((-.56,.91),(-.21,1.),(.07,1.043),(1.,1.032),(2.73,1.029),(3.41,1.03),
                (3.58,1.026),(3.66,.934)):
        rows.append([hat(15.43*r*cos(t),13.37*r*sin(t),z+.37*sin(t*2.+.344*z))
                     for t in (tau*j/32 for j in range(32))])
    a.loft(HEAD,[binding,binding,LEATHER,binding,binding,binding,COPPER,binding],rows)
    if wide:
        def rim(t,r,z=0.):
            w=1. if k==0 else .856
            x=(20.03*w*cos(t)+.66*sin(3*t))*r
            y=20.79*w*sin(t)*r
            warp=(-.82*cos(2*t)-.58*sin(t-.38)+.43*cos(4.*t-.22))*r*r
            return hat(x,y,z+warp)
        a.loft(HEAD,[d.hat,d.hat,d.hat,COPPER,d.hat,d.hat,d.hat],
               [[rim(tau*j/36,r,z) for j in range(36)] for r,z in
                ((.53,-.76),(.78,-.78),(.986,-.58),(1.,-.29),(.994,.086),(.81,.14),(.55,.09))])
        a.path(HEAD,LEATHER,[rim(tau*j/36,.951,.15) for j in range(36)],.14,5,Z,closed=True)
        for i in range(13):
            t=-1.68+i*.145
            a.path(HEAD,'BC8961',[rim(t,.943,.178),rim(t+.078,.943,.178)],.071,4,Z)
    else:
        # Bent, short bill, narrower over the ear than at the worn front.
        def bill(u,v,h):
            w=2.*u-1.
            return hat(8.1+v*(11.57-9.07*w*w),
                       w*(12.01+.46*sin(pi*v)),.32+h-.85*v-2.09*w*w)
        a.patch(HEAD,d.hat,bill,12,5,.79)
        a.path(HEAD,LEATHER,[bill(i/16,.94,.019) for i in range(17)],.138,5,Z)
    if k==0:
        ticket=hat(13.92,-7.11,3.85)
        phi=turn @ Matrix.Rotation(-.51,3,'Z') @ Matrix.Rotation(.22,3,'X')
        a.block(HEAD,LINEN,ticket,(.45,4.5,5.42),phi)
        for z,length,col in ((1.47,3.84,RED),(.64,2.72,LEATHER),(.02,1.93,LEATHER)):
            a.block(HEAD,col,ticket+phi @ V((.246,.17,z)),(.16,length,.42 if col==RED else .15),phi)
        a.disk(HEAD,GOLD,ticket+phi @ V((.458,-.61,-1.79)),phi @ X,.84,.52,10)
        quill=[hat(*p) for p in ((9,-11.32,1.),(6.17,-12.68,5.87),(1.4,-13.71,9.87),
                                 (-3.3,-13.99,12.62),(-6.7,-13.94,13.7))]
        a.path(HEAD,RED,quill,[(.12,.26),(.24,1.79),(.32,2.22),(.18,1.13),(.076,.1)],7,-Y)
        a.path(HEAD,GOLD,[v-Y*r for v,r in zip(quill,(.17,.234,.303,.147,.095))],.126,5)
    elif k==1:
        # Over-the-cap brazing goggles, one cloudy lens and a split strap.
        for s in (-1.,1.):
            p=hat(14.61,5.23*s,3.22-.48*s)
            normal=(turn @ V((1.,.36*s,.19))).normalized()
            a.disk(HEAD,LEATHER,p,normal,4.41,3.66,16)
            a.hoop(HEAD,COPPER,p+normal*1.83,normal,3.67,.611,16)
            a.disk(HEAD,SEA if s<0 else STEEL,p+normal*1.91,normal,3.32,.38,16)
            a.path(HEAD,LINEN,[p+normal*2.116+turn @ V((-.36*s*x-.19*(1.6+.21*x),x,1.6+.21*x))
                   for x in (-1.73,.8)],
                   (.095,.21),5,X)
        a.path(HEAD,COPPER,[hat(15.23,y,3.55+.61*cos(y)) for y in (-2.,-.77,0.,.77,2.)],.52,6)
    elif k==4:
        pos=hat(12.17,9.63,2.02)
        a.block(HEAD,GOLD,pos,(.94,3.77,3.77),turn @ Matrix.Rotation(.73,3,'Z') @ Matrix.Rotation(.76,3,'X'))
        a.disk(HEAD,SEA,pos+V((.43,.46,0.)),V((1.,.83,0.)),.96,.35)
    elif k==7:
        a.path(HEAD,'336C89',[hat(15.41*r*cos(t),13.53*r*sin(t),2.)
                      for r,t in ((1.04,-.48),(1.04,-.38),(1.04,-.31),(1.04,-.22))],.27,5,Z)


def _wrap(face):
    a,d,k=face.art,face.dye,face.kind
    tilt=Matrix.Rotation(radians((0.,0.,-11.,5.,0.,7.,-6.,0.)[k]),3,'X')
    center=V((.71,0.,169.84))
    def p(t,r,z):
        return center+tilt @ V((13.01*r*cos(t),12.12*r*sin(t),z+.26*sin(3*t+.32*z)))
    if k in (3,5):
        # Slouched watch cap and tied head scarf. Seat the crown in the
        # folded band all the way around the back as well as the front.
        crown=[]
        for z,r,sag in ((1.19,.89,0.),(3.76,.97,.32),(5.23,.984,.78),(6.44,1.01,1.44),
                        (9.28,.977,2.11),(11.84,.902,3.39),(13.77,.76,4.11),
                        (14.63,.54,4.52),(15.37,.24,4.97)):
            crown.append([p(t,r*(1.+.015*cos(5.*t+z)),z+.68*sin(t*2.+z*.13))
                          -X*sag for t in (tau*i/20 for i in range(20))])
        a.loft(HEAD,INK if k==3 else RED,crown)
    else:
        a.ball(HEAD,d.hair,(-9.41,.61,176.24),(8.9,8.9,8.21),14,9)
        for q in range(6):
            a.path(HEAD,d.lock if q==2 else d.hair,
                   [(9.,q*2.-4.,173.),(3.,q*2.51-6.,178.2),
                    (-6.,q*2.42-6.,181.+.39*cos(q)),(-13.,q*2.16-5.,178.4)],
                   [1.51,1.92,2.53,1.08],7,Z)
    rings=[]
    profile_=((-1.79,.903),(-1.26,1.03),(-.78,1.079),(.08,1.061),
              (.76,1.10),(2.04,1.081),(3.14,1.034),(3.48,1.05),(4.9,1.036),(5.44,.925))
    for z,r in profile_:
        rings.append([p(t,r+.015*sin(7*t-.41*z),z) for t in (tau*j/24 for j in range(24))])
    a.loft(HEAD,d.hat,rings)
    if k==3:
        for j in range(24):
            if j in (2,22):
                continue  # leave flat cloth under the repair and badge
            a.path(HEAD,SEA,[rings[i][j] for i in range(2,7)],[.076,.141,.164,.14,.051],4)
        turn=tilt @ Matrix.Rotation(.52,3,'Z')
        leather=p(.45,1.102,1.59)
        a.block(HEAD,'CC9E6B',leather,(.667,4.26,3.74),turn)
        for j in (-1.,1.):
            a.path(HEAD,LEATHER,[leather+turn @ V((.331,-1.39*j,z)) for z in (-1.14,1.16)],.109,5)
        a.disk(HEAD,COPPER,leather+turn @ X*.39,turn @ X,.82,.41,7)
    if k in (5,6):
        s=1. if k==5 else -1.
        knot=V((-10.31,8.12,161.14)) if k==5 else V((4.,12.61,172.94))
        a.ball(HEAD,RED,knot,(4.14,3.41,3.27),10,6)
        for i in (-1.,1.):
            offset=V((-3.,i*3.2,-12.-3.*i)) if k==5 else V((-5.+i*4.,i*1.23,i*5.16))
            a.path(HEAD,RED,[knot,knot+offset*.42+V((0.,2.2,0.)),knot+offset],
                   [(.96,1.79),(1.09,3.16),(.58,2.83)],7,Y)
        if k==5:
            # Reading spectacles sit low enough for her to look over the
            # rims. One temple has been repaired with the fishing line.
            for s in (-1.,1.):
                center=V((15.4,4.52*s,EYE-2.69+.14*s))
                normal=V((1.,.236*s,.03)).normalized()
                a.hoop(HEAD,COPPER,center,normal,(3.23,2.01),.164,20,6)
                arm=[center+V((-.69,3.12*s,.18)),V((13.9,8.62*s,EYE-2.09)),
                     V((5.04,9.83*s,EYE+.32)),V((.65,9.63*s,EYE-.24))]
                a.path(HEAD,COPPER,arm,.161,6)
                a.disk(HEAD,GOLD,arm[0],X,.36,.45,8)
                if s<0:
                    p=arm[1].lerp(arm[2],.225)
                    a.disk(HEAD,LINEN,p,arm[2]-arm[1],.311,1.17,7)
                    a.path(HEAD,LINEN,[p,p+V((-.097,-.081,-1.09)),p+V((-.74,-.21,-1.94))],
                           [.122,.083,.05],5)
            a.path(HEAD,COPPER,[(16.,-1.51,EYE-2.36),(16.54,-.837,EYE-1.64),
                               (16.63,.1,EYE-1.52),(16.41,.87,EYE-1.59),(16.,1.47,EYE-2.25)],.181,6)
    else:
        pos=p(-.57,1.095,1.82)
        a.block(HEAD,GOLD,pos,(.45,3.15,3.15),tilt @ Matrix.Rotation(-.57,3,'Z') @ Matrix.Rotation(.84,3,'X'))


def build(art,kind,dye):
    face=Mask(art,kind,dye)
    face.sculpt()
    _hair(face)
    if kind in (0,1,4,7):
        _felt(face)
    else:
        _wrap(face)
