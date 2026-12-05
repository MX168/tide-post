"""Anatomy and animation for the two animals on the lost post route. Local +X faces forward."""
import math
import numpy as np

SPEC = {'BellLimpet': (.18, True, 6800, 96), 'VeilSkate': (2.80, False, 14500, 64)}
CYCLES = {name: spec[3] for name, spec in SPEC.items()}

def basis(name, xyz):
    _, axes = np.linalg.eigh(np.cov(xyz[:, :2].T))
    along = axes[:, 1].copy()
    if name == 'VeilSkate':
        # The span is bilateral. The longitudinal axis has a narrow tail on just one end.
        best = -1.
        for angle in np.linspace(0, math.pi, 150, endpoint=False):
            direction = np.array([math.cos(angle), math.sin(angle)])
            u = xyz[:, :2] @ direction
            v = xyz[:, :2] @ np.array([-direction[1], direction[0]])
            near, far = np.quantile(u, [.075, .925])
            mid = np.ptp(np.quantile(v,[.04,.96]))
            if mid < .001: continue
            widths = [np.ptp(np.quantile(v[t], [.07,.93])) for t in (u<near,u>far)]
            score = abs(widths[0]-widths[1])/mid
            if score > best:
                best = score
                along = direction.copy() if widths[0]<widths[1] else -direction
    elif along[np.argmax(abs(along))] < 0:
        along *= -1
    return [[along[0],along[1],0],[-along[1],along[0],0],[0,0,1]]

def anatomy(name, vertices, bone):
    def surface(x,y,z):
        d = np.square(vertices - [x,y,z]).sum(1)
        return tuple(np.median(vertices[np.argpartition(d,20)[:20]],axis=0))
    if name == 'BellLimpet':
        bone('Body',(-.62,0,-.46),(.58,0,.43),None)
        for i in range(8):
            a=i*math.tau/8
            x,y=math.cos(a),math.sin(a)
            bone('Mantle%02d'%i,(.43*x,.42*y,-.30),surface(.93*x,.92*y,-.63),
                 axis=(-y,x,0),angle=4.6,phase=.67*i)
        return
    bone('Body',(.83,0,0),(-.12,0,0),None)
    for side,suffix in [(-1,'R'),(1,'L')]:
        mid=surface(.20,.54*side,.03)
        wing=bone('Wing'+suffix,(.24,.10*side,0),mid,axis=(1,0,0),angle=11*side)
        bone('WingTip'+suffix,mid,surface(.0,side,.0),wing,axis=(1,0,0),angle=17*side,phase=-.82)
        bone('RearFin'+suffix,(-.07,.20*side,-.12),surface(-.23,.43*side,-.13),
             axis=(1,0,0),angle=6*side,phase=-1.1)
    mid=surface(-.53,0,0)
    tail=bone('TailBase',(-.12,0,0),mid,angle=5,phase=-.58)
    bone('TailTip',mid,surface(-1,0,0),tail,angle=13,phase=-1.3)

def mantle_touch(bone,t):
    i=int(bone[-2:]);a=math.tau*i/8
    pulse=math.sin(math.pi*min(1,t*3)) if t<1/6 else .5+.5*math.cos(math.pi*(t-1/6)/(5/6))
    return (-math.sin(a),math.cos(a),0),-16*pulse,(1,1,1)
