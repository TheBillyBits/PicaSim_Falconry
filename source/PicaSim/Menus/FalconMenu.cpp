#include "FalconMenu.h"
#include "UIHelpers.h"
#include "PicaStyle.h"
#include "Texture.h"
#include "../PicaStrings.h"
#include "../../Platform/S3ECompat.h"
#include "../../Platform/Input.h"
#include "../../Platform/VRMenuRenderer.h"

#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_opengl3.h"

#include <memory>

// Forward declarations from Graphics.cpp
void IwGxClear();

//======================================================================================================================
class FalconMenu
{
public:
    FalconMenu(GameSettings& gameSettings);

    /// Renders one frame. Returns true once the player has chosen a falcon or gone back (see mChosen).
    bool Update();
    bool GetChosen() const {return mChosen;}

private:
    void Render();
    /// One falcon's portrait button with its name and description under it, column wide, at x. Under the cursor it
    /// grows a little and glows (hover, 0..1, eases in and out). Returns true if clicked.
    bool DrawFalcon(const char* id, Texture* texture, bool selected, float& hover, const char* name, const char* info,
        float x, float y, float column, float imageSize);

    GameSettings& mGameSettings;
    bool mFinished;
    bool mChosen;
    std::unique_ptr<Texture> mTextures[Options::FALCON_MAX];
    float mHover[Options::FALCON_MAX]; ///< See DrawFalcon
};

//======================================================================================================================
FalconMenu::FalconMenu(GameSettings& gameSettings)
    : mGameSettings(gameSettings), mFinished(false), mChosen(false), mHover()
{
    UIHelpers::NotifyMenuTransition();
    const char* files[Options::FALCON_MAX] = {"Menus/FalconPeregrine.jpg", "Menus/FalconGyrfalcon.jpg"};
    for (int i = 0 ; i != Options::FALCON_MAX ; ++i)
    {
        mTextures[i] = std::make_unique<Texture>();
        mTextures[i]->LoadFromFile(files[i]);
        mTextures[i]->SetMipMapping(false);
        mTextures[i]->Upload();
    }
}

//======================================================================================================================
bool FalconMenu::Update()
{
    VRMenuRenderer::BeginMenuFrame();
    IwGxClear();
    Render();
    VRMenuRenderer::EndMenuFrame(mGameSettings.mOptions.mVRUIScale, mGameSettings.mOptions.mVROverlayDistance);
    PollEvents();

    // Suppress stale input from the previous menu's touch/click events
    if (UIHelpers::IsInputMuted())
    {
        mFinished = false;
        mChosen = false;
    }
    return mFinished;
}

//======================================================================================================================
bool FalconMenu::DrawFalcon(const char* id, Texture* texture, bool selected, float& hover, const char* name,
    const char* info, float x, float y, float column, float imageSize)
{
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const float scale = UIHelpers::GetFontScale();
    const float imageX = x + (column - imageSize) * 0.5f;

    // The button covers the portrait at its normal size; the picture itself is drawn by hand, so it can grow
    ImGui::SetCursorPos(ImVec2(imageX, y));
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const bool clicked = ImGui::InvisibleButton(id, ImVec2(imageSize, imageSize));
    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();
    const float rate = ImGui::GetIO().DeltaTime / 0.15f; // eases fully in or out in about 0.15 s
    hover = hovered ? Minimum(hover + rate, 1.0f) : Maximum(hover - rate, 0.0f);
    const float ease = hover * hover * (3.0f - 2.0f * hover);

    const float grow = imageSize * (0.05f * ease - (held ? 0.02f : 0.0f)) * 0.5f;
    const ImVec2 imageMin(pos.x - grow, pos.y - grow);
    const ImVec2 imageMax(pos.x + imageSize + grow, pos.y + imageSize + grow);

    // Glow: a soft golden halo fading outwards, drawn as rings of decreasing strength
    if (ease > 0.0f)
    {
        const int rings = 10;
        const float spread = 26.0f * scale;
        for (int r = rings ; r >= 1 ; --r)
        {
            const float f = (float) r / rings;
            const float pad = spread * f;
            const int alpha = (int) (ease * 150.0f * (1.0f - f) * (1.0f - f) + ease * 10.0f);
            drawList->AddRect(ImVec2(imageMin.x - pad, imageMin.y - pad), ImVec2(imageMax.x + pad, imageMax.y + pad),
                IM_COL32(255, 205, 90, alpha), pad, 0, spread / rings + 1.0f);
        }
    }
    drawList->AddImage((ImTextureID)(intptr_t)texture->GetTextureID(), imageMin, imageMax);

    // The falcon chosen last time, framed in gold - brighter under the cursor
    if (selected || ease > 0.0f)
    {
        const float border = (selected ? 4.0f : 3.0f * ease) * scale;
        const int alpha = selected ? 255 : (int) (255 * ease);
        drawList->AddRect(ImVec2(imageMin.x - border, imageMin.y - border),
            ImVec2(imageMax.x + border, imageMax.y + border),
            ease > 0.0f ? IM_COL32(255, 210, 100, alpha) : IM_COL32(212, 168, 60, alpha), 0.0f, 0, border);
    }

    // Name - golden under the cursor - and the description wrapped to the column under it
    float textY = y + imageSize + 14.0f * scale;
    const float nameWidth = ImGui::CalcTextSize(name).x;
    ImGui::SetCursorPos(ImVec2(x + (column - nameWidth) * 0.5f, textY));
    if (ease > 0.0f)
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.62f, 0.42f, 0.05f, 1.0f));
    ImGui::TextUnformatted(name);
    if (ease > 0.0f)
        ImGui::PopStyleColor();
    textY += ImGui::GetTextLineHeightWithSpacing();
    const float infoWidth = ImGui::CalcTextSize(info).x;
    ImGui::SetCursorPos(ImVec2(x + Maximum((column - infoWidth) * 0.5f, 0.0f), textY));
    ImGui::PushTextWrapPos(x + column);
    ImGui::TextWrapped("%s", info);
    ImGui::PopTextWrapPos();
    return clicked;
}

//======================================================================================================================
void FalconMenu::Render()
{
    const float scale = UIHelpers::GetFontScale();
    const Language language = mGameSettings.mOptions.mLanguage;

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
    UIHelpers::ApplyFontScale();
    PicaStyle::PushMenuStyle();

    const ImVec2 winSize = UIHelpers::BeginFullscreenWindow("FalconMenu",
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove);
    const float width = winSize.x;
    const float height = winSize.y;
    const float buttonH = 32.0f * scale;

    // Top row: Back, and the title across the middle (as in the file menus)
    const float rowY = ImGui::GetCursorPosY();
    if (ImGui::Button(TXT(PS_BACK), ImVec2(0, buttonH)))
    {
        mChosen = false;
        mFinished = true;
    }
    const char* title = TXT(PS_SELECTFALCON);
    ImGui::SetCursorPos(ImVec2((width - ImGui::CalcTextSize(title).x) * 0.5f,
        rowY + (buttonH - ImGui::GetTextLineHeight()) * 0.5f));
    ImGui::TextUnformatted(title);

    // The two portraits side by side, at most about a third of the width and under half the height each, the pair
    // and their text centred in the space under the top row
    const float top = buttonH + 20.0f * scale;
    const float textRoom = 3.5f * ImGui::GetTextLineHeightWithSpacing() + 14.0f * scale;
    const float imageSize = Maximum(Minimum(Minimum(width * 0.3f, height * 0.45f), height - top - textRoom - 40.0f * scale), 50.0f);
    const float column = Minimum(imageSize * 1.6f, width * 0.47f);
    const float gap = Maximum(Minimum(30.0f * scale, width - 2.0f * column), 0.0f);
    const float left = (width - 2.0f * column - gap) * 0.5f;
    const float blockTop = top + Maximum((height - top - imageSize - textRoom) * 0.45f, 20.0f * scale);

    const Options::FalconSpecies current = mGameSettings.mOptions.mFalconSpecies;
    const Options::FalconSpecies species[Options::FALCON_MAX] = {Options::FALCON_PEREGRINE, Options::FALCON_GYRFALCON};
    const char* ids[Options::FALCON_MAX] = {"peregrine", "gyrfalcon"};
    const PicaString names[Options::FALCON_MAX] = {PS_PEREGRINE, PS_GYRFALCON};
    const PicaString infos[Options::FALCON_MAX] = {PS_PEREGRINEINFO, PS_GYRFALCONINFO};
    for (int i = 0 ; i != Options::FALCON_MAX ; ++i)
    {
        const float x = left + i * (column + gap);
        if (DrawFalcon(ids[i], mTextures[i].get(), species[i] == current, mHover[i], TXT(names[i]), TXT(infos[i]), x,
            blockTop, column, imageSize))
        {
            mGameSettings.mOptions.mFalconSpecies = species[i];
            mChosen = true;
            mFinished = true;
        }
    }

    ImGui::End();
    PicaStyle::PopMenuStyle();
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

//======================================================================================================================
bool DisplayFalconMenu(GameSettings& gameSettings)
{
    FalconMenu menu(gameSettings);
    while (!menu.Update())
    {
        if (CheckForQuitRequest() ||
            (Input::GetInstance().GetKeyState(SDLK_AC_BACK) & KEY_STATE_PRESSED) ||
            (Input::GetInstance().GetKeyState(SDLK_ESCAPE) & KEY_STATE_PRESSED))
            return false;
    }
    return menu.GetChosen();
}
