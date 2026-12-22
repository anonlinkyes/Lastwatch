"""Small shared library for closed, UV-mapped, weighted character surfaces.

All widths here are radii except for blocks. A pole follows a measured
surface, so sutures and contours share the silhouette in moving poses.
"""
from math import cos, sin, pi, tau, exp, copysign, floor

from mathutils import Matrix, Vector as V

if __package__:
    from . import Arms
else:
    import Arms


X, Y, Z = V((1.,0.,0.)), V((0.,1.,0.)), V((0.,0.,1.))
IDENTITY = Matrix.Identity(3)


def sat(t):
    return min(1., max(0.,t))


def ease(t):
    t=sat(t)
    return t*t*(3.-2.*t)


def signed(t,power):
    return copysign(abs(t)**power,t)


def fade(x,width):
    return exp(-(x/width)**2)


def skin(joint):
    return {joint:1.} if isinstance(joint,str) else joint


def blend(a,b,t):
    return Arms._blend(skin(a),skin(b),sat(t))


def radii(x):
    return (x,x) if isinstance(x,(float,int)) else x


def plane(tangent,guide=X):
    a=tangent.normalized()
    if abs(guide.normalized().dot(a))>.998:
        guide=Y if abs(a.y)<.84 else Z
    x=(guide-a*a.dot(guide)).normalized()
    return x,a.cross(x).normalized()


def smooth(path,divisions=2):
    """Interpolate a short hand-drawn spline, through its endpoints."""
    path=list(map(V,path))
    result=[]
    for i in range(len(path)-1):
        a,b,c,d=path[max(0,i-1)],path[i],path[i+1],path[min(len(path)-1,i+2)]
        for j in range(divisions):
            t=j/divisions
            result.append(b+.5*t*(c-a+t*(2.*a-5.*b+4.*c-d+t*(3.*b-3.*c+d-a))))
    return result+path[-1:]


def profile(rows,z):
    """Linear interpolation through horizontal sections."""
    for i in range(len(rows)-1):
        if rows[i+1][0]>=z:
            break
    a,b=rows[i:i+2]
    t=sat((z-a[0])/(b[0]-a[0]))
    return tuple(x+(y-x)*t for x,y in zip(a[1:],b[1:]))


class Sculpt(Arms._Pattern):
    def attach(self,rig):
        ob=super().attach(rig)
        ob.name=rig.name+' | field dress'
        ob.data.name=rig.name+' | sculpt'
        ob.data.uv_layers[0].name='Grain'
        ob.modifiers[0].name=rig.name+' | deform'
        return ob

    def loft(self,bone,color,rows,closed=False):
        """Stitch equal-sided sections. Inputs ordered about a centre."""
        strips=[]
        length=0.
        for i,ring in enumerate(rows):
            weight=bone[i] if isinstance(bone,list) else bone
            row=[self.vert(p,skin(weight(j,p) if callable(weight) else weight))
                 for j,p in enumerate(ring)]
            dye=color[i] if isinstance(color,list) else color
            if strips:
                length=self.sew(strips[-1],row,dye,length)
            elif not closed:
                self.cap(row,dye)
            strips.append(row)
        if closed:
            self.sew(strips[-1],strips[0],color[0] if isinstance(color,list) else color,length)
        else:
            self.cap(strips[-1],dye)
        return strips

    def cap(self,ring,color):
        weights=self.weights[ring[0]]
        center=sum((self.points[i] for i in ring),V())/len(ring)
        self.end(ring,color(0) if callable(color) else color,center,weights)

    def path(self,bone,color,points,radius,n=7,guide=X,power=1.,closed=False,roll=0.):
        """A swept section. Radius can be a list of independent (x,y) widths."""
        points=list(map(V,points))
        rows=[]
        for i,p in enumerate(points):
            a=points[(i-1)%len(points)] if closed or i else p
            b=points[(i+1)%len(points)] if closed or i<len(points)-1 else p
            tangent=(p-a).normalized()+(b-p).normalized()
            if tangent.length<.001:
                tangent=b-a
            u,v=plane(tangent,guide)
            guide=u
            rx,ry=radii(radius[i] if isinstance(radius,list) else radius)
            phase=roll[i] if isinstance(roll,list) else roll
            ring=[]
            for j in range(n):
                angle=tau*j/n+phase
                ring.append(p+u*rx*signed(cos(angle),power)+v*ry*signed(sin(angle),power))
            rows.append(ring)
        return self.loft(bone,color,rows,closed)

    def ball(self,bone,color,center,abc,n=8,k=5,turn=IDENTITY,power=1.):
        pos=V(center)
        a,b,c=abc
        rings=[]
        for i in range(1,k+1):
            lat=pi*i/(k+1)-pi/2
            length=signed(cos(lat),power)
            rings.append([pos+turn @ V((a*length*signed(cos(tau*j/n),power),
                                        b*length*signed(sin(tau*j/n),power),
                                        c*signed(sin(lat),power))) for j in range(n)])
        return self.loft(bone,color,rings)

    def disk(self,bone,color,center,axis,radius,thickness,n=10,guide=Y):
        center,half=V(center),V(axis).normalized()*thickness*.5
        return self.path(bone,color,[center-half,center+half],radius,n,guide)

    def hoop(self,bone,color,center,axis,radius,thick,n=12,k=5,guide=Y):
        x,y=plane(V(axis),guide)
        a,b=radii(radius)
        path=[V(center)+x*a*cos(tau*j/n)+y*b*sin(tau*j/n) for j in range(n)]
        return self.path(bone,color,path,thick,k,V(axis),closed=True)

    def block(self,bone,color,center,size,turn=IDENTITY,bevel=.11):
        a,b,c=V(size)*.5
        edge=min(a,b)*bevel
        ring=[(a-edge,b),(-a+edge,b),(-a,b-edge),(-a,-b+edge),(-a+edge,-b),
              (a-edge,-b),(a,-b+edge),(a,b-edge)]
        return self.loft(bone,color,[[V(center)+turn @ V((x,y,z)) for x,y in ring] for z in (-c,c)])

    def patch(self,bone,color,point,m=8,n=5,depth=.15):
        """A fitted piece on the outside of an existing surface, closed at the rim."""
        grid=[]
        for j in range(n+1):
            row=[]
            for i in range(m+1):
                row.append(point(i/m,j/n,0.))
            for i in range(m,-1,-1):
                row.append(point(i/m,j/n,-depth))
            grid.append(row)
        last=None
        length=0.
        for j,row in enumerate(grid):
            weight=bone[j] if isinstance(bone,list) else bone
            ring=[self.vert(p,skin(weight(i,p) if callable(weight) else weight))
                  for i,p in enumerate(row)]
            if last:
                length=self.sew(last,ring,color,length)
            if j==0 or j==n:
                for i in range(m):
                    a,b,c,d=ring[i],ring[i+1],ring[-i-2],ring[-i-1]
                    width=(self.points[a]-self.points[b]).length
                    self.face((a,b,c,d),color,((0.,0.),(width,0.),(width,depth),(0.,depth)))
            last=ring

    def bands(self,bone,color,sections,n=14,power=.92,offset=None):
        """Vertical profile of (height, forward offset, depth, half-width)."""
        rings=[]
        for i,(z,x,a,b) in enumerate(sections):
            ring=[]
            for j in range(n):
                t=tau*j/n
                p=V((x+a*signed(cos(t),power),b*signed(sin(t),power),z))
                ring.append(offset(i,t,p) if offset else p)
            rings.append(ring)
        return self.loft(bone,color,rings)
