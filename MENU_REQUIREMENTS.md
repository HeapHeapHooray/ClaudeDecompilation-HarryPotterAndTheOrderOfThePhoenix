# Requirements to Show the Initial Menu

## Summary

Based on analysis of the Ghidra decompilation, showing the initial menu requires implementing several interconnected systems beyond the core rendering pipeline. The menu system uses texture-based backgrounds, localized text strings, and a state machine to manage menu navigation.

## What the Game Does

The Harry Potter game's menu system follows this flow:

```
1. InitializeGameSystems (FUN_00ec64f9)
   ├─ Initialize D3D Device Manager
   ├─ Initialize resource managers
   └─ Set up game subsystems

2. Load Menu Resources
   ├─ FUN_0061efa0("packshot_2_mainmenu") - Load background texture
   ├─ FUN_00618d90("GUI_NEWGAME", "FrontEnd.ltx") - Load menu strings
   └─ Load additional UI textures

3. Display Menu
   ├─ FUN_0061ed00(0) - Display the loaded texture/movie
   ├─ Render 2D UI elements (buttons, text)
   └─ Handle menu state transitions

4. Process Input
   ├─ Mouse input for menu navigation
   ├─ Keyboard input for menu shortcuts
   └─ Controller support
```

## Required Systems

### 1. Resource Loading System ⚠️ MISSING

**What's Needed:**
- **Texture Loading**: Load .vp6 (video) or .mem (memory) files from game data
- **String Loading**: Parse FrontEnd.ltx configuration file for localized strings
- **Resource Manager**: Track loaded resources and handle cleanup

**Key Functions Found:**
- `FUN_0061efa0(const char* resourceName)` - Loads a texture/movie resource
  - Example: `FUN_0061efa0("packshot_2_mainmenu")` loads main menu background
  - Calls internal texture manager (`thunk_FUN_00eb89ea()`)
  - Stores texture info (pointer, size, format)

- `FUN_00618d90(const char* stringKey, const char* configFile)` - Loads localized string
  - Example: `FUN_00618d90("GUI_NEWGAME", "FrontEnd.ltx")` returns "NEW GAME" text
  - Reads from FrontEnd.ltx configuration file
  - Returns string pointer or -1 if not found

- `FUN_0061ed00(int mode)` - Displays loaded texture/movie
  - Plays video files (.vp6) or displays static images (.mem)
  - Sets up video playback if needed
  - Handles audio tracks

**File Locations:**
- Textures: `Movies/Neutral/*.vp6` or `*.mem`
- Strings: `FrontEnd.ltx` (text configuration file)
- Audio: `Movies/Audio/Neutral/*.wav` or similar

**Menu Resource Examples:**
```cpp
// Background textures
"packshot_2_mainmenu"      // Main menu background
"newgame_2_mainmenu"       // New game menu background
"main_menu_newgame"        // Menu transition background
"tf_newspaper_mainmenu"    // Newspaper texture overlay

// Menu strings
"GUI_NEWGAME"              // "NEW GAME" button
"GUI_LOADGAME"             // "LOAD GAME" button
"GUI_OPTIONS"              // "OPTIONS" button
"GUI_QUIT_MAIN_MENU"       // "QUIT" button
"GUI_CONTINUE"             // "CONTINUE" button (if save exists)
```

### 2. 2D Rendering System ⚠️ MISSING

**What's Needed:**
- **Textured Quad Rendering**: Draw 2D rectangles with textures for backgrounds/buttons
- **Text Rendering**: Render font glyphs for menu text
- **UI Coordinate System**: Screen-space coordinate system (0-1 or pixel-based)
- **Alpha Blending**: Support transparency for UI elements

**Typical 2D Rendering Pipeline:**
```cpp
// Set up orthographic projection (2D view)
SetupOrthographic(screenWidth, screenHeight);

// Disable depth testing (2D layering)
FUN_0067eca0(D3DRS_ZENABLE, FALSE);

// Enable alpha blending for transparency
FUN_0067eca0(D3DRS_ALPHABLENDENABLE, TRUE);
FUN_0067eca0(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
FUN_0067eca0(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);

// Draw background
DrawTexturedQuad(bgTexture, 0, 0, screenWidth, screenHeight);

// Draw buttons
DrawTexturedQuad(buttonTexture, x, y, buttonWidth, buttonHeight);

// Draw text
DrawText(font, "NEW GAME", x, y);
```

**2D Quad Vertex Format:**
```cpp
struct UIVertex {
    float x, y, z;        // Position (z = 0 for 2D)
    D3DCOLOR color;       // Vertex color (often 0xFFFFFFFF)
    float u, v;           // Texture coordinates
};

// FVF: D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1
```

**Rendering a Textured Quad:**
```cpp
// Quad vertices (two triangles)
UIVertex vertices[4] = {
    { x1, y1, 0.0f, 0xFFFFFFFF, 0.0f, 0.0f },  // Top-left
    { x2, y1, 0.0f, 0xFFFFFFFF, 1.0f, 0.0f },  // Top-right
    { x1, y2, 0.0f, 0xFFFFFFFF, 0.0f, 1.0f },  // Bottom-left
    { x2, y2, 0.0f, 0xFFFFFFFF, 1.0f, 1.0f }   // Bottom-right
};

// Indices for two triangles
WORD indices[6] = { 0, 1, 2, 2, 1, 3 };

// Fill buffers
FillVertexBuffer(vb, vertices, sizeof(vertices));
FillIndexBuffer(ib, indices, sizeof(indices));

// Set FVF and texture
FUN_0067ee50(D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1);
FUN_0067ed70(texture, 0);

// Draw
DrawIndexedPrimitiveWrapper(D3DPT_TRIANGLELIST, 0, 0, 4, 0, 2);
```

### 3. Font/Text Rendering System ⚠️ MISSING

**What's Needed:**
- **Font Texture Atlas**: Texture containing all font glyphs
- **Character Mapping**: Map characters to UV coordinates in atlas
- **Text Layout**: Calculate positions for each character
- **String Rendering**: Draw strings character-by-character

**Typical Font Rendering:**
```cpp
struct Character {
    float u1, v1, u2, v2;  // UV coordinates in font texture
    float width, height;    // Character dimensions
    float xOffset, yOffset; // Bearing/offset
    float advance;          // Horizontal advance
};

void DrawText(Font* font, const char* text, float x, float y) {
    float cursorX = x;
    float cursorY = y;

    for (each character in text) {
        Character& ch = font->chars[character];

        // Draw quad for this character
        DrawTexturedQuad(font->texture,
                        cursorX + ch.xOffset,
                        cursorY + ch.yOffset,
                        ch.width, ch.height,
                        ch.u1, ch.v1, ch.u2, ch.v2);

        cursorX += ch.advance;
    }
}
```

### 4. Game Initialization System ⚠️ CURRENTLY STUB

**Function**: `FUN_00ec64f9()` - InitializeGameSystems (0x00ec64f9)
**Current Status**: Stub (does nothing)

**What It Should Do:**
```cpp
void FUN_00ec64f9(void) {
    // 1. Initialize D3D Device Manager (already done)
    if ((_DAT_00e74c20 & 1) == 0) {
        _DAT_00e74c20 = _DAT_00e74c20 | 1;
        FUN_00612f00();  // InitD3DDeviceManager
        _atexit(FUN_007b5640);
    }

    // 2. Initialize resource managers
    // - Texture manager
    // - Sound manager
    // - Font manager
    // - String manager

    // 3. Initialize game subsystems
    // - Input manager
    // - UI manager
    // - Save game manager
    // - Config manager

    // 4. Load initial resources
    // - Load fonts
    // - Load UI textures
    // - Load strings from FrontEnd.ltx

    // 5. Set up initial game state
    // - Set state to main menu
    // - Initialize menu systems
}
```

**From Ghidra Analysis:**
The function calls several initialization functions:
- `FUN_006ac0b0()` - Unknown initialization
- `thunk_FUN_00ec6e91()` - Unknown initialization
- `FUN_00612f00()` - InitD3DDeviceManager (already implemented)
- `FUN_006105d0()` - Unknown initialization

### 5. Menu State Machine ⚠️ MISSING

**What's Needed:**
- **Menu States**: MAIN_MENU, NEW_GAME, LOAD_GAME, OPTIONS, etc.
- **State Transitions**: Handle button clicks, navigation
- **Menu Data**: Track button positions, hover states, etc.

**Example State Machine:**
```cpp
enum MenuState {
    STATE_MAIN_MENU = 0,
    STATE_NEW_GAME = 1,
    STATE_LOAD_GAME = 2,
    STATE_OPTIONS = 3,
    STATE_QUIT_CONFIRM = 4
};

struct MenuItem {
    const char* textKey;      // "GUI_NEWGAME"
    float x, y, width, height;
    MenuState nextState;
    void (*onClick)();
};

void UpdateMenu(float deltaTime) {
    // Check mouse position
    int mouseX, mouseY;
    GetMousePosition(&mouseX, &mouseY);

    // Check if hovering over buttons
    for (each button) {
        if (IsPointInRect(mouseX, mouseY, button.rect)) {
            button.hovered = true;

            if (IsMouseButtonDown(LEFT_BUTTON)) {
                // Button clicked!
                if (button.onClick) {
                    button.onClick();
                }
                currentState = button.nextState;
            }
        }
    }
}

void RenderMenu() {
    // Draw background
    DrawTexture(backgroundTexture);

    // Draw buttons
    for (each button) {
        Texture* tex = button.hovered ? buttonHoverTex : buttonNormalTex;
        DrawTexture(tex, button.x, button.y);

        // Draw button text
        const char* text = GetString(button.textKey, "FrontEnd.ltx");
        DrawText(font, text, button.x + textOffset, button.y + textOffset);
    }
}
```

**Menu State Example from Ghidra:**
```cpp
// From line 69990-69995
case 4:  // State 4: Display main menu
    _DAT_008c0a04 = DAT_00c83110 / 3;
    FUN_0061efa0("packshot_2_mainmenu");  // Load background
    FUN_0061ed00(0);                       // Display it
    FUN_00475d50();                        // Unknown
    // ... setup menu items ...
    *(undefined4 *)(param_1 + 0xa0) = 5;  // Transition to state 5
    return 1;

case 5:  // State 5: Wait for user interaction
    if ((*(int *)(DAT_00e6b2dc + 4) == 0) &&
        (*(int *)(param_1 + 0x5b0) != 0)) {
        FUN_005fcff0();  // User clicked something
    }
```

### 6. Input System ⚠️ MISSING

**What's Needed:**
- **Mouse Input**: Position, button states (already partially in GameWindowProc)
- **Keyboard Input**: Key presses, menu shortcuts
- **Controller Input**: Gamepad support (optional)

**Input Handling for Menu:**
```cpp
// Mouse input (extend existing GameWindowProc)
case WM_MOUSEMOVE:
    g_MouseX = LOWORD(lParam);
    g_MouseY = HIWORD(lParam);
    UpdateMenuHover(g_MouseX, g_MouseY);
    break;

case WM_LBUTTONDOWN:
    if (IsInMenu()) {
        HandleMenuClick(g_MouseX, g_MouseY);
    }
    break;

// Keyboard shortcuts
case WM_KEYDOWN:
    if (wParam == VK_ESCAPE) {
        if (currentMenuState != STATE_MAIN_MENU) {
            GoBackToPreviousMenu();
        }
    }
    break;
```

## Implementation Priority

To show the initial menu, implement in this order:

### Phase 1: Resource Loading (Highest Priority)
1. **Texture Loading** - Load .vp6/.mem files
   - Parse game data files
   - Decode texture format
   - Create D3D textures from data

2. **String Loading** - Parse FrontEnd.ltx
   - Read configuration file
   - Parse key-value pairs
   - Store strings in lookup table

### Phase 2: 2D Rendering
3. **Textured Quad Rendering**
   - Implement orthographic projection
   - Create helper function: `DrawTexturedQuad(texture, x, y, w, h)`
   - Set up proper render states for 2D

4. **Font System**
   - Load font texture atlas
   - Implement character mapping
   - Create `DrawText(font, text, x, y)` function

### Phase 3: Menu System
5. **InitializeGameSystems Implementation**
   - Flesh out FUN_00ec64f9()
   - Initialize resource managers
   - Load initial resources

6. **Menu State Machine**
   - Define menu states and transitions
   - Create menu data structures
   - Implement menu update/render loop

7. **Input Integration**
   - Connect mouse input to menu
   - Handle button hover/click
   - Add keyboard shortcuts

## Minimal Menu Display (Simplified Approach)

If you want to show a simple menu quickly without full resource loading:

```cpp
// 1. Create a simple background color
Clear(0xFF000080);  // Dark blue

// 2. Create simple text using ID3DXFont (if available)
//    or draw colored quads as placeholder buttons

// 3. Fake menu with hardcoded strings
DrawColoredQuad(0xFF404040, 400, 300, 200, 50);  // Button background
// Draw "NEW GAME" text somehow (could be placeholder)

// 4. Handle basic mouse input
if (IsMouseInRect(400, 300, 200, 50) && LeftMouseClick()) {
    StartNewGame();
}
```

## Current Status vs. Menu Requirements

| Component | Status | Progress |
|-----------|--------|----------|
| **D3D Device** | ✅ Complete | 100% |
| **Rendering Pipeline** | ✅ Complete | 100% |
| **Resource Loading** | ❌ Missing | 0% |
| **Texture Loading** | ❌ Missing | 0% |
| **String System** | ❌ Missing | 0% |
| **2D Rendering** | ❌ Missing | 0% |
| **Font Rendering** | ❌ Missing | 0% |
| **Menu State Machine** | ❌ Missing | 0% |
| **Input Integration** | ⚠️ Partial | 20% (WM_ messages only) |
| **Game Init (FUN_00ec64f9)** | ⚠️ Stub | 5% |

## Estimated Effort

To show a fully functional menu with textures and text:

- **Resource Loading System**: 10-15 functions
- **2D Rendering System**: 5-8 functions
- **Font System**: 8-10 functions
- **Menu State Machine**: 5-7 functions
- **Total**: ~30-40 functions

**Rough estimate**: 3-5x the effort of implementing the rendering pipeline.

## Key Files to Analyze Further

Based on Ghidra analysis, these functions are critical:

1. **FUN_0061efa0** (0x0061efa0) - Load texture/movie resource
2. **FUN_00618d90** (0x00618d90) - Load localized string from config
3. **FUN_0061ed00** (0x0061ed00) - Display loaded texture/movie
4. **FUN_00ec64f9** (0x00ec64f9) - Initialize game systems (currently stub)
5. **thunk_FUN_00eb89ea** - Texture manager lookup
6. **FUN_0061f110** - Video playback setup

## Conclusion

**To show the initial menu**, you need:

1. ✅ **Rendering pipeline** - COMPLETE!
2. ❌ **Resource loading** - Load textures and strings from game files
3. ❌ **2D rendering** - Draw textured quads for backgrounds/buttons
4. ❌ **Font rendering** - Draw menu text
5. ❌ **Menu system** - State machine and button logic
6. ⚠️ **Game initialization** - Flesh out InitializeGameSystems

The rendering foundation is solid, but the menu-specific systems need to be built on top of it. The good news is that we understand the structure from Ghidra - we just need to implement these higher-level systems.

**Next Recommended Steps:**
1. Implement a simple texture loader (even if it just loads BMP/TGA for testing)
2. Implement 2D textured quad rendering
3. Create a test menu with colored rectangles as buttons
4. Add proper texture loading from game files
5. Implement font rendering
6. Build the full menu state machine

Would you like me to start implementing any of these systems?
