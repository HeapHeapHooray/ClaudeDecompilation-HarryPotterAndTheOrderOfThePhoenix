# Next Steps to First Pixels 🎯

## What We Just Accomplished ✅

We implemented **InitDirect3D9** (0x0067bb30), which:
- Creates the IDirect3D9 interface via `Direct3DCreate9()`
- Enumerates all graphics adapters (GPUs) in the system
- Queries device capabilities (checks for hardware acceleration)
- Enumerates all supported display modes (320x200 minimum)
- Filters and sorts 200+ display modes per adapter
- **Result**: We now have a complete catalog of what the GPU can do!

## Current Status

✅ **Direct3D9 Interface Created** - Can query GPU capabilities  
✅ **Display Modes Enumerated** - Know what resolutions are available  
❌ **No Device Created Yet** - Can't actually render anything  
❌ **No Render Loop** - No Clear/Present calls

## Distance to First Pixels: **2-3 Functions Away** 🚀

### Critical Path:

#### 1. **Device Creation Function** (HIGHEST PRIORITY)
**Estimated Location**: Likely called from `InitializeGameSystems` (0x00ec64f9)

**What it needs to do**:
```cpp
// Create the D3D device
D3DPRESENT_PARAMETERS d3dpp = {0};
d3dpp.Windowed = TRUE;  // or FALSE for fullscreen
d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
d3dpp.BackBufferFormat = D3DFMT_UNKNOWN;
d3dpp.hDeviceWindow = g_GameWindow;

IDirect3DDevice9* pDevice;
g_pDirect3D9->CreateDevice(
    D3DADAPTER_DEFAULT,
    D3DDEVTYPE_HAL,
    g_GameWindow,
    D3DCREATE_HARDWARE_VERTEXPROCESSING,
    &d3dpp,
    &pDevice
);
```

**How to find it**:
```bash
# Search for CreateDevice calls in Ghidra output
grep -n "CreateDevice\|0x40.*DAT_00bf1928" hp_cleaned.c

# Disassemble InitializeGameSystems
objdump -M intel -d hp.exe --start-address=0x00ec64f9 --stop-address=0x00ec6600
```

#### 2. **Render Frame Function** (0x00618140)
Already identified in MainGameLoop! This is called every frame.

**What it likely does**:
```cpp
void RenderFrame() {
    if (pDevice == NULL) return;
    
    // Clear screen to black
    pDevice->Clear(0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER,
                   D3DCOLOR_XRGB(0, 0, 0), 1.0f, 0);
    
    // Begin scene
    pDevice->BeginScene();
    
    // ... render game objects here ...
    
    // End scene
    pDevice->EndScene();
    
    // Present to screen
    pDevice->Present(NULL, NULL, NULL, NULL);
}
```

**How to decompile it**:
```bash
# Get the full function
sed -n '/FUN_00618140 at 00618140/,/^}$/p' hp_cleaned.c
```

#### 3. **Update Function** (0x0067d310)
Also called from MainGameLoop - updates game logic.

**Less critical** - can stub this with empty function initially.

## Recommended Next Action

**Option A: Quick Black Screen (30 minutes)**
1. Decompile device creation function
2. Stub RenderFrame with just Clear + Present
3. **Result**: Black window that clears every frame ✅

**Option B: Proper Render Function (2-3 hours)**
1. Device creation
2. Full RenderFrame implementation
3. **Result**: Might see loading screen or simple geometry

## How to Call InitDirect3D9

Add to `WinMain` before `InitializeGameSystems`:
```cpp
// After creating window:
HRESULT hr = InitDirect3D9();
if (FAILED(hr)) {
    MessageBoxA(NULL, "Failed to initialize Direct3D9!", "Error", MB_OK);
    return -1;
}
```

## Tools for Next Steps

```bash
# Find device creation
grep -B 10 -A 20 "CreateDevice" /path/to/hp_cleaned.c

# Disassemble render function
objdump -M intel -d hp.exe --start-address=0x00618140 --stop-address=0x00618200

# Search for Present/BeginScene/EndScene calls
grep -n "Present\|BeginScene\|EndScene" hp_cleaned.c
```

## Summary

We're **literally 2-3 functions** away from seeing pixels. The hard part (adapter enumeration) is done!

**Next function to decompile**: Device creation (probably in `InitializeGameSystems`)
