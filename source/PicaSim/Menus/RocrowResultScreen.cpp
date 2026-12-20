#include "RocrowResultScreen.h"
#include "UIHelpers.h"
#include "Texture.h"
#include "RenderManager.h"
#include "Trace.h"
#include "../PicaSim.h"
#include "../PicaStrings.h"
#include "../RocrowRanking.h"
#include "../../Platform/S3ECompat.h"
#include "../../Platform/Input.h"
#include "../../Platform/VRMenuRenderer.h"

#include <SDL.h>
#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_opengl3.h"

#include <cfloat>
#include <cmath>
#include <memory>
#include <random>
#include <vector>

//======================================================================================================================
// Everything here is drawn with ImGui's draw lists - no images other than the falcon's portrait, nothing downloaded.
//======================================================================================================================

namespace
{

const float PI_F = 3.14159265f;

float Clamp01(float v) {return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);}
float EaseOutCubic(float t) {t = Clamp01(t); const float u = 1.0f - t; return 1.0f - u * u * u;}
float EaseOutBack(float t)
{
    t = Clamp01(t);
    const float c1 = 1.70158f, c3 = c1 + 1.0f;
    return 1.0f + c3 * powf(t - 1.0f, 3.0f) + c1 * powf(t - 1.0f, 2.0f);
}

ImU32 Col(int r, int g, int b, float alpha) {return IM_COL32(r, g, b, (int) (255.0f * Clamp01(alpha)));}

ImU32 Gold(float alpha) {return Col(240, 196, 92, alpha);}

ImVec2 TextSize(ImFont* font, float size, const char* text)
{
    return font->CalcTextSizeA(size, FLT_MAX, 0.0f, text);
}

/// Text with a soft drop shadow, optionally clipped
void ShadowText(ImDrawList* dl, ImFont* font, float size, ImVec2 pos, ImU32 col, const char* text, float alpha,
    const ImVec4* clip = nullptr)
{
    const float off = Maximum(1.0f, size * 0.05f);
    dl->AddText(font, size, ImVec2(pos.x + off, pos.y + off), Col(0, 0, 0, 0.6f * alpha), text, nullptr, 0.0f, clip);
    dl->AddText(font, size, pos, col, text, nullptr, 0.0f, clip);
}

/// Text with a coloured glow around it: the text repeated faintly in a ring of offsets
void GlowText(ImDrawList* dl, ImFont* font, float size, ImVec2 pos, ImU32 col, ImU32 glow, const char* text, float radius)
{
    const int n = 12;
    for (int ring = 2 ; ring >= 1 ; --ring)
    {
        const float r = radius * ring * 0.5f;
        for (int k = 0 ; k != n ; ++k)
        {
            const float a = 2.0f * PI_F * k / n;
            dl->AddText(font, size, ImVec2(pos.x + cosf(a) * r, pos.y + sinf(a) * r), glow, text);
        }
    }
    dl->AddText(font, size, pos, col, text);
}

/// A gold line fading out towards both ends
void FadedLine(ImDrawList* dl, float x0, float x1, float y, float thickness, float alpha)
{
    const float xm = 0.5f * (x0 + x1);
    dl->AddRectFilledMultiColor(ImVec2(x0, y), ImVec2(xm, y + thickness), Gold(0.0f), Gold(alpha), Gold(alpha), Gold(0.0f));
    dl->AddRectFilledMultiColor(ImVec2(xm, y), ImVec2(x1, y + thickness), Gold(alpha), Gold(0.0f), Gold(0.0f), Gold(alpha));
}

/// The point a fraction f (0..1) of the way round a rectangle's edge, clockwise from its top left
ImVec2 PerimeterPoint(ImVec2 a, ImVec2 b, float f)
{
    const float w = b.x - a.x, h = b.y - a.y;
    float d = (f - floorf(f)) * 2.0f * (w + h);
    if (d < w) return ImVec2(a.x + d, a.y);
    d -= w;
    if (d < h) return ImVec2(b.x, a.y + d);
    d -= h;
    if (d < w) return ImVec2(b.x - d, b.y);
    d -= w;
    return ImVec2(a.x, b.y - d);
}

/// A medal for the top three: a disc in gold, silver or bronze with a darker rim, a shine and the position on it
void DrawMedal(ImDrawList* dl, ImFont* font, float fontSize, ImVec2 c, float r, int position, float alpha)
{
    static const int colours[3][3] = {{240, 196, 70}, {202, 208, 218}, {208, 132, 66}};
    const int* m = colours[position];
    dl->AddCircleFilled(ImVec2(c.x + r * 0.08f, c.y + r * 0.12f), r, Col(0, 0, 0, 0.45f * alpha), 32);
    dl->AddCircleFilled(c, r, Col(m[0], m[1], m[2], alpha), 32);
    dl->AddCircle(c, r * 0.82f, Col(m[0] * 6 / 10, m[1] * 6 / 10, m[2] * 6 / 10, alpha), 32, Maximum(1.0f, r * 0.09f));
    dl->AddCircleFilled(ImVec2(c.x - r * 0.32f, c.y - r * 0.36f), r * 0.26f, Col(255, 255, 255, 0.45f * alpha), 16);
    char text[8];
    snprintf(text, sizeof(text), "%d", position + 1);
    const ImVec2 ts = TextSize(font, fontSize, text);
    dl->AddText(font, fontSize, ImVec2(c.x - ts.x * 0.5f, c.y - ts.y * 0.5f), Col(40, 30, 16, alpha), text);
}

//======================================================================================================================
/// Confetti (for a new record) and feathers (when the falcon won) - simple particles drawn as little shapes
struct Particle
{
    ImVec2 pos;
    ImVec2 vel;
    float angle;
    float spin;
    float size;
    float phase;
    ImU32 colour;
};

class Particles
{
public:
    Particles(bool feathers, float scale) : mFeathers(feathers), mScale(scale), mRng(SDL_GetTicks()), mSpawnAccumulator(0.0f) {}

    void Burst(ImVec2 from, float angle, float spread, int count)
    {
        for (int i = 0 ; i != count ; ++i)
        {
            const float a = angle + Uniform(-spread, spread);
            const float speed = Uniform(500.0f, 1100.0f) * mScale;
            Add(from, ImVec2(cosf(a) * speed, sinf(a) * speed));
        }
    }

    /// Keeps a gentle fall going from the top of the screen, rate per second
    void Rain(float dt, float rate, float width)
    {
        mSpawnAccumulator += dt * rate;
        while (mSpawnAccumulator >= 1.0f)
        {
            mSpawnAccumulator -= 1.0f;
            const ImVec2 pos(Uniform(0.0f, width), -30.0f * mScale);
            Add(pos, mFeathers ? ImVec2(0.0f, Uniform(35.0f, 70.0f) * mScale) : ImVec2(Uniform(-60.0f, 60.0f) * mScale,
                Uniform(80.0f, 200.0f) * mScale));
        }
    }

    void Update(float dt, float t, float height)
    {
        for (size_t i = 0 ; i < mParticles.size() ; )
        {
            Particle& p = mParticles[i];
            if (mFeathers)
            {
                // Drifting down, swinging from side to side as a feather does
                p.pos.x += (p.vel.x + sinf(t * 1.4f + p.phase) * 45.0f * mScale) * dt;
                p.pos.y += p.vel.y * dt;
                p.angle = 0.5f * sinf(t * 1.4f + p.phase + 0.8f);
            }
            else
            {
                // Thrown up and out, slowed by the air, then falling and fluttering
                const float drag = expf(-1.6f * dt);
                p.vel.x *= drag;
                p.vel.y = p.vel.y * drag + 420.0f * mScale * dt;
                if (p.vel.y > 260.0f * mScale)
                    p.vel.y = 260.0f * mScale;
                p.pos.x += (p.vel.x + sinf(t * 3.0f + p.phase) * 25.0f * mScale) * dt;
                p.pos.y += p.vel.y * dt;
                p.angle += p.spin * dt;
            }
            if (p.pos.y > height + 40.0f * mScale)
            {
                mParticles[i] = mParticles.back();
                mParticles.pop_back();
            }
            else
            {
                ++i;
            }
        }
    }

    void Draw(ImDrawList* dl, float t) const
    {
        for (const Particle& p : mParticles)
        {
            const float c = cosf(p.angle), s = sinf(p.angle);
            if (mFeathers)
            {
                // A feather: a long, pointed vane along a shaft
                const float len = p.size, wid = p.size * 0.16f;
                ImVec2 pts[12];
                const int n = 6;
                for (int k = 0 ; k != n ; ++k)
                {
                    const float u = (float) k / (n - 1);                  // base to tip
                    const float w = wid * sinf(PI_F * (0.12f + 0.8f * u)); // widest a little past the middle
                    const float along = (u - 0.5f) * len;
                    pts[k] = ImVec2(p.pos.x + along * s + w * c, p.pos.y + along * c - w * s);
                    pts[2 * n - 1 - k] = ImVec2(p.pos.x + along * s - w * c, p.pos.y + along * c + w * s);
                }
                dl->AddConvexPolyFilled(pts, 2 * n, p.colour);
                dl->AddLine(ImVec2(p.pos.x - 0.6f * len * s, p.pos.y - 0.6f * len * c),
                    ImVec2(p.pos.x + 0.5f * len * s, p.pos.y + 0.5f * len * c), IM_COL32(235, 235, 235, 150), 1.0f);
            }
            else
            {
                // A paper rectangle turning over: its width shrinks and grows as it flips
                const float hw = p.size * 0.5f * fabsf(cosf(t * 7.0f + p.phase)) + 0.5f;
                const float hh = p.size * 0.3f;
                const ImVec2 ax(c * hw, s * hw), ay(-s * hh, c * hh);
                dl->AddQuadFilled(ImVec2(p.pos.x - ax.x - ay.x, p.pos.y - ax.y - ay.y),
                    ImVec2(p.pos.x + ax.x - ay.x, p.pos.y + ax.y - ay.y),
                    ImVec2(p.pos.x + ax.x + ay.x, p.pos.y + ax.y + ay.y),
                    ImVec2(p.pos.x - ax.x + ay.x, p.pos.y - ax.y + ay.y), p.colour);
            }
        }
    }

private:
    float Uniform(float a, float b) {return std::uniform_real_distribution<float>(a, b)(mRng);}

    void Add(ImVec2 pos, ImVec2 vel)
    {
        Particle p;
        p.pos = pos;
        p.vel = vel;
        p.angle = Uniform(0.0f, 2.0f * PI_F);
        p.spin = Uniform(-6.0f, 6.0f);
        p.phase = Uniform(0.0f, 2.0f * PI_F);
        if (mFeathers)
        {
            p.size = Uniform(22.0f, 40.0f) * mScale;
            const int g = (int) Uniform(150.0f, 215.0f);
            p.colour = IM_COL32(g, g, g + 6, 190);
        }
        else
        {
            static const ImU32 colours[] = {IM_COL32(240, 196, 70, 255), IM_COL32(255, 236, 150, 255),
                IM_COL32(230, 70, 60, 255), IM_COL32(70, 160, 240, 255), IM_COL32(90, 210, 120, 255),
                IM_COL32(245, 245, 245, 255), IM_COL32(200, 110, 230, 255)};
            p.size = Uniform(9.0f, 16.0f) * mScale;
            p.colour = colours[(int) Uniform(0.0f, 6.999f)];
        }
        mParticles.push_back(p);
    }

    bool mFeathers;
    float mScale;
    std::minstd_rand mRng;
    float mSpawnAccumulator;
    std::vector<Particle> mParticles;
};

//======================================================================================================================
class RocrowResultScreen
{
public:
    RocrowResultScreen(const RocrowResult& result, const RocrowRanking& ranking, Language language);

    /// One frame: returns true once the player has dismissed it
    bool Update(float dt);

private:
    void Draw(float dt);
    void DrawRanking(ImDrawList* dl, ImVec2 a, ImVec2 b, float alpha);

    const RocrowResult& mResult;
    const RocrowRanking& mRanking;
    Language mLanguage;
    std::unique_ptr<Texture> mPortrait;
    std::unique_ptr<Particles> mParticles;
    float mTime;
    bool mDone;
};

//======================================================================================================================
RocrowResultScreen::RocrowResultScreen(const RocrowResult& result, const RocrowRanking& ranking, Language language)
    : mResult(result), mRanking(ranking), mLanguage(language), mTime(0.0f), mDone(false)
{
    UIHelpers::NotifyMenuTransition();
    mPortrait = std::make_unique<Texture>();
    mPortrait->LoadFromFile(result.mFalcon == Options::FALCON_GYRFALCON ? "Menus/FalconGyrfalcon.jpg" :
        "Menus/FalconPeregrine.jpg");
    mPortrait->SetMipMapping(false);
    mPortrait->Upload();

    // Confetti for a new record, feathers drifting down when the falcon won - nothing for a win that didn't get in
    if (result.mHighlight >= 0 || !result.mWin)
        mParticles = std::make_unique<Particles>(!result.mWin, UIHelpers::GetFontScale());
}

//======================================================================================================================
bool RocrowResultScreen::Update(float dt)
{
    mTime += dt;

    VRMenuRenderer::BeginMenuFrame();
    if (RenderManager::GetExists())
        RenderManager::GetInstance().RenderWithoutSwap();
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
    UIHelpers::ApplyFontScale();

    Draw(dt);

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    // (PicaSim always exists at the end of a mission; the defaults are just in case)
    static const Options defaults;
    const Options& options = PicaSim::IsCreated() ? PicaSim::GetInstance().GetSettings().mOptions : defaults;
    VRMenuRenderer::EndMenuFrame(options.mVRUIScale, options.mVROverlayDistance);

    // Enter or Escape close it too - but not straight away, so the Enter that confirmed the name doesn't
    Input& input = Input::GetInstance();
    if (mTime > 0.6f && ((input.GetKeyState(SDLK_RETURN) & KEY_STATE_PRESSED) ||
        (input.GetKeyState(SDLK_KP_ENTER) & KEY_STATE_PRESSED) || (input.GetKeyState(SDLK_ESCAPE) & KEY_STATE_PRESSED) ||
        (input.GetKeyState(SDLK_AC_BACK) & KEY_STATE_PRESSED)))
        mDone = true;
    if (CheckForQuitRequest())
        mDone = true;
    return mDone;
}

//======================================================================================================================
void RocrowResultScreen::Draw(float dt)
{
    const Language language = mLanguage;
    const float t = mTime;
    const float scale = UIHelpers::GetFontScale();
    ImGuiIO& io = ImGui::GetIO();
    const float sw = io.DisplaySize.x, sh = io.DisplaySize.y;
    ImFont* font = ImGui::GetFont();
    ImFont* display = UIHelpers::GetDisplayFont();
    const float fs = ImGui::GetFontSize();
    ImDrawList* bg = ImGui::GetBackgroundDrawList();
    ImDrawList* fg = ImGui::GetForegroundDrawList();

    // --- The game darkened behind, more so towards the edges
    const float fade = Clamp01(t / 0.35f);
    bg->AddRectFilled(ImVec2(0, 0), ImVec2(sw, sh), Col(4, 8, 16, 0.55f * fade));
    const float edge = 0.22f;
    const ImU32 dark = Col(0, 0, 0, 0.6f * fade), clear = Col(0, 0, 0, 0.0f);
    bg->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(sw, sh * edge), dark, dark, clear, clear);
    bg->AddRectFilledMultiColor(ImVec2(0, sh * (1 - edge)), ImVec2(sw, sh), clear, clear, dark, dark);
    bg->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(sw * edge, sh), dark, clear, clear, dark);
    bg->AddRectFilledMultiColor(ImVec2(sw * (1 - edge), 0), ImVec2(sw, sh), clear, dark, dark, clear);

    // --- Particles: feathers behind the panel, confetti in front of it
    if (mParticles)
    {
        if (mResult.mWin)
        {
            if (t - dt <= 0.25f && t > 0.25f)
            {
                // Two bursts from the bottom corners, thrown up and inwards
                mParticles->Burst(ImVec2(0.0f, sh), -PI_F * 0.30f, 0.22f, 90);
                mParticles->Burst(ImVec2(sw, sh), -PI_F * 0.70f, 0.22f, 90);
            }
            // A shower at first, then a light fall for as long as the screen is up
            mParticles->Rain(dt, t < 4.0f ? 45.0f : 4.0f, sw);
        }
        else
        {
            mParticles->Rain(dt, 1.6f, sw);
        }
        mParticles->Update(dt, t, sh);
        mParticles->Draw(mResult.mWin ? fg : bg, t);
    }

    // --- The panel, dropping in from above
    const float drop = EaseOutBack(t / 0.5f);
    const float alpha = Clamp01(t / 0.3f);
    const float pw = Minimum(sw * 0.88f, sh * 1.6f);
    const float ph = sh * 0.88f;
    const float px = (sw - pw) * 0.5f;
    const float py = (sh - ph) * 0.5f - (1.0f - drop) * 80.0f * scale;
    const ImVec2 pa(px, py), pb(px + pw, py + ph);
    const float rounding = 18.0f * scale;
    bg->AddRectFilled(ImVec2(pa.x + 8 * scale, pa.y + 12 * scale), ImVec2(pb.x + 8 * scale, pb.y + 12 * scale),
        Col(0, 0, 0, 0.35f * alpha), rounding);
    // Deep navy, lighter towards the top: a dark base with a lighter wash over it fading out downwards
    bg->AddRectFilled(pa, pb, Col(6, 9, 18, 0.94f * alpha), rounding);
    bg->AddRectFilled(pa, ImVec2(pb.x, pa.y + rounding), Col(26, 36, 62, 0.9f * alpha), rounding,
        ImDrawFlags_RoundCornersTop);
    bg->AddRectFilledMultiColor(ImVec2(pa.x, pa.y + rounding), ImVec2(pb.x, pb.y - rounding),
        Col(26, 36, 62, 0.9f * alpha), Col(26, 36, 62, 0.9f * alpha), Col(26, 36, 62, 0.0f), Col(26, 36, 62, 0.0f));
    // A faint light from the top of the panel
    bg->AddRectFilledMultiColor(ImVec2(pa.x + rounding, pa.y + 2), ImVec2(pb.x - rounding, pa.y + ph * 0.25f),
        Col(255, 255, 255, 0.06f * alpha), Col(255, 255, 255, 0.06f * alpha), Col(255, 255, 255, 0.0f),
        Col(255, 255, 255, 0.0f));
    // Gold border, and a shine running round it
    bg->AddRect(pa, pb, Gold(0.85f * alpha), rounding, 0, 2.0f * scale);
    bg->AddRect(ImVec2(pa.x + 5 * scale, pa.y + 5 * scale), ImVec2(pb.x - 5 * scale, pb.y - 5 * scale),
        Gold(0.25f * alpha), rounding * 0.8f, 0, 1.0f);
    for (int k = 0 ; k != 2 ; ++k)
    {
        const float head = t * 0.12f + k * 0.5f;
        const int steps = 60;
        for (int j = 0 ; j != steps ; ++j)
        {
            const float f = head - j * 0.0009f;
            const float a = (1.0f - (float) j / steps);
            const ImVec2 p = PerimeterPoint(ImVec2(pa.x + rounding * 0.3f, pa.y + rounding * 0.3f),
                ImVec2(pb.x - rounding * 0.3f, pb.y - rounding * 0.3f), f);
            bg->AddCircleFilled(p, (3.0f - 1.5f * j / steps) * scale, Col(255, 240, 190, 0.85f * a * a * alpha), 12);
        }
    }

    // --- Header: the falcon's portrait, the result and the time
    const float pad = 26.0f * scale;
    const float portrait = Minimum(ph * 0.2f, 140.0f * scale);
    const ImVec2 ia(pa.x + pad, pa.y + pad), ib(ia.x + portrait, ia.y + portrait);
    bg->AddRectFilled(ImVec2(ia.x - 4 * scale, ia.y - 4 * scale), ImVec2(ib.x + 4 * scale, ib.y + 4 * scale), Gold(alpha),
        6.0f * scale);
    bg->AddImage((ImTextureID)(intptr_t)mPortrait->GetTextureID(), ia, ib, ImVec2(0, 0), ImVec2(1, 1),
        Col(255, 255, 255, alpha));

    const float titleSize = fs * 2.3f;
    const ImVec2 titlePos(ib.x + pad, ia.y - fs * 0.15f);
    if (mResult.mWin)
    {
        const float glow = 0.25f + 0.15f * sinf(t * 3.0f);
        GlowText(bg, display, titleSize, titlePos, Col(255, 214, 110, alpha), Col(255, 190, 60, glow * 0.35f * alpha),
            mResult.mTitle.c_str(), 5.0f * scale);
    }
    else
    {
        ShadowText(bg, display, titleSize, titlePos, Col(238, 92, 80, alpha), mResult.mTitle.c_str(), alpha);
    }
    bg->AddText(font, fs, ImVec2(titlePos.x, titlePos.y + titleSize * 1.05f), Col(214, 220, 232, alpha),
        mResult.mText.c_str());

    // The time, big, on the right
    const std::string time = RocrowRanking::FormatTime(mResult.mTime);
    const float timeSize = fs * 2.6f;
    const ImVec2 timeExtent = TextSize(display, timeSize, time.c_str());
    const char* timeLabel = TXT(PS_ROCROWTIME);
    const ImVec2 labelExtent = TextSize(font, fs, timeLabel);
    const float right = pb.x - pad;
    bg->AddText(font, fs, ImVec2(right - labelExtent.x, ia.y), Col(170, 180, 200, alpha), timeLabel);
    ShadowText(bg, display, timeSize, ImVec2(right - timeExtent.x, ia.y + fs * 1.1f), Col(255, 255, 255, alpha),
        time.c_str(), alpha);

    // ... and the points under it, in gold
    char pointsTxt[64];
    snprintf(pointsTxt, sizeof(pointsTxt), "%s  %d", TXT(PS_ROCROWPOINTS), mResult.mPoints);
    const float pointsSize = fs * 1.3f;
    const ImVec2 pointsExtent = TextSize(display, pointsSize, pointsTxt);
    ShadowText(bg, display, pointsSize, ImVec2(right - pointsExtent.x, ia.y + fs * 1.1f + timeSize * 1.05f),
        Gold(alpha), pointsTxt, alpha);

    float y = ib.y + pad * 0.6f;

    // --- A new record: a pulsing banner
    if (mResult.mHighlight >= 0)
    {
        const float appear = EaseOutBack((t - 0.35f) / 0.45f);
        const float pulse = 1.0f + 0.05f * sinf(t * 6.0f);
        const float size = fs * 1.6f * appear * pulse;
        // Not until it is at least a pixel: ImGui rounds font sizes to whole pixels and asserts they're above 0, so a
        // frame landing just as it starts to grow (under half a pixel) used to abort the game
        if (size >= 1.0f)
        {
            const char* banner = TXT(PS_ROCROWNEWRECORDBANNER);
            const ImVec2 ext = TextSize(display, size, banner);
            const float cx = (pa.x + pb.x) * 0.5f;
            GlowText(bg, display, size, ImVec2(cx - ext.x * 0.5f, y + (fs * 1.6f - ext.y) * 0.5f),
                Col(255, 226, 130, alpha), Col(255, 170, 40, 0.18f * alpha), banner, 6.0f * scale);
        }
        y += fs * 1.9f;
    }

    FadedLine(bg, pa.x + pad, pb.x - pad, y, 2.0f * scale, 0.8f * alpha);
    y += pad * 0.5f;

    // --- The best times, down to just above the OK button
    const float buttonH = 46.0f * scale;
    DrawRanking(bg, ImVec2(pa.x + pad, y), ImVec2(pb.x - pad, pb.y - pad - buttonH - pad * 0.5f), alpha);

    // --- OK
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(sw, sh));
    ImGui::Begin("RocrowResult", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    if (t > 0.45f)
    {
        const float buttonW = 190.0f * scale;
        ImGui::SetCursorScreenPos(ImVec2((pa.x + pb.x - buttonW) * 0.5f, pb.y - pad - buttonH));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, buttonH * 0.5f);
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.86f, 0.66f, 0.24f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.0f, 0.80f, 0.36f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.70f, 0.50f, 0.14f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.12f, 0.08f, 0.02f, 1.0f));
        if (ImGui::Button(TXT(PS_OK), ImVec2(buttonW, buttonH)) && !UIHelpers::IsInputMuted())
            mDone = true;
        if (ImGui::IsItemHovered())
        {
            const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
            for (int r = 1 ; r <= 6 ; ++r)
                ImGui::GetWindowDrawList()->AddRect(ImVec2(a.x - r * 2.0f, a.y - r * 2.0f),
                    ImVec2(b.x + r * 2.0f, b.y + r * 2.0f), Gold(0.22f * (1.0f - r / 7.0f)), buttonH * 0.5f + r * 2.0f,
                    0, 2.0f);
        }
        ImGui::PopStyleColor(4);
        ImGui::PopStyleVar();
    }
    ImGui::End();
}

//======================================================================================================================
void RocrowResultScreen::DrawRanking(ImDrawList* dl, ImVec2 a, ImVec2 b, float alpha)
{
    const Language language = mLanguage;
    const float t = mTime;
    const float scale = UIHelpers::GetFontScale();
    ImFont* font = ImGui::GetFont();
    ImFont* display = UIHelpers::GetDisplayFont();
    const float fs = ImGui::GetFontSize();
    const float w = b.x - a.x;

    // Section title
    const float headSize = fs * 1.35f;
    ShadowText(dl, display, headSize, a, Gold(alpha), TXT(PS_ROCROWRANKING), alpha);
    float y = a.y + headSize * 1.2f;

    const std::vector<RocrowRanking::Entry>& entries = mRanking.GetEntries();
    if (entries.empty())
    {
        const char* text = TXT(PS_ROCROWNORANKING);
        const ImVec2 ext = TextSize(font, fs, text);
        dl->AddText(font, fs, ImVec2(a.x + (w - ext.x) * 0.5f, (y + b.y - ext.y) * 0.5f), Col(200, 206, 220, alpha), text);
        return;
    }

    // Columns: position, pilot, time, points, falcon, date
    const float colX[7] = {0.0f, 0.08f, 0.33f, 0.47f, 0.66f, 0.85f, 1.0f};
    const PicaString heads[6] = {PS_NUM_STRINGS, PS_ROCROWPILOT, PS_ROCROWTIME, PS_ROCROWPOINTS, PS_ROCROWFALCON,
        PS_ROCROWDATE};
    const float smallSize = fs * 0.85f;
    for (int c = 1 ; c != 6 ; ++c)
        dl->AddText(font, smallSize, ImVec2(a.x + colX[c] * w, y), Col(150, 162, 186, alpha), TXT(heads[c]));
    y += smallSize * 1.5f;

    const float rowH = Minimum((b.y - y) / RocrowRanking::MAX_ENTRIES, fs * 2.0f);
    for (int i = 0 ; i != (int) entries.size() ; ++i)
    {
        const RocrowRanking::Entry& e = entries[i];
        // Each row slides in from the right, one after another
        const float appear = EaseOutCubic((t - 0.55f - i * 0.07f) / 0.4f);
        if (appear <= 0.0f)
            continue;
        const float ra = appear * alpha;
        const float x0 = a.x + (1.0f - appear) * 90.0f * scale;
        const float y0 = y + i * rowH;
        const ImVec2 ra0(x0, y0 + rowH * 0.06f), ra1(x0 + w, y0 + rowH * 0.94f);
        const float r = rowH * 0.25f;

        if (i == mResult.mHighlight)
        {
            // The new entry: a pulsing gold glow, an accent bar and a shine sweeping across now and then
            const float pulse = 0.5f + 0.5f * sinf(t * 4.0f);
            dl->AddRectFilled(ra0, ra1, Gold((0.16f + 0.14f * pulse) * ra), r);
            dl->AddRect(ra0, ra1, Gold((0.6f + 0.4f * pulse) * ra), r, 0, 2.0f * scale);
            dl->AddRectFilled(ImVec2(ra0.x, ra0.y + r * 0.5f), ImVec2(ra0.x + 4.0f * scale, ra1.y - r * 0.5f), Gold(ra));
            const float sweep = fmodf(t, 2.6f) / 1.2f;
            if (sweep < 1.0f)
            {
                const float sx = ra0.x + (w + 160.0f * scale) * sweep - 80.0f * scale;
                const float half = 50.0f * scale;
                dl->PushClipRect(ra0, ra1, true);
                dl->AddRectFilledMultiColor(ImVec2(sx - half, ra0.y), ImVec2(sx, ra1.y), Col(255, 255, 255, 0.0f),
                    Col(255, 255, 255, 0.25f * ra), Col(255, 255, 255, 0.25f * ra), Col(255, 255, 255, 0.0f));
                dl->AddRectFilledMultiColor(ImVec2(sx, ra0.y), ImVec2(sx + half, ra1.y), Col(255, 255, 255, 0.25f * ra),
                    Col(255, 255, 255, 0.0f), Col(255, 255, 255, 0.0f), Col(255, 255, 255, 0.25f * ra));
                dl->PopClipRect();
            }
        }
        else
        {
            dl->AddRectFilled(ra0, ra1, Col(255, 255, 255, (i % 2 ? 0.04f : 0.08f) * ra), r);
        }

        const float textY = y0 + (rowH - fs) * 0.5f;
        if (i < 3)
        {
            DrawMedal(dl, display, fs * 0.95f, ImVec2(x0 + colX[1] * w * 0.45f, y0 + rowH * 0.5f),
                Minimum(rowH * 0.38f, fs * 0.8f), i, ra);
        }
        else
        {
            char pos[8];
            snprintf(pos, sizeof(pos), "%d", i + 1);
            const ImVec2 ext = TextSize(font, fs, pos);
            dl->AddText(font, fs, ImVec2(x0 + colX[1] * w * 0.45f - ext.x * 0.5f, textY), Col(170, 180, 200, ra), pos);
        }

        std::string falcon = "-";
        if (e.mFalcon == Options::FALCON_PEREGRINE)
            falcon = TXT(PS_PEREGRINE);
        else if (e.mFalcon == Options::FALCON_GYRFALCON)
            falcon = TXT(PS_GYRFALCON);
        const std::string time = RocrowRanking::FormatTime(e.mTime);
        const std::string points = e.mPoints >= 0 ? std::to_string(e.mPoints) : "-";
        const char* cells[5] = {e.mName.c_str(), time.c_str(), points.c_str(), falcon.c_str(), e.mDate.c_str()};
        for (int c = 0 ; c != 5 ; ++c)
        {
            const float cx0 = x0 + colX[c + 1] * w, cx1 = x0 + colX[c + 2] * w - 8.0f * scale;
            const ImVec4 clip(cx0, y0, cx1, y0 + rowH);
            const bool strong = c <= 1; // the pilot and the time stand out
            const ImU32 colour = strong ? Col(250, 250, 255, ra) : Col(190, 198, 214, ra);
            if (c == 1)
                dl->AddText(display, fs * 1.12f, ImVec2(cx0, y0 + (rowH - fs * 1.12f) * 0.5f),
                    i == mResult.mHighlight ? Col(255, 220, 120, ra) : colour, cells[c], nullptr, 0.0f, &clip);
            else
                dl->AddText(font, fs, ImVec2(cx0, textY), colour, cells[c], nullptr, 0.0f, &clip);
        }
    }
}

} // namespace

//======================================================================================================================
void ShowRocrowResultScreen(const RocrowResult& result, const RocrowRanking& ranking, Language language)
{
    TRACE("ShowRocrowResultScreen: %s - %s", result.mTitle.c_str(), result.mText.c_str());
    RocrowResultScreen screen(result, ranking, language);
    uint64_t lastTime = SDL_GetTicks64();
    while (true)
    {
        PollEvents();
        SDL_Delay(1);
        const uint64_t now = SDL_GetTicks64();
        const float dt = Minimum((float) (now - lastTime), 100.0f) * 0.001f;
        lastTime = now;
        if (screen.Update(dt))
            break;
    }
}
