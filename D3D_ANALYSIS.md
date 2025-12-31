# Analysis of FUN_0067bb30 - D3D Initialization

## Function Overview
**Address**: 0x0067bb30
**Purpose**: Initialize Direct3D9 and enumerate display adapters/modes

## Key Global Variables

| Address | Purpose | Type |
|---------|---------|------|
| 0xbf1928 | IDirect3D9* pointer | IDirect3D9* |
| 0xbf19a0 | Adapter count | UINT |
| 0xbf19a8 | Adapter info array | D3DAdapterInfo* |

## D3D9 Vtable Offsets Used

| Offset | Method | Ghidra Code |
|--------|--------|-------------|
| +0x10 | GetAdapterCount() | `(*DAT_00bf1928 + 0x10)` |
| +0x14 | GetAdapterIdentifier(adapter, flags, pId) | `(*DAT_00bf1928 + 0x14)` |
| +0x18 | GetAdapterModeCount(adapter, format) | `(*DAT_00bf1928 + 0x18)` |
| +0x1c | EnumAdapterModes(adapter, format, mode, pMode) | `(*DAT_00bf1928 + 0x1c)` |
| +0x38 | GetDeviceCaps(adapter, devType, pCaps) | `(*DAT_00bf1928 + 0x38)` |

## Structure Layout (0x584 bytes per adapter)

```c
struct D3DAdapterInfo {
    // +0x000 to +0x453: D3DADAPTER_IDENTIFIER9
    // +0x454: Device type (1 = HAL available)
    DWORD deviceType;
    // +0x44c: Display mode count
    DWORD modeCount;
    // +0x450: Pointer to display mode array
    D3DDISPLAYMODE* pModes;
    // ... other fields ...
};
```

## Function Logic

### Step 1: Check if already initialized
```c
if (DAT_00bf19a8 != NULL) {
    return 0; // Already initialized
}
```

### Step 2: Create Direct3D9
```c
if (DAT_00bf1928 == NULL) {
    DAT_00bf1928 = Direct3DCreate9(D3D_SDK_VERSION);
    if (DAT_00bf1928 == NULL) {
        return 0x80004005; // E_FAIL
    }
}
```

### Step 3: Get adapter count
```c
DAT_00bf19a0 = IDirect3D9::GetAdapterCount(DAT_00bf1928);
```

### Step 4: Allocate adapter info array
```c
DAT_00bf19a8 = malloc(DAT_00bf19a0 * 0x584);
memset(DAT_00bf19a8, 0, DAT_00bf19a0 * 0x584);
```

### Step 5: Enumerate each adapter
```c
for (int adapter = 0; adapter < adapterCount; adapter++) {
    // Get adapter identifier
    GetAdapterIdentifier(adapter, 0, &adapterInfo[adapter]);
    
    // Get device caps
    GetDeviceCaps(adapter, D3DDEVTYPE_HAL, &caps);
    
    if (caps.DeviceType == 1) { // HAL available
        // Enumerate display modes for formats: D3DFMT_X8R8G8B8, D3DFMT_R5G6B5, D3DFMT_X1R5G5B5
        // Formats 0x16=22, 0x17=23, 0x18=24
        
        int formats[] = {0x16, 0x17, 0x18}; // D3DFMT_X8R8G8B8, R5G6B5, X1R5G5B5
        int totalModes = 0;
        
        for (int fmt = 0; fmt < 3; fmt++) {
            int modeCount = GetAdapterModeCount(adapter, formats[fmt]);
            totalModes += modeCount;
        }
        
        // Allocate mode array
        adapterInfo[adapter].pModes = malloc(totalModes * 16);
        adapterInfo[adapter].modeCount = 0;
        
        // Enumerate all modes
        for (int fmt = 0; fmt < 3; fmt++) {
            int modeCount = GetAdapterModeCount(adapter, formats[fmt]);
            
            for (int mode = 0; mode < modeCount; mode++) {
                D3DDISPLAYMODE displayMode;
                EnumAdapterModes(adapter, formats[fmt], mode, &displayMode);
                
                // Filter: width > 319, height > 199
                if (displayMode.Width > 0x13f && displayMode.Height > 199) {
                    // Check for duplicates
                    bool isDuplicate = false;
                    for (int i = 0; i < adapterInfo[adapter].modeCount; i++) {
                        if (modes[i].Width == displayMode.Width &&
                            modes[i].Height == displayMode.Height &&
                            modes[i].RefreshRate == displayMode.RefreshRate) {
                            isDuplicate = true;
                            break;
                        }
                    }
                    
                    if (!isDuplicate) {
                        // Add mode to list
                        modes[adapterInfo[adapter].modeCount++] = displayMode;
                    }
                }
            }
        }
        
        // Sort modes
        qsort(adapterInfo[adapter].pModes, adapterInfo[adapter].modeCount, 16, compare_func);
    }
}
```

### Step 6: Call helper function
```c
FUN_0067bb20(); // Additional initialization
```

## Display Mode Filtering

The game only supports display modes:
- **Width** > 319 pixels (320+)
- **Height** > 199 pixels (200+)  
- **Formats**: X8R8G8B8 (32-bit), R5G6B5 (16-bit), X1R5G5B5 (16-bit)

Duplicate modes (same width/height/refresh) are filtered out.

## Return Values

| Value | Meaning |
|-------|---------|
| 0x00000000 | Success (S_OK) |
| 0x80004005 | Failed to create D3D9 (E_FAIL) |

## Next Steps

This function creates IDirect3D9 and enumerates capabilities, but does NOT create the device yet.
Device creation happens in a separate function.
