"""Mercy Repeater. No.7, salvaged from the west ferry.

Editable Blender 4.5 model for Lastwatch's five independent display pieces.
All geometry is original. The battered upper fittings and orange-red pieces
are cut from the same enamel ferry sign. The split stock, sailmaker's thread
and the double sky scratched on the repair plate link the object to Mercy.

Unreal colour families (hex sRGB, material names match the exported slots)
    wood    58372E 92532F C78648    oiled grain, fence oak, broken edges
    wrap    716858 B3A082 E6DDBB    dirty cloth, sail tape, frayed hemp
    bronze  926C49 E8AF60           old brass and recent wear
    steel   151E25 303E48 536167 91A3A4 C0C6BB    from slag to polished
    paint   376063 713E31 B5432D DF7443    green primer, oxide, enamel, chips
    leather 432822 69402E 824934    dark seam, oil, rolled edge

Coordinates use the existing Repeater's illustration grid. A unit here
is .1 Unreal centimetres and the local origin is offset by (0,16,-14).
Real-time sights, barrel variants, scale, follower and cases are attached
in Unreal so every attachment and ammo count uses the same host mesh.
"""
import math
from math import sin, cos, pi, tau, atan2, radians

import bpy
import bmesh
from mathutils import Vector, Euler


grain, oak, split = '58372E', '92532F', 'C78648'
dirty, canvas, hemp = '716858', 'B3A082', 'E6DDBB'
patina, brass = '926C49', 'E8AF60'
black, blue, iron, steel, silver = '151E25', '303E48', '536167', '91A3A4', 'C0C6BB'
green, rust, sign, chip = '376063', '713E31', 'B5432D', 'DF7443'
welt, oil, hide = '432822', '69402E', '824934'


def _colour(code):
    material = bpy.data.materials.get(code)
    if material is None:
        material = bpy.data.materials.new(code)
        material.diffuse_color = [pow(i/255, 2.2) for i in bytes.fromhex(code)] + [1]
        if code in (blue, iron, steel, silver, black, brass, patina):
            material.metallic = .68 if code != black else .44
            material.roughness = .36 if code in (steel, silver, brass) else .53
        else:
            material.roughness = .70 if code in (hemp, canvas, dirty) else .55
    return material


def _shape(x, power):
    return math.copysign(abs(x)**power, x)


def _offset(c, u, v, a):
    return c+u*cos(a)+v*sin(a)


class Workshop:
    """A closed mesh per hand-made piece. No shared caps, coincident UV
    layers, or object transforms are required by the runtime exporter."""
    def __init__(self):
        self.groups = {name: [] for name in ('Body','Pack','Bolt','Loop','Trigger')}
        self.group = 'Body'
        self.collection = bpy.data.collections.new('West ferry • No.7')
        bpy.context.scene.collection.children.link(self.collection)
        self.folders = {}
        for name in self.groups:
            folder = bpy.data.collections.new('No.7 / '+name)
            self.collection.children.link(folder)
            self.folders[name] = folder

    def mesh(self, title, colour, xyz, faces, smooth):
        name = '7 / '+title
        data = bpy.data.meshes.new(name)
        data.from_pydata([(x*.1, 16+y*.1, z*.1-14) for x,y,z in xyz], (), faces)
        bm = bmesh.new()
        bm.from_mesh(data)
        if not all(e.is_manifold for e in bm.edges):
            bm.free()
            raise ValueError('Unclosed detail '+name)
        bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
        if smooth:
            bm.normal_update()
            for f in bm.faces:
                f.smooth = len(f.verts) <= 4
            for e in bm.edges:
                e.smooth = e.calc_face_angle() < radians(58)
        bm.to_mesh(data)
        bm.free()
        data.update()
        data.materials.append(_colour(colour))
        obj = bpy.data.objects.new(name, data)
        self.folders[self.group].objects.link(obj)
        self.groups[self.group].append(obj)
        return obj

    def loft(self, title, colour, rings, *, closed=False, smooth=True):
        size = len(rings[0])
        n = len(rings)
        xyz = [p for row in rings for p in row]
        faces = []
        for a in range(n if closed else n-1):
            x, y = a*size, ((a+1)%n)*size
            for i in range(size):
                j = (i+1)%size
                faces.append((x+i, x+j, y+j, y+i))
        if not closed:
            faces.append(tuple(reversed(range(size))))
            faces.append(tuple(range((n-1)*size,n*size)))
        return self.mesh(title, colour, xyz, faces, smooth)

    def stock(self, title, colour, sections, *, sides=20, power=.82, upright=False):
        # Cross-sections are (station, height of centre, half breadth, half depth).
        rings = []
        for x,z,w,h in sections:
            row = []
            for i in range(sides):
                a = tau*i/sides
                up = z+h*_shape(sin(a),power)
                side = w*_shape(cos(a),power)
                row.append((up,side,x) if upright else (x,side,up))
            rings.append(row)
        return self.loft(title, colour, rings)

    def billet(self, title, colour, location, extents, cut=0., rotation=None):
        """Half-mitred corners. Each end has a narrow bevel, even when the
        flat is kept wide for a painted mark. Rotation is XYZ degrees."""
        dx,dy,dz = (d*.5 for d in extents)
        centre = Vector(location)
        R = Euler(tuple(map(radians,rotation))).to_matrix() if rotation else None
        h = min(min(dx,dy,dz)*.84,cut)
        if h>0:
            ring = ((dy-h,dz),(-dy+h,dz),(-dy,dz-h),(-dy,h-dz),
                    (-dy+h,-dz),(dy-h,-dz),(dy,h-dz),(dy,dz-h))
            stations = [(-dx,h*.58),(-dx+h,0),(dx-h,0),(dx,h*.58)]
        else:
            ring = ((dy,dz),(-dy,dz),(-dy,-dz),(dy,-dz))
            stations = [(-dx,0),(dx,0)]
        rings = []
        for x,d in stations:
            row = []
            for y,z in ring:
                p = Vector((x,y*(1-d/dy),z*(1-d/dz)))
                row.append(centre+(R@p if R else p))
            rings.append(row)
        return self.loft(title, colour, rings, smooth=False)

    def wheel(self,title,colour,axis,centre,profile,*,sides=20,closed=False):
        """Turn a profile about one of the three illustration axes."""
        c = Vector(centre)
        direction = Vector(axis).normalized()
        u = direction.orthogonal().normalized()
        v = direction.cross(u)
        rings = [[_offset(c+direction*x,u*r,v*r,tau*i/sides) for i in range(sides)]
                 for x,r in profile]
        return self.loft(title, colour, rings, closed=closed)

    def peg(self, title, colour, a, b, radius, *, sides=12, bevel=0.):
        delta = Vector(b)-Vector(a)
        n = delta.length
        h = min(radius*.45, n*.4, bevel)
        profile = [(0,radius-h),(h,radius),(n-h,radius),(n,radius-h)] if h else [(0,radius),(n,radius)]
        return self.wheel(title,colour,delta,a,profile,sides=sides)

    def stroke(self, title, colour, path, radius, *, sides=6, closed=False, normal=None):
        """Sweep along a bend, preserving the twist across turns."""
        path = list(map(Vector,path))
        row = []
        for i,p in enumerate(path):
            a = (i-1)%len(path) if closed else max(0,i-1)
            b = (i+1)%len(path) if closed else min(i+1,len(path)-1)
            tangent = (path[b]-path[a]).normalized()
            if i == 0:
                u = Vector(normal) if normal else tangent.orthogonal()
            u = (u-tangent*tangent.dot(u)).normalized()
            v = tangent.cross(u)
            r = radius if isinstance(radius,(int,float)) else radius[i]
            row.append([_offset(p,u*r,v*r,tau*j/sides) for j in range(sides)])
        return self.loft(title, colour, row, closed=closed)

    def stud(self, x, y, z, r=3.5, turn=20, colour=steel):
        side = math.copysign(1,y)
        self.wheel('Peened washer',black,(0,side,0),(x,y,z),[(-.45,1.15*r),(.67,1.15*r)],sides=12)
        self.wheel('Peened stud',colour,(0,side,0),(x,y,z),[(.58,r),(1.54,r),(1.88,r*.83)],sides=12)
        self.billet('Damaged slot',black,(x,y+side*1.88,z),(1.28*r,.35,.32*r),rotation=(0,turn,0))

    def cut(self,title,colour,path,*,axis=1,thickness=.45):
        # A bent strip pressed onto the neighbouring part, tapered at both
        # ends. Each knot is a position and a half-width, in drawing space.
        up=Vector((axis==0,axis==1,axis==2))
        points=[Vector(p[:3]) for p in path]
        rings=[]
        for i,p in enumerate(points):
            d=points[min(len(points)-1,i+1)]-points[max(i-1,0)]
            w=up.cross(d).normalized()*path[i][3]
            rings.append([p+w*a+up*thickness*b for a,b in ((1,1),(-1,1),(-1,-1),(1,-1))])
        self.loft(title,colour,rings,smooth=False)

    def hoop(self,title,colour,centre,radius,wire,*,axis=1,steps=24):
        x,y,z=centre
        path = [(x+radius*cos(tau*j/steps),y,z+radius*sin(tau*j/steps))
                if axis==1 else (x,y+radius*cos(tau*j/steps),z+radius*sin(tau*j/steps))
                for j in range(steps)]
        self.stroke(title,colour,path,wire,sides=6,closed=True,normal=(axis==0,axis==1,0))


_BUTT=[
    (58,-62,20,52),(62,-62,22,54),(80,-56,22,50),(109,-48,21,43),
    (128,-41,21,36),(148,-34,20.5,30),(159,-31,20,28),
    (174,-27,19,24),(186,-23.7,18.7,22),(204,-22.8,20.2,21),
    (226,-22.1,21.7,21),(242,-21,23,21),(258,-20.5,22,21)]
_CHEEK=[(78,-9,13,2.4),(87,-9,22,7),(122,-7.6,24,8),
        (147,-6,23,8.7),(165,-4,22,7.8),(175,-2.5,18,5.6),(180,-2.7,12,3.8)]


def _surface(profile,x,a,offset=0.,power=.74):
    """Evaluate the carved cross-section at a longitudinal station.
    Used for the steel straps and for the paint caught in wood breaks."""
    for q,p in zip(profile,profile[1:]):
        if x<=p[0]+.00001:
            t=(x-q[0])/(p[0]-q[0])
            z,w,h=(q[i]+(p[i]-q[i])*t for i in (1,2,3))
            return Vector((x,(w+offset)*_shape(cos(a),power),z+(h+offset)*_shape(sin(a),power)))
    raise ValueError('Outside stock')


def _stock(g):
    # Carved stock with a hollow under the cheek for the gloved thumb.
    g.stock('Old fence oak',oak,_BUTT,power=.74)
    g.stock('Dark butt shoe',black,[(44,-62,19,52),(47,-62,22,55),
            (54,-62,23,57),(60,-62,22.8,55)],power=.75)
    g.stock('Rusty butt plate',rust,[(58,-62,23,56),(61,-62,23,56),
            (64,-62,22.9,55)],power=.73)
    g.stock('Cheek pad',oil,_CHEEK)
    g.stock('Rounded grip',grain,[
        (-133,209,18,17),(-127,210,21.1,20),(-118,210.5,21,20.4),
        (-103,211,20.7,20),(-88,211.4,20,19),(-77,211.8,19.7,18.5),
        (-66,212,18.7,17.2),(-56,213.5,18.5,17.3),(-43,215,20,19.2),
        (-35,216,20.6,21.3),(-23,219,20,24.3)],upright=True)
    g.stock('Heel cap',blue,[(-138,210,18.2,19),(-136,210,21,21),
            (-131,210,22.3,22),(-128,210,21.7,21.6)],upright=True,power=.76)
    g.stock('Crimped wrist socket',blue,[(228,-21,22,21),(233,-20.5,24,21.5),
            (248,-20,25,21.6),(259,-20,25,21.6)],power=.48,sides=16)
    g.stock('Shrunk collar',rust,[(249,-20,26,21.6),(252,-20,27,22),
            (256,-20,27,22),(258,-20,26,21.6)],power=.47,sides=16)
    g.billet('Hand-filed tang',blue,(212,0,-1.79),(62,23,4.4),1.2)


def _joinery(g):
    # New ash at the heel, stained through an older varnish. The checks
    # follow the taper of the carved wood rather than a flat side plane.
    for s in (-1,1):
        for i,(start,end,angle) in enumerate(((67,121,-.51),(70,172,-.21),(114,147,-.15),
                                              (64,152,.21),(83,144,.27),(115,164,.53))):
            path=[]
            for j in range(8):
                t=j/7
                x=start+(end-start)*t
                a=angle+.036*sin(t*6+i)+.014*sin(t*13+i*.4)-t*.08
                p=_surface(_BUTT,x,pi-a if s<0 else a,-.12)
                path.append((*p,.2+.65*sin(pi*t)**.75))
            g.cut('Open grain',grain if i%3 else split,path,thickness=.25)
        # Patched split with a pale scuffed margin under the rear butt.
        for i,(colour,shift) in enumerate(((split,-.055),(grain,0))):
            line=[]
            for x,a,r in ((64,-.22,.81),(77,-.31,1.12),(85,-.27,.89),
                          (110,-.54,.67),(117,-.49,.46),(133,-.68,.16)):
                a+=shift
                line.append((*_surface(_BUTT,x,pi-a if s<0 else a,-.13),r))
            g.cut('Old crack',colour,line,thickness=.36)
        g.billet('Heel repair',rust,(75,21.75*s,-58),(15,3.1,53),1.12,(0,-8,0))
        for x,z in ((72,-39),(77.5,-77.5)):
            g.stud(x,23.1*s,z,3.45,14*s,patina)
        seam=[]
        for j in range(12):
            x=87+j*7.45
            a=pi+.14 if s<0 else -.14
            seam.append(_surface(_CHEEK,x,a,.19,power=.82))
            if 1<=j<=10:
                p=_surface(_CHEEK,x-2.4,pi-.24 if s<0 else .24,.1,power=.82)
                q=_surface(_CHEEK,x+2.4,pi-.39 if s<0 else .39,.1,power=.82)
                g.peg('Saddler stitch',canvas,p,q,.61,sides=5)
        g.stroke('Worn piping',hide,seam,1.31,sides=6)
        g.stroke('Turned seam',welt,[p+Vector((0,0,-1.7)) for p in seam],.73,sides=5)
    # Three tightening wires fixed through the lower wood, under the pad.
    for i in range(3):
        knots=[]
        for j in range(29):
            a=pi*.76+j*pi*1.52/28
            x=93.6+i*6.2+.5*sin(2*a)+4.2*sin(a)
            knots.append(_surface(_BUTT,x,a,.51))
        g.stroke('Tension wire',iron if i!=1 else steel,knots,1.4,sides=7,normal=(1,0,0))
    # The breech end is visible under the bolt when the grip is inspected.
    g.billet('Weather strip',black,(202,0,.42),(35,8,.8),.24)
    g.billet('Bright edge',iron,(208,7.6,.46),(36,1.35,.73))
    g.peg('Recessed tang pin',patina,(193,0,.48),(193,0,1.26),4.2,sides=14)
    g.billet('Tang slot',black,(193,0,1.32),(5.7,1.15,.44),rotation=(0,0,-16))
    for s in (-1,1):
        g.stud(242,24.35*s,-15,3.64,39*s,iron)
    # A stitched leather strip stops just short of the wrist.
    g.stock('Grip welt',oil,[(-131,210,20,20),(-128,210,21.6,20.7),
            (-125,210,21.5,20.5),(-124,210,21,20)],upright=True,power=.78,sides=16)


def _fore_end(g):
    # The support glove closes between x=460 and x=530. Keep that zone
    # smooth, with the reclaimed sail tape and its knots farther forward.
    g.stock('Fore-end', oak,[(438,-22,22,21),(454,-25,23,22.6),
            (468,-26,23,23),(516,-26,23,23),(535,-26,22.9,22.8),
            (548,-26,22.7,22.1),(583,-25,22.5,22.6),
            (611,-24.8,21.5,22.5),(633,-24,21,21.6),(642,-24,19.5,19.5)])
    g.stock('Root ferrule',blue,[(435,-22,25,23),(439,-22,25,23.5),
            (448,-22,24.2,23.5),(451,-22,23.8,22.2)],power=.70,sides=16)
    g.stock('Muzzle end ferrule',iron,[(625,-24,22,22),(627,-24,24,22.6),
            (640,-24,24,23),(642,-24,22.8,21.7)],power=.62,sides=16)
    g.stock('Sail binding backing',dirty,[(539,-25,24,24),(541,-25,25,25),
            (593,-25,25,25),(594,-25,24,24)])
    # A single length of old sail, wrapped four times. Its frayed hem
    # crosses the exposed side and disappears under the return of the knot.
    for i in range(4):
        rings=[]
        hem=[]
        for j in range(25):
            a=pi*.5+tau*j/24
            x=535.8+i*12.3+j*12.3/24+.61*sin(4*a+i)
            r=26.7+.58*sin(i*1.4-.6)+.37*sin(a*4+i)
            rings.append([(x+b,(r+d)*cos(a),(r+d)*sin(a)-25) for b,d in
                          ((0,-2.49),(.42,-.66),(1.63,.16),(4,.48),(8.4,.07),(11.75,-.12),
                           (13.92,-.51),(13.92,-2.66))])
            if 2<=j<=20:
                hem.append((x+1.72,(r+.28)*cos(a),(r+.28)*sin(a)-25))
        g.loft('Slipped binding',canvas if i!=1 else dirty,rings)
        g.stroke('Weft',hemp if i!=1 else canvas,hem,.57,sides=5,normal=(1,0,0))
    g.billet('Sail repair',dirty,(566,-27,-22),(48,3.6,13),1,(0,15.1,0))
    g.billet('Folded edge',canvas,(566,-28.3,-21.5),(46,2.3,8),.7,(0,15.1,0))
    g.stroke('Frayed selvage',hemp,[(543,-29,-13),(553,-29.2,-15),
             (565,-29.4,-18),(588,-28.9,-24.5)],.73,sides=6)
    g.loft('Loose end',canvas,[[(x+d,y+b,z) for d,b in ((-6,-1),(6,-1),(6,1),(-6,1))]
             for x,y,z in ((578,-26.2,-26),(581,-26.4,-32),(582,-24.4,-36),
                           (586,-24.2,-45),(592,-25,-51))])
    for i in range(4):
        g.peg('Loose thread',hemp,(587+i*2.7,-25,-50.5),
              (589+i*2.5,-25.2,-53.3-2*sin(i)),.55,sides=5)
    for s in (-1,1):
        g.stud(633,23.83*s,-25,3.7,22*s)
        g.cut('Chipped stave',grain,[(595,22.04*s,-26,.44),(603,21.9*s,-24,1.1),
              (616,21.4*s,-26,.5),(625,21.24*s,-24,.13)])
        g.cut('Exposed oak',split,[(604,21.29*s,-21,.31),(615,21.1*s,-20,.93),
              (621,20.99*s,-21,.22)])
    g.billet('Sail crimp',rust,(440,0,-23),(5,50,45),2.2)
    g.billet('Retaining strap',black,(639,0,-23),(5,47,43),2.3)


def _receiver(g):
    # The continuous groove between the top edges receives the slider.
    # The selected irons or optic sit on the independent folded shoulders.
    g.billet('Recovered pump housing',blue,(348,0,-17.5),(180,54.4,39.5),5)
    g.billet('Blackened bottom',black,(350,0,-37.4),(170,44,5),1.8)
    g.billet('Back slab',iron,(260,0,-18),(8.2,54,40),2)
    for side in (-1,1):
        g.billet('Folded shoulder',green,(348,21.4*side,13),(180,12.2,28),2.3)
        g.billet('Slide rail',iron,(348,19.8*side,26),(176,9.2,4),1.4)
        g.billet('Scope seat',black,(367,16.4*side,29.4),(116,7.4,5.6),1.1)
        g.billet('Top strip',steel,(333,21*side,28),(128,2.4,1.2),.35)
    g.wheel('Blanking crown',iron,(1,0,0),(0,0,19),
            [(393,14),(396,15.7),(427,15.7),(436,14.4)],sides=22)
    g.wheel('Copper stay',rust,(1,0,0),(0,0,19),[(418,16),(427,16)],sides=18)
    g.billet('Inlet bolster',rust,(352,-28.6,-3),(66,5.3,42),2.2)
    g.billet('Inlet lip',iron,(352,-30.6,-3),(64,3.6,37),1.2)
    g.billet('Port',black,(352,-32,-3),(59,2.2,32),.7)
    g.billet('Horn stop',iron,(352,-38.5,13.9),(58,14.2,3.6),.92)
    g.billet('Guide',green,(352,-38.5,-18.9),(58,14.4,4.3),1)
    g.billet('Holdback plate',green,(287.3,-28.8,-7),(49,5,43),2.1,(0,4,0))
    g.billet('Enamel backing',rust,(407,-29,-5),(50,5.4,45),1.75,(0,-3,0))
    g.billet('Ferry sign fragment',sign,(407,-31.3,-5),(47,2.1,41.6),.72,(0,-3,0))
    # These markings read correctly in Unreal's left-handed camera. The
    # raised diagonal on the thumb catch continues the same brush stroke.
    g.stroke('Remnant of a seven',hemp,[(417,-32.4,5),(398,-32.4,4),(409,-32.4,-15)],2,sides=7)
    g.stroke('Crossbar',hemp,[(410,-32.4,-4),(398,-32.4,-5)],1.45,sides=6)
    for x,z,turn in ((391,-18,9),(425,8,-35),(425,-16,24)):
        g.stud(x,-32.1,z,2.9,turn)
    g.stud(313,-30,-6,5.8,-17)


def _badges(g):
    # The two skies and the western pole star, stamped on an old ferry
    # token that has been pressed into service as a field repair.
    g.billet('Folded plate edge',iron,(287,-29.2,-5.2),(51.4,3.4,45),1.26,(0,4,0))
    g.billet('Painted plate',green,(287,-30.7,-5.2),(47.2,2.36,39.1),.83,(0,4,0))
    g.peg('Token recess',black,(286,-32.7,-5),(286,-30.7,-5),16,sides=24)
    g.peg('Old ferry token',patina,(286,-33.74,-5),(286,-32.12,-5),14.6,sides=32,bevel=.47)
    g.peg('Face',blue,(286,-34,-5),(286,-33.37,-5),12.5,sides=28)
    g.hoop('Beaten edge',brass,(286,-33.85,-5),13.55,.47,steps=28)
    g.hoop('Sky on the water',patina,(282.42,-34.16,-5.8),6.3,.72,steps=20)
    g.hoop('Sky on the bank',brass,(289.58,-34.46,-5.1),6.32,.71,steps=20)
    for x,z,r in ((285.9,4.89,.92),(285.9,-14.86,.53),(278.4,1.47,.61),(293.35,-12.33,.68)):
        g.peg('Star',brass,(x,-34.2,z),(x,-33.66,z),r,sides=7)
    for x,z,angle in ((270.5,10.17,-33),(269.91,-17.65,42),
                      (303.4,-20.59,-25),(304.14,7.5,-40)):
        g.stud(x,-31.67,z,2.46,angle,steel)
    # Two discoloured pieces of the same sign wrap around onto the rail.
    g.billet('Folded station number',sign,(407,-28.4,15.8),(45.8,2.7,12),.88,(-29,-2.4,0))
    g.billet('Bent lip',rust,(407,-22,24.3),(46,3.6,11.2),1,(-42,-2.5,0))
    g.billet('Enamel at the lip',sign,(408,-20.6,26.12),(41,3.1,10),.74,(-47,-2.1,0))
    # A chip has taken a crescent out of the paint and the slash below has
    # worn through. Flat cuts leave an irregular edge under the grazing light.
    for i,(colour,margin) in enumerate(((rust,1.43),(chip,1.05),(steel,.64))):
        y=-32.29-i*.18
        g.cut('Chipped corner',colour,[(388.55,y,-10.1,.31),(388.8,y,-5,margin),
              (390.14,y,-1.8,margin*1.53),(389.63,y,3.25,margin),(390.4,y,11.7,.21)],thickness=.18)
    for x,z,w,turn in ((401,-8,3.9,-17),(420,-19,6.4,11),(410,-16.9,4.3,-12),
                        (414.5,12.5,12.4,1),(396,10.4,5.8,24)):
        g.billet('Fleck',chip,(x,-32.48,z),(w,.54,1.05),rotation=(0,turn,0))
    g.cut('Cracked enamel',rust,[(400,-32.6,-24,.32),(398,-32.6,-15,.65),
          (401,-32.6,-11,.36),(395,-32.6,-7,.22)],thickness=.32)
    g.cut('Exposed substrate',steel,[(394,-32.5,-22,.33),(403,-32.5,-21,1.36),
          (407,-32.5,-22,.8),(417,-32.5,-21.3,.21)],thickness=.23)
    g.cut('Worn top edge',chip,[(391,-29.76,15,.32),(402,-27.9,20,1),
          (413,-26.33,22,.57),(420,-26.28,21,.26)],thickness=.41)
    # Right side clears the ejection slot mounted by the game at x=352.
    g.billet('Ejector side patch',blue,(289,27.31,-5),(53,4.18,40.2),1.4,(0,-3,0))
    g.billet('Hammered brass shim',patina,(288,29.25,-5),(49.5,1.8,35.9),.72,(0,-3,0))
    g.billet('Flaked enamel',green,(288,29.95,-5),(46,1.73,31),.64,(0,-3,0))
    for side in (-1,1):
        g.stud(288+side*17,30.84,-5,3.47,side*26,steel)
    g.hoop('Repair seal',patina,(288,30.87,-5),8.9,.93,steps=22)
    g.stroke('No 7',canvas,[(283,31,-.24),(291,31,.06),(286,31,-10)],1.15)
    g.billet('Upper rail',iron,(350,29,20),(66,3,3.7),1)
    g.billet('Lower rail',iron,(350,28.5,-4.8),(66,3.7,4),1)
    g.billet('Soot under port',black,(351,27,-15.8),(64,4,12),1.45)
    for i in range(6):
        g.billet('Worn step',iron,(332+7.4*i,29,-16.23),(3.6,1.3,8.5),.35,(0,-19,0))
    g.billet('Hand fitted cover',iron,(410,27,-6),(47,4.26,40),1.7)
    g.billet('Hammered cover',blue,(410,29.1,-5.5),(42,3.04,36.7),1.43)
    for x in (394,425):
        g.stud(x,30.38,-6,3.34,x-410,patina)
    for i in range(5):
        g.billet('Cut vent',black,(399+i*5.3,30.44,-4.4),(2.43,1.4,20),.53,(0,-12,0))


def _rail_trim(g):
    # Broad dark flats against broken, thin highlights on the top edges.
    # This is the region of the model most frequently visible in game.
    for s in (-1,1):
        g.billet('Rail return',black,(263,21.2*s,13),(10.2,12,29),2.45)
        g.billet('Receiver spine',blue,(343,27.2*s,18),(158,2.1,9.6),.76)
        g.billet('Milled return',steel,(306,26.8*s,21),(76,2.8,1.9),.58)
        g.billet('Short rail',green,(301,21.1*s,27.58),(66,9.7,3.8),1.18)
        g.billet('Long catch',iron,(326,21.06*s,28.46),(51,5.4,1.46),.56)
        g.billet('Worn rail corners',steel,(288,22.24*s,29.24),(29,2.7,1.43),.52)
        g.billet('Blunt end',blue,(265.1,21.3*s,27.56),(8.1,7.83,3.82),.9)
        g.billet('Staked strap',blue,(401,23*s,26),(25,8.6,4.7),1.11)
        g.billet('Test stripe',rust,(398,21.23*s,28.48),(6.5,5.28,1.52),.54)
        g.peg('Band stud',black,(417,21*s,27),(417,21*s,29.6),3.9,sides=14)
        g.peg('Band boss',steel,(417,21*s,29),(417,21*s,30.28),3.02,sides=12)
        g.peg('Rail screw',patina,(277,20.6*s,29),(277,20.6*s,30.6),3.56,sides=14)
        g.billet('Scored slot',black,(277,20.6*s,30.61),(4.49,1.1,.54),rotation=(0,0,-29*s))
        for i in range(3):
            g.billet('Witness marks',black,(288+4.3*i,21.1*s,29.94),
                     (1.43,4.45,1.15),rotation=(0,0,-27*s))
        g.billet('Lower rail flange',iron,(318,24.33*s,-33.3),(108,4,5.8),1.05)
        g.billet('Ground edge',steel,(294,25.94*s,-33),(39,1.3,1.26),.28)
        g.cut('Tool drift',steel,[(268,28.06*s,18,.2),(278,28.1*s,18,.84),
              (283,28.1*s,17,.55),(298,28.07*s,17,.18)],thickness=.33)
        for i in range(5):
            g.billet('Punch mark',black,(352+i*4.3,28.3*s,17.9),
                     (1.94,1.08,6.24),.36,(0,-22,0))
        g.peg('Rail plug',steel,(257.8,21*s,13.8),(259.7,21*s,13.8),3.52,sides=12)
        g.billet('Plug slot',black,(257.64,21*s,13.8),(1,4.2,1.12),rotation=(-28*s,0,0))
    # This straight, protected run must stay clear as the breech slides
    # below the aim line. The inboard arcs only wear at the tips.
    g.wheel('Front plug face',black,(1,0,0),(0,0,19),[(394,15.83),(401,15.83)],sides=22)
    g.billet('Crown notch',iron,(405,0,34.8),(16.3,9.6,2.66),.83)
    g.billet('Crown stripe',steel,(407,-1.2,36),(11.3,3.1,.7))
    g.billet('Tin catch',iron,(352,-45.3,14.1),(57.15,2.8,2.4),.72)
    g.billet('Old nickel',steel,(344,-46.7,13.92),(31.06,1,1.92),.41)
    g.billet('Heel latch',iron,(311,-29,-7),(13,5.6,15),1.04)
    g.billet('Gate latch',blue,(311,-32,-7),(9.4,2.2,13.7),.52)
    g.billet('Latch handle',patina,(312,-34.4,-8),(4.86,3,11),1.07,(0,-22,0))
    for i in range(4):
        g.billet('Gate rib',iron,(341+7*i,-33.09,-3),(2,1,10),.37,(0,-10,0))
    for i in range(2):
        g.billet('Port groove',black,(336+32*i,-38.6,-16.8),(4.2,13.26,.68))
    g.billet('Locking corner',iron,(352,-44.7,-18.84),(58,3,3.52),.62)


def _cassette(g):
    g.group = 'Pack'
    # Keep the in-game scale, witness, and four visible case heads clear.
    # Four nearly square corners give the soft finger pads a broad contact.
    g.billet('Cassette tray',black,(352,-52.2,-5.76),(49,37,17.08),1.24)
    g.billet('Feed floor',rust,(351,-52.1,2.35),(44,36.3,.96),.3)
    g.billet('Stamped heel',blue,(327,-52,-6),(2.6,36,15.8),.68)
    g.billet('Scale panel',black,(325.65,-52,-6.5),(1.3,26,9),.31)
    g.billet('Bottom lip',iron,(325.6,-52,-13),(1.46,34,2.2),.46)
    g.billet('Bright heel',steel,(325.55,-52,.2),(1.4,34,2.5),.48)
    for y in (-66,-38):
        g.billet('Heel ears',green,(326.8,y,-4.5),(3.3,4,15),.59)
    g.billet('Baseplate',green,(352,-70,-3),(52,6,26),1.22)
    g.billet('Stepped base',iron,(352,-74,-3),(47,3.2,23.6),1.16)
    g.billet('Palm saddle',blue,(352,-76.3,-3),(42,2.54,20),1)
    g.billet('Worn palm swell',rust,(352,-77,-3),(29,1.4,13),.45)
    g.billet('Thumb rest',green,(352,-76.1,5),(39,3.8,5),1.1)
    g.stroke('Latch slash',hemp,[(356,-78.14,-8),(349,-78.14,2)],1.2)
    for x in (331,373):
        g.billet('Finger rim',iron,(x,-58.7,-15.23),(4.1,23,1.88),.52)
        g.stud(x,-75.25,-3,2.5,25)
    g.billet('Curled pad seat',blue,(352,-58.8,-15.1),(44,23,2.12),.63)
    g.billet('Retaining lip',iron,(374,-54,5.9),(4,35,8.5),1.1)
    g.billet('Rail polish',steel,(374,-54,10.1),(4,32,1.4),.55)
    g.billet('Thumb witness',sign,(361,-77.4,5.6),(10,1.94,2.6),.4)
    g.billet('Creased rim',steel,(353,-73.05,8.75),(41,1.42,1.26),.37)
    g.billet('Enamel edge',chip,(359,-78,6.62),(4.3,.66,1.15),.28)
    g.billet('Dark insert',black,(352,-77.49,-3.4),(26,1.02,11.7),.44)
    g.billet('Worn enamel',rust,(351,-78,-3.3),(24,.55,10.63),rotation=(0,3,0))
    for i in range(3):
        g.billet('Thumb ridge',blue,(342.4+i*3.28,-78.16,-3.7),(1.06,.64,6.7),rotation=(0,4,0))
    for x in (333,370):
        g.billet('Scraped base',steel,(x,-73.9,-13.9),(6.3,2.18,1.35),.47)
    g.cut('Ground lip',steel,[(324.72,-65,-13,.2),(324.72,-59,-13,.46),
          (324.72,-53,-12.86,.23)],axis=0,thickness=.16)


def _bolt(g):
    g.group = 'Bolt'
    g.wheel('Scored slide',steel,(1,0,0),(0,0,19),
            [(226,11.6),(228,11.8),(390,11.8),(392,11.6)],sides=24)
    g.wheel('Sleeve',blue,(1,0,0),(0,0,19),[(256,12),(259,12.6),(310,12.6),(313,12)],sides=24)
    g.wheel('Rail wear',black,(1,0,0),(0,0,19),[(314,12.1),(316,12.6),(350,12.6),(352,12.1)],sides=22)
    g.wheel('Scorched plug',rust,(1,0,0),(0,0,19),[(246,14),(249,15),(258,15)],sides=18)
    g.wheel('Slide bell',black,(1,0,0),(0,0,19),
            [(220,11),(222,14),(228,16.1),(242,16.1),(247,14)],sides=24)
    g.wheel('Painted cap',sign,(1,0,0),(0,0,19),[(218,10.4),(219.7,12.6),(223,12.6)],sides=24)
    g.wheel('Ember seal',patina,(1,0,0),(0,0,19),[(216.7,6),(217.4,7.7),(219,8)],sides=20)
    g.wheel('Bent coin',silver,(1,0,0),(0,0,19),[(215.8,5.3),(216.4,5.9),(218,5.9)],sides=18)
    g.billet('Coin slot',black,(215.6,0,19),(1.1,10.8,2.2),.4,(33,0,0))
    # Deliberately not concentric with the newer coin. The white witness
    # was painted when the split rim was peened back under the dark band.
    g.hoop('Beaten cap edge',rust,(218.25,0,19),9.18,.52,axis=0,steps=28)
    g.hoop('Rear seal',black,(217.3,0,19),6.66,.55,axis=0)
    for i in range(10):
        a=tau*i/10+.1
        y,z=11.47*cos(a),19+11.47*sin(a)
        g.peg('Peened witness',iron if i%3 else chip,(218.55,y,z),(220.27,y,z),.72,sides=7)
    for i in (-1,1):
        g.billet('Service slash',hemp,(217.75,-4.89*i,19+7.46*i),(1.25,2.5,4.82),.46,(33,0,0))
    for j,(x,w,r,dye) in enumerate(((223,2.3,14.92,iron),(228,2.55,16.52,blue),
                                 (238,2.65,16.59,blue),(243,3.8,16.58,steel),
                                 (248,2.35,15.52,iron),(256,1.87,15.37,patina))):
        g.wheel('Wear band',dye,(1,0,0),(0,0,19),[(x,r-.74),(x+.57,r),
                (x+w-.57,r),(x+w,r-.74)],sides=24)
    for i in range(14):
        a=tau*i/14
        g.billet('Knurled crown',iron if i%4 else steel,
                 (233.48,15.98*cos(a),19+15.98*sin(a)),(8.5,1.26,2.82),.34,
                 (math.degrees(a),-15,0))
    g.billet('Old black seam',black,(276,0,31.57),(32,3.1,.59))
    g.billet('Bright rub',iron,(272,-4.1,30.61),(22.1,2.4,.83),rotation=(20,0,0))
    g.billet('Broken rub',steel,(263,-5.32,30.38),(5.1,1.2,.47),rotation=(22,0,0))
    for i in range(3):
        g.wheel('Burnt edge',black if i==1 else iron,(1,0,0),(0,0,19),
                [(291+5*i,12.81),(293.4+5*i,12.81)],sides=20)


def _loop(g):
    g.group = 'Loop'
    g.peg('Lower hinge',black,(359,-29,-34),(359,23,-34),11.4,sides=18,bevel=1.44)
    g.peg('Hinge screw',iron,(359,-33,-34),(359,-28,-34),7.3,sides=16,bevel=.9)
    g.billet('Hinge slot',black,(359,-33,-34),(11,1.5,3),.4,(0,-17,0))
    # A soft oval curve around the first finger. Arc and heel have very
    # different angles, even when seen in silhouette during inspection.
    path = [(359,-34),(375,-43),(382,-53),(383,-62),(380,-72),(374,-79),
            (364,-83),(351,-84),(329,-82),(293,-76.4),(270,-72),
            (263,-68),(261,-60),(263,-52),(267,-45),(267,-39.98)]
    rings = []
    for i,(x,z) in enumerate(path):
        dx = path[min(len(path)-1,i+1)][0]-path[max(0,i-1)][0]
        dz = path[min(len(path)-1,i+1)][1]-path[max(0,i-1)][1]
        q = atan2(dz,dx)
        rings.append([(x-5*sin(q)*_shape(cos(a),.6),6.5*_shape(sin(a),.6),
                       z+5*cos(q)*_shape(cos(a),.6)) for a in [tau*j/12 for j in range(12)]])
    g.loft('Cast lower guard',blue,rings)
    for i in range(5):
        g.billet('Palm wrap',dirty if i%2 else canvas,(275+11.5*i,0,-73.6-1.88*i),
                 (11.4,16,13),2.8,(0,9.3,0))
    for side in (-1,1):
        g.stroke('Guard reveal',iron,[(334,6.41*side,-82.6),(351,6.41*side,-84),
            (363,6.41*side,-83),(373,6.41*side,-79),(379,6.41*side,-72),
            (382.2,6.41*side,-62),(381.2,6.41*side,-54)],.96)
        g.stroke('Worn guard',steel,[(363,6.91*side,-83),(373,6.91*side,-79),
            (379,6.91*side,-72)],[.49,.78,.41])
        for i in range(4):
            g.peg('Blind stitch',hemp,(273+11*i,7.92*side,-74-1.8*i),
                  (280+11*i,7.92*side,-75-1.8*i),.63,sides=5)
    g.hoop('Hinge lip',black,(359,-33.22,-34),5.9,.62,steps=18)


def _trigger(g):
    g.group = 'Trigger'
    g.stock('Old brass shoe',patina,[(-57,321.4,3.1,2.5),(-56,320,4,3.3),
            (-53.5,319,4.1,3.5),(-50.5,318.4,4.1,3.6),(-48,318.5,4.1,3.6),
            (-43,320,4.5,3.7),(-39,322.5,4.8,4),(-35,323,4.8,4.1)],upright=True,
            sides=12,power=.56)
    g.peg('Shoe pin',black,(323,-6,-37.5),(323,6,-37.5),3.7,sides=14,bevel=.6)
    for side in (-1,1):
        g.billet('Wear on the shoe',brass,(319.4,3.94*side,-52),(1.42,.67,6.8),.32,(0,-9,0))


def build():
    """Create one editable set in the current scene and return object lists."""
    g = Workshop()
    _stock(g)
    _joinery(g)
    _fore_end(g)
    _receiver(g)
    _badges(g)
    _rail_trim(g)
    _cassette(g)
    _bolt(g)
    _loop(g)
    _trigger(g)
    bpy.context.view_layer.update()
    return g.groups
