// From below the sea, the surface transmits directional sky radiance inside Snell's window
// and reflects the underwater hemisphere outside it. All sample positions are world-space cm.
float t=OpticalClock>=0.0?OpticalClock:Clock;
float h=0,dx=0,dy=0;
WAVE_SERIES
float3 I=normalize(P-Eye);
float distanceCM=length(P-Eye);
float2 uv=P.xy/162.;
float2 wind=float2(.875,.484);
float2 crosswind=float2(-wind.y,wind.x);
float2 patchPos=P.xy/1870.-t*wind*.007;
float shelter=Texture2DSample(Waves,WavesSampler,patchPos).b;
float2 longSlope=(Texture2DSample(Waves,WavesSampler,uv*.48-t*wind*.105).rg-.5);
float2 axisUV=float2(dot(uv,wind),dot(uv,crosswind));
float2 fine=(Texture2DSample(Waves,WavesSampler,axisUV*1.36-t*float2(.141,-.021)+longSlope*.09).rg-.5);
float2 fineWorld=wind*fine.x+crosswind*fine.y;
float2 tilt=float2(dx,dy)+(.26+.23*shelter)*longSlope+(.12+.12*shelter)*fineWorld;
// Tangent normals are BC5 in the supplied wreck. Sampling the raw RG avoids dependence on its alpha.
float2 wreck0=Texture2DSample(WaterNormal,WaterNormalSampler,P.xy/460.-t*wind*.018).rg*2.-1.;
float2 wreck1=Texture2DSample(WaterNormal,WaterNormalSampler,axisUV*.30+t*float2(-.023,.006)).rg*2.-1.;
tilt+=.108*wreck0+.053*(wind*wreck1.x+crosswind*wreck1.y);
float3 normal=normalize(float3(-tilt,1));
const float index=1.334;
float ci=saturate(dot(I,normal));
float k=1.-index*index*(1.-ci*ci);
float ct=sqrt(max(k,.0000001));
float rs=(index*ci-ct)/max(index*ci+ct,.0001);
float rp=(ci-index*ct)/max(ci+index*ct,.0001);
float width=clamp(fwidth(k)*.62,.0004,.034);
float skyShare=smoothstep(-width,width,k)*(1.-saturate(.5*(rs*rs+rp*rp)));
float3 air=normalize(index*I+(ct-index*ci)*normal);
float3 underwater=reflect(I,normal);
float3 capture=TextureCubeSampleLevel(Probe,ProbeSampler,underwater,1.9+1.4*smoothstep(400.,3300.,distanceCM)).rgb;
float3 reflected=float3(.010,.034,.048)+min(capture,float3(.43,.57,.65))*float3(.25,.38,.46);
float elev=saturate(air.z);
float2 cloudUV=air.xy/(.52+elev)*.47+t*float2(.00042,-.00019);
float cloud=Texture2DSample(Waves,WavesSampler,cloudUV).b;
float3 sky=lerp(float3(.23,.35,.39),float3(.082,.19,.285),sqrt(elev));
sky*=.85+.26*cloud;
float3 lightAir=normalize(float3(0,-.92,1));
float alignment=saturate(dot(air,lightAir));
float disc=exp2(-10400.*(1.-alignment));
float aureole=.34*exp2(-110.*(1.-alignment))+.11*pow(alignment,9.);
float3 direct=Tint.rgb*((1.38*disc+aureole)*(.59+.48*cloud));
float3 moon=normalize(float3(.8344,-.2597,.4861));
float3 moonRight=normalize(cross(float3(0,0,1),moon));
float2 discUV=float2(dot(air,moonRight),dot(air,cross(moon,moonRight)))/.005;
float radius=length(discUV), aa=clamp(fwidth(radius)*.65,.05,.68);
float moonMask=(1.-smoothstep(1.-aa,1.+aa,radius))*step(.98,dot(air,moon));
float lunar=Texture2DSampleLevel(MoonMap,MoonMapSampler,saturate(.5+discUV*.45),1.).r;
sky=lerp(sky,float3(.67,.77,.80)*(.42+1.4*lunar),moonMask);
// Refract the exposed architecture in the physically compressed sky window. The opaque underwater rock is a real mesh.
float arDist=(3350.-P.x)/max(air.x,.0001);float3 arHit=P+air*arDist;
float2 arUV=float2(.5+(arHit.y-1780.)/2080.,.5-(arHit.z-1712.75)/2080.);
float4 building=Texture2DSample(Abbey,AbbeySampler,saturate(arUV));
float arMask=step(.025,air.x)*step(0.,arDist)*step(1510.,arHit.z)*step(0.,min(arUV.x,arUV.y))*step(max(arUV.x,arUV.y),1.)*building.a;
sky=lerp(sky,building.rgb*float3(.46,.63,.74)+float3(.043,.073,.091),arMask);
direct*=1.-arMask;
float3 lampVector=LampPosition.xyz-P;
float lampRange=length(lampVector);
float3 L=lampVector/max(1.,lampRange);
float cone=smoothstep(.87,.985,dot(-L,LampDirection.xyz));
float lampAlignment=saturate(dot(underwater,L));
float torch=cone*pow(saturate(1.-lampRange/max(1.,LampPosition.w)),2.)*pow(lampAlignment,96.)*LampDirection.w;
// Reflection is a capture-control value, normally one. Hold the same optics for both eyes.
float3 waterSide=lerp(float3(.010,.034,.048),reflected+torch*float3(.81,.91,1.),Reflection);
float3 radiance=lerp(waterSide,sky+Reflection*direct,skyShare);
float3 T=exp(-distanceCM*float3(.00072,.00036,.00022));
float3 scatter=float3(.012,.064,.103)*(.48+.52*saturate(I.z));
float3 col=radiance*T+scatter*(1.-T);
float border=(1.-smoothstep(3600.,5020.,abs(P.x-830.)))*(1.-smoothstep(3250.,4640.,abs(P.y+130.)));
float coverage=border*smoothstep(.052,.18,I.z)*Enabled;
// Looking down from the surface lookout exposes the sky reflected about the moving normal.
if(Eye.z>P.z && I.z<0.){
    float3 sr=reflect(I,normal);
    float gl=pow(saturate(dot(sr,lightAir)),2200.);
    float fr=.0204+.9796*pow(1.-saturate(dot(-I,normal)),5.);
    float3 skyMirror=lerp(float3(.14,.255,.31),float3(.066,.146,.232),saturate(sr.z));
    float mDist=(3350.-P.x)/max(sr.x,.0001);float3 mHit=P+sr*mDist;
    float2 mUV=float2(.5+(mHit.y-1780.)/2080.,.5-(mHit.z-1712.75)/2080.);
    float4 mir=Texture2DSample(Abbey,AbbeySampler,saturate(mUV));
    float mMask=step(.025,sr.x)*step(0.,mDist)*step(1510.,mHit.z)*step(0.,min(mUV.x,mUV.y))*step(max(mUV.x,mUV.y),1.)*mir.a;
    skyMirror=lerp(skyMirror,mir.rgb*float3(.47,.61,.68)+float3(.027,.041,.049),mMask);
    float3 upper=lerp(float3(.016,.071,.085),skyMirror,fr)+gl*float3(.97,1.,1.)*.88;
    return float4(upper,saturate(border*(.59+.39*fr)));
}
return float4(max(col,0.),saturate(coverage)*.978);