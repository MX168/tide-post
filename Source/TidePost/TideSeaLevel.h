#pragma once
#include "CoreMinimal.h"
namespace TideSea {
constexpr float MeanHeight=1510.f;
inline double Height(double x,double y,double seconds){
    double z=MeanHeight;
#define TIDE_SWELL(kx,ky,amplitude,omega,phase) z+=amplitude*FMath::Sin(kx*x+ky*y-omega*seconds+phase);
#include "TideSurfaceWaves.inl"
#undef TIDE_SWELL
    return z;
}
}
