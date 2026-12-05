// Open sea seen from the surface lookout, blended over the normal underwater background.
float3 ray=normalize(-ViewToEye);
float horizon=saturate(ray.z);
float glow=pow(saturate(dot(ray,normalize(float3(0,-.92,1)))),150.);
float3 sky=lerp(float3(.16,.265,.31),float3(.055,.118,.20),sqrt(horizon))+float3(.41,.44,.42)*glow;
return lerp(Original,sky,smoothstep(1509.,1540.,Eye.z));