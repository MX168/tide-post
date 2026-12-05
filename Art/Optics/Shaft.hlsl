// Integrate forward-scattered light inside a finite shaft. All distances in cm.
float3 axis=normalize(Axis);
float3 ray=normalize(Surface-Eye);
float3 o=Eye-Center;
float h=dot(o,axis), k=dot(ray,axis);
float3 side=o-h*axis, dr=ray-k*axis;
float a=max(dot(dr,dr),.00001), b=dot(side,dr);
float disc=b*b-a*(dot(side,side)-90.*90.);
float sr=sqrt(max(disc,0.));
float lo=max(0.,(-b-sr)/a),hi=(-b+sr)/a;
float kk=abs(k)<.00001?.00001:k;
float2 caps=(float2(-600.,600.)-h)/kk;
lo=max(lo,min(caps.x,caps.y)); hi=min(hi,max(caps.x,caps.y));
hi=min(hi,SceneZ*length(Surface-Eye)/max(1.,SurfZ));
bool inside=abs(h)<600. && dot(side,side)<8100.;
if(disc<=0. || hi<=lo || ((Face<0.)!=inside))return 0.;
float light=0.;
[unroll] for(int i=0;i<5;i++){
    float3 q=o+ray*lerp(lo,hi,(i+.5)/5.);
    float height=dot(q,axis);
    float3 r=q-height*axis;
    float radial=dot(r,r)/8100.;
    float edge=saturate(1.-radial);
    float bands=.7+.3*sin(dot(r,float3(.058,.041,0.))+height*.0017+Clock*.38+sin(r.y*.021-Clock*.22));
    light+=edge*edge*bands*smoothstep(-600.,-180.,height)*(1.-smoothstep(510.,600.,height));
}
return min(.16,light*.2*(hi-lo)*.00046)*float3(.22,.56,.63);
