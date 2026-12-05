// Depth-aware colour and low-amplitude displacement in the current eye's view rectangle.
float2 uv=GetViewportUV(Parameters);
float depth=max(0.,DepthCm);
float water=smoothstep(140.,1050.,depth);
float animal=(abs(Mask.r-27.)<.5 && abs(SkinZ.r-depth)<max(4.,depth*.015))?1.:0.;
water=max(water,animal*lerp(.72,.90,smoothstep(65.,420.,depth)));
float3 ray=normalize(-Sight);
if(abs(Mask.r-49.)<.5&&SkinZ.r<=depth+5.)return Source.rgb;
float above=smoothstep(1514.,1555.,EyePosition.z);
float emerges=above*smoothstep(-.16,.055,ray.z);
water*=1.-.84*emerges;
float deep=1.-smoothstep(-.35,.45,ray.z);
float2 q=float2(atan2(ray.y,ray.x),ray.z);
float2 bend=float2(sin(q.y*31.+q.x*8.+Clock*.45+.6*sin(q.x*14.)),
                   sin(q.x*27.-q.y*11.-Clock*.32));
float2 delta=bend*float2(.00125,.00080)*smoothstep(240.,950.,depth);
float2 pos=ClampSceneTextureUV(ViewportUVToSceneTextureUV(saturate(uv+delta),14),14);
#if SHADING_PATH_MOBILE
float3 c=MobileSceneTextureLookup(Parameters,14,pos).rgb;
#else
float3 c=SceneTextureLookup(pos,14,false).rgb;
#endif
c*=lerp(float3(1.,1.,1.),float3(.64,.83,.95),animal);
float l=dot(c,float3(.2126,.7152,.0722));
float3 blue=float3(.47*c.r+.075*l, .74*c.g+.14*l, .76*c.b+.22*c.g+.06*l);
blue*=lerp(1.04,.51,deep);
float3 haze=lerp(float3(.009,.040,.105),float3(.048,.22,.39),1.-deep);
float angle=dot(ray,normalize(float3(.69,-.46,.56)));
float column=pow(saturate(angle),10.)*(.86+.14*sin(q.x*32.+q.y*7.+Clock*.15));
blue=lerp(blue,haze,.24*water)+column*float3(.076,.19,.22);
return lerp(Source.rgb,blue,water);
