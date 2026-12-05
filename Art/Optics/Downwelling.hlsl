// World-anchored light, with Beer-Lambert extinction between each eye and the visible surface.
// Map RG stores the highest blocker along the solar ray, B the ribbons, A the wider sky opening.
float t = OpticalClock >= 0.0 ? OpticalClock : Clock;
float3 pigment = Pigment;
float3 toLight = normalize(float3(0.0,-0.92,1.0));
float3 toPoint = P-Eye;
float distanceCm = max(length(toPoint),0.01);
float3 ray = toPoint/distanceCm;
float2 origin = float2(-680.0,-2140.0), extent = float2(3500.0,5050.0);
float3 colour = 0;
if (Strength > 0.001) {
    float2 projection = float2(P.x, P.y+0.92*P.z);
    float2 uv = (projection-origin)/extent;
    float4 lightmap = Texture2DSampleLevel(Visibility,VisibilitySampler,saturate(uv),0);
    float inside = all(uv>=0) && all(uv<=1);
    float roof = dot(lightmap.rg,float2(65280.0,255.0))/65535.0*1900.0-300.0;
    float facing = saturate(dot(normalize(N),toLight));
    float exposed = lerp(1.0,smoothstep(-3.0,4.0,P.z-roof+7.5),inside);
    float2 waterUV = projection/380.0;
    float2 swellUV = waterUV*.37+float2(-.009,.006)*t;
    float2 ripple = Texture2DSample(Waves,WavesSampler,swellUV).gb-.5;
    float2 flow = waterUV + float2(.012,-.008)*t + .110*ripple;
    float2 crossflow = float2(.81*flow.x-.586*flow.y,.586*flow.x+.81*flow.y)*.74 + float2(-.009,.014)*t;
    float a = Texture2DSample(Waves,WavesSampler,flow).r;
    float b = Texture2DSample(Waves,WavesSampler,crossflow).r;
    float focus = max(a*.92,b*.55) + .26*min(a,b);
    float pool = lerp(.51,.38+.95*lightmap.b+.19*lightmap.a,inside);
    float direct = exposed*sqrt(facing)*pool*clamp((focus-.085)*2.35,0.,2.7);
    // Coloured reflection follows the existing surface albedo. Emissive readouts and clue paper opt out.
    float3 reflectance = .94*max(pigment,0.) + .055*sqrt(saturate(pigment)) + .015;
    colour += Strength*direct*reflectance;
}
// A short quadrature along actual view distance gives scattering in front of the hull and zero length on near-field detail.
// It uses ordinary material texture samples, including on stereo mobile renderers without HDR post-processing.
#if SHADING_PATH_MOBILE
    const int taps=4;
#else
    const int taps=8;
#endif
float span=min(distanceCm,2250.0);
float ds=span/taps;
float phase=.32+.92*pow(saturate(.39+.61*dot(ray,toLight)),2.6);
float scatter=0;
[unroll] for(int i=0;i<taps;i++) {
    float travel=(float(i)+.5)*ds;
    float3 at=Eye+ray*travel;
    float2 q=float2(at.x,at.y+.92*at.z);
    float2 uv=(q-origin)/extent;
    float4 mask=Texture2DSampleLevel(Visibility,VisibilitySampler,saturate(uv),0.0);
    float edge=saturate(min(min(uv.x,uv.y),min(1.-uv.x,1.-uv.y))*25.);
    float roof=dot(mask.rg,float2(65280.,255.))/65535.*1900.-300.;
    float open=lerp(1.,smoothstep(-4.,7.,at.z-roof),edge);
    float filament=.76+.14*sin(q.y*.016+q.x*.011+t*.33+sin(q.x*.026-t*.21))+.10*sin(q.y*.037-q.x*.014-t*.44);
    float ribbons=lerp(.045,.88*mask.b*filament+.18*mask.a,edge);
    float water=smoothstep(-230.,-110.,at.z)*(1.-smoothstep(1435.,1510.,at.z));
    scatter+=open*ribbons*water*exp(-travel*.0009)*exp(-max(0.,1080.-at.z)*.00042);
}
colour+=ds*.00118*phase*scatter*float3(.47,.76,1.);
return colour*Tint.rgb*Enabled;