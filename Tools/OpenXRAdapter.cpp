// Resolve the graphics device chosen by the active OpenXR runtime before UE creates its RHI.
#define XR_USE_PLATFORM_WIN32
#define XR_USE_GRAPHICS_API_D3D11
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_6.h>
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include <cstdio>
#include <cstring>
int wmain(int argc,wchar_t** argv){
    if(argc!=2)return 1;
    HMODULE loader=LoadLibraryW(argv[1]);if(!loader)return 2;
    auto proc=reinterpret_cast<PFN_xrGetInstanceProcAddr>(GetProcAddress(loader,"xrGetInstanceProcAddr"));
    PFN_xrCreateInstance create=nullptr;if(!proc||XR_FAILED(proc(nullptr,"xrCreateInstance",reinterpret_cast<PFN_xrVoidFunction*>(&create))))return 3;
    XrInstanceCreateInfo info{XR_TYPE_INSTANCE_CREATE_INFO};strcpy_s(info.applicationInfo.applicationName,"TidePostAdapter");
    info.applicationInfo.apiVersion=XR_MAKE_VERSION(1,0,0);
    const char* extension=XR_KHR_D3D11_ENABLE_EXTENSION_NAME;info.enabledExtensionCount=1;info.enabledExtensionNames=&extension;
    XrInstance xr{};if(XR_FAILED(create(&info,&xr)))return 4;
    PFN_xrGetSystem system=nullptr;PFN_xrGetD3D11GraphicsRequirementsKHR requirements=nullptr;PFN_xrDestroyInstance destroy=nullptr;
    proc(xr,"xrGetSystem",reinterpret_cast<PFN_xrVoidFunction*>(&system));proc(xr,"xrGetD3D11GraphicsRequirementsKHR",reinterpret_cast<PFN_xrVoidFunction*>(&requirements));
    proc(xr,"xrDestroyInstance",reinterpret_cast<PFN_xrVoidFunction*>(&destroy));
    XrSystemGetInfo sys{XR_TYPE_SYSTEM_GET_INFO};sys.formFactor=XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;XrSystemId id{};
    XrGraphicsRequirementsD3D11KHR graphics{XR_TYPE_GRAPHICS_REQUIREMENTS_D3D11_KHR};
    if(!system||!requirements||XR_FAILED(system(xr,&sys,&id))||XR_FAILED(requirements(xr,id,&graphics))){if(destroy)destroy(xr);return 5;}
    IDXGIFactory6* factory=nullptr;if(FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))){destroy(xr);return 6;}
    int index=-1;
    for(UINT i=0;;++i){IDXGIAdapter1* adapter=nullptr;if(FAILED(factory->EnumAdapterByGpuPreference(i,DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,IID_PPV_ARGS(&adapter))))break;
        DXGI_ADAPTER_DESC1 desc{};adapter->GetDesc1(&desc);adapter->Release();
        if(graphics.adapterLuid.LowPart==desc.AdapterLuid.LowPart && graphics.adapterLuid.HighPart==desc.AdapterLuid.HighPart){index=int(i);break;}
    }
    factory->Release();destroy(xr);if(index<0)return 7;printf("%d\n",index);return 0;
}
