#include "AIControllerLure.h"
#include "Menus/PicaDialog.h"
#include "AeroplanePhysics.h"
#include "AeroplaneGraphics.h"
#include "PicaSim.h"

//======================================================================================================================
AIControllerLure::AIControllerLure(const AIControllersSettings::AIControllerSetting& aiControllerSetting, int AIControllerIndex)
    : mAIControllerSetting(aiControllerSetting)
{
    mAeroplane = 0;
    mAIControllerIndex = AIControllerIndex;
}

//======================================================================================================================
bool AIControllerLure::Init(LoadingScreenHelper* loadingScreen)
{
    const GameSettings& gs = PicaSim::GetInstance().GetSettings();

    for (unsigned int i = 0 ; i != MAX_CHANNELS ; ++i)
        mOutputControls[i] = 0.0f;
    mOutputControls[Controller::CHANNEL_SMOKE1] = -1.0f;
    mOutputControls[Controller::CHANNEL_SMOKE2] = -1.0f;
    mOutputControls[Controller::CHANNEL_HOOK] = -1.0f;

    EntityManager::GetInstance().RegisterEntity(this, ENTITY_LEVEL_CONTROL);

    AeroplaneSettings as;
    if (!as.LoadFromFile(mAIControllerSetting.mAeroplaneFile.c_str()))
    {
        const Language language = gs.mOptions.mLanguage;
        ShowDialog("PicaSim", "Failed to load the lure", TXT(PS_OK));
        return false;
    }

    mAeroplane = std::make_unique<Aeroplane>(*this);
    Vector3 launchPos = PicaSim::GetInstance().GetObserver().GetCameraTransform(0).GetTrans();
    mAeroplane->Init(as, &launchPos, loadingScreen);

    Reset();
    return true;
}

//======================================================================================================================
void AIControllerLure::AttachToPlayer()
{
    Aeroplane* tug = mTug ? mTug : PicaSim::GetInstance().GetPlayerAeroplane();
    if (tug && mAeroplane)
        mAeroplane->LaunchAsTowedLure(*tug);
}

//======================================================================================================================
void AIControllerLure::Reset()
{
    AttachToPlayer();
}

//======================================================================================================================
void AIControllerLure::Relaunched()
{
    // The player has been moved: put the lure back on the end of its rope
    AttachToPlayer();
}

//======================================================================================================================
void AIControllerLure::Terminate()
{
    TRACE_METHOD_ONLY(ONCE_2);
    EntityManager::GetInstance().UnregisterEntity(this, ENTITY_LEVEL_CONTROL);
    PicaSim::GetInstance().RemoveCameraTarget(mAeroplane.get());

    if (mAeroplane)
    {
        mAeroplane->Terminate();
        mAeroplane.reset();
    }
}

//======================================================================================================================
void AIControllerLure::EntityUpdate(float deltaTime, int entityLevel)
{
    // No controls: the lure just trails on its rope
    for (unsigned int i = 0 ; i != MAX_CHANNELS ; ++i)
        mOutputControls[i] = 0.0f;
    mOutputControls[Controller::CHANNEL_SMOKE1] = -1.0f;
    mOutputControls[Controller::CHANNEL_SMOKE2] = -1.0f;
    mOutputControls[Controller::CHANNEL_HOOK] = -1.0f;
}
