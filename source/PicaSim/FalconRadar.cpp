#include "FalconRadar.h"
#include "RenderManager.h"
#include "ShaderManager.h"
#include "Shaders.h"
#include "Graphics.h"
#include "PicaSim.h"
#include "Environment.h"
#include "PicaStrings.h"
#include "../Platform/FontRenderer.h"
#include "../Platform/Platform.h"
#include <cctype>
#include <vector>
#include <string>

// Layout: radius as a fraction of the smaller display dimension
static const float sRadarRadiusFraction = 0.06f;
static const float sCardHeight = 2.0f;          // every number sits on a row this many (normal) text lines high...
static const float sLabelScale = 0.62f;         // ... its name above it this size, relative to normal text...
static const float sValueScale = 1.15f;          // ... and the number itself this size
static const float sBigValueScale = sValueScale * 1.15f;   // the height's, the runway's and the falcon's distances are a little bigger...
static const float sSmallValueScale = sValueScale * 0.85f; // ... and the wind's and the speed's a little smaller
static const float sDialScale = 0.85f;                     // the dials other than the radar's are this much of their size
static const float sBottomMargin = 0.05f;                  // text lines kept clear along the bottom of the display
static const float sCardGap = 0.1f;             // the gap (in text lines) between the radar or a gauge and the card under it
static const int sNumCircleSegments = 72;
static const float sRanges[] = {50.0f, 100.0f, 200.0f, 400.0f, 800.0f};

/// The names on the cards are in brass, like the engraving on an old falconer's gear
static const float sBrassR = 0.88f, sBrassG = 0.74f, sBrassB = 0.45f;
/// The points are gold
static const float sGoldR = 1.0f, sGoldG = 0.84f, sGoldB = 0.43f;

//======================================================================================================================
/// Converts a distance measured down from the top of the display (as text is laid out) to the overlay's y, which is
/// measured up from the bottom - and the other way round
static float FromTopToOverlayY(const DisplayConfig& displayConfig, float fromTop)
{
    return displayConfig.mBottom + displayConfig.mHeight - (fromTop - displayConfig.mBottom);
}

//======================================================================================================================
/// The radar sits at the bottom centre of the display, in the middle of the bottom row of instruments, with the text of
/// the falcon's distance under it. cy is measured up from the bottom of the display, as overlays are.
static void GetRadarLayout(const DisplayConfig& displayConfig, float& radius, float& cx, float& cy)
{
    const float fontHeight = FontRenderer::GetInstance().GetFontHeight();
    radius = sRadarRadiusFraction * Minimum(displayConfig.mWidth, displayConfig.mHeight);
    cx = displayConfig.mLeft + 0.5f * displayConfig.mWidth;
    cy = displayConfig.mBottom + (sBottomMargin + sCardHeight + sCardGap) * fontHeight + radius;
}

/// The text row under the radar, for the falcon's distance (centre and size). The runway's and the wind's, under
/// their gauges, and the flight gauges', are on the same row.
static void GetFalconCardLayout(const DisplayConfig& displayConfig, float& cx, float& cy, float& w, float& h)
{
    const float fontHeight = FontRenderer::GetInstance().GetFontHeight();
    float radius, radarX, radarY;
    GetRadarLayout(displayConfig, radius, radarX, radarY);
    w = fontHeight * 5.6f;
    h = fontHeight * sCardHeight;
    cx = radarX;
    cy = displayConfig.mBottom + fontHeight * sBottomMargin + 0.5f * h;
}

/// The gauges on either side of the radar - the wind on the right (side = 1), the runway on the left (side = -1): a
/// small dial level with the radar's middle, and its number on the text row underneath (centre and size, overlay
/// coordinates). Far enough out that its text clears the falcon's.
static void GetSideGaugeLayout(const DisplayConfig& displayConfig, float side, float& x, float& y, float& r,
    float& cardX, float& cardY, float& cardW, float& cardH)
{
    const float fontHeight = FontRenderer::GetInstance().GetFontHeight();
    float radius, radarX, radarY;
    GetRadarLayout(displayConfig, radius, radarX, radarY);
    float falconX, falconY, falconW, falconH;
    GetFalconCardLayout(displayConfig, falconX, falconY, falconW, falconH);
    r = radius * 0.72f * sDialScale;
    cardW = fontHeight * 5.0f;
    cardH = fontHeight * sCardHeight;
    x = radarX + side * Maximum(radius * 1.95f, 0.5f * falconW + fontHeight * 0.5f + 0.5f * cardW);
    y = radarY;
    cardX = x;
    cardY = falconY;
}

/// Whether the runway gauge is showing (not in the lure plane mode, which has no runway to reach), and whether the
/// flight gauges are (the speedometer and the altimeter, outside the other two), which decide how wide the row of
/// instruments is. Set at the start of each frame's drawing (see FalconRadar::RenderOverlayUpdate).
static bool sRunwayGaugeShown = true;
static bool sFlightGaugesShown = true;

/// How far out from the middle of the radar the instruments go on the given side, up to the wind or runway gauge and
/// its text
static float GetInnerExtent(const DisplayConfig& displayConfig, float side)
{
    const float fontHeight = FontRenderer::GetInstance().GetFontHeight();
    float radius, radarX, radarY;
    GetRadarLayout(displayConfig, radius, radarX, radarY);
    float falconX, falconY, falconW, falconH;
    GetFalconCardLayout(displayConfig, falconX, falconY, falconW, falconH);
    if (side < 0.0f && !sRunwayGaugeShown)
        return 0.5f * falconW + fontHeight * 0.2f;
    float x, y, r, cardX, cardY, cardW, cardH;
    GetSideGaugeLayout(displayConfig, side, x, y, r, cardX, cardY, cardW, cardH);
    return fabsf(x - radarX) + Maximum(0.5f * cardW, r * 1.12f);
}

/// The flight gauges, outside the others: the altimeter on the left (side = -1), the speedometer on the right (side = 1),
/// each a dial level with the radar's middle with its number on the text row underneath
static void GetFlightGaugeLayout(const DisplayConfig& displayConfig, float side, float& x, float& y, float& r,
    float& cardX, float& cardY, float& cardW, float& cardH)
{
    const float fontHeight = FontRenderer::GetInstance().GetFontHeight();
    float radius, radarX, radarY;
    GetRadarLayout(displayConfig, radius, radarX, radarY);
    float falconX, falconY, falconW, falconH;
    GetFalconCardLayout(displayConfig, falconX, falconY, falconW, falconH);
    r = radius * 0.95f * sDialScale;
    cardW = fontHeight * (side < 0.0f ? 6.2f : 5.4f); // (the height columns, on the left, have two numbers to carry)
    cardH = fontHeight * sCardHeight;
    x = radarX + side * (GetInnerExtent(displayConfig, side) + fontHeight * 0.5f + Maximum(r, 0.5f * cardW));
    y = radarY;
    cardX = x;
    cardY = falconY;
}

/// The row of instruments' extent: its left and right edges and its top (overlay coordinates); it runs down off the
/// bottom of the display
static void GetBottomPanelLayout(const DisplayConfig& displayConfig, float& left, float& right, float& top)
{
    const float fontHeight = FontRenderer::GetInstance().GetFontHeight();
    float radius, radarX, radarY;
    GetRadarLayout(displayConfig, radius, radarX, radarY);
    float extent[2];
    for (int i = 0 ; i != 2 ; ++i)
    {
        const float side = i == 0 ? -1.0f : 1.0f;
        extent[i] = GetInnerExtent(displayConfig, side);
        if (sFlightGaugesShown)
        {
            float x, y, r, cardX, cardY, cardW, cardH;
            GetFlightGaugeLayout(displayConfig, side, x, y, r, cardX, cardY, cardW, cardH);
            extent[i] = fabsf(x - radarX) + Maximum(0.5f * cardW, r * 1.12f);
        }
    }
    left = radarX - extent[0] - fontHeight * 0.8f;
    right = radarX + extent[1] + fontHeight * 0.8f;
    top = radarY + radius * 1.08f + fontHeight * 0.4f;
}

/// The wind's colour by its strength: green when light, through yellow, to orange when strong
static void GetWindColour(float speed, float& r, float& g, float& b)
{
    const float t = ClampToRange(speed / 8.0f, 0.0f, 1.0f);
    if (t < 0.5f)
    {
        const float u = t * 2.0f;
        r = 0.35f + 0.6f * u; g = 0.95f; b = 0.55f - 0.35f * u;
    }
    else
    {
        const float u = (t - 0.5f) * 2.0f;
        r = 0.95f + 0.05f * u; g = 0.95f - 0.4f * u; b = 0.2f - 0.05f * u;
    }
}

/// The landing zone marker's colour (as the zone on the radar), and its size: the diamond's half-height and the
/// arrow's length, in text lines
static const float sZoneR = 0.3f, sZoneG = 0.95f, sZoneB = 0.5f;
static const float sZoneMarkerSize = 1.1f;

/// The distance readout's colour: cyan when far, amber when close, red when about to be caught
static void GetDistanceColour(float distance, float& r, float& g, float& b)
{
    if (distance < 20.0f)
    {
        r = 1.0f; g = 0.18f; b = 0.15f;
    }
    else if (distance < 50.0f)
    {
        r = 1.0f; g = 0.6f; b = 0.12f;
    }
    else
    {
        r = 0.15f; g = 0.85f; b = 1.0f;
    }
}

/// Each mission phase's accent colour: climb blue, dive amber, evade red, capture green
static void GetPhaseColour(int phase, float& r, float& g, float& b)
{
    static const float sColours[4][3] = {{0.3f, 0.65f, 1.0f}, {1.0f, 0.72f, 0.2f}, {1.0f, 0.32f, 0.25f}, {0.3f, 0.92f, 0.45f}};
    const int i = ClampToRange(phase, 0, 3);
    r = sColours[i][0]; g = sColours[i][1]; b = sColours[i][2];
}

//======================================================================================================================
FalconRadar::FalconRadar()
    : mVisible(true), mHaveState(false), mPreyPos(0, 0, 0), mFalconPos(0, 0, 0), mPreyHeading(0.0f),
      mFalconHeading(0.0f), mRange(sRanges[0]), mDistance(0.0f), mHaveMissionTime(false), mMissionTime(0.0f),
      mCaptureZoneActive(false), mCaptureZoneOverRunway(false)
{
    RenderManager::GetInstance().RegisterRenderOverlayObject(this, 0);
    RenderManager::GetInstance().RegisterRenderGxObject(this, 0);
}

//======================================================================================================================
FalconRadar::~FalconRadar()
{
    if (RenderManager::GetExists())
    {
        RenderManager::GetInstance().UnregisterRenderOverlayObject(this, 0);
        RenderManager::GetInstance().UnregisterRenderGxObject(this, 0);
    }
}

//======================================================================================================================
void FalconRadar::SetState(const Vector3& preyPos, float preyHeading, const Vector3& falconPos, float falconHeading)
{
    mPreyPos = preyPos;
    mPreyHeading = preyHeading;
    mFalconPos = falconPos;
    mFalconHeading = falconHeading;
    mHaveState = true;

    // Smallest range that keeps the falcon comfortably inside (a little hysteresis so the scale doesn't flicker)
    const Vector3 delta = falconPos - preyPos;
    const float previousDistance = mDistance;
    mDistance = delta.GetLength();

    // How fast the falcon is closing in on the aeroplane (m/s, negative if it is falling behind), smoothed over a
    // moment, from the real time between calls (a long gap - paused, or a restart - starts it again)
    const double now = Timer::GetSeconds();
    const float elapsed = (float) (now - mClosingRateTime);
    if (mClosingRateTime >= 0.0 && elapsed > 1e-3f && elapsed < 0.5f)
        mClosingRate += ((previousDistance - mDistance) / elapsed - mClosingRate) * Minimum(1.0f, elapsed * 6.0f);
    else
        mClosingRate = 0.0f;
    mClosingRateTime = now;
    const float horDist = sqrtf(delta.x * delta.x + delta.y * delta.y);
    const int numRanges = sizeof(sRanges) / sizeof(sRanges[0]);
    float wanted = sRanges[numRanges - 1];
    for (int i = 0 ; i != numRanges ; ++i)
    {
        if (horDist < sRanges[i] * 0.85f)
        {
            wanted = sRanges[i];
            break;
        }
    }
    if (wanted > mRange || horDist < mRange * 0.4f)
        mRange = wanted;
}

//======================================================================================================================
/// Draws client-side vertex data with the flat-colour controller shader
static void DrawShape(const ControllerShader* shader, GLenum mode, const float* xy, int numVerts, float r, float g, float b, float a)
{
    glUniform4f(shader->u_colour, r, g, b, a);
    glVertexAttribPointer(shader->a_position, 2, GL_FLOAT, GL_FALSE, 0, xy);
    glDrawArrays(mode, 0, numVerts);
}

//======================================================================================================================
/// Draws a small filled circle (e.g. a traffic-light lamp) with the flat-colour controller shader
static void DrawFilledCircle(const ControllerShader* shader, float cx, float cy, float r, float red, float green, float blue, float alpha)
{
    float verts[(sNumCircleSegments + 2) * 2];
    verts[0] = cx;
    verts[1] = cy;
    for (int i = 0 ; i <= sNumCircleSegments ; ++i)
    {
        const float a = 2.0f * PI * i / sNumCircleSegments;
        verts[2 + i * 2] = cx + r * cosf(a);
        verts[3 + i * 2] = cy + r * sinf(a);
    }
    DrawShape(shader, GL_TRIANGLE_FAN, verts, sNumCircleSegments + 2, red, green, blue, alpha);
}

//======================================================================================================================
/// Draws a ring of the given radius (a line loop) with the flat-colour controller shader
static void DrawRing(const ControllerShader* shader, float cx, float cy, float r, float red, float green, float blue, float alpha)
{
    float ring[sNumCircleSegments * 2];
    for (int i = 0 ; i != sNumCircleSegments ; ++i)
    {
        const float a = 2.0f * PI * i / sNumCircleSegments;
        ring[i * 2] = cx + r * cosf(a);
        ring[i * 2 + 1] = cy + r * sinf(a);
    }
    DrawShape(shader, GL_LINE_LOOP, ring, sNumCircleSegments, red, green, blue, alpha);
}

//======================================================================================================================
/// Draws a band between two radii from angle a0 to a1 (radians, anticlockwise from +x, at most a whole turn): a piece
/// of a thick ring
static void DrawArcBand(const ControllerShader* shader, float cx, float cy, float r0, float r1, float a0, float a1,
    float red, float green, float blue, float alpha)
{
    const int steps = Maximum(1, (int) ceilf(fabsf(a1 - a0) / (2.0f * PI) * sNumCircleSegments));
    float verts[(sNumCircleSegments + 1) * 4];
    for (int i = 0 ; i <= steps ; ++i)
    {
        const float a = a0 + (a1 - a0) * i / steps;
        const float c = cosf(a), s = sinf(a);
        verts[i * 4] = cx + r0 * c;
        verts[i * 4 + 1] = cy + r0 * s;
        verts[i * 4 + 2] = cx + r1 * c;
        verts[i * 4 + 3] = cy + r1 * s;
    }
    DrawShape(shader, GL_TRIANGLE_STRIP, verts, (steps + 1) * 2, red, green, blue, alpha);
}

//======================================================================================================================
/// Draws a filled pie slice from angle a0 to a1 (radians, anticlockwise from +x)
static void DrawWedge(const ControllerShader* shader, float cx, float cy, float r, float a0, float a1,
    float red, float green, float blue, float alpha)
{
    const int numSteps = 4;
    float verts[(numSteps + 2) * 2];
    verts[0] = cx;
    verts[1] = cy;
    for (int i = 0 ; i <= numSteps ; ++i)
    {
        const float a = a0 + (a1 - a0) * i / numSteps;
        verts[2 + i * 2] = cx + r * cosf(a);
        verts[3 + i * 2] = cy + r * sinf(a);
    }
    DrawShape(shader, GL_TRIANGLE_FAN, verts, numSteps + 2, red, green, blue, alpha);
}

//======================================================================================================================
/// A rounded rectangle centred on (cx, cy): filled, then outlined (either can be left out with an alpha of 0)
static void DrawRoundedRect(const ControllerShader* shader, float cx, float cy, float w, float h, float radius,
    float fillR, float fillG, float fillB, float fillA, float edgeR, float edgeG, float edgeB, float edgeA)
{
    const int numCornerSteps = 5;
    const int numOutline = 4 * (numCornerSteps + 1);
    const float r = Minimum(radius, 0.5f * Minimum(w, h));
    const float hx = 0.5f * w - r, hy = 0.5f * h - r;
    // Corners anticlockwise from the top right, each a quarter turn
    const float cornerX[4] = {cx + hx, cx - hx, cx - hx, cx + hx};
    const float cornerY[4] = {cy + hy, cy + hy, cy - hy, cy - hy};
    float outline[numOutline * 2];
    int n = 0;
    for (int corner = 0 ; corner != 4 ; ++corner)
    {
        for (int i = 0 ; i <= numCornerSteps ; ++i)
        {
            const float a = (corner + (float) i / numCornerSteps) * 0.5f * PI;
            outline[n++] = cornerX[corner] + r * cosf(a);
            outline[n++] = cornerY[corner] + r * sinf(a);
        }
    }
    if (fillA > 0.0f)
    {
        float fan[(numOutline + 2) * 2];
        fan[0] = cx;
        fan[1] = cy;
        for (int i = 0 ; i != numOutline * 2 ; ++i)
            fan[2 + i] = outline[i];
        fan[2 + numOutline * 2] = outline[0];
        fan[3 + numOutline * 2] = outline[1];
        DrawShape(shader, GL_TRIANGLE_FAN, fan, numOutline + 2, fillR, fillG, fillB, fillA);
    }
    if (edgeA > 0.0f)
        DrawShape(shader, GL_LINE_LOOP, outline, numOutline, edgeR, edgeG, edgeB, edgeA);
}

//======================================================================================================================
/// A small stooping falcon seen from above, wings swept back, centred on (x, y) and s tall
static void DrawFalconIcon(const ControllerShader* shader, float x, float y, float s, float r, float g, float b, float a)
{
    const float bird[] = {
        x, y - 0.1f * s,
        x, y + s, x + 1.15f * s, y - 0.45f * s, x + 0.35f * s, y - 0.1f * s, x, y - 0.8f * s,
        x - 0.35f * s, y - 0.1f * s, x - 1.15f * s, y - 0.45f * s, x, y + s};
    DrawShape(shader, GL_TRIANGLE_FAN, bird, 8, r, g, b, a);
}

//======================================================================================================================
/// Fills the outline pts (n points, in units of s about (x, y)) as a fan from (cx, cy), also in units of s
static void DrawIconShape(const ControllerShader* shader, float x, float y, float s, float cx, float cy,
    const float (*pts)[2], int n, float r, float g, float b, float a)
{
    float fan[(24 + 2) * 2];
    if (n > 24)
        return;
    fan[0] = x + cx * s;
    fan[1] = y + cy * s;
    for (int i = 0 ; i != n ; ++i)
    {
        fan[2 + i * 2] = x + pts[i][0] * s;
        fan[3 + i * 2] = y + pts[i][1] * s;
    }
    fan[2 + n * 2] = fan[2];
    fan[3 + n * 2] = fan[3];
    DrawShape(shader, GL_TRIANGLE_FAN, fan, n + 2, r, g, b, a);
}

//======================================================================================================================
/// A falcon's head in profile, looking left, centred on (x, y) and about 2s tall: rounded crown, hooked beak (paler),
/// the dark eye with a glint, and the dark "moustache" stripe under it that a peregrine has - the badge of the falcon's
/// height column
static void DrawFalconHeadIcon(const ControllerShader* shader, float x, float y, float s, float r, float g, float b, float a)
{
    static const float head[][2] = {
        {0.10f, 0.95f}, {0.45f, 0.88f}, {0.75f, 0.65f}, {0.92f, 0.30f}, {0.95f, -0.10f}, {0.85f, -0.55f}, {0.80f, -1.0f},
        {-0.05f, -1.0f}, {-0.20f, -0.60f}, {-0.40f, -0.35f}, {-0.62f, -0.22f}, {-0.70f, 0.30f}, {-0.50f, 0.55f},
        {-0.22f, 0.85f}};
    static const float beak[][2] = {
        {-0.62f, -0.22f}, {-0.80f, -0.20f}, {-0.92f, -0.40f}, {-0.99f, -0.12f}, {-0.88f, 0.12f}, {-0.70f, 0.30f}};
    static const float stripe[][2] = {
        {-0.30f, 0.16f}, {-0.12f, 0.12f}, {-0.10f, -0.25f}, {-0.20f, -0.58f}, {-0.31f, -0.28f}};
    DrawIconShape(shader, x, y, s, 0.15f, -0.05f, head, sizeof(head) / sizeof(head[0]), r, g, b, a);
    DrawIconShape(shader, x, y, s, -0.80f, 0.0f, beak, sizeof(beak) / sizeof(beak[0]),
        Interpolate(r, 1.0f, 0.55f), Interpolate(g, 0.95f, 0.55f), Interpolate(b, 0.7f, 0.55f), a);
    DrawIconShape(shader, x, y, s, -0.21f, -0.15f, stripe, sizeof(stripe) / sizeof(stripe[0]), r * 0.3f, g * 0.3f, b * 0.3f, a);
    DrawFilledCircle(shader, x - 0.34f * s, y + 0.30f * s, 0.14f * s, 0.05f, 0.04f, 0.03f, a);
    DrawFilledCircle(shader, x - 0.38f * s, y + 0.34f * s, 0.045f * s, 1.0f, 1.0f, 1.0f, a);
}

//======================================================================================================================
/// A small aeroplane seen from above, nose up, centred on (x, y) and s tall
static void DrawPlaneIcon(const ControllerShader* shader, float x, float y, float s, float r, float g, float b, float a)
{
    static const float outline[][2] = {
        {0.0f, 1.0f}, {0.16f, 0.4f}, {1.0f, -0.05f}, {1.0f, -0.3f}, {0.16f, -0.15f}, {0.14f, -0.7f}, {0.5f, -0.92f},
        {0.5f, -1.0f}, {0.0f, -0.9f}, {-0.5f, -1.0f}, {-0.5f, -0.92f}, {-0.14f, -0.7f}, {-0.16f, -0.15f}, {-1.0f, -0.3f},
        {-1.0f, -0.05f}, {-0.16f, 0.4f}, {0.0f, 1.0f}};
    const int numPoints = sizeof(outline) / sizeof(outline[0]);
    float fan[(numPoints + 1) * 2];
    fan[0] = x;
    fan[1] = y;
    for (int i = 0 ; i != numPoints ; ++i)
    {
        fan[2 + i * 2] = x + outline[i][0] * s;
        fan[3 + i * 2] = y + outline[i][1] * s;
    }
    DrawShape(shader, GL_TRIANGLE_FAN, fan, numPoints + 1, r, g, b, a);
}

//======================================================================================================================
/// An arrow centred on (x, y) pointing along the unit vector (dx, dy): its tail tail behind the centre, its tip head in
/// front of it
static void DrawArrow(const ControllerShader* shader, float x, float y, float dx, float dy, float tail, float head,
    float headLength, float headWidth, float shaftWidth, float r, float g, float b, float a)
{
    const float px = dy, py = -dx; // across it
    const float baseX = x + dx * (head - headLength), baseY = y + dy * (head - headLength);
    const float shaft[] = {
        x - dx * tail + px * shaftWidth, y - dy * tail + py * shaftWidth,
        baseX + px * shaftWidth, baseY + py * shaftWidth,
        baseX - px * shaftWidth, baseY - py * shaftWidth,
        x - dx * tail - px * shaftWidth, y - dy * tail - py * shaftWidth};
    DrawShape(shader, GL_TRIANGLE_FAN, shaft, 4, r, g, b, a);
    const float tip[] = {
        x + dx * head, y + dy * head,
        baseX + px * headWidth, baseY + py * headWidth,
        baseX - px * headWidth, baseY - py * headWidth};
    DrawShape(shader, GL_TRIANGLES, tip, 3, r, g, b, a);
}

//======================================================================================================================
/// A gauge's dial: dark glass with a faint glow, a rim in the given colour and ticks every 45 degrees (longer at the
/// four points)
static void DrawGaugeDial(const ControllerShader* shader, float x, float y, float r, float red, float green, float blue)
{
    DrawFilledCircle(shader, x, y, r * 1.12f, red, green, blue, 0.08f);
    DrawFilledCircle(shader, x, y, r, 0.0f, 0.03f, 0.06f, 0.6f);
    for (int k = 1 ; k <= 3 ; ++k)
        DrawFilledCircle(shader, x, y, r * (1.0f - 0.25f * k), 0.0f, 0.25f, 0.35f, 0.07f);
    DrawRing(shader, x, y, r, red, green, blue, 0.9f);
    for (int k = 0 ; k != 8 ; ++k)
    {
        const float a = PI * 0.25f * k;
        const float inner = r * ((k % 2) ? 0.88f : 0.78f);
        const float tick[] = {x + sinf(a) * inner, y + cosf(a) * inner, x + sinf(a) * r * 0.97f, y + cosf(a) * r * 0.97f};
        DrawShape(shader, GL_LINES, tick, 2, 0.6f, 0.85f, 0.95f, (k % 2) ? 0.4f : 0.75f);
    }
}

//======================================================================================================================
/// Text on the HUD: centreY is the middle of the line, overlay coordinates (up from the bottom); the text is
/// positioned in the rectangle starting at left and width wide. Colour components are 0 to 1.
static void DrawHudText(const DisplayConfig& displayConfig, const char* text, float left, float width, float centreY,
    FontAlignHor align, float scale, float r, float g, float b, float a)
{
    FontRenderer& font = FontRenderer::GetInstance();
    const float height = font.GetFontHeight() * scale;
    font.SetTextScale(scale);
    font.SetRect((int16) left, (int16) (FromTopToOverlayY(displayConfig, centreY) - 0.5f * height), (int16) width, (int16) height);
    font.SetAlignmentHor(align);
    // A faint dark shadow under the letters keeps them legible on any sky without a panel behind them
    const float shadow = Maximum(1.0f, 0.06f * font.GetFontHeight());
    font.SetRect((int16) (left + shadow), (int16) (FromTopToOverlayY(displayConfig, centreY) - 0.5f * height + shadow), (int16) width, (int16) height);
    font.SetColour(0, 0, 0, (uint8) (ClampToRange(a, 0.0f, 1.0f) * 150.0f));
    font.RenderText(text);
    font.SetRect((int16) left, (int16) (FromTopToOverlayY(displayConfig, centreY) - 0.5f * height), (int16) width, (int16) height);
    font.SetColour((uint8) (ClampToRange(r, 0.0f, 1.0f) * 255.0f), (uint8) (ClampToRange(g, 0.0f, 1.0f) * 255.0f),
        (uint8) (ClampToRange(b, 0.0f, 1.0f) * 255.0f), (uint8) (ClampToRange(a, 0.0f, 1.0f) * 255.0f));
    font.RenderText(text);
    font.SetTextScale(1.0f);
}

/// The same, shrunk if need be so that it fits in the width
static void DrawHudTextFitted(const DisplayConfig& displayConfig, const char* text, float left, float width, float centreY,
    FontAlignHor align, float scale, float r, float g, float b, float a)
{
    const float natural = FontRenderer::GetInstance().MeasureText(text, 1.0f);
    if (natural * scale > width && natural > 0.0f)
        scale = width / natural;
    DrawHudText(displayConfig, text, left, width, centreY, align, scale, r, g, b, a);
}

/// A card's name as it's engraved on it: capitals (the font only has plain letters, so accents are dropped first)
static std::string CardName(const char* name)
{
    std::string upper = FontRenderer::FoldToAscii(name);
    for (size_t i = 0 ; i != upper.size() ; ++i)
        upper[i] = (char) toupper((unsigned char) upper[i]);
    return upper;
}

/// A card's two lines, centred in the rectangle starting at left and width wide: its name in brass above, its
/// number, in the given colour, below. cy is the middle of the card.
static void DrawCardText(const DisplayConfig& displayConfig, float left, float width, float cy, float cardHeight,
    const char* name, const char* value, float r, float g, float b, float valueScale)
{
    const float fontHeight = (float) FontRenderer::GetInstance().GetFontHeight();
    const float margin = fontHeight * 0.3f;
    DrawHudTextFitted(displayConfig, CardName(name).c_str(), left + margin, width - 2.0f * margin, cy + 0.36f * cardHeight,
        FONT_ALIGN_CENTRE, sLabelScale, sBrassR, sBrassG, sBrassB, 1.0f);
    DrawHudTextFitted(displayConfig, value, left + margin, width - 2.0f * margin, cy - 0.2f * cardHeight,
        FONT_ALIGN_CENTRE, valueScale, r, g, b, 1.0f);
}

//======================================================================================================================
/// The aeroplane's climb or sink, as a colour: green going up, red coming down, yellow level
static void GetAscentColour(float ascentRate, float& r, float& g, float& b)
{
    const float up = ClampToRange(0.5f + ascentRate / 12.0f, 0.0f, 1.0f);
    r = 0.4f + 0.6f * (1.0f - up);
    g = 0.4f + 0.6f * up;
    b = 0.2f;
}

/// The runway card's colour: green when over it, otherwise by how far it is - and how much that matters in the phase:
/// nothing in the climb and the dive, a little in Evade (Capture is coming) and a lot in Capture itself, where the
/// aeroplane has to be over it to be let caught
static void GetRunwayColour(float distance, int phase, float& r, float& g, float& b)
{
    if (distance <= 0.0f)
    {
        r = 0.3f; g = 0.95f; b = 0.5f;         // over it: green
    }
    else if (phase == 3)
    {
        if (distance <= 40.0f)
        {
            r = 0.15f; g = 0.85f; b = 1.0f;    // close: cyan
        }
        else if (distance <= 100.0f)
        {
            r = 1.0f; g = 0.65f; b = 0.12f;    // a way to go: amber
        }
        else
        {
            r = 1.0f; g = 0.25f; b = 0.2f;     // too far to be let caught here: red
        }
    }
    else if (phase == 2 && distance > 150.0f)
    {
        r = 1.0f; g = 0.65f; b = 0.12f;        // Capture is coming: amber
    }
    else
    {
        r = 0.15f; g = 0.85f; b = 1.0f;        // nothing to worry about yet: cyan
    }
}

//======================================================================================================================
void FalconRadar::SetHeight(bool show, float metres, float displayValue, const char* unit, float ascentRate)
{
    mHeightShown = show;
    mHeightMetres = metres;
    mHeight = displayValue;
    mAscentRate = ascentRate;
    snprintf(mHeightUnit, sizeof(mHeightUnit), "%s", unit ? unit : "m");
}

//======================================================================================================================
void FalconRadar::SetAirspeed(float metresPerSecond, float displayValue, const char* unit)
{
    mAirspeedMetres = metresPerSecond;
    mAirspeed = displayValue;
    snprintf(mSpeedUnit, sizeof(mSpeedUnit), "%s", unit ? unit : "m/s");
}

//======================================================================================================================
/// The falcon's distance: under the radar, a small falcon beside the number (the text is drawn in GxRender), the colour
/// that of the distance
void FalconRadar::RenderFalconCard(const ControllerShader* shader, const DisplayConfig& displayConfig, float alert) const
{
    float x, y, w, h;
    GetFalconCardLayout(displayConfig, x, y, w, h);
    float r, g, b;
    GetDistanceColour(mDistance, r, g, b);
    const float fontHeight = (float) FontRenderer::GetInstance().GetFontHeight();
    const float pulse = mDistance < 20.0f ? 1.0f + 0.3f * alert : 1.0f; // close: the falcon flutters
    DrawFalconIcon(shader, x - 0.5f * w + 0.8f * fontHeight, y - 0.1f * fontHeight, 0.5f * fontHeight * pulse, r, g, b, 0.95f);
}

//======================================================================================================================
/// The row of instruments' backdrop, shaped like the binnacle of a sports car: dark glass that
/// follows the dials - rising over each in an arc, the radar's highest, and dipping between them to just over the
/// text underneath - with its ends tapering away, and a thin lit edge along its top. It is as dark as the left
/// column's tab and stays that colour: only the numbers on it change colour (the falcon's distance goes red as it
/// closes in).
void FalconRadar::RenderBottomPanel(const ControllerShader* shader, const DisplayConfig& displayConfig) const
{
    const float fontHeight = (float) FontRenderer::GetInstance().GetFontHeight();
    float radius, radarX, radarY;
    GetRadarLayout(displayConfig, radius, radarX, radarY);

    // The dials the shape wraps round: where each is and how far out its arc goes
    struct Dial {float x, r;};
    Dial dials[5];
    int numDials = 0;
    dials[numDials++] = {radarX, radius * 1.08f + 0.25f * fontHeight};
    float x, y, r, cardX, cardY, cardW, cardH;
    const float margin = 0.3f * fontHeight;
    for (int i = 0 ; i != 2 ; ++i)
    {
        const float side = i == 0 ? -1.0f : 1.0f;
        if (side > 0.0f || sRunwayGaugeShown)
        {
            GetSideGaugeLayout(displayConfig, side, x, y, r, cardX, cardY, cardW, cardH);
            dials[numDials++] = {x, r * 1.12f + margin};
        }
        if (sFlightGaugesShown)
        {
            GetFlightGaugeLayout(displayConfig, side, x, y, r, cardX, cardY, cardW, cardH);
            // (the height columns' pane, on the left, is wider than a dial)
            dials[numDials++] = {x, Maximum(r * 1.12f, side < 0.0f ? 0.2f * cardW + 0.5f * r : 0.0f) * 1.08f + (side < 0.0f ? 0.3f * r : 0.0f) + margin};
        }
    }

    const float bottom = (float) displayConfig.mBottom;
    const float base = bottom + (sBottomMargin + sCardHeight + 0.15f) * fontHeight;  // just over the text under the dials
    const float shoulder = fontHeight * 1.0f;      // how far the shape takes to dip from a dial down to the base
    const float taper = fontHeight * 1.8f;         // the length of the tapered ends
    float left = FLT_MAX, right = -FLT_MAX;
    for (int i = 0 ; i != numDials ; ++i)
    {
        left = Minimum(left, dials[i].x - dials[i].r - shoulder);
        right = Maximum(right, dials[i].x + dials[i].r + shoulder);
    }

    // The top edge of the shape, column by column
    const float step = Maximum(2.0f, fontHeight * 0.12f);
    const int numColumns = (int) ((right - left) / step) + 2;
    std::vector<float> topEdge(numColumns), baseEdge(numColumns), columnX(numColumns);
    for (int c = 0 ; c != numColumns ; ++c)
    {
        const float px = Minimum(left + c * step, right);
        float top = base;
        for (int i = 0 ; i != numDials ; ++i)
        {
            const float dx = fabsf(px - dials[i].x);
            float h = base;
            if (dx < dials[i].r)
            {
                h = radarY + sqrtf(dials[i].r * dials[i].r - dx * dx);
            }
            else if (dx < dials[i].r + shoulder)
            {
                const float u = (dx - dials[i].r) / shoulder;
                h = base + (radarY - base) * (1.0f - u * u * (3.0f - 2.0f * u));
            }
            top = Maximum(top, h);
        }
        // The ends taper down to nothing
        const float e = ClampToRange(Minimum(px - left, right - px) / taper, 0.0f, 1.0f);
        const float taperFactor = e * e * (3.0f - 2.0f * e);
        columnX[c] = px;
        topEdge[c] = bottom + (top - bottom) * taperFactor;
        baseEdge[c] = bottom + (base - bottom) * taperFactor;
    }

    // The same dark glass as the left column, whatever the falcon is doing: only the numbers change colour
    const float fr = 0.0f, fg = 0.04f, fb = 0.08f;
    const float er = 0.15f, eg = 0.85f, eb = 1.0f;

    std::vector<float> strip(numColumns * 4);
    for (int pass = 0 ; pass != 2 ; ++pass)
    {
        // The whole shape as dark as the left column's tab, and the part under the dials a touch more
        const std::vector<float>& edge = pass == 0 ? topEdge : baseEdge;
        for (int c = 0 ; c != numColumns ; ++c)
        {
            strip[c * 4] = columnX[c];
            strip[c * 4 + 1] = bottom - 2.0f;
            strip[c * 4 + 2] = columnX[c];
            strip[c * 4 + 3] = edge[c];
        }
        DrawShape(shader, GL_TRIANGLE_STRIP, strip.data(), numColumns * 2, fr, fg, fb, pass == 0 ? 0.6f : 0.12f);
    }

    // The thin lit edge along the top, with a fainter one just above it
    std::vector<float> line(numColumns * 2);
    for (int pass = 0 ; pass != 2 ; ++pass)
    {
        for (int c = 0 ; c != numColumns ; ++c)
        {
            line[c * 2] = columnX[c];
            line[c * 2 + 1] = topEdge[c] + (pass == 0 ? 0.0f : 2.0f);
        }
        DrawShape(shader, GL_LINE_STRIP, line.data(), numColumns, er, eg, eb, pass == 0 ? 0.4f : 0.13f);
    }
}

//======================================================================================================================
/// Where the rows of the left column go, which depends on which of them are showing
struct FalconRadar::ColumnLayout
{
    bool phase = false;     ///< The phase sign, and
    bool mission = false;   ///< the time and the points, only when the radar is showing
    bool evade = false;
    float left = 0.0f, right = 0.0f, top = 0.0f, bottom = 0.0f; ///< The column's edges (overlay coordinates)
    float slant = 0.0f;     ///< How much further in its right-hand edge is at the top than at the bottom
    float phaseY = 0.0f, timeY = 0.0f, pointsY = 0.0f, evadeY = 0.0f; ///< Centres of the rows
    float phaseH = 0.0f, rowH = 0.0f;

    /// Where the column's slanted right-hand edge is at height y
    float EdgeX(float y) const
    {
        const float t = ClampToRange((y - bottom) / Maximum(top - bottom, 1.0f), 0.0f, 1.0f);
        return right - slant * t;
    }
};

/// The left column holds the mission's numbers: the phase, the time, the points and, in Evade, the countdown to Capture
/// - a row each, so the eye finds them always in the same place. It is a slim tab with a slanted edge, under the zoom
/// view when that is showing, otherwise at the top. Returns false if there is nothing to show.
bool FalconRadar::GetColumnLayout(const DisplayConfig& displayConfig, ColumnLayout& c) const
{
    const bool radarShown = mVisible && mHaveState;
    c.mission = radarShown && mHaveMissionTime;
    c.phase = c.mission && mMissionPhase >= 0;
    c.evade = mEvadeShown;
    if (!c.mission && !c.evade)
        return false;

    const Options& options = PicaSim::GetInstance().GetSettings().mOptions;
    const float fontHeight = (float) FontRenderer::GetInstance().GetFontHeight();
    c.rowH = fontHeight * 1.5f;
    c.phaseH = fontHeight * 1.8f;
    c.slant = fontHeight * 1.1f;

    float topFromTop = fontHeight * 0.3f;
    if (PicaSim::GetInstance().GetZoomViewport().GetEnabled() && !options.mControllerStaggered)
        topFromTop = displayConfig.mBottom + options.mZoomViewSize * displayConfig.mHeight + fontHeight * 0.3f;
    c.left = (float) displayConfig.mLeft;
    c.right = c.left + fontHeight * 11.0f;
    c.top = FromTopToOverlayY(displayConfig, topFromTop);

    float y = c.top - fontHeight * 0.2f;
    if (c.phase)
    {
        c.phaseY = y - 0.5f * c.phaseH;
        y -= c.phaseH;
    }
    if (c.mission)
    {
        c.timeY = y - 0.5f * c.rowH;
        c.pointsY = y - 1.5f * c.rowH;
        y -= 2.0f * c.rowH;
    }
    if (c.evade)
    {
        c.evadeY = y - 0.5f * c.rowH;
        y -= c.rowH;
    }
    c.bottom = y - fontHeight * 0.2f;
    return true;
}

//======================================================================================================================
/// The left column's tab and what is drawn on it rather than written (see GxRender for the words): dark glass with a
/// slanted right-hand edge lit in the phase's colour, fine lines between the rows, the phase's progress as a row of
/// segments, and the countdown's ring that empties - orange, then red and pulsing for the last ten seconds
void FalconRadar::RenderColumn(const ControllerShader* shader, const DisplayConfig& displayConfig, float time) const
{
    ColumnLayout c;
    if (!GetColumnLayout(displayConfig, c))
        return;
    const float fontHeight = (float) FontRenderer::GetInstance().GetFontHeight();
    float r = 0.15f, g = 0.85f, b = 1.0f;
    if (c.phase)
        GetPhaseColour(mMissionPhase, r, g, b);

    // The tab runs off the left of the screen; its right-hand edge slants outwards going down
    const float x0 = c.left - fontHeight * 2.0f;
    const float topRight = c.EdgeX(c.top), bottomRight = c.EdgeX(c.bottom);
    const float tab[] = {x0, c.top, topRight, c.top, bottomRight, c.bottom, x0, c.bottom};
    DrawShape(shader, GL_TRIANGLE_FAN, tab, 4, 0.0f, 0.04f, 0.08f, 0.62f);
    const float edgeWidth = 0.14f * fontHeight;
    const float edge[] = {topRight - edgeWidth, c.top, topRight, c.top, bottomRight, c.bottom, bottomRight - edgeWidth, c.bottom};
    DrawShape(shader, GL_TRIANGLE_FAN, edge, 4, r, g, b, 0.95f);
    const float topLine[] = {x0, c.top, topRight, c.top};
    DrawShape(shader, GL_LINES, topLine, 2, r, g, b, 0.4f);
    const float bottomLine[] = {x0, c.bottom, bottomRight, c.bottom};
    DrawShape(shader, GL_LINES, bottomLine, 2, r, g, b, 0.4f);

    // Fine lines between the rows
    float dividerY[3];
    int numDividers = 0;
    float y = c.top - fontHeight * 0.2f;
    if (c.phase)
        dividerY[numDividers++] = (y -= c.phaseH);
    if (c.mission)
    {
        dividerY[numDividers++] = y - c.rowH;
        if (c.evade)
            dividerY[numDividers++] = y - 2.0f * c.rowH;
    }
    for (int i = 0 ; i != numDividers ; ++i)
    {
        const float line[] = {c.left + 0.5f * fontHeight, dividerY[i], c.EdgeX(dividerY[i]) - 0.6f * fontHeight, dividerY[i]};
        DrawShape(shader, GL_LINES, line, 2, 0.6f, 0.85f, 0.95f, 0.18f);
    }

    // The phase's progress: a row of segments along the bottom of its row, lit up to the current step
    if (c.phase)
    {
        const int numSteps = Maximum(mNumMissionSteps, 1);
        const float barY = c.phaseY - 0.5f * fontHeight;
        const float barHalfH = 0.07f * fontHeight;
        const float barLeft = c.left + 0.7f * fontHeight, barRight = c.EdgeX(barY) - 0.9f * fontHeight;
        const float segmentGap = 0.15f * fontHeight;
        const float segmentW = (barRight - barLeft - (numSteps - 1) * segmentGap) / numSteps;
        for (int i = 0 ; i != numSteps ; ++i)
        {
            const float sx = barLeft + i * (segmentW + segmentGap);
            const float segment[] = {sx, barY - barHalfH, sx + segmentW, barY - barHalfH,
                sx + segmentW, barY + barHalfH, sx, barY + barHalfH};
            DrawShape(shader, GL_TRIANGLE_FAN, segment, 4, r, g, b, i <= mMissionStep ? 0.95f : 0.2f);
        }
    }

    // Points just gained: the row lights up faintly
    if (c.mission && mScoreRecentGain > 0)
    {
        const float lo = c.pointsY - 0.5f * c.rowH, hi = c.pointsY + 0.5f * c.rowH;
        const float glow[] = {c.left, lo, c.EdgeX(lo) - edgeWidth, lo, c.EdgeX(hi) - edgeWidth, hi, c.left, hi};
        DrawShape(shader, GL_TRIANGLE_FAN, glow, 4, sGoldR, sGoldG, sGoldB, 0.1f);
    }

    // The countdown to Capture: a ring at the end of its row that empties as the seconds run out
    if (c.evade)
    {
        const bool urgent = mEvadeSecondsLeft < 10.0f;
        const float pulse = urgent ? 0.5f + 0.5f * sinf(time * 8.0f) : 0.0f;
        const float er = 1.0f, eg = urgent ? 0.25f : 0.65f, eb = urgent ? 0.18f : 0.1f;
        const float ringX = c.EdgeX(c.evadeY) - 1.2f * fontHeight, ringR = 0.5f * fontHeight;
        if (urgent)
            DrawFilledCircle(shader, ringX, c.evadeY, ringR * (1.3f + 0.3f * pulse), er, eg, eb, 0.12f + 0.15f * pulse);
        DrawRing(shader, ringX, c.evadeY, ringR, er, eg, eb, 0.25f);
        const float left = ClampToRange(mEvadeSecondsLeft / Maximum(mEvadeTotal, 0.001f), 0.0f, 1.0f);
        if (left > 0.005f)
            DrawArcBand(shader, ringX, c.evadeY, ringR * 0.74f, ringR, 0.5f * PI - 2.0f * PI * left, 0.5f * PI, er, eg, eb, 0.95f);
    }
}

//======================================================================================================================
/// The analog gauges' dials run clockwise through three quarters of a turn: from the lower left, over the top, to the
/// lower right
static const float sGaugeStart = 1.25f * PI;
static const float sGaugeSweep = 1.5f * PI;
static const float sSpeedGaugeRange = 40.0f;     ///< m/s at the end of the speedometer's scale
static const float sAltimeterRange = 160.0f;     ///< m at the top of the height columns

static float GaugeAngle(float fraction)
{
    return sGaugeStart - sGaugeSweep * ClampToRange(fraction, 0.0f, 1.0f);
}

/// An analog gauge: dark glass, a track round the scale that fills up to the needle in the accent colour, ticks every
/// tenth (longer at the halves), the needle with a soft glow and a hub, and the rim
static void DrawAnalogGauge(const ControllerShader* shader, float x, float y, float r, float fraction,
    float red, float green, float blue)
{
    DrawFilledCircle(shader, x, y, r * 1.1f, red, green, blue, 0.07f);
    DrawFilledCircle(shader, x, y, r, 0.0f, 0.03f, 0.06f, 0.6f);
    for (int k = 1 ; k <= 3 ; ++k)
        DrawFilledCircle(shader, x, y, r * (1.0f - 0.22f * k), 0.0f, 0.25f, 0.35f, 0.06f);

    DrawArcBand(shader, x, y, r * 0.84f, r * 0.93f, GaugeAngle(1.0f), GaugeAngle(0.0f), red, green, blue, 0.18f);
    if (fraction > 0.005f)
        DrawArcBand(shader, x, y, r * 0.84f, r * 0.93f, GaugeAngle(fraction), GaugeAngle(0.0f), red, green, blue, 0.9f);

    float ticks[11 * 4];
    for (int i = 0 ; i <= 10 ; ++i)
    {
        const float a = GaugeAngle(i / 10.0f);
        const float inner = r * (i % 5 == 0 ? 0.64f : 0.74f);
        ticks[i * 4] = x + cosf(a) * inner;
        ticks[i * 4 + 1] = y + sinf(a) * inner;
        ticks[i * 4 + 2] = x + cosf(a) * r * 0.8f;
        ticks[i * 4 + 3] = y + sinf(a) * r * 0.8f;
    }
    DrawShape(shader, GL_LINES, ticks, 22, 0.75f, 0.9f, 1.0f, 0.6f);

    const float a = GaugeAngle(fraction);
    const float dx = cosf(a), dy = sinf(a), px = -dy, py = dx;
    for (int pass = 0 ; pass != 2 ; ++pass)
    {
        const float w = r * (pass == 0 ? 0.13f : 0.055f);
        const float tip = r * (pass == 0 ? 0.86f : 0.78f), tail = r * 0.14f;
        const float needle[] = {x + px * w, y + py * w, x + dx * tip, y + dy * tip, x - px * w, y - py * w, x - dx * tail, y - dy * tail};
        if (pass == 0)
            DrawShape(shader, GL_TRIANGLE_FAN, needle, 4, red, green, blue, 0.22f);
        else
            DrawShape(shader, GL_TRIANGLE_FAN, needle, 4, 1.0f, 1.0f, 1.0f, 1.0f);
    }
    DrawFilledCircle(shader, x, y, r * 0.09f, 0.85f, 0.95f, 1.0f, 1.0f);
    DrawRing(shader, x, y, r, red, green, blue, 0.85f);
}

/// A mark across the scale of a gauge, at the given fraction of it
static void DrawGaugeMark(const ControllerShader* shader, float x, float y, float r, float fraction,
    float red, float green, float blue, float alpha)
{
    const float a = GaugeAngle(fraction);
    DrawArcBand(shader, x, y, r * 0.66f, r * 0.97f, a - 0.04f, a + 0.04f, red, green, blue, alpha);
}

//======================================================================================================================
/// The flight gauges, outside the runway and wind gauges: on the left two columns side by side, the aeroplane's height
/// (cyan, with a small aeroplane at its foot) and the falcon's (orange, with a falcon's head), so that how high each is,
/// and how they stand to each other, is seen at a glance; on the right an analog speedometer. (Their numbers are drawn
/// in GxRender, on the row under them.) The mission's marks run across both columns: the height to bring the falcon
/// up to and the one to dive the aeroplane down to, in the colours of those phases, the one being flown to pulsing. A
/// small arrow beside the aeroplane's column says whether it is climbing or sinking.
void FalconRadar::RenderFlightGauges(const ControllerShader* shader, const DisplayConfig& displayConfig, float time) const
{
    if (!mHeightShown)
        return;
    float x, y, r, cardX, cardY, cardW, cardH;

    GetFlightGaugeLayout(displayConfig, 1.0f, x, y, r, cardX, cardY, cardW, cardH);
    DrawAnalogGauge(shader, x, y, r, mAirspeedMetres / sSpeedGaugeRange, 0.15f, 0.85f, 1.0f);

    // The two columns, on a pane of dark glass
    GetFlightGaugeLayout(displayConfig, -1.0f, x, y, r, cardX, cardY, cardW, cardH);
    const float columnOffset = 0.2f * cardW;        // from the middle to the middle of each column
    const float columnWidth = 0.46f * r;
    const float paneHalfWidth = columnOffset + 0.5f * columnWidth + 0.3f * r;
    const float paneHalfHeight = 1.2f * r, paneY = y + 0.1f * r;          // (taller than a dial is: the columns need the height)
    const float bottom = y - 0.52f * r, top = y + 1.14f * r;
    DrawRoundedRect(shader, x, paneY, 2.0f * paneHalfWidth * 1.08f, 2.0f * paneHalfHeight * 1.06f, 0.3f * r, 0.0f, 0.0f, 0.0f, 0.0f, 0.15f, 0.85f, 1.0f, 0.1f);
    DrawRoundedRect(shader, x, paneY, 2.0f * paneHalfWidth, 2.0f * paneHalfHeight, 0.3f * r, 0.0f, 0.03f, 0.06f, 0.6f, 0.15f, 0.85f, 1.0f, 0.85f);

    // Faint lines across every quarter of the scale
    for (int i = 1 ; i != 4 ; ++i)
    {
        const float ly = Interpolate(bottom, top, i / 4.0f);
        const float line[] = {x - paneHalfWidth + 0.15f * r, ly, x + paneHalfWidth - 0.15f * r, ly};
        DrawShape(shader, GL_LINES, line, 2, 0.6f, 0.85f, 0.95f, 0.14f);
    }

    struct Column {float x, metres, red, green, blue; bool shown;};
    const Column columns[2] = {
        {x - columnOffset, mHeightMetres, 0.15f, 0.85f, 1.0f, true},                       // the aeroplane's
        {x + columnOffset, mFalconHeightMetres, 1.0f, 0.6f, 0.1f, mFalconHeightShown}};    // and the falcon's
    for (int i = 0 ; i != 2 ; ++i)
    {
        const Column& c = columns[i];
        // The track the column rises in, then the column itself, with a bright cap
        const float track[] = {c.x - 0.5f * columnWidth, bottom, c.x + 0.5f * columnWidth, bottom,
            c.x + 0.5f * columnWidth, top, c.x - 0.5f * columnWidth, top};
        DrawShape(shader, GL_TRIANGLE_FAN, track, 4, c.red, c.green, c.blue, 0.14f);
        if (c.shown)
        {
            const float level = ClampToRange(c.metres / sAltimeterRange, 0.0f, 1.0f);
            const float fillTop = Interpolate(bottom, top, level);
            if (level > 0.003f)
            {
                const float fill[] = {c.x - 0.5f * columnWidth, bottom, c.x + 0.5f * columnWidth, bottom,
                    c.x + 0.5f * columnWidth, fillTop, c.x - 0.5f * columnWidth, fillTop};
                DrawShape(shader, GL_TRIANGLE_FAN, fill, 4, c.red, c.green, c.blue, 0.85f);
            }
            const float cap[] = {c.x - 0.7f * columnWidth, fillTop, c.x + 0.7f * columnWidth, fillTop};
            DrawShape(shader, GL_LINES, cap, 2, Interpolate(c.red, 1.0f, 0.6f), Interpolate(c.green, 1.0f, 0.6f), Interpolate(c.blue, 1.0f, 0.6f), 1.0f);
        }
        // Who it belongs to, at its foot
        if (c.shown)
        {
            // (an aeroplane and a falcon's head, so there's no mistaking which column is which)
            if (i == 0)
                DrawPlaneIcon(shader, c.x, y - 0.79f * r, 0.24f * r, c.red, c.green, c.blue, 0.95f);
            else
                DrawFalconHeadIcon(shader, c.x, y - 0.79f * r, 0.235f * r, c.red, c.green, c.blue, 0.95f);
        }
    }

    // The mission's marks across both columns
    const float pulse = 0.5f + 0.5f * sinf(time * 6.0f);
    const float marks[2] = {mClimbMark, mDiveMark};
    for (int i = 0 ; i != 2 ; ++i)
    {
        if (marks[i] <= 0.0f)
            continue;
        float mr, mg, mb;
        GetPhaseColour(i, mr, mg, mb);  // the climb's, then the dive's
        const float my = Interpolate(bottom, top, ClampToRange(marks[i] / sAltimeterRange, 0.0f, 1.0f));
        const float alpha = mMissionPhase == i ? 0.65f + 0.35f * pulse : 0.6f;
        const float half = 0.04f * r;
        const float mark[] = {x - paneHalfWidth + 0.08f * r, my - half, x + paneHalfWidth - 0.08f * r, my - half,
            x + paneHalfWidth - 0.08f * r, my + half, x - paneHalfWidth + 0.08f * r, my + half};
        DrawShape(shader, GL_TRIANGLE_FAN, mark, 4, mr, mg, mb, alpha);
    }

    // Whether the aeroplane is climbing or sinking: an arrow beside the top of its column
    float ar, ag, ab;
    GetAscentColour(mAscentRate, ar, ag, ab);
    const float s = 0.15f * r;
    const float ax = columns[0].x - 0.5f * columnWidth - 0.2f * r;
    const float ay = Interpolate(bottom, top, ClampToRange(mHeightMetres / sAltimeterRange, 0.0f, 1.0f));
    if (mAscentRate > 0.5f)
    {
        const float arrow[] = {ax, ay + s, ax - 0.9f * s, ay - 0.7f * s, ax + 0.9f * s, ay - 0.7f * s};
        DrawShape(shader, GL_TRIANGLES, arrow, 3, ar, ag, ab, 1.0f);
    }
    else if (mAscentRate < -0.5f)
    {
        const float arrow[] = {ax, ay - s, ax - 0.9f * s, ay + 0.7f * s, ax + 0.9f * s, ay + 0.7f * s};
        DrawShape(shader, GL_TRIANGLES, arrow, 3, ar, ag, ab, 1.0f);
    }
    else
    {
        const float dash[] = {ax - s, ay - 0.15f * s, ax + s, ay - 0.15f * s, ax + s, ay + 0.15f * s, ax - s, ay + 0.15f * s};
        DrawShape(shader, GL_TRIANGLE_FAN, dash, 4, ar, ag, ab, 1.0f);
    }
}

//======================================================================================================================
/// The runway gauge, left of the radar: a dial with an arrow pointing the way to the runway as the radar sees it
/// (the aeroplane's heading is up), a miniature of it turning under the aeroplane when it is over it, and in Capture
/// the big lamp instead - green and pulsing ("let it catch you now") when a catch now would land inside, red when not.
/// The number is on its card underneath (the text is drawn in GxRender).
void FalconRadar::RenderRunwayGauge(const ControllerShader* shader, const DisplayConfig& displayConfig, float time) const
{
    if (!mShowZone && !mCaptureZoneActive)
        return;
    float x, y, r, cardX, cardY, cardW, cardH;
    GetSideGaugeLayout(displayConfig, -1.0f, x, y, r, cardX, cardY, cardW, cardH);
    float cr, cg, cb;
    GetRunwayColour(mZoneDistance, mMissionPhase, cr, cg, cb);

    if (mCaptureZoneActive)
    {
        const bool inside = mCaptureZoneOverRunway;
        const float gr = inside ? 0.25f : 1.0f, gg = inside ? 0.95f : 0.25f, gb = inside ? 0.45f : 0.2f;
        const float pulse = inside ? 0.5f + 0.5f * sinf(time * 7.0f) : 0.0f;
        DrawFilledCircle(shader, x, y, r * (1.25f + 0.15f * pulse), gr, gg, gb, 0.12f + 0.15f * pulse);
        DrawFilledCircle(shader, x, y, r, 0.0f, 0.04f, 0.08f, 0.8f);
        DrawFilledCircle(shader, x, y, r * 0.86f, gr * 0.8f, gg * 0.8f, gb * 0.8f, 0.85f + 0.15f * pulse);
        DrawRing(shader, x, y, r, gr, gg, gb, 1.0f);
        return;
    }

    DrawGaugeDial(shader, x, y, r, cr, cg, cb);

    // The runway's direction as the radar sees it: (right, forward) in the aeroplane's frame
    const float sinH = sinf(mPreyHeading), cosH = cosf(mPreyHeading);
    if (mZoneDistance <= 0.0f)
    {
        // Over it: a miniature runway, turning as the aeroplane turns, with the aeroplane's chevron on it
        const float alongX = cosH, alongY = sinH;     // the world's x axis, seen from the aeroplane
        const float acrossX = -sinH, acrossY = cosH;  // ... and its y axis
        const float halfLength = 0.55f * r;
        const float halfWidth = halfLength * mZoneHalfY / Maximum(mZoneHalfX, 1.0f);
        float strip[8];
        const float corners[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
        for (int i = 0 ; i != 4 ; ++i)
        {
            strip[i * 2] = x + corners[i][0] * halfLength * alongX + corners[i][1] * halfWidth * acrossX;
            strip[i * 2 + 1] = y + corners[i][0] * halfLength * alongY + corners[i][1] * halfWidth * acrossY;
        }
        DrawShape(shader, GL_TRIANGLE_FAN, strip, 4, cr, cg, cb, 0.35f);
        DrawShape(shader, GL_LINE_LOOP, strip, 4, cr, cg, cb, 0.95f);
        const float s = r * 0.2f;
        const float plane[] = {x, y + 1.6f * s, x - s, y - s, x, y - 0.4f * s, x + s, y - s};
        DrawShape(shader, GL_TRIANGLE_FAN, plane, 4, 0.9f, 1.0f, 1.0f, 1.0f);
        return;
    }

    const Vector3 d = mZoneCentre - mPreyPos;
    float dirX = d.x * cosH - d.y * sinH;
    float dirY = d.x * sinH + d.y * cosH;
    const float length = sqrtf(dirX * dirX + dirY * dirY);
    if (length < 1e-3f)
    {
        dirX = 0.0f;
        dirY = 1.0f;
    }
    else
    {
        dirX /= length;
        dirY /= length;
    }
    // A soft glow under the arrow, then the arrow itself
    DrawArrow(shader, x, y, dirX, dirY, 0.55f * r, 0.7f * r, 0.36f * r, 0.36f * r, 0.17f * r, cr, cg, cb, 0.18f);
    DrawArrow(shader, x, y, dirX, dirY, 0.55f * r, 0.7f * r, 0.34f * r, 0.26f * r, 0.07f * r, cr, cg, cb, 1.0f);
}

//======================================================================================================================
bool FalconRadar::GetZoneMarkerLayout(const DisplayConfig& displayConfig, float& x, float& y, float& dirX, float& dirY) const
{
    // Where the middle of the zone is seen on the screen, through the main camera (whose transform looks along X, with
    // Y to the left and Z up) - see Camera::SetupCameraProjection for the field of view
    Viewport& viewport = PicaSim::GetInstance().GetMainViewport();
    const Camera* camera = viewport.GetCamera();
    const Transform& cameraTM = camera->GetTransform();
    const float aspectRatio = Maximum(viewport.GetAspectRatio(), 0.01f);
    float tanHalfHor, tanHalfVer;
    if (aspectRatio < 1.0f)
    {
        tanHalfHor = tanf(0.5f * camera->GetHorizontalFOV());
        tanHalfVer = tanHalfHor / aspectRatio;
    }
    else
    {
        tanHalfVer = tanf(0.5f * camera->GetVerticalFOV());
        tanHalfHor = tanHalfVer * aspectRatio;
    }
    // The point of the zone nearest the aeroplane (under it, when it is over the zone): the camera is the pilot, in the
    // middle of the zone, so the middle itself is at its feet
    Vector3 zone = mZoneCentre;
    zone.x = ClampToRange(mPreyPos.x, mZoneCentre.x - mZoneHalfX, mZoneCentre.x + mZoneHalfX);
    zone.y = ClampToRange(mPreyPos.y, mZoneCentre.y - mZoneHalfY, mZoneCentre.y + mZoneHalfY);
    zone.z = Environment::GetInstance().GetTerrain().GetTerrainHeight(zone.x, zone.y, true) + 1.0f;
    const Vector3 delta = zone - cameraTM.GetTrans();
    const float ahead = delta.Dot(cameraTM.RowX());
    const float right = -delta.Dot(cameraTM.RowY());
    const float up = delta.Dot(cameraTM.RowZ());

    const float halfWidth = 0.5f * displayConfig.mWidth * viewport.GetWidth();
    const float halfHeight = 0.5f * displayConfig.mHeight * viewport.GetHeight();
    const float screenX = displayConfig.mLeft + halfWidth;
    const float screenY = displayConfig.mBottom + halfHeight;

    // Kept clear of the edges of the screen, and of the radar along the bottom
    const float fontHeight = FontRenderer::GetInstance().GetFontHeight();
    const float margin = fontHeight * 2.5f;
    float radarRadius, radarX, radarY;
    GetRadarLayout(displayConfig, radarRadius, radarX, radarY);
    const float minX = displayConfig.mLeft + margin;
    const float maxX = displayConfig.mLeft + displayConfig.mWidth - margin;
    float panelLeft, panelRight, panelTop;
    GetBottomPanelLayout(displayConfig, panelLeft, panelRight, panelTop);
    const float minY = panelTop + fontHeight * 1.5f;
    const float maxY = displayConfig.mBottom + displayConfig.mHeight - margin;

    if (ahead > 0.1f)
    {
        x = screenX + right / ahead / tanHalfHor * halfWidth;
        y = screenY + up / ahead / tanHalfVer * halfHeight;
        dirX = 0.0f;
        dirY = -1.0f;
        if (x >= minX && x <= maxX && y >= minY && y <= maxY)
            return true;
        dirX = x - screenX;
        dirY = y - screenY;
    }
    else
    {
        // Behind the camera: towards whichever side of it the zone is
        dirX = right;
        dirY = up;
    }
    const float length = sqrtf(dirX * dirX + dirY * dirY);
    if (length < 1e-4f)
    {
        dirX = 0.0f;
        dirY = -1.0f;
    }
    else
    {
        dirX /= length;
        dirY /= length;
    }

    // Out of view: on the edge of the allowed area, from its middle in the direction of the zone
    const float midX = 0.5f * (minX + maxX), midY = 0.5f * (minY + maxY);
    const float halfX = Maximum(0.5f * (maxX - minX), 1.0f), halfY = Maximum(0.5f * (maxY - minY), 1.0f);
    const float t = Minimum(fabsf(dirX) > 1e-4f ? halfX / fabsf(dirX) : FLT_MAX, fabsf(dirY) > 1e-4f ? halfY / fabsf(dirY) : FLT_MAX);
    x = midX + dirX * t;
    y = midY + dirY * t;
    return false;
}

//======================================================================================================================
void FalconRadar::RenderZoneMarker(const ControllerShader* shader, const DisplayConfig& displayConfig, float time) const
{
    if (mZoneMarkerStrength <= 0.0f)
        return;

    float x, y, dirX, dirY;
    const bool inView = GetZoneMarkerLayout(displayConfig, x, y, dirX, dirY);
    const float s = FontRenderer::GetInstance().GetFontHeight() * sZoneMarkerSize;
    const float a = mZoneMarkerStrength;
    const float pulse = 0.5f + 0.5f * sinf(time * 5.0f);

    if (inView)
    {
        // A diamond over the middle of the zone, with a glowing halo that pulses
        const float h = s * (1.0f + 0.35f * pulse);
        const float halo[] = {x, y + h, x - h, y, x, y - h, x + h, y};
        DrawShape(shader, GL_TRIANGLE_FAN, halo, 4, sZoneR, sZoneG, sZoneB, 0.12f * a);
        const float diamond[] = {x, y + s, x - s * 0.7f, y, x, y - s, x + s * 0.7f, y};
        DrawShape(shader, GL_TRIANGLE_FAN, diamond, 4, 0.0f, 0.04f, 0.08f, 0.55f * a);
        DrawShape(shader, GL_LINE_LOOP, diamond, 4, sZoneR, sZoneG, sZoneB, a);
        const float c = s * 0.3f;
        const float centre[] = {x, y + c, x - c * 0.7f, y, x, y - c, x + c * 0.7f, y};
        DrawShape(shader, GL_TRIANGLE_FAN, centre, 4, sZoneR, sZoneG, sZoneB, a);
    }
    else
    {
        // An arrow at the edge of the screen pointing the way to it, nudging outwards
        const float push = s * 0.25f * pulse;
        const float tipX = x + dirX * (s + push), tipY = y + dirY * (s + push);
        const float baseX = x - dirX * s * 0.4f + dirX * push, baseY = y - dirY * s * 0.4f + dirY * push;
        const float halfW = s * 0.8f;
        const float arrow[] = {tipX, tipY, baseX - dirY * halfW, baseY + dirX * halfW, baseX + dirY * halfW, baseY - dirX * halfW};
        DrawFilledCircle(shader, x, y, s * 1.6f, 0.0f, 0.04f, 0.08f, 0.45f * a);
        DrawShape(shader, GL_TRIANGLE_FAN, arrow, 3, sZoneR, sZoneG, sZoneB, 0.95f * a);
        DrawShape(shader, GL_LINE_LOOP, arrow, 3, 1.0f, 1.0f, 1.0f, 0.5f * a);
    }
}

//======================================================================================================================
void FalconRadar::RenderOverlayUpdate(int renderLevel, DisplayConfig& displayConfig)
{
    if (!PicaSim::GetInstance().GetShowUI())
        return;
    // The height and the countdown to Capture show whether or not the radar does
    const bool radarShown = mVisible && mHaveState;
    if (!radarShown && !mHeightShown && !mEvadeShown)
        return;

    sRunwayGaugeShown = mShowZone || mCaptureZoneActive;
    sFlightGaugesShown = mHeightShown;

    // Animation runs on real time, so the sweep keeps turning smoothly whatever the game is doing
    const float time = (float) fmod(Timer::GetSeconds(), 1000.0);

    DisableDepthMask disableDepthMask;
    DisableDepthTest disableDepthTest;
    EnableBlend enableBlend;
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    const ControllerShader* shader = (ControllerShader*) ShaderManager::GetInstance().GetShader(SHADER_CONTROLLER);
    shader->Use();
    glBindBuffer(GL_ARRAY_BUFFER, 0); // Ensure no VBO bound before client-side arrays
    glEnableVertexAttribArray(shader->a_position);

    esPushMatrix();
    esLoadIdentity();
    esSetModelViewProjectionMatrix(shader->u_mvpMatrix);

    // Smooth, and as thick as the display's size calls for, the lines of the dials and rings
#if !defined(PICASIM_ANDROID) && !defined(PICASIM_IOS)
    const GLboolean lineSmoothWasOn = glIsEnabled(GL_LINE_SMOOTH);
    glEnable(GL_LINE_SMOOTH);
#endif
    glLineWidth(Maximum(1.0f, Platform::GetDisplayHeight() / 720.0f));

    if (radarShown)
        RenderRadarCluster(shader, displayConfig, time);
    RenderColumn(shader, displayConfig, time);
    RenderFlightGauges(shader, displayConfig, time);

    glLineWidth(1.0f);
#if !defined(PICASIM_ANDROID) && !defined(PICASIM_IOS)
    if (!lineSmoothWasOn)
        glDisable(GL_LINE_SMOOTH);
#endif
    esPopMatrix();
    glDisableVertexAttribArray(shader->a_position);
}

//======================================================================================================================
/// The radar and everything round it, and the mission's cards (see RenderOverlayUpdate)
void FalconRadar::RenderRadarCluster(const ControllerShader* shader, const DisplayConfig& displayConfig, float time) const
{
    float radius, cx, cy;
    GetRadarLayout(displayConfig, radius, cx, cy);

    // Falcon relative to the aeroplane, in the aeroplane's frame (forward = up the screen)
    const Vector3 delta = mFalconPos - mPreyPos;
    const float sinH = sinf(mPreyHeading);
    const float cosH = cosf(mPreyHeading);
    const float right = delta.x * cosH - delta.y * sinH;
    const float fwd = delta.x * sinH + delta.y * cosH;
    float px = right / mRange * radius;
    float py = fwd / mRange * radius;
    const float len = sqrtf(px * px + py * py);
    const bool pinned = len > radius * 0.95f;
    if (pinned)
    {
        px *= radius * 0.95f / len;
        py *= radius * 0.95f / len;
    }

    // Theme colour (cyan), turning to a pulsing red alert when the falcon is about to strike
    const float alert = mDistance < 20.0f ? 0.5f + 0.5f * sinf(time * 12.0f) : 0.0f;
    const float themeR = 0.15f + 0.85f * alert;
    const float themeG = 0.85f - 0.65f * alert;
    const float themeB = 1.0f - 0.8f * alert;

    // The binnacle the instruments sit in
    RenderBottomPanel(shader, displayConfig);

    // Screen: dark glass, a radial gradient from a faint glow in the middle out to the dark edge (built from
    // overlapping translucent discs)
    DrawFilledCircle(shader, cx, cy, radius, 0.0f, 0.03f, 0.06f, 0.6f);
    for (int k = 1 ; k <= 4 ; ++k)
        DrawFilledCircle(shader, cx, cy, radius * (1.0f - 0.2f * k), 0.0f, 0.25f, 0.35f, 0.07f);

    // Sweep: a rotating beam with a fading trail behind it, once every two seconds
    const float sweepPeriod = 2.0f;
    const float sweepAngle = PI * 0.5f - 2.0f * PI * fmodf(time, sweepPeriod) / sweepPeriod; // clockwise, from the top
    const int numTrailSteps = 18;
    const float trailLength = DegreesToRadians(70.0f);
    for (int i = 0 ; i != numTrailSteps ; ++i)
    {
        const float a0 = sweepAngle + trailLength * i / numTrailSteps;
        const float a1 = sweepAngle + trailLength * (i + 1) / numTrailSteps;
        DrawWedge(shader, cx, cy, radius, a0, a1, themeR, themeG, themeB, 0.28f * (1.0f - (float) i / numTrailSteps));
    }
    const float beam[] = {cx, cy, cx + radius * cosf(sweepAngle), cy + radius * sinf(sweepAngle)};
    DrawShape(shader, GL_LINES, beam, 2, themeR, themeG, themeB, 0.9f);

    // Range rings and compass ticks
    DrawRing(shader, cx, cy, radius / 3.0f, themeR, themeG, themeB, 0.22f);
    DrawRing(shader, cx, cy, radius * 2.0f / 3.0f, themeR, themeG, themeB, 0.22f);
    float ticks[12 * 4];
    for (int i = 0 ; i != 12 ; ++i)
    {
        const float a = 2.0f * PI * i / 12;
        const float inner = radius * (i % 3 == 0 ? 0.84f : 0.92f);
        ticks[i * 4 + 0] = cx + inner * cosf(a);
        ticks[i * 4 + 1] = cy + inner * sinf(a);
        ticks[i * 4 + 2] = cx + radius * cosf(a);
        ticks[i * 4 + 3] = cy + radius * sinf(a);
    }
    DrawShape(shader, GL_LINES, ticks, 24, themeR, themeG, themeB, 0.55f);

    // Glowing bezel: a bright rim with fainter halos just outside it
    DrawRing(shader, cx, cy, radius, themeR, themeG, themeB, 0.95f);
    DrawRing(shader, cx, cy, radius * 1.025f, themeR, themeG, themeB, 0.4f);
    DrawRing(shader, cx, cy, radius * 1.05f, themeR, themeG, themeB, 0.15f);

    // A world position on the radar, in the aeroplane's frame like the falcon, pulled in to the rim if beyond it
    auto toRadar = [&](const Vector3& p, float& x, float& y) -> bool
    {
        const Vector3 d = p - mPreyPos;
        x = (d.x * cosH - d.y * sinH) / mRange * radius;
        y = (d.x * sinH + d.y * cosH) / mRange * radius;
        const float l = sqrtf(x * x + y * y);
        const bool onScreen = l <= radius * 0.97f;
        if (!onScreen)
        {
            x *= radius * 0.97f / l;
            y *= radius * 0.97f / l;
        }
        x += cx;
        y += cy;
        return onScreen;
    };

    // The landing zone the rest of the time (see SetShowZone): so the pilot always knows where it is and can plan the
    // flight - faintly, not to compete with the falcon. In range, its outline with a faint fill; beyond it, a notch on
    // the rim pointing the way to it, brighter the nearer it is.
    if (!mCaptureZoneActive && mShowZone)
    {
        float zx, zy;
        if (toRadar(mZoneCentre, zx, zy))
        {
            float zone[8];
            const float corners[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
            for (int i = 0 ; i != 4 ; ++i)
                toRadar(mZoneCentre + Vector3(corners[i][0] * mZoneHalfX, corners[i][1] * mZoneHalfY, 0.0f), zone[i * 2], zone[i * 2 + 1]);
            DrawShape(shader, GL_TRIANGLE_FAN, zone, 4, sZoneR, sZoneG, sZoneB, 0.07f);
            DrawShape(shader, GL_LINE_LOOP, zone, 4, sZoneR, sZoneG, sZoneB, 0.5f);
        }
        else
        {
            const Vector3 d = mZoneCentre - mPreyPos;
            const float distance = sqrtf(d.x * d.x + d.y * d.y);
            const float nearness = ClampToRange(1.0f - (distance - mRange) / 600.0f, 0.0f, 1.0f);
            const float alpha = 0.6f + 0.4f * nearness;
            const float dirX = (zx - cx) / (radius * 0.97f), dirY = (zy - cy) / (radius * 0.97f);
            // A wedge sitting across the rim, its point outwards, outlined dark to stand out against the sky
            const float tipX = cx + dirX * radius * 1.14f, tipY = cy + dirY * radius * 1.14f;
            const float baseX = cx + dirX * radius * 0.84f, baseY = cy + dirY * radius * 0.84f;
            const float halfW = radius * 0.14f;
            const float notch[] = {tipX, tipY, baseX - dirY * halfW, baseY + dirX * halfW, baseX + dirY * halfW, baseY - dirX * halfW};
            DrawShape(shader, GL_TRIANGLE_FAN, notch, 3, sZoneR, sZoneG, sZoneB, alpha);
            DrawShape(shader, GL_LINE_LOOP, notch, 3, 0.05f, 0.15f, 0.1f, alpha);
        }
    }

    // ROCROW Capture phase landing guide (see SetCaptureGuide). It doesn't exist at all outside the Capture phase.
    if (mCaptureZoneActive)
    {
        const bool inside = mCaptureZoneOverRunway;
        const float gr = inside ? 0.25f : 1.0f, gg = inside ? 0.95f : 0.25f, gb = inside ? 0.45f : 0.2f;

        // The landing zone: its outline (with a faint fill) when it's in range, otherwise an arrow on the rim
        // pointing the way to it
        float zx, zy;
        if (toRadar(mZoneCentre, zx, zy))
        {
            float zone[8];
            const float corners[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
            for (int i = 0 ; i != 4 ; ++i)
                toRadar(mZoneCentre + Vector3(corners[i][0] * mZoneHalfX, corners[i][1] * mZoneHalfY, 0.0f), zone[i * 2], zone[i * 2 + 1]);
            DrawShape(shader, GL_TRIANGLE_FAN, zone, 4, 0.3f, 0.95f, 0.5f, 0.12f);
            DrawShape(shader, GL_LINE_LOOP, zone, 4, 0.3f, 0.95f, 0.5f, 0.9f);
        }
        else
        {
            const float dirX = (zx - cx) / (radius * 0.97f), dirY = (zy - cy) / (radius * 0.97f);
            const float tipX = cx + dirX * radius * 1.0f, tipY = cy + dirY * radius * 1.0f;
            const float baseX = cx + dirX * radius * 0.78f, baseY = cy + dirY * radius * 0.78f;
            const float halfW = radius * 0.1f;
            const float arrow[] = {tipX, tipY, baseX - dirY * halfW, baseY + dirX * halfW, baseX + dirY * halfW, baseY - dirX * halfW};
            DrawShape(shader, GL_TRIANGLE_FAN, arrow, 3, 0.3f, 0.95f, 0.5f, 0.95f);
        }

        // Where the pair would come down if caught now: a cross, green inside the zone, red outside
        float lx, ly;
        toRadar(mPredictedLanding, lx, ly);
        const float ls = radius * 0.08f;
        const float landing[] = {lx - ls, ly - ls, lx + ls, ly + ls, lx - ls, ly + ls, lx + ls, ly - ls};
        DrawShape(shader, GL_LINES, landing, 4, gr, gg, gb, 1.0f);
        DrawRing(shader, lx, ly, ls * 1.3f, gr, gg, gb, 0.8f);
    }

    // The aeroplane: a chevron at the centre pointing up, with a soft glow
    const float s = radius * 0.09f;
    DrawFilledCircle(shader, cx, cy, s * 1.8f, themeR, themeG, themeB, 0.15f);
    const float plane[] = {cx, cy + 1.6f * s, cx - s, cy - s, cx, cy - 0.4f * s, cx + s, cy - s};
    DrawShape(shader, GL_TRIANGLE_FAN, plane, 4, 0.75f, 1.0f, 1.0f, 1.0f);

    // The falcon: colour says whether it is above (red) or below (yellow) us, or level (orange)
    float r = 1.0f, g = 0.6f, b = 0.1f;
    if (delta.z > 8.0f)
    {
        g = 0.1f; b = 0.1f;
    }
    else if (delta.z < -8.0f)
    {
        g = 1.0f; b = 0.1f;
    }
    const float fs = radius * 0.07f;
    const float fx = cx + px;
    const float fy = cy + py;

    // It flares as the sweep passes over it, then fades until the next pass - like a real radar return
    const float blipAngle = atan2f(py, px);
    float sinceSwept = fmodf(blipAngle - sweepAngle, 2.0f * PI); // the sweep turns clockwise, i.e. -ve angles
    if (sinceSwept < 0.0f)
        sinceSwept += 2.0f * PI;
    const float flare = 1.0f - sinceSwept / (2.0f * PI);
    DrawFilledCircle(shader, fx, fy, fs * (2.2f + 1.2f * flare), r, g, b, 0.12f + 0.25f * flare);
    DrawFilledCircle(shader, fx, fy, fs * 1.4f, r, g, b, 0.35f + 0.3f * flare);
    if (pinned)
        DrawRing(shader, fx, fy, fs, r, g, b, 1.0f);
    else
        DrawFilledCircle(shader, fx, fy, fs, r, g, b, 1.0f);

    // Close in: alarm pings ripple out from the falcon
    if (mDistance < 50.0f)
    {
        const float pingPeriod = mDistance < 20.0f ? 0.6f : 1.2f;
        for (int i = 0 ; i != 2 ; ++i)
        {
            const float phase = fmodf(time / pingPeriod + 0.5f * i, 1.0f);
            DrawRing(shader, fx, fy, fs * (1.2f + 4.0f * phase), r, g, b, 0.8f * (1.0f - phase));
        }
    }

    // A tick shows where it is heading
    const float dh = mFalconHeading - mPreyHeading;
    const float tick[] = {fx, fy, fx + sinf(dh) * 3.0f * fs, fy + cosf(dh) * 3.0f * fs};
    DrawShape(shader, GL_LINES, tick, 2, r, g, b, 1.0f);

    RenderFalconCard(shader, displayConfig, alert);
    RenderZoneMarker(shader, displayConfig, time);
    RenderWindGauge(shader, displayConfig, time);
    RenderRunwayGauge(shader, displayConfig, time);
    RenderHitFlash(shader, displayConfig);
    RenderCombatLine(shader, displayConfig, time);
}

//======================================================================================================================
/// The wind gauge beside the radar, in the same dark glass: a dial with the points of the compass marked (relative to
/// the screen, like the windsock it replaces), an arrow pointing the way the wind blows, coloured by its strength,
/// with chevrons streaming along it - the faster, the stronger the wind - and its speed on a card underneath (the
/// text is drawn in GxRender)
void FalconRadar::RenderWindGauge(const ControllerShader* shader, const DisplayConfig& displayConfig, float time) const
{
    if (!mWindVisible)
        return;
    float x, y, r, cardX, cardY, cardW, cardH;
    GetSideGaugeLayout(displayConfig, 1.0f, x, y, r, cardX, cardY, cardW, cardH);
    float wr, wg, wb;
    GetWindColour(mWindSpeed, wr, wg, wb);

    DrawGaugeDial(shader, x, y, r, wr, wg, wb);

    const float strength = ClampToRange(mWindSpeed / 8.0f, 0.0f, 1.0f);
    if (mWindSpeed < 0.2f)
    {
        // Calm: just a small dot in the middle
        DrawFilledCircle(shader, x, y, r * 0.08f, wr, wg, wb, 0.9f);
        return;
    }

    // The arrow along the wind's direction (dx, dy up the screen), with a soft glow
    const float dx = sinf(mWindAngle), dy = cosf(mWindAngle);
    const float px = dy, py = -dx; // across it
    const float tail = r * 0.62f, head = r * 0.7f;
    const float headLength = r * 0.32f, headWidth = r * 0.24f;
    const float shaftWidth = r * (0.05f + 0.04f * strength);
    const float baseX = x + dx * (head - headLength), baseY = y + dy * (head - headLength);
    for (int glow = 0 ; glow != 2 ; ++glow)
    {
        const float grow = glow == 0 ? 2.2f : 1.0f;
        const float alpha = glow == 0 ? 0.18f : 1.0f;
        const float shaft[] = {
            x - dx * tail + px * shaftWidth * grow, y - dy * tail + py * shaftWidth * grow,
            baseX + px * shaftWidth * grow, baseY + py * shaftWidth * grow,
            baseX - px * shaftWidth * grow, baseY - py * shaftWidth * grow,
            x - dx * tail - px * shaftWidth * grow, y - dy * tail - py * shaftWidth * grow};
        DrawShape(shader, GL_TRIANGLE_FAN, shaft, 4, wr, wg, wb, alpha);
        const float tip[] = {
            x + dx * head * (glow == 0 ? 1.06f : 1.0f), y + dy * head * (glow == 0 ? 1.06f : 1.0f),
            baseX + px * headWidth * grow * 0.75f, baseY + py * headWidth * grow * 0.75f,
            baseX - px * headWidth * grow * 0.75f, baseY - py * headWidth * grow * 0.75f};
        DrawShape(shader, GL_TRIANGLES, tip, 3, wr, wg, wb, alpha);
    }

    // Chevrons streaming along the arrow, faster in a stronger wind, fading in at the tail and out at the head
    const float rate = 0.35f + 1.4f * strength;
    for (int i = 0 ; i != 3 ; ++i)
    {
        const float t = fmodf(time * rate + i / 3.0f, 1.0f);
        const float along = -tail + (tail + head - headLength) * t;
        const float fade = sinf(PI * t);
        const float cx = x + dx * along, cy = y + dy * along;
        const float w = r * 0.2f, back = r * 0.13f;
        const float chevron[] = {cx - dx * back + px * w, cy - dy * back + py * w, cx, cy,
            cx - dx * back - px * w, cy - dy * back - py * w};
        DrawShape(shader, GL_LINE_STRIP, chevron, 3, 1.0f, 1.0f, 1.0f, 0.75f * fade);
    }
}

//======================================================================================================================
/// Where a point in the world is seen on the screen through the main camera (overlay coordinates, up from the
/// bottom), or false if it is behind the camera. Optionally also how far in front of the camera it is (metres) and how
/// many pixels a metre across is at that distance.
static bool ProjectToScreen(const DisplayConfig& displayConfig, const Vector3& pos, float& x, float& y,
    float* depth = nullptr, float* pixelsPerMetre = nullptr)
{
    Viewport& viewport = PicaSim::GetInstance().GetMainViewport();
    const Camera* camera = viewport.GetCamera();
    const Transform& cameraTM = camera->GetTransform();
    const float aspectRatio = Maximum(viewport.GetAspectRatio(), 0.01f);
    float tanHalfHor, tanHalfVer;
    if (aspectRatio < 1.0f)
    {
        tanHalfHor = tanf(0.5f * camera->GetHorizontalFOV());
        tanHalfVer = tanHalfHor / aspectRatio;
    }
    else
    {
        tanHalfVer = tanf(0.5f * camera->GetVerticalFOV());
        tanHalfHor = tanHalfVer * aspectRatio;
    }
    const Vector3 delta = pos - cameraTM.GetTrans();
    const float ahead = delta.Dot(cameraTM.RowX());
    if (ahead < 0.1f)
        return false;
    const float halfWidth = 0.5f * displayConfig.mWidth * viewport.GetWidth();
    const float halfHeight = 0.5f * displayConfig.mHeight * viewport.GetHeight();
    x = displayConfig.mLeft + halfWidth - delta.Dot(cameraTM.RowY()) / ahead / tanHalfHor * halfWidth;
    y = displayConfig.mBottom + halfHeight + delta.Dot(cameraTM.RowZ()) / ahead / tanHalfVer * halfHeight;
    if (depth)
        *depth = ahead;
    if (pixelsPerMetre)
        *pixelsPerMetre = halfHeight / (ahead * tanHalfVer);
    return true;
}

//======================================================================================================================
/// Capture's wide shot: a combat line from the falcon to the aeroplane, like the line a fighter's sights draw from it to
/// its target, drawn in the 3D of the scene so that it gives the sense of how far apart they are. The line is a ribbon
/// laid in the world between them, seen in perspective: the part of it nearer the camera is wider, brighter and has bigger
/// marks than the part further away. Chevrons stream along it, evenly spaced in the world so that they bunch up into the
/// distance, faster the faster the falcon closes in (slowly backwards while it falls behind), a pulse of light runs down
/// it, and fine ticks mark every ten metres like a ruler. Dotted drop lines fall from the two of them to the ground and
/// a faint line between the points under them, which says how high they are and how they stand to each other. The line
/// goes from green and thin when the falcon is far to amber and red and thick as it closes in; a small marker where it
/// leaves the falcon says whether that is above (red), below (yellow) or level with the aeroplane (orange), as on the
/// radar, and it ends in a faceted lock-on arrowhead.
void FalconRadar::RenderCombatLine(const ControllerShader* shader, const DisplayConfig& displayConfig, float time) const
{
    if (mCombatLine <= 0.0f)
        return;
    const Vector3 delta = mPreyPos - mFalconPos;
    const float worldLength = delta.GetLength();
    if (worldLength < 0.5f)
        return;

    // A point of the line, seen on the screen: where, how far from the camera, and how many pixels a metre is there
    struct Point {float x, y, depth, scale; bool ok;};
    auto pointAt = [&](float t) -> Point
    {
        Point p;
        p.ok = ProjectToScreen(displayConfig, mFalconPos + delta * t, p.x, p.y, &p.depth, &p.scale);
        return p;
    };
    const Point start = pointAt(0.0f), end = pointAt(1.0f);
    if (!start.ok || !end.ok)
        return;

    const float fontHeight = (float) FontRenderer::GetInstance().GetFontHeight();
    float dx = end.x - start.x, dy = end.y - start.y;
    const float length = sqrtf(dx * dx + dy * dy);
    if (length < 2.0f * fontHeight)
        return; // so near each other on the screen that there is no line to draw
    const float a = mCombatLine;

    // Depth: what is nearer than the middle of the line is drawn bigger and brighter, what is further, smaller and
    // fainter - a little more than the true perspective, to make it plain
    const float meanDepth = 0.5f * (start.depth + end.depth);
    auto depthFactor = [&](float depth) {return ClampToRange(powf(meanDepth / Maximum(depth, 0.1f), 1.6f), 0.4f, 2.4f);};

    // How close they are, 0 at 60 m and beyond to 1 at 8 m and less, and the colour that goes with it
    const float close = ClampToRange((60.0f - mDistance) / 52.0f, 0.0f, 1.0f);
    float r, g, b;
    if (close < 0.5f)
    {
        const float u = close * 2.0f;
        r = Interpolate(0.3f, 1.0f, u); g = Interpolate(1.0f, 0.72f, u); b = Interpolate(0.6f, 0.15f, u);
    }
    else
    {
        const float u = (close - 0.5f) * 2.0f;
        r = 1.0f; g = Interpolate(0.72f, 0.2f, u); b = Interpolate(0.15f, 0.12f, u);
    }
    const float lr = Interpolate(r, 1.0f, 0.5f), lg = Interpolate(g, 1.0f, 0.5f), lb = Interpolate(b, 1.0f, 0.5f); // lighter

    // Short of each end (as a fraction of the way along it), so that the line doesn't cover them
    const float gapScale = Minimum(1.0f, length / (5.0f * fontHeight));
    const float t0 = 0.6f * fontHeight * gapScale / length, t1 = 1.0f - 1.0f * fontHeight * gapScale / length;

    //------------------------------------------------------------------------------------------------------------------
    // Drop lines to the ground, and the line along the ground between the points under them: faint dotted lines that
    // say how high the two are and how they lie
    {
        const Terrain& terrain = Environment::GetInstance().GetTerrain();
        const Vector3 ends[2] = {mFalconPos, mPreyPos};
        Vector3 under[2];
        Point underPoint[2], endPoint[2] = {start, end};
        bool haveUnder = true;
        for (int i = 0 ; i != 2 ; ++i)
        {
            under[i] = Vector3(ends[i].x, ends[i].y, terrain.GetTerrainHeight(ends[i].x, ends[i].y, true));
            underPoint[i].ok = ProjectToScreen(displayConfig, under[i], underPoint[i].x, underPoint[i].y, &underPoint[i].depth, &underPoint[i].scale);
            haveUnder = haveUnder && underPoint[i].ok;
        }
        // Kept clear of the row of instruments along the bottom of the display
        float panelLeft, panelRight, panelTop;
        GetBottomPanelLayout(displayConfig, panelLeft, panelRight, panelTop);
        const float lowestY = panelTop + 0.5f * fontHeight;
        const bool groundLineClear = haveUnder && underPoint[0].y >= lowestY && underPoint[1].y >= lowestY;
        const int numDashes = 9;
        for (int i = 0 ; i != 2 && haveUnder ; ++i)
        {
            if (ends[i].z - under[i].z < 3.0f)
                continue;
            bool reachesGround = true;
            if (underPoint[i].y < lowestY)
            {
                // It runs on behind the instruments: stop it just above them
                if (endPoint[i].y <= lowestY)
                    continue;
                const float u = (endPoint[i].y - lowestY) / (endPoint[i].y - underPoint[i].y);
                underPoint[i].x = Interpolate(endPoint[i].x, underPoint[i].x, u);
                underPoint[i].y = lowestY;
                reachesGround = false;
            }
            float dashes[numDashes * 4];
            for (int k = 0 ; k != numDashes ; ++k)
            {
                const float u0 = (k + 0.15f) / numDashes, u1 = (k + 0.65f) / numDashes;
                dashes[k * 4] = Interpolate(endPoint[i].x, underPoint[i].x, u0);
                dashes[k * 4 + 1] = Interpolate(endPoint[i].y, underPoint[i].y, u0);
                dashes[k * 4 + 2] = Interpolate(endPoint[i].x, underPoint[i].x, u1);
                dashes[k * 4 + 3] = Interpolate(endPoint[i].y, underPoint[i].y, u1);
            }
            DrawShape(shader, GL_LINES, dashes, numDashes * 2, r, g, b, 0.3f * a);
            // A small cross where it meets the ground
            if (!reachesGround)
                continue;
            const float c = 0.25f * fontHeight;
            const float cross[] = {underPoint[i].x - c, underPoint[i].y, underPoint[i].x + c, underPoint[i].y,
                underPoint[i].x, underPoint[i].y - 0.5f * c, underPoint[i].x, underPoint[i].y + 0.5f * c};
            DrawShape(shader, GL_LINES, cross, 4, r, g, b, 0.35f * a);
        }
        if (groundLineClear)
        {
            float dashes[numDashes * 4];
            for (int k = 0 ; k != numDashes ; ++k)
            {
                const float u0 = (k + 0.2f) / numDashes, u1 = (k + 0.6f) / numDashes;
                dashes[k * 4] = Interpolate(underPoint[0].x, underPoint[1].x, u0);
                dashes[k * 4 + 1] = Interpolate(underPoint[0].y, underPoint[1].y, u0);
                dashes[k * 4 + 2] = Interpolate(underPoint[0].x, underPoint[1].x, u1);
                dashes[k * 4 + 3] = Interpolate(underPoint[0].y, underPoint[1].y, u1);
            }
            DrawShape(shader, GL_LINES, dashes, numDashes * 2, r, g, b, 0.18f * a);
        }
    }

    //------------------------------------------------------------------------------------------------------------------
    // The ribbon, in segments along it, each with the width and the brightness of its depth. A pulse of light runs
    // down it from the falcon (backwards if the falcon is falling behind), quicker the quicker it closes in.
    const float baseHalfWidth = fontHeight * (0.05f + 0.1f * close);
    const float strength = a * (0.3f + 0.3f * close);
    float pulseRate = 0.8f; // runs of the line a second (negative: backwards)
    if (mClosingRate > 0.5f)
        pulseRate = ClampToRange(0.8f + 0.05f * mClosingRate, 0.8f, 2.0f);
    else if (mClosingRate < -0.5f)
        pulseRate = -0.5f;
    const float pulsePhase = time * pulseRate;
    const float pulsePosition = pulsePhase - floorf(pulsePhase);
    const int numSegments = 24;
    Point previous = pointAt(t0);
    for (int i = 1 ; i <= numSegments ; ++i)
    {
        const float t = t0 + (t1 - t0) * i / numSegments;
        const Point next = pointAt(t);
        if (previous.ok && next.ok)
        {
            float sx = next.x - previous.x, sy = next.y - previous.y;
            const float sLength = sqrtf(sx * sx + sy * sy);
            if (sLength > 1e-3f)
            {
                sx /= sLength;
                sy /= sLength;
                const float px = -sy, py = sx;
                const float tMid = t - 0.5f * (t1 - t0) / numSegments;
                const float pulseDistance = (tMid - pulsePosition) / 0.06f;
                const float pulse = expf(-pulseDistance * pulseDistance);
                const float w0 = baseHalfWidth * depthFactor(previous.depth) * (1.0f + 0.6f * pulse);
                const float w1 = baseHalfWidth * depthFactor(next.depth) * (1.0f + 0.6f * pulse);
                const float alpha = Minimum(1.0f, strength * (0.35f + 0.65f * (float) i / numSegments) *
                    Interpolate(1.0f, depthFactor(next.depth), 0.7f) + 0.5f * a * pulse);
                const float glow[] = {previous.x + px * w0 * 2.6f, previous.y + py * w0 * 2.6f, next.x + px * w1 * 2.6f, next.y + py * w1 * 2.6f,
                    previous.x - px * w0 * 2.6f, previous.y - py * w0 * 2.6f, next.x - px * w1 * 2.6f, next.y - py * w1 * 2.6f};
                DrawShape(shader, GL_TRIANGLE_STRIP, glow, 4, r, g, b, 0.22f * alpha);
                const float band[] = {previous.x + px * w0, previous.y + py * w0, next.x + px * w1, next.y + py * w1,
                    previous.x - px * w0, previous.y - py * w0, next.x - px * w1, next.y - py * w1};
                DrawShape(shader, GL_TRIANGLE_STRIP, band, 4, r, g, b, alpha);
                const float core[] = {previous.x + px * w0 * 0.35f, previous.y + py * w0 * 0.35f, next.x + px * w1 * 0.35f, next.y + py * w1 * 0.35f,
                    previous.x - px * w0 * 0.35f, previous.y - py * w0 * 0.35f, next.x - px * w1 * 0.35f, next.y - py * w1 * 0.35f};
                DrawShape(shader, GL_TRIANGLE_STRIP, core, 4, lr, lg, lb, Minimum(1.0f, 0.8f * alpha));
            }
        }
        previous = next;
    }

    //------------------------------------------------------------------------------------------------------------------
    // The direction of the line on the screen near a fraction t of the way along it
    auto directionAt = [&](float t, float& ux, float& uy) -> bool
    {
        const Point before = pointAt(ClampToRange(t - 0.02f, 0.0f, 1.0f)), after = pointAt(ClampToRange(t + 0.02f, 0.0f, 1.0f));
        if (!before.ok || !after.ok)
            return false;
        ux = after.x - before.x;
        uy = after.y - before.y;
        const float l = sqrtf(ux * ux + uy * uy);
        if (l < 1e-3f)
            return false;
        ux /= l;
        uy /= l;
        return true;
    };

    // Fine ticks across the line every ten metres (five when they are near each other), like a ruler laid along it
    const float tickSpacing = worldLength > 45.0f ? 10.0f : 5.0f;
    for (float metres = tickSpacing ; metres < worldLength - 1.5f ; metres += tickSpacing)
    {
        const float t = metres / worldLength;
        if (t < t0 || t > t1)
            continue;
        const Point p = pointAt(t);
        float ux, uy;
        if (!p.ok || !directionAt(t, ux, uy))
            continue;
        const float size = ClampToRange(0.3f * fontHeight * depthFactor(p.depth), 0.12f * fontHeight, 0.7f * fontHeight);
        const float tick[] = {p.x - uy * size, p.y + ux * size, p.x + uy * size, p.y - ux * size};
        DrawShape(shader, GL_LINES, tick, 2, lr, lg, lb, 0.55f * a * ClampToRange(depthFactor(p.depth), 0.5f, 1.2f));
    }

    // Chevrons streaming along it, evenly spaced in the world - so they bunch up into the distance - and sized by their
    // depth
    float speed = 4.0f; // m/s along the line (negative: backwards)
    float chevronAlpha = 0.6f;
    if (mClosingRate > 0.5f)
    {
        speed = ClampToRange(6.0f + 1.2f * mClosingRate, 6.0f, 30.0f);
        chevronAlpha = 0.85f;
    }
    else if (mClosingRate < -0.5f)
    {
        speed = -5.0f;
        chevronAlpha = 0.45f;
    }
    const float spacing = ClampToRange(worldLength / 6.0f, 1.5f, 12.0f); // metres
    const float shift = time * speed / spacing - floorf(time * speed / spacing);
    for (int k = -1 ; k <= (int) (worldLength / spacing) + 1 ; ++k)
    {
        const float t = (k + shift) * spacing / worldLength;
        if (t < t0 || t > t1)
            continue;
        const Point p = pointAt(t);
        float ux, uy;
        if (!p.ok || !directionAt(t, ux, uy))
            continue;
        const float fade = sinf(PI * (t - t0) / (t1 - t0)); // in at the falcon's end, out at the target's
        const float size = ClampToRange(0.4f * fontHeight * depthFactor(p.depth), 0.15f * fontHeight, 0.9f * fontHeight);
        const float vx = -uy, vy = ux; // across
        const float chevron[] = {p.x - ux * size + vx * size * 0.8f, p.y - uy * size + vy * size * 0.8f,
            p.x + ux * size * 0.4f, p.y + uy * size * 0.4f,
            p.x - ux * size - vx * size * 0.8f, p.y - uy * size - vy * size * 0.8f};
        DrawShape(shader, GL_LINE_STRIP, chevron, 3, lr, lg, lb,
            a * chevronAlpha * fade * (0.55f + 0.45f * close) * ClampToRange(depthFactor(p.depth), 0.5f, 1.2f));
    }

    //------------------------------------------------------------------------------------------------------------------
    // The lock-on arrowhead at the aeroplane's end, in two facets - one lit, one in shade - so that it looks solid
    {
        float ux, uy;
        if (directionAt(t1, ux, uy))
        {
            const Point p = pointAt(t1);
            const float scale = ClampToRange(depthFactor(end.depth), 0.7f, 1.5f);
            const float headLength = 0.7f * fontHeight * scale, headWidth = 0.5f * fontHeight * scale;
            const float vx = -uy, vy = ux;
            const float tipX = p.x + ux * headLength, tipY = p.y + uy * headLength;
            const float leftX = p.x + vx * headWidth, leftY = p.y + vy * headWidth;
            const float rightX = p.x - vx * headWidth, rightY = p.y - vy * headWidth;
            const float notchX = p.x - ux * 0.2f * headLength, notchY = p.y - uy * 0.2f * headLength;
            const float lit[] = {tipX, tipY, leftX, leftY, notchX, notchY};
            const float shade[] = {tipX, tipY, rightX, rightY, notchX, notchY};
            DrawShape(shader, GL_TRIANGLES, lit, 3, lr, lg, lb, a * (0.45f + 0.25f * close));
            DrawShape(shader, GL_TRIANGLES, shade, 3, r * 0.6f, g * 0.6f, b * 0.6f, a * (0.45f + 0.25f * close));
            const float outline[] = {tipX, tipY, leftX, leftY, notchX, notchY, rightX, rightY};
            DrawShape(shader, GL_LINE_LOOP, outline, 4, r, g, b, a * (0.6f + 0.3f * close));
        }
    }

    // A small marker where the line leaves the falcon: red above the aeroplane, yellow below it, orange level, as on the radar
    {
        float ux, uy;
        if (directionAt(t0, ux, uy))
        {
            const float heightDifference = mFalconPos.z - mPreyPos.z;
            const float mr = 1.0f, mg = heightDifference > 8.0f ? 0.1f : heightDifference < -8.0f ? 1.0f : 0.6f, mb = 0.1f;
            const float m = 0.22f * fontHeight * ClampToRange(depthFactor(start.depth), 0.7f, 1.5f);
            const float markerX = start.x + ux * 0.3f * fontHeight * gapScale, markerY = start.y + uy * 0.3f * fontHeight * gapScale;
            const float diamond[] = {markerX, markerY + m, markerX - m * 0.7f, markerY, markerX, markerY - m, markerX + m * 0.7f, markerY};
            DrawShape(shader, GL_TRIANGLE_FAN, diamond, 4, mr, mg, mb, a * 0.9f);
        }
    }
}

//======================================================================================================================
/// After a blow from the falcon: the edges of the screen flash red, darkest at the very edge and fading inwards, the
/// whole fading out over the moment after the blow
void FalconRadar::RenderHitFlash(const ControllerShader* shader, const DisplayConfig& displayConfig) const
{
    if (mHitFlash <= 0.0f)
        return;
    const float strength = mHitFlash * mHitFlash;
    const float x0 = (float) displayConfig.mLeft, y0 = (float) displayConfig.mBottom;
    const float x1 = x0 + (float) displayConfig.mWidth, y1 = y0 + (float) displayConfig.mHeight;
    const float depth = 0.18f * (float) Minimum(displayConfig.mWidth, displayConfig.mHeight);
    const int bands = 10;
    for (int i = 0 ; i != bands ; ++i)
    {
        // Frames, one inside the next, each fainter: together a gradient from the edge inwards
        const float a = depth * i / bands, b = depth * (i + 1) / bands;
        const float alpha = 0.8f * strength * (1.0f - (float) i / bands) / bands * 2.0f;
        const float frame[] = {
            x0 + a, y0 + a, x0 + b, y0 + b, x1 - a, y0 + a, x1 - b, y0 + b,
            x1 - a, y1 - a, x1 - b, y1 - b, x0 + a, y1 - a, x0 + b, y1 - b,
            x0 + a, y0 + a, x0 + b, y0 + b};
        DrawShape(shader, GL_TRIANGLE_STRIP, frame, 10, 1.0f, 0.1f, 0.05f, alpha);
    }
}

//======================================================================================================================
void FalconRadar::GxRender(int renderLevel, DisplayConfig& displayConfig)
{
    if (!PicaSim::GetInstance().GetShowUI())
        return;
    const bool radarShown = mVisible && mHaveState;
    if (!radarShown && !mHeightShown && !mEvadeShown)
        return;

    sRunwayGaugeShown = mShowZone || mCaptureZoneActive;
    sFlightGaugesShown = mHeightShown;

    FontRenderer& font = FontRenderer::GetInstance();
    const uint32 origColour = font.GetColourABGR();
    const float fontHeight = (float) font.GetFontHeight();
    const Language language = PicaSim::GetInstance().GetSettings().mOptions.mLanguage;
    char txt[64];

    // The left column (drawn in RenderColumn): a row each, its name in brass at the left and its number at the right,
    // up against its slanted edge
    ColumnLayout column;
    if (GetColumnLayout(displayConfig, column))
    {
        const float labelLeft = column.left + 0.7f * fontHeight;
        // A row: the name, then the number up against the right-hand end (leaving room for what is drawn there)
        auto row = [&](float y, const char* name, const char* value, float r, float g, float b, float reserve)
        {
            const float rowRight = column.EdgeX(y) - 0.9f * fontHeight;
            const std::string label = CardName(name);
            DrawHudText(displayConfig, label.c_str(), labelLeft, rowRight - labelLeft, y, FONT_ALIGN_LEFT, sValueScale,
                sBrassR, sBrassG, sBrassB, 1.0f);
            const float valueLeft = labelLeft + font.MeasureText(label.c_str(), sValueScale) + 0.5f * fontHeight;
            DrawHudTextFitted(displayConfig, value, valueLeft, rowRight - reserve - valueLeft, y, FONT_ALIGN_RIGHT,
                sValueScale, r, g, b, 1.0f);
        };

        if (column.phase)
        {
            static const PicaString sPhaseNames[4] =
                {PS_ROCROWPHASECLIMB, PS_ROCROWPHASEDIVE, PS_ROCROWPHASEEVADE, PS_ROCROWPHASECAPTURE};
            // (the segments under it say which step of how many)
            const float phaseRight = column.EdgeX(column.phaseY) - 0.9f * fontHeight;
            DrawHudTextFitted(displayConfig, TXT(sPhaseNames[ClampToRange(mMissionPhase, 0, 3)]), labelLeft, phaseRight - labelLeft,
                column.phaseY + 0.22f * fontHeight, FONT_ALIGN_CENTRE, sValueScale, 1.0f, 1.0f, 1.0f, 1.0f);
        }
        if (column.mission)
        {
            const int minutes = (int) (mMissionTime / 60.0f);
            const float seconds = mMissionTime - minutes * 60.0f;
            if (minutes > 0)
                snprintf(txt, sizeof(txt), "%d:%04.1f", minutes, seconds);
            else
                snprintf(txt, sizeof(txt), "%.1f s", seconds);
            row(column.timeY, TXT(PS_ROCROWTIME), txt, 1.0f, 1.0f, 1.0f, 0.0f);

            snprintf(txt, sizeof(txt), "%d", mScorePoints);
            row(column.pointsY, TXT(PS_ROCROWPOINTS), txt, sGoldR, sGoldG, sGoldB, 0.0f);
            // What has just been gained, in green just before the points
            if (mScoreRecentGain > 0)
            {
                const float valueWidth = font.MeasureText(txt, sValueScale);
                char gain[16];
                snprintf(gain, sizeof(gain), "+%d", mScoreRecentGain);
                const float rowRight = column.EdgeX(column.pointsY) - 0.9f * fontHeight;
                DrawHudText(displayConfig, gain, labelLeft, rowRight - labelLeft - valueWidth - 0.4f * fontHeight, column.pointsY,
                    FONT_ALIGN_RIGHT, 0.9f, 0.6f, 1.0f, 0.5f, 1.0f);
            }
        }
        if (column.evade)
        {
            // Rounded up, so each number shows for the whole second leading up to it - and changes just as the spoken
            // countdown says it (see ChallengeFreeFly::UpdateChallenge)
            const bool urgent = mEvadeSecondsLeft < 10.0f;
            snprintf(txt, sizeof(txt), "%d", (int) ceilf(mEvadeSecondsLeft));
            row(column.evadeY, TXT(PS_ROCROWCAPTUREIN), txt, 1.0f, urgent ? 0.3f : 0.7f, urgent ? 0.22f : 0.15f, 1.1f * fontHeight);
        }
    }

    // The flight gauges' numbers (the dials are drawn in RenderFlightGauges), on the row under them
    if (mHeightShown)
    {
        float x, y, r, cardX, cardY, cardW, cardH;
        GetFlightGaugeLayout(displayConfig, -1.0f, x, y, r, cardX, cardY, cardW, cardH);
        // The height columns': their name, and each one's number in its own colour under it
        const float margin = 0.3f * fontHeight;
        snprintf(txt, sizeof(txt), "%s %s", CardName(TXT(PS_ROCROWHEIGHT)).c_str(), mHeightUnit);
        DrawHudTextFitted(displayConfig, txt, cardX - 0.5f * cardW + margin, cardW - 2.0f * margin,
            cardY + 0.36f * cardH, FONT_ALIGN_CENTRE, sLabelScale, sBrassR, sBrassG, sBrassB, 1.0f);
        snprintf(txt, sizeof(txt), "%.0f", mHeight);
        DrawHudTextFitted(displayConfig, txt, cardX - 0.4f * cardW, 0.4f * cardW, cardY - 0.2f * cardH, FONT_ALIGN_CENTRE,
            sBigValueScale, 0.15f, 0.85f, 1.0f, 1.0f);
        if (mFalconHeightShown)
        {
            snprintf(txt, sizeof(txt), "%.0f", mFalconHeight);
            DrawHudTextFitted(displayConfig, txt, cardX, 0.4f * cardW, cardY - 0.2f * cardH, FONT_ALIGN_CENTRE,
                sBigValueScale, 1.0f, 0.6f, 0.1f, 1.0f);
        }

        GetFlightGaugeLayout(displayConfig, 1.0f, x, y, r, cardX, cardY, cardW, cardH);
        snprintf(txt, sizeof(txt), "%.0f %s", mAirspeed, mSpeedUnit);
        DrawCardText(displayConfig, cardX - 0.5f * cardW, cardW, cardY, cardH, TXT(PS_ROCROWSPEED), txt, 0.15f, 0.85f, 1.0f, sSmallValueScale);
    }

    if (radarShown)
    {
        // The falcon's distance, big, under the radar (the falcon is drawn in RenderFalconCard), in the distance's colour
        {
            float x, y, w, h;
            GetFalconCardLayout(displayConfig, x, y, w, h);
            float r, g, b;
            GetDistanceColour(mDistance, r, g, b);
            snprintf(txt, sizeof(txt), "%.0f m", mDistance);
            const float textLeft = x - 0.5f * w + 1.4f * fontHeight;
            DrawCardText(displayConfig, textLeft, x + 0.5f * w - textLeft, y, h, TXT(PS_ROCROWFALCON), txt, r, g, b, sBigValueScale);
        }

        // The wind's speed, under the wind gauge (drawn in RenderWindGauge)
        if (mWindVisible)
        {
            float x, y, r, cardX, cardY, cardW, cardH;
            GetSideGaugeLayout(displayConfig, 1.0f, x, y, r, cardX, cardY, cardW, cardH);
            float wr, wg, wb;
            GetWindColour(mWindSpeed, wr, wg, wb);
            snprintf(txt, sizeof(txt), "%.1f m/s", mWindSpeed);
            DrawCardText(displayConfig, cardX - 0.5f * cardW, cardW, cardY, cardH, TXT(PS_ROCROWWIND), txt, wr, wg, wb, sSmallValueScale);
        }

        // The runway's distance, under the runway gauge (drawn in RenderRunwayGauge) - "INSIDE" when over it - and in
        // Capture "INSIDE"/"OUTSIDE" across the landing lamp that takes the dial's place
        if (mShowZone || mCaptureZoneActive)
        {
            float x, y, r, cardX, cardY, cardW, cardH;
            GetSideGaugeLayout(displayConfig, -1.0f, x, y, r, cardX, cardY, cardW, cardH);
            float cr, cg, cb;
            GetRunwayColour(mZoneDistance, mMissionPhase, cr, cg, cb);
            if (mZoneDistance <= 0.0f)
                snprintf(txt, sizeof(txt), "%s", TXT(PS_ROCROWLANDINSIDE));
            else
                snprintf(txt, sizeof(txt), "%.0f m", mZoneDistance);
            DrawCardText(displayConfig, cardX - 0.5f * cardW, cardW, cardY, cardH, TXT(PS_ROCROWZONE), txt, cr, cg, cb, sBigValueScale);

            if (mCaptureZoneActive)
            {
                DrawHudTextFitted(displayConfig, mCaptureZoneOverRunway ? TXT(PS_ROCROWLANDINSIDE) : TXT(PS_ROCROWLANDOUTSIDE),
                    x - 0.85f * r, 1.7f * r, y, FONT_ALIGN_CENTRE, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);
            }
        }

        // The landing zone marker's label (the marker itself is drawn in RenderZoneMarker): how far away the zone is,
        // above the diamond over it - or, when it's out of view, just in from the arrow pointing the way
        if (mZoneMarkerStrength > 0.0f)
        {
            float x, y, dirX, dirY;
            const float s = fontHeight * sZoneMarkerSize;
            float labelY; // the middle of the text, up from the bottom
            if (GetZoneMarkerLayout(displayConfig, x, y, dirX, dirY))
            {
                labelY = y + s * 1.5f + 0.6f * fontHeight;
            }
            else
            {
                x -= dirX * s * 2.8f;
                labelY = y - dirY * s * 2.2f;
            }
            const float labelWidth = fontHeight * 9.0f;
            x = ClampToRange(x, displayConfig.mLeft + 0.5f * labelWidth, displayConfig.mLeft + displayConfig.mWidth - 0.5f * labelWidth);
            if (mZoneDistance <= 0.0f)
                snprintf(txt, sizeof(txt), "%s  %s", TXT(PS_ROCROWZONE), TXT(PS_ROCROWLANDINSIDE));
            else
                snprintf(txt, sizeof(txt), "%s  %.0f m", TXT(PS_ROCROWZONE), mZoneDistance);
            DrawHudTextFitted(displayConfig, txt, x - 0.5f * labelWidth, labelWidth, labelY, FONT_ALIGN_CENTRE, 1.0f,
                sZoneR, sZoneG, sZoneB, ClampToRange(mZoneMarkerStrength, 0.0f, 1.0f));
        }
    }

    font.SetColourABGR(origColour);
}
