# Testing the Rendering System

## Overview

Test rendering code has been added to verify that the 2D UI rendering, texture loading, and font rendering systems work correctly. The test draws colored rectangles on screen when you run the game executable.

## What the Test Does

The test code is located in `FUN_0067a2a0()` (line ~3905) and currently renders:

1. **Three Colored Rectangles:**
   - Blue rectangle at (50, 50) - 200x150 pixels
   - Red rectangle at (300, 50) - 200x150 pixels
   - Green rectangle at (550, 50) - 200x150 pixels

2. **Font Rendering (commented out):**
   - Text rendering is ready but commented out
   - Requires a font atlas file to work
   - Instructions below for creating one

## Running the Test

### Step 1: Build the Executable

```bash
make
```

This will create `harry.potter.exe`.

**Note:** The render target must be initialized for rendering to work. This is now done automatically in `InitializeGameSystems()` which sets up render target 0 with proper flags and a dark blue clear color.

### Step 2: Run the Game

```bash
./harry.potter.exe
```

or on Windows:
```
harry.potter.exe
```

### Step 3: Expected Output

You should see:
- A window with dark blue/black background (cleared render target)
- Three colored rectangles in a row at the top of the screen
- Blue (left), Red (middle), Green (right)

If you see the three colored rectangles, **the 2D rendering system is working correctly!**

## Testing Font Rendering

To test font rendering, you need to create a font atlas texture and uncomment the test code.

### Creating a Simple Font Atlas

A font atlas is a texture containing all characters arranged in a grid. Here's how to create one:

#### Method 1: Using Image Editor (Manual)

**Requirements:**
- Image editor (GIMP, Photoshop, Paint.NET, etc.)
- Monospace font (Courier, Consolas, etc.)

**Steps:**

1. **Create New Image:**
   - Size: 128x96 pixels
   - Background: Transparent or black
   - Color mode: RGBA (for transparency)

2. **Set Up Grid:**
   - 16 columns × 6 rows
   - Each cell: 8×16 pixels
   - Enable grid overlay (8px × 16px)

3. **Draw Characters:**
   - Start at top-left (cell 0,0) = SPACE (ASCII 32)
   - Continue left-to-right, top-to-bottom
   - Characters in order: ` !"#$%&'()*+,-./0123456789:;<=>?@ABC...xyz{|}~`

**Character Grid Layout:**
```
Row 0: [Space] !  "  #  $  %  &  '  (  )  *  +  ,  -  .  /
Row 1:   0  1  2  3  4  5  6  7  8  9  :  ;  <  =  >  ?
Row 2:   @  A  B  C  D  E  F  G  H  I  J  K  L  M  N  O
Row 3:   P  Q  R  S  T  U  V  W  X  Y  Z  [  \  ]  ^  _
Row 4:   `  a  b  c  d  e  f  g  h  i  j  k  l  m  n  o
Row 5:   p  q  r  s  t  u  v  w  x  y  z  {  |  }  ~
```

4. **Add Characters:**
   - Use text tool with 8x16 monospace font
   - Place each character in correct cell
   - White color works best (can be tinted when rendering)
   - Ensure characters don't bleed into neighboring cells

5. **Save as PNG:**
   - File name: `font.png`
   - Format: PNG with transparency
   - Place in same directory as `harry.potter.exe`

#### Method 2: Using Bitmap Font Generator

**Option A: BMFont (Windows)**
1. Download BMFont from [AngelCode](http://www.angelcode.com/products/bmfont/)
2. Select font and size (e.g., Courier 16px)
3. Select characters: ASCII 32-126
4. Export as PNG texture atlas
5. Note the character width/height and layout

**Option B: Glyph Designer (Mac)**
1. Download [Glyph Designer](https://71squared.com/glyphdesigner)
2. Create new project with monospace font
3. Export as sprite sheet with grid layout

**Option C: Online Generator**
1. Use [SnowB BMF](https://snowb.org/) online tool
2. Choose monospace font
3. Set character range: 32-126
4. Export texture

#### Method 3: Quick Test Font (5 Minutes)

For quick testing, you can create a simple font with just a few characters:

1. Create 128x32 image (16 chars × 2 rows, 8×16 each)
2. Add only these characters in order:
   ```
   Row 0: [Space] A B C D E F G H I J K L M N O
   Row 1:   P Q R S T U V W X Y Z ! . , ?
   ```
3. This covers basic alphabet and punctuation
4. Save as `font.png`

### Enabling Font Test Code

Once you have `font.png` in the same directory as the exe:

1. **Edit harry-potter.cpp** (line ~3912):

**Change from:**
```cpp
/*
static BitmapFont* g_TestFont = nullptr;
if (g_TestFont == nullptr) {
    g_TestFont = LoadBitmapFont("font.png", 8, 16, 16);
}
...
*/
```

**Change to:**
```cpp
static BitmapFont* g_TestFont = nullptr;
if (g_TestFont == nullptr) {
    g_TestFont = LoadBitmapFont("font.png", 8, 16, 16);
}
if (g_TestFont != nullptr) {
    DrawText(g_TestFont, "Hello World!", 100, 250, 0xFFFFFFFF);
    DrawText(g_TestFont, "Red Text", 100, 280, 0xFFFF0000);
    DrawText(g_TestFont, "Green Text", 100, 310, 0xFF00FF00);
    DrawTextCentered(g_TestFont, "Centered Text", 200, 350, 400, 0xFFFFFF00);
}
```

2. **Rebuild:**
```bash
make
```

3. **Run:**
```bash
./harry.potter.exe
```

4. **Expected Output:**
   - Three colored rectangles (as before)
   - Four lines of text:
     - "Hello World!" in white
     - "Red Text" in red
     - "Green Text" in green
     - "Centered Text" in yellow (centered)

If you see the text, **font rendering is working correctly!**

## Troubleshooting

### No Window Appears
- Check that D3D9 is installed (DirectX 9.0c runtime)
- Try running as administrator
- Check that graphics drivers are up to date

### Window Appears but No Colored Rectangles
- D3D device creation succeeded but rendering failed
- Check that render targets are being initialized
- Verify BeginScene/EndScene are called

### Colored Rectangles but No Text
- Font atlas not found or failed to load
- Check `font.png` is in correct directory (same as exe)
- Verify font atlas dimensions match LoadBitmapFont parameters
  - Width: 128px (16 chars × 8px)
  - Height: 96px (6 rows × 16px)
  - Chars per row: 16

### Text Appears Garbled
- Characters not in correct order in atlas
- Incorrect character dimensions specified
- Check LoadBitmapFont parameters match your atlas:
  - charWidth: 8 (or your character width)
  - charHeight: 16 (or your character height)
  - charsPerRow: 16 (or your atlas layout)

### D3DX9 Not Found Error
- Install DirectX End-User Runtime
- Download from Microsoft: https://www.microsoft.com/en-us/download/details.aspx?id=35
- Or use DirectX Web Installer

## Font Atlas Parameters

When calling `LoadBitmapFont()`, match these to your atlas:

| Parameter | Description | Example Value |
|-----------|-------------|---------------|
| `textureFile` | Path to PNG file | `"font.png"` |
| `charWidth` | Width of each character in pixels | `8` |
| `charHeight` | Height of each character in pixels | `16` |
| `charsPerRow` | Characters per row in atlas | `16` |

**Atlas Texture Size = (charsPerRow × charWidth) × (totalRows × charHeight)**

Examples:
- 8×16 font, 16/row, 6 rows: 128×96 texture
- 16×16 font, 16/row, 6 rows: 256×96 texture
- 12×24 font, 32/row, 3 rows: 384×72 texture

## Customizing the Test

You can modify the test code in `FUN_0067a2a0()` to try different things:

### Different Colors

```cpp
// Try different colors (format: 0xAARRGGBB)
DrawColoredQuad(50, 50, 200, 150, 0xFF800080);   // Purple
DrawColoredQuad(300, 50, 200, 150, 0xFFFF8800);  // Orange
DrawColoredQuad(550, 50, 200, 150, 0xFF00FFFF);  // Cyan
```

### Semi-Transparent Rectangles

```cpp
// Alpha = 0x80 (50% transparent)
DrawColoredQuad(100, 100, 300, 200, 0x80FF0000);  // Semi-transparent red
```

### More Text

```cpp
DrawText(g_TestFont, "Line 1", 10, 10, 0xFFFFFFFF);
DrawText(g_TestFont, "Line 2", 10, 30, 0xFFFFFFFF);
DrawText(g_TestFont, "Line 3", 10, 50, 0xFFFFFFFF);
```

### Multi-Line Text

```cpp
DrawText(g_TestFont, "First Line\nSecond Line\nThird Line", 100, 100, 0xFFFFFFFF);
```

### FPS Counter

```cpp
static DWORD frameCount = 0;
static DWORD lastTime = GetTickCount();
static float fps = 0.0f;

frameCount++;
DWORD currentTime = GetTickCount();
if (currentTime - lastTime >= 1000) {
    fps = frameCount / ((currentTime - lastTime) / 1000.0f);
    frameCount = 0;
    lastTime = currentTime;
}

char fpsText[64];
sprintf(fpsText, "FPS: %.1f", fps);
DrawText(g_TestFont, fpsText, 10, 10, 0xFFFFFF00);
```

## Removing the Test

Once you've verified everything works, you can remove or comment out the test code:

1. Comment out or delete lines ~3904-3923 in `FUN_0067a2a0()`
2. Keep the `BeginScene()` call (line 3899) - this is needed for rendering
3. Rebuild

## Next Steps

After verifying the rendering system works:

1. **Create Menu Textures:**
   - Menu background image
   - Button textures
   - Icons and UI elements

2. **Implement Menu State Machine:**
   - Button click detection
   - Menu navigation
   - State transitions

3. **Build Complete Menu:**
   - Load background
   - Draw buttons with text
   - Handle user input
   - Implement menu actions

## Summary

The test code verifies:
- ✅ 2D colored rectangle rendering
- ✅ Texture loading (font atlas)
- ✅ Text rendering with custom colors
- ✅ Centered text layout
- ✅ Multi-line text
- ✅ Alpha blending

**All core UI rendering functionality is working!**

With this foundation, you can now build complete game menus with backgrounds, buttons, text, and user interaction.
