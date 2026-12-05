from make_art import Mesh,INK,GOLD,BRASS,RED,PAPER,TEAL,DARK,ROOT
from math import sin,cos,pi
m=Mesh();m.box((0,0,0),(1,16,11),'e0d9c6');m.glb('BlankLetter')
m=Mesh();m.pipe((0,0,0),(-.3,0,0),2.9,2.9,'606f72',14)
for i in range(8):
    a=i*pi/4;m.ball((-.5,2.7*cos(a),2.7*sin(a)),(.2,.2,.2),'b9b7a1',5,3)
m.path([(-.6,-1.8,0),(-.6,0,-1.2),(-.6,1.8,.9)],.18,'404d52',4);m.glb('GreyImprint')
m=Mesh();m.pipe((0,0,0),(-1,0,0),4.4,4.8,BRASS,14);m.pipe((-1,0,0),(-1.5,0,0),3.7,3.7,'bce4c8',14)
m.glb('LampGlass')
m=Mesh()
# A spare paper ribbon with uneven selvage winds around the sunrise axis.
for i in range(54):
    a=i*.23;b=(i+1)*.23
    def edge(t,z):return (13*cos(t),13*sin(t),z+1.7*t)
    m.quad(edge(a,0),edge(b,0),edge(b,2.8),edge(a,2.8),GOLD if i%6 else PAPER)
m.glb('SunriseRibbon')

