# Buffer Binding Implementation

## Session Summary

Successfully implemented buffer binding functions that wrap IDirect3DDevice9::SetStreamSource() and SetIndices() for binding vertex and index buffers to the rendering pipeline.

## What Was Accomplished

### 1. Implemented FUN_00684ce0 (SetStreamSource Wrapper)

**Function**: `FUN_00684ce0` (0x00684ce0)
**Status**: WELL DEFINED FUNCTION, NOT A STUB

Binds a vertex buffer to an input stream for rendering.

**Parameters:**
- `bufferHandle` - Buffer handle from FUN_006846c0 (vertex buffer allocation)
- `stride` - Size of each vertex in bytes (e.g., 0x1c = 28 bytes)
- `offsetInBytes` - Offset into the buffer where vertices start
- `streamNumber` - Stream index (usually 0 for the primary vertex stream)

**Buffer Handle Format:**
```
Bit 31:    Buffer type (0 = dynamic/temp, 1 = static)
Bits 0-30: Buffer index into array
```

**Operation Flow:**

1. **Validate Input**
   - Check bufferHandle != 0xbad1bad1
   - Check g_pD3DDevice != nullptr

2. **Parse Buffer Handle**
   - Extract buffer type from bit 31
   - Mask bits 0-30 for buffer index

3. **Get Buffer Entry**
   - Dynamic buffers (bit 31 = 0): Array at 0x009e4cc0
   - Static buffers (bit 31 = 1): Array at 0x00aeeac8
   - Calculate entry: `array[bufferIndex]`

4. **Extract D3D Buffer**
   - Get pBuffer from entry at offset +0x10
   - Cast to IDirect3DVertexBuffer9*

5. **Bind to Stream**
   - Call SetStreamSource via vtable offset +0x190:
     ```cpp
     HRESULT SetStreamSource(
         UINT StreamNumber,           // streamNumber parameter
         IDirect3DVertexBuffer9* pStreamData,  // pBuffer from entry
         UINT OffsetInBytes,          // offsetInBytes parameter
         UINT Stride                  // stride parameter
     );
     ```

**D3D API:**
- Method: IDirect3DDevice9::SetStreamSource
- Vtable offset: +0x190 (400 decimal)
- Method index: 100

**Usage Example:**
```cpp
// Allocate vertex buffer
DWORD vbHandle = FUN_006846c0(100, 0x1c, 1);  // 100 vertices, 28-byte stride, static

// Bind to stream 0
FUN_00684ce0(vbHandle, 0x1c, 0, 0);  // stride=28, offset=0, stream=0
```

### 2. Implemented FUN_00684d60 (SetIndices Wrapper)

**Function**: `FUN_00684d60` (0x00684d60)
**Status**: WELL DEFINED FUNCTION, NOT A STUB

Binds an index buffer for indexed rendering.

**Parameters:**
- `bufferHandle` - Buffer handle from FUN_006848e0 (index buffer allocation)

**Buffer Handle Format:**
```
Bit 31:    Buffer type (0 = dynamic/temp, 1 = static)
Bits 0-30: Buffer index into array
```

**Operation Flow:**

1. **Validate Input**
   - Check g_pD3DDevice != nullptr

2. **Parse Buffer Handle**
   - Extract buffer type from bit 31
   - Mask bits 0-30 for buffer index

3. **Get Buffer Entry**
   - Dynamic buffers (bit 31 = 0): Array at 0x009c8ad8
   - Static buffers (bit 31 = 1): Array at 0x009dc9d0
   - Calculate entry: `array[bufferIndex]`

4. **Extract D3D Buffer**
   - Get pBuffer from entry at offset +0x10
   - Cast to IDirect3DIndexBuffer9*

5. **Bind Index Buffer**
   - Call SetIndices via vtable offset +0x1a0:
     ```cpp
     HRESULT SetIndices(
         IDirect3DIndexBuffer9* pIndexData  // pBuffer from entry
     );
     ```

**D3D API:**
- Method: IDirect3DDevice9::SetIndices
- Vtable offset: +0x1a0 (416 decimal)
- Method index: 104

**Usage Example:**
```cpp
// Allocate index buffer
DWORD ibHandle = FUN_006848e0(300, 1);  // 300 indices, static

// Bind index buffer
FUN_00684d60(ibHandle);
```

## Technical Details

### Buffer Handle Encoding

The game uses a clever encoding for buffer handles:

**High Bit (31)** - Buffer Type:
- `0` = Dynamic/temp buffer (allocated from temp buffer pools)
- `1` = Static buffer (allocated from static buffer arrays)

**Lower Bits (0-30)** - Buffer Index:
- Index into the appropriate buffer array
- Max value: 0x7fffffff (2,147,483,647)

**Decoding Example:**
```cpp
DWORD handle = 0x80000005;  // Example handle

bool isStatic = (handle & 0x80000000) != 0;  // true (bit 31 set)
DWORD index = handle & 0x7fffffff;            // 5
```

### Buffer Arrays

**Vertex Buffer Arrays:**
- Dynamic: 0x009e4cc0 (not yet allocated in our implementation)
- Static: 0x00aeeac8 (g_VertexBufferArrays)

**Index Buffer Arrays:**
- Dynamic: 0x009c8ad8 (not yet allocated in our implementation)
- Static: 0x009dc9d0 (g_IndexBufferArray)

Each entry is 20 bytes (0x14):
```cpp
struct D3DBufferEntry {
    void* field_00;     // +0x00
    void* pData;        // +0x04
    DWORD field_08;     // +0x08
    DWORD lockFlag;     // +0x0C
    void* pBuffer;      // +0x10 <- D3D buffer interface pointer
};
```

### D3D Device Vtable

The IDirect3DDevice9 interface uses a vtable for method dispatch:

**Vtable Layout:**
```
Method Index    Offset (bytes)    Method Name
0               0x00              QueryInterface
1               0x04              AddRef
2               0x08              Release
...
100             0x190 (400)       SetStreamSource
...
104             0x1a0 (416)       SetIndices
```

**Calling Convention:**
- __stdcall (callee cleans stack)
- First parameter is always `this` pointer (the device)

**Vtable Access:**
```cpp
// Get vtable
void** vtable = *(void***)g_pD3DDevice;

// Get method pointer
SetStreamSourceFunc func = (SetStreamSourceFunc)vtable[100];

// Call method
func(g_pD3DDevice, streamNumber, pBuffer, offset, stride);
```

### Rendering Pipeline Integration

Buffer binding fits into the rendering pipeline:

```
Buffer Creation:
    FUN_006846c0() - Allocate vertex buffer
    FUN_006848e0() - Allocate index buffer
    ↓
Buffer Filling:
    FUN_006838e0() - Lock buffers
    memcpy() - Fill with data
    FUN_00683c60() - Unlock buffers
    ↓
Buffer Binding:
    FUN_00684ce0() - Bind vertex buffer (SetStreamSource)
    FUN_00684d60() - Bind index buffer (SetIndices)
    ↓
Vertex Format:
    SetVertexDeclaration() or SetFVF()
    ↓
Drawing:
    DrawIndexedPrimitive() or DrawPrimitive()
```

### Stream Semantics

**Multiple Streams:**

D3D9 supports multiple vertex streams (up to 16), allowing:
- Split vertex data across buffers
- Vertex blending (stream 0 = position, stream 1 = weights)
- Instancing (stream 0 = geometry, stream 1 = per-instance data)

**Stream 0:**
- Primary vertex stream
- Contains main vertex data (position, normal, texcoords)
- Most common usage

**Stream Frequency:**
- Can set different update frequencies per stream
- Used for instanced rendering

### Index Buffer Format

The game uses 16-bit indices (D3DFMT_INDEX16):
- Each index is 2 bytes (WORD)
- Max vertex index: 65,535
- Smaller memory footprint than 32-bit indices

## Current Status

### ✅ Complete
- FUN_00684ce0 (SetStreamSource wrapper) - FULLY IMPLEMENTED
- FUN_00684d60 (SetIndices wrapper) - FULLY IMPLEMENTED
- Buffer handle parsing logic
- D3D vtable access patterns

### 🔨 Partial
- Dynamic buffer arrays (not yet allocated)
- Static buffer arrays (declared but not initialized)

### 📋 TODO

1. **Allocate Buffer Arrays**
   - Initialize g_VertexBufferArrays
   - Initialize g_IndexBufferArray
   - Allocate dynamic buffer arrays

2. **Vertex Format Functions**
   - SetVertexDeclaration wrapper
   - SetFVF wrapper
   - Vertex declaration creation

3. **Drawing Functions**
   - DrawIndexedPrimitive wrapper
   - DrawPrimitive wrapper
   - State setup before drawing

4. **Integration Testing**
   - Create test vertex/index buffers
   - Fill with test geometry (e.g., triangle)
   - Bind and attempt to render

## Statistics

- **Total Functions**: 56 (was 54)
- **New Functions**: 2 (both well-defined)
- **Well-Defined**: 42
- **Stubs/Simplified**: 14
- **Lines Added**: ~163

## Memory Addresses

### Buffer Arrays (Corrected)
- `0x00aeeac8` - Static vertex buffer array
- `0x009dc9d0` - Static index buffer array
- `0x009e4cc0` - Dynamic vertex buffer array (TODO: allocate)
- `0x009c8ad8` - Dynamic index buffer array (TODO: allocate)

### D3D Device
- `0x00bf1920` - g_pD3DDevice pointer

## What's Next

To complete the rendering system:

1. **Vertex Format Setup**
   - Implement SetVertexDeclaration wrapper
   - OR implement SetFVF wrapper
   - Define common vertex formats

2. **Drawing Commands**
   - Implement DrawIndexedPrimitive wrapper
   - Implement DrawPrimitive wrapper
   - Handle primitive type, vertex count, etc.

3. **Test Rendering**
   - Create simple triangle geometry
   - Fill vertex/index buffers
   - Bind buffers
   - Call DrawIndexedPrimitive
   - See first pixels!

Estimated: 3-5 more functions to render actual geometry!

## Commits

1. `d6380f0` - Implemented buffer binding functions

---

**Achievement**: Buffer Binding Complete! 🎮✨

We can now bind vertex and index buffers to the D3D device! The rendering pipeline is almost complete - just need vertex format setup and draw calls to see actual rendered geometry!
