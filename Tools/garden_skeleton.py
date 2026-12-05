"""Anatomical bone placement in the measured, heading-normalised Tripo meshes."""
import math
import numpy as np

CYCLES={'ScarletFan':112,'CarnationCoral':96,'TableCoral':144,'ReefLionfish':74,'LyretailAnthias':38,'BlueNudibranch':112,'SilverGlassfish':30,'BlueGreenChromis':36,'LongfinBannerfish':56,'YellowtailScad':32,'SpottedReefGoby':72}
ROOTED={'ScarletFan','CarnationCoral','TableCoral'}
TOUCH={'BlueNudibranch','ScarletFan','CarnationCoral'}

def anatomy(name, points, bone):
    # points live in the measured bounding box, with longitudinal +X towards the face.
    def nearest(p,cloud):
        return cloud[np.argmin(((cloud-p)**2).sum(1))]
    if name in ROOTED:
        base=np.median(points[points[:,2]<-.8],axis=0)
        stem=np.median(points[(points[:,2]>-.65)&(points[:,2]<-.4)],axis=0)
        bone('Body',base,stem,None)
        if name=='TableCoral':
            upper=points[points[:,2]>.10]
            for i in range(8):
                a=i*math.tau/8
                tip=nearest([math.cos(a)*.74,math.sin(a)*.8,.63],upper)
                root=tip-[0,0,.13]
                bone('PolypCrown'+str(i),root,tip,axis=(-math.sin(a),math.cos(a),0),angle=.8,phase=i*.71,pulse=.025)
            return
        mid=np.median(points[(points[:,2]>-.40)&(points[:,2]<-.20)],axis=0)
        bone('Stem',stem,mid,angle=2.1,axis=(1,0,0))
        # Endpoints follow individual branch tips rather than a uniformly scaled colony.
        for i in range(7):
            a=(i+.5)*math.tau/7
            target=np.array([(i-3)/3*.9, .04*math.sin(a),.66+.27*math.sin(i*.97)]) if name=='ScarletFan' else np.array([.86*math.cos(a),.80*math.sin(a),.54+.30*math.sin(i*2.12)])
            tip=nearest(target,points[points[:,2]>.10]); elbow=mid*.44+tip*.56
            branch=bone('Branch'+str(i),mid,elbow,'Stem',axis=(1,.18,0),angle=2.6,phase=i*.45)
            bone('Crown'+str(i),elbow,tip,branch,axis=(1,.25,0),angle=3.5 if name=='ScarletFan' else 4.8,phase=i*.45-.72)
        return
    if name=='BlueNudibranch':
        bone('Body',(-.49,0,-.73),(.29,0,-.60),None)
        bone('Tail',(-.46,0,-.70),(-.95,0,-.78),angle=4,phase=-.9)
        bone('Head',(.29,0,-.60),(.88,0,-.56),angle=2.7,phase=.62)
        for side,label in ((-1,'L'),(1,'R')):
            for i,x in enumerate([-.52,.06,.62]):
                tip=nearest([x,side*.9,-.39],points)
                bone('Mantle'+label+str(i),(x,side*.32,-.55),tip,axis=(1,0,0),angle=side*5.2,phase=i*.86+side*.3)
            upper=points[(points[:,0]>.37)&(points[:,1]*side>0)&(points[:,2]>.24)]
            if len(upper):
                tip=np.median(upper[upper[:,2]>=np.percentile(upper[:,2],85)],axis=0)
            else:tip=np.array([.68,side*.33,.84])
            bone('Rhinophore'+label,(tip[0]-.035,tip[1]*.91,-.15),tip,'Head',axis=(0,1,0),angle=5,phase=side*.78)
        g=points[(points[:,0]<-.18)&(points[:,2]>.21)]
        base=np.median(g[g[:,2]<np.percentile(g[:,2],45)],axis=0);base[2]=-.09
        mid=base+np.array([0,0,.34])
        bone('GillBase',base,mid,axis=(0,1,0),angle=3,phase=.55,pulse=.045)
        for i in range(6):
            a=i*math.tau/6
            tip=nearest([base[0]+.20*math.cos(a),base[1]+.40*math.sin(a),.86],g)
            bone('GillPlume'+str(i),mid,tip,'GillBase',axis=(-math.sin(a),math.cos(a),0),angle=4.3,phase=i*.74,pulse=.035)
        return
    lion=name=='ReefLionfish'
    bone('Body',(.92,0,0),(.04,0,0),None)
    bone('Spine',(.04,0,0),(-.43,0,.04),angle=5 if lion else 9)
    bone('Peduncle',(-.43,0,.04),(-.72,0,.06),'Spine',angle=8 if lion else 14,phase=-.63)
    bone('Caudal',(-.72,0,.06),(-.98,0,.04),'Peduncle',angle=12 if lion else 19,phase=-1.04)
    for side,label in ((-1,'L'),(1,'R')):
        edge=points[points[:,1]*side>.5]
        tip=nearest([-.34 if lion else .05,side*.97,-.48],edge);base=np.array([.34,side*.22,-.15]);mid=(base+tip)*.5
        j=bone('Pectoral'+label,base,mid,axis=(1,0,0),angle=side*(7 if lion else 11),phase=side*.31)
        bone('FinTip'+label,mid,tip,j,axis=(1,0,0),angle=side*6,phase=side*.31-.63)
    if name=='SpottedReefGoby':
        for s,l in [(-1,'L'),(1,'R')]:
            edge=points[(points[:,1]*s>.45)&(points[:,2]<0)]
            tip=nearest([.18,s*.70,-.93],edge)
            bone('Pelvic'+l,(.28,s*.16,-.42),tip,axis=(0,1,0),angle=2.,phase=s*.65)
    if name=='LongfinBannerfish':
        plume=points[points[:,2]>.58]
        tip=plume[np.argmax(plume[:,2]-.2*plume[:,0])]
        base=np.array([.12,0,.26]);mid=(base+tip)*.5
        b=bone('Pennant',base,mid,axis=(1,0,0),angle=5,phase=-.2)
        bone('PennantTip',mid,tip,b,axis=(1,0,0),angle=9,phase=-.84)
    if lion:
        for i,x in enumerate([-.46,-.14,.18,.46]):
            tip=nearest([x,0,.96],points)
            bone('DorsalRay'+str(i),(tip[0],0,.16),tip,axis=(1,0,0),angle=2.5,phase=i*.65)

def contact_pose(species,bone,t):
    # A rapid withdrawal and a slower extension, both ending exactly at rest.
    f=min(1.,t/.18) if t<.18 else max(0.,(1-t)/.72) if t>.28 else 1.
    f=f*f*(3.-2*f)
    if species=='BlueNudibranch':
        if bone.startswith('Rhinophore'):return (0,1,0),-19*f,(1.,1.-.74*f,1.)
        if bone=='GillBase':return (0,1,0),8*f,(1.-.24*f,1.-.66*f,1.-.24*f)
        if bone.startswith('GillPlume'):return (0,1,0),-10*f,(1.,1.-.43*f,1.)
        if bone.startswith('Mantle'):return (1,0,0),(-1 if 'L' in bone else 1)*5*f,(1.,1.,1.)
    if bone.startswith(('Branch','Crown','Stem')):
        return (1,0,0),(5 if bone.startswith('Crown') else 3)*f,(1.,1.-(.08*f if species=='CarnationCoral' else 0),1.)
    return (1,0,0),0.,(1.,1.,1.)
