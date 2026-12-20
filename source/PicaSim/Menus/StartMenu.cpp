#include "StartMenu.h"
#include "SettingsMenu.h"
#include "HelpMenu.h"
#include "Menu.h"
#include "UIHelpers.h"
#include "../VersionChecker.h"
#include "../VersionInfo.h"
#include "../PicaJoystick.h"
#include "Texture.h"
#include "Platform.h"
#include "../../Platform/S3ECompat.h"
#include "../../Platform/Input.h"
#include "../../Platform/VRMenuRenderer.h"
#include "../../Framework/Trace.h"

#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_opengl3.h"

#include <algorithm>
#include <memory>
#include <string>

// Forward declarations from Graphics.cpp
void IwGxClear();
void IwGxSwapBuffers();

//======================================================================================================================
class StartMenu
{
public:
    StartMenu(GameSettings& gameSettings);
    ~StartMenu();

    // Render one frame, returns the result (STARTMENU_MAX if no action yet)
    StartMenuResult Update();

private:
    void LoadTextures();
    void Render();

    GameSettings& mGameSettings;
    StartMenuResult mResult;

    // Textures
    std::unique_ptr<Texture> mBackgroundTexture;
    std::unique_ptr<Texture> mHelpTexture;
    std::unique_ptr<Texture> mSettingsTexture;
    std::unique_ptr<Texture> mExitTexture;
    std::unique_ptr<Texture> mNewVersionTexture;
};

//======================================================================================================================
StartMenu::StartMenu(GameSettings& gameSettings)
    : mGameSettings(gameSettings)
    , mResult(STARTMENU_MAX)
{
    UIHelpers::NotifyMenuTransition();
    LoadTextures();
}

//======================================================================================================================
StartMenu::~StartMenu()
{
    // unique_ptr handles texture cleanup
}

//======================================================================================================================
void StartMenu::LoadTextures()
{
    // Background: the FalconryRC artwork (no text or logos in it), widened with soft margins so a wide screen never
    // crops the birds (see tools/make_start_background.py)
    mBackgroundTexture = std::make_unique<Texture>();
    mBackgroundTexture->LoadFromFile("Menus/StartBackgroundFalconry.jpg");
    mBackgroundTexture->SetMipMapping(false);
    mBackgroundTexture->Upload();

    // Icon buttons
    mHelpTexture = std::make_unique<Texture>();
    mHelpTexture->LoadFromFile("Menus/Help.png");
    mHelpTexture->SetMipMapping(false);
    mHelpTexture->Upload();

    mSettingsTexture = std::make_unique<Texture>();
    mSettingsTexture->LoadFromFile("Menus/Utilities.png");
    mSettingsTexture->SetMipMapping(false);
    mSettingsTexture->Upload();

    mExitTexture = std::make_unique<Texture>();
    mExitTexture->LoadFromFile("Menus/Stop.png");
    mExitTexture->SetMipMapping(false);
    mExitTexture->Upload();

#if defined(PICASIM_WINDOWS)
    // NewVersion texture (Windows only)
    mNewVersionTexture = std::make_unique<Texture>();
    mNewVersionTexture->LoadFromFile("Menus/NewVersion.png");
    mNewVersionTexture->SetMipMapping(false);
    mNewVersionTexture->Upload();
#endif
}

//======================================================================================================================
StartMenuResult StartMenu::Update()
{
    mResult = STARTMENU_MAX;

    // Clear and render
    TRACE_FILE_IF(FRAME_1) TRACE("StartMenu::Update - glClear");
    VRMenuRenderer::BeginMenuFrame();
    IwGxClear();
    TRACE_FILE_IF(FRAME_1) TRACE("StartMenu::Update - Render");
    Render();
    TRACE_FILE_IF(FRAME_1) TRACE("StartMenu::Update - SwapBuffers");
    VRMenuRenderer::EndMenuFrame(mGameSettings.mOptions.mVRUIScale, mGameSettings.mOptions.mVROverlayDistance);
    TRACE_FILE_IF(FRAME_1) TRACE("StartMenu::Update - PollEvents");
    PollEvents();
    TRACE_FILE_IF(FRAME_1) TRACE("StartMenu::Update - done");

    // Suppress stale input from the previous menu's touch/click events
    if (UIHelpers::IsInputMuted())
        mResult = STARTMENU_MAX;

    // Check for quit request
    if (CheckForQuitRequest())
    {
        mResult = STARTMENU_QUIT;
    }

    return mResult;
}

//======================================================================================================================
void StartMenu::Render()
{
    float scale = UIHelpers::GetFontScale();

    // Begin ImGui frame
    TRACE_FILE_IF(FRAME_1) TRACE("StartMenu::Render - ImGui NewFrame");
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
    TRACE_FILE_IF(FRAME_1) TRACE("StartMenu::Render - drawing UI");

    // Apply font scaling for button text
    UIHelpers::ApplyFontScale();

    // Draw background
    UIHelpers::DrawBackground(mBackgroundTexture.get());

    // Calculate sizes
    float iconSize = 60.0f * scale;
    float mainButtonW = 200.0f * scale;
    float mainButtonH = 70.0f * scale;
    float buttonInsetAmount = 0.01f;

    // Create full-screen invisible window for button placement
    ImVec2 winSize = UIHelpers::BeginFullscreenWindow("StartMenu",
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize);
    float width = winSize.x;
    float height = winSize.y;

    // The background artwork has the falcon and the crow across the middle and the pilot down on the right, so the
    // controls go where the artwork is empty: a row of icons along the top right, among the clouds, the main buttons on
    // the grass under the falcon's talons, and the name of this version with its "unofficial version" notice at the
    // bottom left.

    // Exit button (top-right) - not on iPhone/Win10
    const float exitX = width - iconSize - width * buttonInsetAmount;
#if !defined(PICASIM_IOS) && !defined(PICASIM_WIN10)
    if (UIHelpers::DrawImageButton("exit", mExitTexture.get(),
                                   exitX, height * buttonInsetAmount, iconSize))
    {
        mResult = STARTMENU_QUIT;
    }
#endif

#if defined(PICASIM_WINDOWS)
    // NewVersion button (next to the exit button) - Windows desktop only
    if (mNewVersionTexture && IsNewVersionAvailable())
    {
        if (UIHelpers::DrawImageButton(
            "newversion", mNewVersionTexture.get(),
            exitX - iconSize * 1.3f, height * buttonInsetAmount, iconSize))
        {
            NewVersion();
        }
    }
#endif

    // Style for main buttons (using unified style system)
    PicaStyle::PushStartMenuButtonStyle(scale);

    Language language = mGameSettings.mOptions.mLanguage;

    // Falconry, Free-Fly and Challenge buttons: side by side on the grass under the birds, left of the pilot
    const float buttonGap = 30.0f * scale;
    const float buttonsX = width * 0.42f - (3.0f * mainButtonW + 2.0f * buttonGap) * 0.5f;
    const float buttonsY = height * 0.74f;
    ImGui::SetCursorPos(ImVec2(buttonsX, buttonsY));
    if (ImGui::Button(TXT(PS_FALCONRY), ImVec2(mainButtonW, mainButtonH)))
    {
        mResult = STARTMENU_FALCONRY;
    }

    ImGui::SetCursorPos(ImVec2(buttonsX + mainButtonW + buttonGap, buttonsY));
    if (ImGui::Button(TXT(PS_FREEFLY), ImVec2(mainButtonW, mainButtonH)))
    {
        mResult = STARTMENU_FLY;
    }

    ImGui::SetCursorPos(ImVec2(buttonsX + 2.0f * (mainButtonW + buttonGap), buttonsY));
    if (ImGui::Button(TXT(PS_CHALLENGE), ImVec2(mainButtonW, mainButtonH)))
    {
        mResult = STARTMENU_CHALLENGE;
    }

    PicaStyle::PopStartMenuButtonStyle();

    // Info label (gamepad detected) - Windows only
#if defined(PICASIM_WINDOWS)
    if (!mGameSettings.mJoystickSettings.mEnableJoystick && JoystickAvailable())
    {
        Language language = mGameSettings.mOptions.mLanguage;
        UIHelpers::DrawCenteredText(TXT(PS_GAMEPADDETECTED),
                                     0.90f, UIHelpers::Colors::Yellow);
    }
#endif

    // This version's name and the notice that it is an unofficial version of PicaSim, bottom left on a dark panel
    {
        ImDrawList* drawList = ImGui::GetWindowDrawList();
        const float baseSize = ImGui::GetFontSize();
        const std::string title = std::string("PicaSim Falconry ") + VersionInfo::GetVersionString();
        const char* notice = TXT(PS_UNOFFICIALVERSION);
        ImFont* titleFont = UIHelpers::GetDisplayFont() ? UIHelpers::GetDisplayFont() : ImGui::GetFont();
        ImFont* noticeFont = UIHelpers::GetFont() ? UIHelpers::GetFont() : ImGui::GetFont();
        const float titleSize = baseSize * 1.5f;
        const float noticeSize = baseSize;
        const ImVec2 titleExtent = titleFont->CalcTextSizeA(titleSize, FLT_MAX, 0.0f, title.c_str());
        const ImVec2 noticeExtent = noticeFont->CalcTextSizeA(noticeSize, FLT_MAX, 0.0f, notice);
        const float pad = 0.5f * baseSize;
        const float boxW = std::max(titleExtent.x, noticeExtent.x) + 2.0f * pad;
        const float boxH = titleExtent.y + noticeExtent.y + 2.0f * pad;
        const float boxX = width * 0.015f;
        const float boxY = height * 0.985f - boxH;
        drawList->AddRectFilled(ImVec2(boxX, boxY), ImVec2(boxX + boxW, boxY + boxH),
                                IM_COL32(0, 0, 0, 150), 0.3f * baseSize);
        drawList->AddText(titleFont, titleSize, ImVec2(boxX + pad, boxY + pad),
                          IM_COL32(255, 255, 255, 255), title.c_str());
        drawList->AddText(noticeFont, noticeSize, ImVec2(boxX + pad, boxY + pad + titleExtent.y),
                          IM_COL32(255, 214, 120, 255), notice);
    }

    // Top icon row, to the left of the exit button (and of the new-version button's place beside it): Settings, then
    // Help
    const float topY = height * buttonInsetAmount;
    const float iconSpacing = iconSize * 1.3f;
    const float settingsX = exitX - 2.0f * iconSpacing;
    const float helpX = settingsX - iconSpacing;

    // Help
    float iconX = helpX;
    if (UIHelpers::DrawImageButton("help", mHelpTexture.get(),
                                   iconX, topY, iconSize))
    {
        mResult = STARTMENU_HELP;
    }

    // Settings
    iconX = settingsX;
    if (UIHelpers::DrawImageButton("settings", mSettingsTexture.get(),
                                   iconX, topY, iconSize))
    {
        mResult = STARTMENU_SETTINGS;
    }

    ImGui::End();

    // Render ImGui
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

//======================================================================================================================
StartMenuResult DisplayStartMenu(GameSettings& gameSettings)
{
    StartMenuResult result = STARTMENU_MAX;

    while (result == STARTMENU_MAX)
    {
        StartMenu startMenu(gameSettings);

        // Menu loop
        while (true)
        {
            result = startMenu.Update();

            if (result != STARTMENU_MAX)
                break;

            // Check for back button / quit
            if (CheckForQuitRequest() ||
                    (Input::GetInstance().GetKeyState(SDLK_AC_BACK) & KEY_STATE_PRESSED))
            {
                result = STARTMENU_QUIT;
                break;
            }
        }

        // Handle sub-menus (return to start menu after)
        if (result == STARTMENU_SETTINGS)
        {
            SettingsChangeActions actions;
            DisplaySettingsMenu(gameSettings, actions);
            result = STARTMENU_MAX;  // Return to start menu
        }
        else if (result == STARTMENU_HELP)
        {
            DisplayHelpMenu(gameSettings, false);
            result = STARTMENU_MAX;  // Return to start menu
        }
        else if (result == STARTMENU_REFRESH)
        {
            result = STARTMENU_MAX;  // Just refresh
        }
    }

    return result;
}
