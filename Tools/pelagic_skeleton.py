"""Physical size, screen budgets and local anatomical cycles for the outer-harbour animals.
Local +X is the snout or arm crown; crabs face the chelae. Sizes are metres."""
import math
import numpy as np
# length, floor pivot, triangles, cycle in frames at 24 fps
SPEC = {
    'BottlenoseDolphin': (2.70, False, 13800, 32),
    'HumpbackWhale': (15.8, False, 26000, 144),
    'GiantSquid': (6.5, False, 21500, 92),
    'OceanGreenTurtle': (1.55, False, 15000, 108),
    'MoonJelly': (.43, False, 3800, 66),
    'ReefRockCrab': (.37, True, 6800, 52),
    'JuvenileReefCrab': (.105, True, 3600, 42),
    'GlassShrimp': (.107, False, 2400, 34),
    'BigeyeTrevally': (.40, False, 3900, 38),
    'GiantReefOctopus': (4.65, True, 29500, 124),
}
CYCLES = {name: row[3] for name,row in SPEC.items()}
def basis(name,xyz):
    flat=xyz[:,:2];_,axes=np.linalg.eigh(np.cov(flat.T));along=axes[:,-1].copy()
    if along[np.abs(along).argmax()]<0:along*=-1
    left=np.array([-along[1],along[0]])
    if name=='BottlenoseDolphin':
        # Tail flukes form a much wider horizontal span than the narrow rostrum.
        station=flat@along;side=flat@left
        if np.ptp(side[station>np.quantile(station,.89)])>np.ptp(side[station<np.quantile(station,.11)]):along=-along
    elif name=='ReefRockCrab':along=-along
    elif name=='JuvenileReefCrab':along=-left
    elif name in ('HumpbackWhale','BigeyeTrevally','GlassShrimp','GiantSquid','OceanGreenTurtle'):
        along=-along
    return ((along[0],along[1],0),(-along[1],along[0],0),(0,0,1))

def anatomy(name,v,b):
    def tip(x,y,z):
        target=np.array((x,y,z));dist=((v-target)**2).sum(1);ids=np.argpartition(dist, min(28,len(v)-1))[:28]
        return tuple(np.median(v[ids],axis=0))
    def polar(x,y,z):return (float(x),float(y),float(z))
    if name in ('HumpbackWhale','BottlenoseDolphin','BigeyeTrevally'):
        whale=name!='BigeyeTrevally';axis=(0,1,0) if whale else (0,0,1)
        b('Body',(.91,0,.03),(.12,0,.07),None)
        b('Spine',(.12,0,.07),(-.34,0,.08),axis=axis,angle=3 if whale else 7)
        b('Peduncle',(-.34,0,.08),(-.74,0,.08),'Spine',axis=axis,angle=7 if whale else 12,phase=-.54)
        b('Caudal',(-.74,0,.08),(-.97,0,.04),'Peduncle',axis=axis,angle=10 if whale else 16,phase=-1.)
        if whale:
            for side in [-1,1]:
                b('Fluke'+str(side),(-.83,side*.05,.03),tip(-.91,side*.75,.04),'Caudal',axis=(1,0,0),angle=side*5,phase=-1.35)
        for s in [-1,1]:
            b('Pectoral'+str(s),(.37,s*.27,-.03),tip(.11,s*.97,-.51),axis=(1,0,0),angle=s*(8 if whale else 14),phase=s*.37)
    elif name=='OceanGreenTurtle':
        b('Body',(-.67,0,.05),(.38,0,.22),None)
        b('Neck',(.37,0,.14),(.73,0,.06),axis=(0,1,0),angle=4,phase=.6)
        b('Head',(.73,0,.06),tip(.98,0,.04),'Neck',angle=3,phase=.2)
        for s in [-1,1]:
            q=(.23,s*.61,-.10)
            j=b('Foreflipper'+str(s),(.37,s*.26,.03),q,axis=(1,0,0),angle=s*20,phase=s*.13)
            b('Paddle'+str(s),q,tip(.03,s*.98,-.41),j,axis=(1,0,0),angle=s*13,phase=-.63+s*.13)
            b('Hindflipper'+str(s),(-.42,s*.23,-.13),tip(-.83,s*.57,-.38),angle=s*10,phase=1.7)
    elif name=='MoonJelly':
        b('Body',(0,0,.64),(0,0,.97),None)
        for i in range(10):
            a=i*math.tau/10;c=math.cos(a);s=math.sin(a)
            q=tip(.59*c,.59*s,.62);e=tip(.96*c,.96*s,.23)
            b('BellSector%02d'%i,q,e,axis=(-s,c,0),angle=11,phase=.12*math.sin(a),pulse=.075)
        for i in range(6):
            a=i*math.tau/6;c=math.cos(a);s=math.sin(a)
            q=tip(.38*c,.38*s,-.16)
            j=b('OralArm%02d'%i,(.25*c,.25*s,.36),q,axis=(1,0,0),angle=7,phase=i*.46-.65)
            b('ArmTip%02d'%i,q,tip(.4*c,.4*s,-.85),j,axis=(0,1,0),angle=13,phase=i*.46-1.4)
    elif name in ('ReefRockCrab','JuvenileReefCrab'):
        b('Body',(-.36,0,.36),(.22,0,.30),None)
        for s in [-1,1]:
            for i,x in enumerate([-.68,-.40,-.09,.24]):
                q=tip(x,s*.62,.20);e=tip(x-.10,s*.9,-.77);phase=math.pi*(i%2+(s>0))
                j=b('Coxa%d_%d'%(s,i),(x*.60,s*.27,.23),q,angle=s*7,phase=phase)
                b('WalkingLeg%d_%d'%(s,i),q,e,j,axis=(1,0,0),angle=s*11,phase=phase+.64)
            q=tip(.63,s*.52,.29)
            j=b('Chela'+str(s),(.28,s*.29,.21),q,axis=(0,1,0),angle=6,phase=s*.72)
            b('Pincer'+str(s),q,tip(.91,s*.50,.25),j,angle=s*8,phase=.65*s)
    elif name=='GlassShrimp':
        b('Body',(.63,0,.1),(.03,0,.2),None)
        for i in range(4):
            x=.04-i*.245;j=b('Abdomen%d'%i,(x,0,.16),(x-.245,0,.12-i*.023),'Body' if i==0 else 'Abdomen%d'%(i-1),axis=(0,1,0),angle=4+i,phase=-.42*i)
        b('TailFan',(-.86,0,.04),tip(-.98,0,-.1),j,axis=(0,1,0),angle=12,phase=-1.75)
        for s in [-1,1]:
            b('Antenna'+str(s),(.48,s*.18,.21),tip(.96,s*.48,.52),axis=(0,1,0),angle=s*9,phase=s*.7)
            for i in range(4):
                x=.34-.16*i
                b('Swimmeret%d_%d'%(s,i),(x,s*.13,-.06),tip(x-.05,s*.52,-.68),axis=(0,1,0),angle=17,phase=i*.88+s*.39)
    elif name=='GiantSquid':
        b('Body',(-.70,0,.05),(.02,0,.09),None)
        b('Mantle',(-.08,0,.05),tip(-.91,0,.09),axis=(0,1,0),angle=2.8,pulse=.075)
        for s in [-1,1]:b('Fin'+str(s),(-.63,s*.16,.07),tip(-.88,s*.75,.10),axis=(1,0,0),angle=s*13,phase=s*.19)
        for i in range(10):
            a=math.tau*i/10;c=math.cos(a);s=math.sin(a);long=i in (1,7)
            start=(.02,c*.18,.06+s*.14);q=tip(.31 if long else .24,c*.52,s*.47)
            end=tip(.94 if long else .61,c*.83,s*.8)
            j=b('Tentacle%02d'%i,start,q,axis=(0,1,0),angle=5,phase=i*.58)
            b('Club%02d'%i,q,end,j,angle=9 if long else 12,phase=i*.58-.8)
    else:
        # Fit each arm chain to a radial sector of the real capture, including unequal splayed arms.
        b('Body',(-.06,0,.08),(.03,0,.5),None)
        b('Mantle',(.01,0,.38),tip(-.08,0,.94),axis=(0,1,0),angle=3,pulse=.045)
        angle=np.arctan2(v[:,1],v[:,0]);distance=np.linalg.norm(v[:,:2],axis=1)
        for i in range(8):
            a=i*math.tau/8;rad=v[(np.cos(angle-a)>.91)&(v[:,2]<.52)]
            if len(rad)<20:rad=v
            rd=np.linalg.norm(rad[:,:2],axis=1);end_dist=np.quantile(rd,.98)
            joints=[]
            for f in (.19,.44,.73,.96):
                near=rad[np.argsort(abs(rd-f*end_dist))[:max(12,len(rad)//40)]]
                joints.append(tuple(np.median(near,axis=0)))
            parent='Body'
            for j in range(3):
                parent=b('Arm%02d_%d'%(i,j),joints[j],joints[j+1],parent,angle=(5+4*j),phase=i*.61-j*.66)

def reach_pose(name,u):
    # The long arm rolls outward; neighbouring arms brace. Both endpoints meet the rest pose.
    envelope=math.sin(math.pi*u)**2
    if name.startswith('Arm'):
        sector=int(name[3:5]);segment=int(name[-1]);side=1 if sector<4 else -1
        near=math.cos(sector*math.tau/8)
        if near>.65:
            delay=.085*segment
            stretch=math.sin(math.pi*max(0.,min(1.,(u-delay)/(1.-delay))))**2
            return (0,1,0),(-7+segment*4)*stretch,(1,1+(.10+.065*segment)*stretch,1)
        return (0,0,1),side*(2.5+segment)*envelope,(1,1,1)
    return (0,1,0),1.8*envelope,(1,1+.037*envelope,1)
