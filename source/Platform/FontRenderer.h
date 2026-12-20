#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Font alignment enums
enum FontAlignHor
{
    FONT_ALIGN_LEFT = 0,
    FONT_ALIGN_CENTRE = 1,
    FONT_ALIGN_RIGHT = 2
};

enum FontAlignVer
{
    FONT_ALIGN_TOP = 0,
    FONT_ALIGN_MIDDLE = 1,
    FONT_ALIGN_BOTTOM = 2
};

// Font renderer using bitmap font texture
// Supports both GL1 (fixed function) and GL2 (shaders)
class FontRenderer
{
public:
    FontRenderer();
    ~FontRenderer();

    static FontRenderer& GetInstance();

    // Override the display height used for scaling (0 = use actual display height)
    // Used by VR overlay rendering to decouple from desktop window / headset resolution
    static void SetDisplayHeightOverride(int height) { sDisplayHeightOverride = height; }

    // Initialize font renderer - call after OpenGL context is ready
    bool Init();

    // Shutdown and release resources
    void Shutdown();

    // Set font state
    void SetRect(int16_t x, int16_t y, int16_t w, int16_t h);
    void SetAlignmentHor(FontAlignHor align);
    void SetAlignmentVer(FontAlignVer align);
    void SetColour(uint8_t r, uint8_t g, uint8_t b, uint8_t a);
    void SetColourABGR(uint32_t abgr);
    // Draw text this much bigger (or smaller) than normal - e.g. for a headline readout. Remember to set it back
    // to 1 afterwards. GetFontHeight() is unaffected; multiply it by the scale for the height of scaled text.
    void SetTextScale(float scale) { mTextScale = scale; }

    // Get font info
    uint16_t GetFontHeight() const;
    uint32_t GetColour() const { return mColour; }
    uint32_t GetColourABGR() const;

    // How wide the text would be drawn at the given scale (as SetTextScale), in pixels. Accented letters count as the
    // plain ones they are drawn as.
    float MeasureText(const char* text, float scale = 1.0f) const;

    // UTF-8 text with its accented letters folded to plain ASCII (e.g. "Déjate" -> "Dejate"), which is all the font has
    static std::string FoldToAscii(const char* text);

    // Draw text (named RenderText to avoid Windows DrawText macro collision)
    void RenderText(const char* text);

private:
    // Disable copy
    FontRenderer(const FontRenderer&) = delete;
    FontRenderer& operator=(const FontRenderer&) = delete;

    // Display scale factor for resolution-independent text
    float GetDisplayScale() const;
    // The display scale combined with SetTextScale - what text is actually drawn at
    float GetTextScale() const { return GetDisplayScale() * mTextScale; }

    // Generate font texture from TTF file. The text's layout (the character sizes and advances below) is always
    // that of fontSize pixels; the glyphs themselves are drawn into the texture at the size the display needs (see
    // ChooseAtlasPixelSize), so they are crisp rather than a small bitmap stretched up.
    bool GenerateFontTexture(const char* ttfPath, int fontSize);

    // How many pixels tall the glyphs in the texture should be, for the display as it is now: the base size scaled up
    // as the text is, a little over so that the larger headline text isn't stretched much either
    int ChooseAtlasPixelSize(int baseFontSize) const;

    // Rebuilds the texture if the display has changed size enough to want different glyphs
    void UpdateAtlasForDisplay();

    // Load font texture from PNG file
    bool LoadFontTexture(const char* pngPath);

    // Create fallback font texture (embedded simple font)
    bool CreateFallbackFont();

    // Draw a single character at position
    void DrawCharacter(char c, float x, float y);

    // Calculate text width in pixels
    int CalculateTextWidth(const char* text) const;

    // Font texture
    uint32_t mTextureID;
    int mTextureWidth;
    int mTextureHeight;

    // Character metrics
    int mCharWidth;   // Width of each character cell, in layout pixels (the glyphs in the texture may be drawn bigger)
    int mCharHeight;  // Height of each character cell, likewise
    int mCellPixelsW; // The size of a cell in the texture itself, in its pixels...
    int mCellPixelsH;
    float mAtlasScale; // ... which is this many times the layout size (1 for the fallback fonts)
    int mAtlasPixelSize; // The glyph height the TTF texture was generated at (0: not from a TTF)
    int mBaseFontSize;   // ... and the size the layout is that of
    std::vector<unsigned char> mTtfData; // The TTF file, kept to make the texture again at another size
    std::string mTtfPath;
    int mCharsPerRow; // Characters per row in texture
    int mFirstChar;   // First ASCII character in font (usually 32 = space)
    float mCharAdvance[96]; // Per-character advance width (in layout pixels) for proper spacing

    // Font state
    int16_t mRectX, mRectY, mRectW, mRectH;
    FontAlignHor mAlignH;
    FontAlignVer mAlignV;
    uint32_t mColour; // ARGB format
    float mTextScale = 1.0f; // see SetTextScale

    bool mInitialized;

    static int sDisplayHeightOverride;
};

// Global FontRenderer instance pointer (set in main())
extern FontRenderer* gFontRenderer;
