# .MEM Texture Format Analysis

## Overview

The Harry Potter game uses a custom `.mem` texture format for storing game textures. This document analyzes the texture loading system from the decompiled code.

## File System Architecture

### File Types

The game uses two main asset file types:

1. **`.vp6`** - Video files (VP6 codec)
   - Located in: `Movies/Neutral/*.vp6` or `Movies/{language}/*.vp6`
   - Used for cutscenes and video playback
   - Example: "packshot_2_mainmenu" → "packshot_2_mainmenu.vp6"

2. **`.mem`** - Texture/image files (custom format)
   - Located via file registry system
   - Used for all game textures, UI, sprites
   - Example: "packshot_2_mainmenu" → "packshot_2_mainmenu.mem"

### File Loading System

#### Function: FUN_0061ed00 (0x0061ed00) - Main File Loader

This function determines file type and builds the file path:

```c
void __thiscall FUN_0061ed00(int param_1, undefined4 param_2)
{
    // Check if resource is video (vp6) or texture (mem)
    if (*(char *)((int)in_EAX + 0xd) == '\0') {
        pcVar3 = "%s.vp6";  // Video file
        // Build path: "Movies/Neutral/{name}.vp6"
        sprintf(acStack_100, "%s/%s/%s", "Movies", "Neutral", acStack_200);
    }
    else {
        pcVar3 = "%s.mem";  // Texture file
        // Use file registry to locate .mem file
        FUN_00619030(DAT_00e6b37c, acStack_200, &pcStack_32c, &uStack_328);
    }
}
```

**Key Observations:**
- Byte at offset +0xd in the resource structure determines file type
- 0 = video file (.vp6)
- Non-zero = texture file (.mem)

#### Function: FUN_00619030 (0x00619030) - File Registry Lookup

This function searches a file registry for .mem files:

```c
uint FUN_00619030(int param_1, char *param_2,
                   undefined4 *param_3, undefined4 *param_4)
{
    // param_1: File registry base pointer (DAT_00e6b37c)
    // param_2: Filename to search for
    // param_3: Output - pointer to file data
    // param_4: Output - file size

    // Search through up to 8 registry entries
    for (int i = 0; i < 8; i++) {
        char *entryName = (char *)(param_1 + i * 0x2c + 0xc);
        if (strncmp(param_2, entryName, strlen(param_2)) == 0) {
            *param_3 = *(void **)(param_1 + i * 0x2c + 4);
            *param_4 = *(uint *)(param_1 + i * 0x2c + 8);
            return 1;
        }
    }
    return 0;
}
```

**File Registry Structure:**
```
Offset | Size | Description
-------|------|------------
+0x00  | 4    | Unknown/flags
+0x04  | 4    | Pointer to file data (or archive offset)
+0x08  | 4    | File size in bytes
+0x0c  | 32   | Filename string (null-terminated)
```

Each entry is **0x2c (44) bytes**, with up to 8 entries tracked.

### Texture Manager System

#### Function: thunk_FUN_00eb89ea (0x0061f8f0) - Texture Cache Lookup

This is the main texture manager that caches loaded textures:

```c
int thunk_FUN_00eb89ea(void)
{
    // Search texture cache tree
    iVar2 = FUN_006202c0(in_EAX);  // Search by name

    if (found) {
        piVar3 = (int *)FUN_0061fa60(iVar2);  // Get texture entry
        return iVar2 + 0x28;  // Return texture data pointer
    }

    return 0;  // Not found
}
```

**Architecture:**
- Uses C++ STL tree structure (likely `std::map<std::string, TextureEntry>`)
- Caches loaded textures to avoid reloading
- Returns pointer to texture data at offset +0x28 from entry

#### Function: FUN_0061efa0 (0x0061efa0) - Load Texture By Name

This is the public API for loading textures:

```c
void FUN_0061efa0(char *param_1)  // Resource name
{
    // Initialize texture entry structure
    *unaff_ESI = 0;
    unaff_ESI[1] = 0;
    unaff_ESI[2] = 0;
    *(char *)(unaff_ESI + 3) = 1;
    *(char *)((int)unaff_ESI + 0xd) = 0;  // Type flag (0=video, 1=texture)
    unaff_ESI[4] = &DAT_00885370;

    if (param_1 != NULL) {
        // Look up in texture cache
        piVar2 = (int *)thunk_FUN_00eb89ea();
        puVar1 = (undefined4 *)*piVar2;

        *unaff_ESI = param_1;  // Resource name
        if (puVar1 != NULL) {
            unaff_ESI[1] = *puVar1;  // Texture data pointer
            *(char *)((int)unaff_ESI + 0xd) = *(char *)((int)puVar1 + 5);  // Flags
            *(char *)(unaff_ESI + 3) = *(char *)(puVar1 + 1);  // Additional flags
        }
    }
}
```

**Resource Entry Structure (ESI register):**
```
Offset | Size | Description
-------|------|------------
+0x00  | 4    | Resource name string pointer
+0x04  | 4    | Texture data pointer (from cache)
+0x08  | 4    | Unknown
+0x0c  | 1    | Unknown flag
+0x0d  | 1    | Type flag (0=video, 1=texture)
+0x0e  | ?    | Additional data
+0x10  | 4    | Callback function pointer?
```

## .MEM File Format

### Current Understanding

Based on the code analysis, the .mem format appears to be:

1. **Loaded into memory** - Either from disk or extracted from archive
2. **Registered in file table** - At address DAT_00e6b37c
3. **Cached in texture manager** - C++ map structure
4. **Accessed by resource name** - Not file path

### What We DON'T Know Yet

- **Binary format** of .mem files:
  - Header structure
  - Pixel data layout
  - Compression (if any)
  - Mipmap storage
  - Texture dimensions
  - Pixel format (ARGB, RGB, DXT, etc.)

- **Archive system** (if used):
  - Are .mem files stored in archive files?
  - Archive format and structure
  - Index/TOC format

- **How textures are uploaded to D3D**:
  - Does the game use CreateTexture and fill it?
  - Does it use D3DXCreateTextureFromFileInMemory?
  - Custom texture creation routine?

## Menu Texture References

From strings found in binary:

### Main Menu
- `packshot_2_mainmenu` - Main menu background
- `newgame_2_mainmenu` - New game menu
- `main_menu_newgame` - Transition texture
- `mainmenu_2_newgame` - Another transition
- `tf_newspaper_mainmenu` - Newspaper overlay (?)

### UI Elements
- `start_menu` - Start menu
- `options_2_newgame` - Options screen
- `newgame_2_options` - Options transition
- `tf_newspaper_loadnewgame` - Load game newspaper overlay

### Control Hints
- `CONTROL_MENU_BACK` - Back button texture
- `CONTROL_MENU_SELECT` - Select button texture

## Implementation Strategy

### Phase 1: Stubbed Implementation (Current)

Create stub implementations that:
- Match original function signatures exactly
- Use placeholder graphics (programmatic or PNG files)
- Maintain original architecture and call flow
- Document what needs real .mem support

### Phase 2: Binary Analysis (Future)

Required to fully implement:
1. **Obtain game data files**
   - Extract from installed game
   - Locate .mem files or archives

2. **Reverse engineer .mem format**
   - Analyze binary structure with hex editor
   - Identify header, dimensions, pixel data
   - Determine compression/encoding

3. **Implement .mem parser**
   - Read .mem file header
   - Extract texture dimensions and format
   - Decode pixel data
   - Create D3D texture from data

4. **Implement file registry**
   - Load files into registry at startup
   - Support archive extraction if needed
   - Populate DAT_00e6b37c structure

5. **Implement texture manager**
   - Cache system for loaded textures
   - Reference counting
   - Memory management

## Alternative: Use Game Installation

If the game is installed, we could:
1. Load .mem files from game directory at runtime
2. Parse the format on-the-fly
3. Display actual game graphics

**Challenges:**
- Need to reverse engineer .mem format
- Need to handle archives if files are packed
- Requires game installation path

## References

### Decompiled Functions
- `FUN_0061efa0` (0x0061efa0) - Load texture by name
- `FUN_0061ed00` (0x0061ed00) - File loader (video/texture)
- `FUN_00619030` (0x00619030) - File registry lookup
- `thunk_FUN_00eb89ea` (0x0061f8f0) - Texture cache lookup
- `FUN_0061fa60` (0x0061fa60) - Texture cache retrieval

### Global Variables
- `DAT_00e6b37c` - File registry base pointer
- `DAT_00c83138` - Texture cache root pointer
- `DAT_00885370` - Unknown constant

### Source Files
- `hp_cleaned.c` lines 341853+ - Texture loading
- `hp_cleaned.c` lines 341752+ - File path building
- `hp_cleaned.c` lines 337233+ - File registry
- `hp_cleaned.c` lines 342373+ - Texture manager

## Conclusion

The game uses a sophisticated texture management system with:
- Custom .mem format for textures
- File registry for tracking loaded assets
- C++ STL-based cache for texture reuse
- Resource names instead of file paths

To properly implement menu loading, we need either:
1. **Full .mem format reverse engineering** (complex, time-consuming)
2. **Stub implementations with placeholders** (faster, allows progress)

Recommended approach: Implement accurate stubs matching original architecture, document requirements, and fill in real .mem support when format is understood.
