"""Build the editable flat-colour harbour models in centimetres, then export standard GLB 2.0."""
from pathlib import Path
from math import sin, cos, pi, sqrt
import json, struct, random
R = random.Random(107)
ROOT = Path(__file__).resolve().parents[1]
INK='192e3a'; BRASS='b58247'; GOLD='e7b96c'; PAPER='eee3bf'; TEAL='498e8d'; DARK='264657'; RED='bd654e'; LIGHT='ffd788'
def add(a,b): return tuple(x+y for x,y in zip(a,b))
def sub(a,b): return tuple(x-y for x,y in zip(a,b))
def mul(a,k): return tuple(x*k for x in a)
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def unit(a):return mul(a,1/max(0.000001,sqrt(sum(x*x for x in a))))
def pos(c,d):return add(c,d)
class Mesh:
    def __init__(self): self.v=[]; self.c=[]
    def face(self,a,b,c,col):
        normal=unit(cross(sub(b,a),sub(c,a)))
        shade=(0.78+0.18*abs(normal[2])+0.08*normal[1])*R.uniform(.975,1.025)
        rgb=bytes([min(255,int(int(col[i:i+2],16)*shade)) for i in (0,2,4)]+[255])
        self.v.extend([a,b,c]);self.c.extend([rgb]*3)
    def quad(self,a,b,c,d,col):self.face(a,b,c,col);self.face(c,d,a,col)
    def box(self,c,size,col):
        x,y,z=[a*.5 for a in size]
        v=[add(c,(i,j,k)) for k in (-z,z) for j in (-y,y) for i in (-x,x)]
        for a,b,d,e in [(0,2,3,1),(4,5,7,6),(0,1,5,4),(1,3,7,5),(3,2,6,7),(2,0,4,6)]:self.quad(v[a],v[b],v[d],v[e],col)
    def pipe(self,a,b,r,s,col,n=10):
        axis=unit(sub(b,a)); u=unit(cross(axis,(1,0,0) if abs(axis[0])<.85 else (0,1,0)));v=cross(axis,u)
        def ring(p,rad,i):return add(p,mul(add(mul(u,cos(2*pi*i/n)),mul(v,sin(2*pi*i/n))),rad))
        for i in range(n):
            aa,ab,ba,bb=ring(a,r,i),ring(a,r,i+1),ring(b,s,i),ring(b,s,i+1)
            self.quad(aa,ab,bb,ba,col);self.face(a,ab,aa,col);self.face(b,ba,bb,col)
    def path(self,points,r,col,n=7):
        for a,b in zip(points,points[1:]): self.pipe(a,b,r,r,col,n)
    def ball(self,c,rad,col,n=12,k=7):
        def p(i,j):
            t=pi*j/k;h=2*pi*i/n
            return add(c,(rad[0]*sin(t)*cos(h),rad[1]*sin(t)*sin(h),rad[2]*cos(t)))
        for j in range(k):
            for i in range(n):
                if j: self.face(p(i,j),p(i,j+1),p(i+1,j),col)
                if j+1<k:self.face(p(i+1,j),p(i,j+1),p(i+1,j+1),col)
    def glb(self,name):
        # Store in glTF right-handed metres. Vertex RGB is linear, per glTF 2.0.
        p=[(y/100,z/100,-x/100) for x,y,z in self.v]
        data=b''.join(struct.pack('<fff',*v) for v in p)
        rgb=b''.join(bytes([round((x/255)**2.2*255) for x in c[:3]]+[255]) for c in self.c)
        binary=data+rgb
        doc={'asset':{'version':'2.0','generator':'Tide Post atelier'},'scene':0,'scenes':[{'nodes':[0]}],'nodes':[{'mesh':0,'name':name}],'meshes':[{'name':name,'primitives':[{'attributes':{'POSITION':0,'COLOR_0':1},'material':0}]}],'materials':[{'name':'Pigment','doubleSided':True,'pbrMetallicRoughness':{'metallicFactor':0,'roughnessFactor':1}}],'buffers':[{'byteLength':len(binary)}],'bufferViews':[{'buffer':0,'byteOffset':0,'byteLength':len(data)},{'buffer':0,'byteOffset':len(data),'byteLength':len(rgb)}],'accessors':[{'bufferView':0,'componentType':5126,'count':len(p),'type':'VEC3','min':list(map(min,zip(*p))),'max':list(map(max,zip(*p)))},{'bufferView':1,'componentType':5121,'normalized':True,'count':len(p),'type':'VEC4'}]}
        js=json.dumps(doc,separators=(',',':')).encode();js+=b' '*(-len(js)%4)
        out=struct.pack('<4sII',b'glTF',2,28+len(js)+len(binary))+struct.pack('<I4s',len(js),b'JSON')+js+struct.pack('<I4s',len(binary),b'BIN\0')+binary
        (ROOT/'Art'/('SM_TP_'+name+'.glb')).write_bytes(out)
        print(name,len(p)//3)

def courier():
    m=Mesh()
    m.ball((0,0,0),(22,42,29),INK,20,12);m.ball((-2,0,2),(22,38,26),'44606a',20,10)
    # A paper drawer and brass paper guides are visible through the belly porthole.
    for x in (-1,1):
        m.pipe((x*17,-2,-3),(x*21,-2,-3),18,17,BRASS,22)
        m.pipe((x*21,-2,-3),(x*22,-2,-3),15,15,'89bebe',20)
        for j in range(3):m.box((x*22.6,-3,-10+j*2),(1,17-j*2,1.2),PAPER)
        m.ball((x*15,-23,13),(7,7,7),BRASS);m.ball((x*19,-25,14),(4,4,4),INK);m.ball((x*21,-26,16),(1.8,1.6,1.7),PAPER)
        m.face((x*13,10,1),(x*33,31,-11),(x*16,22,-12),BRASS)
        for j in range(4):m.box((x*17,15+j*3,4),(3,1,12-j),GOLD)
    for a,b in [((0,30,0),(0,49,16)),((0,31,0),(0,51,-20))]:m.pipe(a,b,7,2,INK)
    m.face((0,34,0),(0,51,-21),(0,49,18),TEAL)
    for j in range(4):m.face((0,j*8-8,21),(0,j*8+4,36-j),(0,j*8+8,19),BRASS)
    m.path([(0,-16,22),(0,-18,40),(0,-29,49),(0,-41,47),(0,-50,34)],1.8,GOLD)
    m.pipe((0,-50,36),(0,-50,29),3.8,4.6,BRASS);m.ball((0,-50,27),(4,4,5),LIGHT)
    m.glb('MS03')
def creatures():
    m=Mesh();m.ball((0,0,5),(7,11,5),RED)
    for j in (-1,1):
        for k in range(3):m.path([(0,j*6,5),(k*3-4,j*13,6),(k*4-6,j*16,0)],.8,BRASS)
        m.pipe((-2,j*8,7),(-7,j*13,11),2.5,1.4,RED);m.pipe((-7,j*13,11),(-10,j*15,13),2,0.3,GOLD)
        m.ball((-5,j*4,10),(1.5,1.5,2),INK)
    m.glb('ProofCrab')
    m=Mesh();m.ball((0,0,7),(12,13,9),'9ad9c9')
    for i in range(7):
        a=2*pi*i/7;x,y=9*cos(a),9*sin(a)
        m.path([(x,y,4),(x+2,y,-3),(x-1,y+1,-11),(x+2,y-2,-19+i%3)],.8,PAPER,4)
    m.glb('EchoBell')
    m=Mesh();m.ball((0,0,0),(3,7,2),TEAL);m.pipe((-2,0,3),(2,0,3),4,4,BRASS,16);m.pipe((-2.3,0,3),(-2,0,3),3.5,3.5,PAPER,14);m.path([(-2.6,0,3),(-2.6,-2,5)],.3,INK);m.glb('ClockSnail')
    m=Mesh();m.face((0,-12,2),(-17,6,0),(0,8,-2),PAPER);m.face((0,-12,2),(0,8,-2),(17,6,0),'a5c0bb');m.path([(0,7,-2),(0,16,-1),(1,22,1)],.6,INK);m.glb('PaperRay')
def objects():
    m=Mesh();m.box((0,0,0),(1,16,11),PAPER)
    m.path([(-.7,-7,4),(-.7,0,-.8),(-.7,7,4)],.28,BRASS)
    m.pipe((-.7,0,-1),(-1.4,0,-1),1.5,1.6,RED,12)
    for i in range(4):m.box((-.6,4+i*.6,-3),(.25,.25,1.8),TEAL)
    m.glb('Letter')
    m=Mesh();m.pipe((-1,0,0),(1,0,0),3,3,GOLD,8)
    for j in range(8):
        a=j*pi/4;m.ball((0,3*cos(a),3*sin(a)),(1,1,1),PAPER,5,3)
    m.glb('InkGear')
    m=Mesh();m.box((0,0,0),(3,46,25),INK);m.box((-1.6,0,0),(.65,43,22),BRASS);m.box((-2,0,0),(.5,41,20),DARK)
    for y in (-21.8,21.8):
        for z in (-10.8,10.8):m.ball((-2,y,z),(1.2,.9,.9),GOLD,6,4)
    m.glb('Instrument')
    m=Mesh()
    for i in range(10):
        a=i*2*pi/10;m.pipe((0,0,0),(0,0,5),18,16,DARK,10) if i==0 else None
        m.pipe((12*cos(a),12*sin(a),2),(17*cos(a),17*sin(a),8+i%3*3),3,0.2,'a5d6c9',5)
    m.glb('SaltShell')
    m=Mesh();m.pipe((0,0,0),(0,0,5),5,5,BRASS);m.pipe((0,0,5),(0,0,13),2.4,1.6,INK);m.ball((0,0,16),(3,3,3),RED);m.glb('Stamp')
    m=Mesh();m.box((0,0,1),(7,10,2),BRASS);m.pipe((0,0,2),(-2,0,10),1,1,GOLD);m.ball((-2,0,11),(2,2,2),RED);m.glb('LampLever')
def architecture():
    m=Mesh()
    for z,r,s,h,col in [(0,140,127,26,DARK),(26,100,79,80,BRASS),(106,82,54,260,TEAL),(366,58,53,16,BRASS),(382,54,36,165,TEAL),(547,59,62,15,BRASS),(562,38,38,51,LIGHT),(613,62,9,35,INK),(648,8,3,40,GOLD)]:
        m.pipe((0,0,z),(0,0,z+h),r,s,col,14)
    for i in range(10):
        a=2*pi*i/10;x,y=40*cos(a),40*sin(a);m.pipe((x,y,561),(x,y,615),2.5,2.5,DARK,6)
    for z in range(125,500,45):m.box((-63+(z-125)*.08,0,z),(8,9,16),GOLD)
    m.glb('NozzleTower')
    m=Mesh();m.box((0,0,7),(135,150,14),DARK)
    for x in (-40,40):
        for y in (-53,53):m.pipe((x,y,10),(x,y,110),4,4,BRASS);m.pipe((x,y,11),(x,y,22),7,6,TEAL)
    for z,w,d in [(108,132,167),(116,116,150),(124,96,132)]:m.box((0,0,z),(w,d,8),TEAL)
    m.box((0,0,63),(58,74,80),DARK);m.box((-30,0,69),(3,60,43),BRASS)
    for y in (-20,0,20):m.ball((-32,y,71),(2,6,11),'9ed3ba')
    m.glb('SodaShrine')
    m=Mesh()
    for j in range(17):
        y=(j-8)*31;m.box((0,y,-4+R.uniform(-1,1)),(185+R.uniform(-7,7),29,9),R.choice(['685e51','706556','877456','605951']))
        for x in (-70,70):m.ball((x,y,1),(1.2,1.2,.45),BRASS,5,3)
    for y in [-260,260]:
        for x in (-85,66):m.pipe((x,y,-55),(x,y,59),5,4,TEAL);m.ball((x,y,61),(5,5,4),GOLD)
        m.path([(-85,y,48),(0,y,42),(66,y,48)],1.7,BRASS)
    m.glb('ObservationDeck')
    m=Mesh()
    for i in range(220):
        a=R.uniform(0,2*pi);r=R.uniform(340,4200);x=r*cos(a);y=r*sin(a);z=-120+R.uniform(-25,10);s=R.uniform(9,70)
        m.ball((x,y,z),(s*1.4,s,s*.75),R.choice(['456665','386468','48767a','38616a']),7,4)
        if i%3:continue
        for j in range(4):
            xx=x+R.uniform(-25,25);yy=y+R.uniform(-25,25);h=R.uniform(24,115)
            m.path([(xx,yy,z),(xx+4,yy+4,z+h*.45),(xx-9,yy+8,z+h)],R.uniform(1.5,4),R.choice(['68958a','519286','b78e71']),5)
    m.glb('Reef')
    m=Mesh();n=28
    for i in range(n):
        for j in range(n):
            def ground(i,j):
                x=(i-n/2)*380;y=(j-n/2)*380
                return (x,y,-142+11*sin(i*1.6+j*.6)+12*cos(j*.9+i*.6))
            m.quad(ground(i,j),ground(i+1,j),ground(i+1,j+1),ground(i,j+1),R.choice(['517679','52737a','577a7d','50747b']))
    m.glb('Silt')
    m=Mesh();n=40
    bands=[(-3100,'163c50'),(-260,'285365'),(60,'326878'),(450,'387f88'),(1100,'528e94'),(3000,'76a9a2'),(8500,'b3c4aa')]
    for (z,lo),(zz,hi) in zip(bands,bands[1:]):
        for i in range(n):
            def p(i,z):return (8000*cos(i*2*pi/n),8000*sin(i*2*pi/n),z)
            start=len(m.c);m.quad(p(i,z),p(i+1,z),p(i+1,zz),p(i,zz),lo)
            m.c[start:]=[bytes.fromhex(c+'ff') for c in [lo,lo,hi,hi,hi,lo]]
    m.glb('WaterColumn')
    m=Mesh()
    for i in range(650):
        x,y,z=R.uniform(-1800,3300),R.uniform(-2300,2300),R.uniform(-90,1500)
        size=R.uniform(.5,2.7);m.face((x,y-size,z),(x,y+size,z),(x,y,z+size*1.4),R.choice(['94b7ae','91b3b0','80a7a5']))
    for i in range(75):
        x=R.uniform(800,2100);y=R.uniform(-1600,1500);z=320+120*sin(y/360)+R.uniform(-55,55);s=R.uniform(4,11)
        m.face((x,y-s,z),(x,y+s,z),(x,y,z+s*.35),'628c91');m.face((x,y+s*.4,z),(x,y+s*1.4,z+s*.5),(x,y+s*1.3,z-s*.3),'61878b')
    m.glb('Drift')
if __name__=='__main__':
    courier();creatures();objects();architecture()

