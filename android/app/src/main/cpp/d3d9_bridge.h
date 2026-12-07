#pragma once
#include <cstdint>
#include <string>
#include <vector>
struct ANativeWindow;
void configureD3D9Bridge(void* guestBase,uint32_t (*allocator)(uint32_t),void (*deallocator)(uint32_t));
void shutdownD3D9Bridge();
void setD3D9HostWindow(ANativeWindow* window);
void setD3D9RenderSize(unsigned width,unsigned height);
// Launcher compatibility options; call before the game creates its device.
void setD3D9Compatibility(bool cpuTextures,unsigned backBuffers);
// Menu bar key icons: 0 no pad (blank), 1 Xbox, 2 PlayStation (d3d9_pad_icons.inc).
void setD3D9PadIconStyle(int style);
bool d3d9RequestsSurface();
// The window changed shape (foldable opened/closed): the game sees a lost device and
// applies its resolution option again (0x6DB0D0), now sized for the new window.
void requestD3D9Reset();
void acknowledgeD3D9Surface(bool available);
uint32_t createGuestD3D9(uint32_t sdk);
// Native ID3DXEffect (d3dx_bridge.inc): the D3DXCreateEffect* overrides.
uint32_t createGuestD3DXEffect(uint32_t device,uint32_t data,uint32_t size,uint32_t flags,uint32_t pool,uint32_t output,uint32_t errors);
uint32_t createGuestD3DXEffectPool(uint32_t output);
// Differential self-test of the native effects (d3dx_selftest.inc).
uint32_t d3d9TestTexture(uint32_t guestDevice,unsigned seed);
void d3d9TestBaseline(uint32_t guestDevice,bool capture);
std::vector<uint32_t> d3d9TestSnapshot(uint32_t guestDevice);
const std::string& d3d9TestLabel(size_t index);
uint32_t dispatchGuestD3D9(uint32_t token,const uint32_t* args,uint32_t* argumentCount);
