#include "ChallengeFreeFly.h"
#include "PicaSim.h"
#include "Aeroplane.h"
#include "AeroplanePhysics.h"
#include "AeroplaneGraphics.h"
#include "AIControllerGlider.h"
#include "AIControllerPowered.h"
#include "AIControllerFalcon.h"
#include "AIControllerLure.h"
#include "RocrowRanking.h"
#include "HitBurst.h"
#include "Menus/RocrowResultScreen.h"
#include "Environment.h"
#include "Menus/PicaDialog.h"
#include "Menus/Menu.h"

#include "../Platform/S3ECompat.h"
#include "../Platform/FontRenderer.h"
#include "ShaderManager.h"
#include "Shaders.h"
#include "Graphics.h"

namespace
{
    //======================================================================================================================
    /// Rocrow_Fence.xml's corner posts enclose a 100 x 100 m square centred on the pilot - the observer, at
    /// (-135.93, -286.522), whose place the panorama fixes, so it is the field that was put round him: the runway is
    /// that whole square and the pilot stands in the middle of it - axis-aligned (the runway's own mRunwayAngle is 0).
    /// This checks against the fence's real footprint, for both the radar light and the win/loss decision, so they
    /// can never disagree.
    /// margin grows (positive) or shrinks (negative) the checked rectangle without changing the real fence - used
    /// to give the radar light a small hysteresis band so it doesn't flicker for an aeroplane flying right along
    /// the line (see mRocrowCaptureZoneDisplayInside). The win/loss check always calls this with margin 0.
    const Vector3 sRocrowFenceCentre(-135.93f, -286.522f, 0.0f);
    const float sRocrowFenceHalfLength = 50.0f;  // along x
    const float sRocrowFenceHalfWidth = 50.0f;   // along y
    const float sRocrowClimbAltitude = 120.0f; // m - the height the falcon is to be brought up to...
    const float sRocrowDiveAltitude = 30.0f;   // m - ... and the one the aeroplane is to dive down to
    const float sRocrowLandedContactTime = 0.5f; // s on the ground after a blow in Capture before it counts as landed
    const float sRocrowEvadeDuration = 30.0f; // seconds of Evade before Capture
    const float sRocrowMaxFOV = DegreesToRadians(50.0f); // widest vertical field of view the camera opens out to

    bool RocrowInsideAirfence(const Vector3& pos, float margin = 0.0f)
    {
        const Vector3 delta = pos - sRocrowFenceCentre;
        return fabsf(delta.x) <= sRocrowFenceHalfLength + margin && fabsf(delta.y) <= sRocrowFenceHalfWidth + margin;
    }

    /// How far pos is from the airfence, horizontally, to its nearest edge (0 inside it)
    float RocrowDistanceToAirfence(const Vector3& pos)
    {
        const Vector3 delta = pos - sRocrowFenceCentre;
        const float dx = Maximum(fabsf(delta.x) - sRocrowFenceHalfLength, 0.0f);
        const float dy = Maximum(fabsf(delta.y) - sRocrowFenceHalfWidth, 0.0f);
        return sqrtf(dx * dx + dy * dy);
    }

    //======================================================================================================================
    /// The spoken distance to the airfence (see ChallengeFreeFly::mRocrowZoneSounds): 10 to 200 m in steps of 10 m
    /// (sounds 0 to 19), then 250 to 500 m in steps of 50 m (20 to 25), then "more than 500 m" (26). Inside it, "inside
    /// the zone" (27).
    const float sRocrowZoneCalloutInterval = 3.0f; ///< seconds - never more often than this...
    const float sRocrowZoneCalloutChange = 10.0f;  ///< ... and only once the distance has changed by this much (m)
    const int sRocrowZoneSoundFar = 26;
    const int sRocrowZoneSoundInside = 27;

    int GetRocrowZoneSoundIndex(float distance)
    {
        if (distance <= 0.0f)
            return sRocrowZoneSoundInside;
        if (distance < 205.0f)
            return ClampToRange((int) floorf(distance / 10.0f + 0.5f), 1, 20) - 1;
        if (distance < 525.0f)
            return 19 + ClampToRange((int) floorf(distance / 50.0f + 0.5f) - 4, 0, 6);
        return sRocrowZoneSoundFar;
    }

    /// The file for each spoken distance, numbered as GetRocrowZoneSoundIndex
    void GetRocrowZoneSoundFile(int index, char* file, size_t size)
    {
        if (index == sRocrowZoneSoundInside)
            snprintf(file, size, "SystemData/Audio/RocrowZoneInside22050Mono.raw");
        else if (index == sRocrowZoneSoundFar)
            snprintf(file, size, "SystemData/Audio/RocrowZoneFar22050Mono.raw");
        else
            snprintf(file, size, "SystemData/Audio/RocrowZone%dm_22050Mono.raw", index < 20 ? (index + 1) * 10 : 200 + (index - 19) * 50);
    }

    /// The falcon that hunts the player's aeroplane - or, in the lure plane mode, the lure: the one with a radar (the
    /// intro's perched falcon has none). Null if there isn't one.
    const AIControllerFalcon* FindRocrowFalcon(const AIControllers& controllers, bool huntingLure)
    {
        for (size_t i = 0 ; i != controllers.size() ; ++i)
        {
            const AIControllerFalcon* falcon = dynamic_cast<const AIControllerFalcon*>(controllers[i]);
            if (falcon && falcon->GetRadar() && falcon->GetAeroplane() && falcon->IsHuntingLure() == huntingLure)
                return falcon;
        }
        return nullptr;
    }

    //======================================================================================================================
    /// Where the falcon and the aeroplane would come down if it grabbed the aeroplane right now. While held, the
    /// aeroplane's forward speed dies away at AIControllerFalcon::GetGrabForwardDamping() per second (see its
    /// ApplyGrabDrag) for roughly as long as it takes to fall from its height, so that's how far it carries on before
    /// landing. An estimate - the win/loss is decided by where they really land - but a close one, as the falcon drags
    /// the pair down nearly vertically.
    Vector3 RocrowPredictGrabLanding(const Aeroplane& aeroplane)
    {
        const Vector3 pos = aeroplane.GetTransform().GetTrans();
        const Vector3 vel = aeroplane.GetVelocity();
        const float groundHeight = Environment::GetInstance().GetTerrain().GetTerrainHeight(pos.x, pos.y, true);
        const float fallTime = sqrtf(2.0f * Maximum(pos.z - groundHeight, 0.0f) / 9.81f);
        const float damping = AIControllerFalcon::GetGrabForwardDamping();
        const float carry = (1.0f - expf(-damping * fallTime)) / damping;
        return Vector3(pos.x + vel.x * carry, pos.y + vel.y * carry, groundHeight);
    }

    //======================================================================================================================
    /// A do-nothing Controller: every channel reads as centred/off. Fitted to the aeroplane once the falcon has
    /// grabbed it during Capture, taking away the pilot's own input so it falls under gravity and whatever trim it
    /// has rather than being flown - its Bullet physics keeps simulating normally, so the fall itself needs no
    /// special-casing, just nobody steering or powering it any more.
    struct RocrowGrabbedController : public Controller
    {
        float GetControl(Channel) const OVERRIDE {return 0.0f;}
    };
    RocrowGrabbedController sRocrowGrabbedController;

    //======================================================================================================================
    /// Fitted to the player's aeroplane while the ROCROW intro plays: controls centred, engine idle, no smoke - so it
    /// waits quietly, out of sight, whatever the player does with the sticks meanwhile
    struct RocrowIntroHeldController : public Controller
    {
        float GetControl(Channel channel) const OVERRIDE
        {
            switch (channel)
            {
            case CHANNEL_THROTTLE:
            case CHANNEL_SMOKE1:
            case CHANNEL_SMOKE2:
            case CHANNEL_HOOK:
                return -1.0f;
            default:
                return 0.0f;
            }
        }
    };
    RocrowIntroHeldController sRocrowIntroHeldController;
}

//======================================================================================================================
void ChallengeFreeFly::StartRocrowIntro()
{
    mRocrowIntroPlayed = true;
    if (!mRocrowIntro || mRocrowIntroActive)
        return;
    mRocrowIntro->Start();
    mRocrowIntroActive = true;

    mRocrowIntroAeroplaneTM = mAeroplane->GetTransform();
    EndRocrowHit();
    mRocrowIntroOriginalController = &mAeroplane->GetController();
    mAeroplane->SetController(&sRocrowIntroHeldController);
    if (mAeroplane->GetGraphics())
        mAeroplane->GetGraphics()->SetHidden(true);
    for (size_t i = 0 ; i != mAIControllers.size() ; ++i)
    {
        AIControllerFalcon* falcon = dynamic_cast<AIControllerFalcon*>(mAIControllers[i]);
        if (falcon)
            falcon->SetHidden(true);
        else if (mAIControllers[i]->GetAeroplane() && mAIControllers[i]->GetAeroplane()->GetGraphics())
            mAIControllers[i]->GetAeroplane()->GetGraphics()->SetHidden(true);
    }
}

//======================================================================================================================
void ChallengeFreeFly::FinishRocrowIntro(bool relaunch)
{
    if (!IsRocrowIntroPlaying())
        return;

    // This frame is drawn before PicaSim::HandleMode next sets the camera up, so it mustn't be left looking through
    // or at anything of the intro's once it's over
    Camera* camera = PicaSim::GetInstance().GetMainViewport().GetCamera();
    if (camera->GetCameraTransform() == mRocrowIntro->GetCameraTransform())
        camera->SetCameraTransform(&PicaSim::GetInstance().GetObserver());
    if (camera->GetCameraTarget() == mRocrowIntro->GetCameraTarget())
        camera->SetCameraTarget(mAeroplane);
    mRocrowIntro->Stop();
    mRocrowIntroActive = false;

    if (mRocrowIntroOriginalController)
    {
        mAeroplane->SetController(mRocrowIntroOriginalController);
        mRocrowIntroOriginalController = nullptr;
    }
    if (mAeroplane->GetGraphics())
        mAeroplane->GetGraphics()->SetHidden(false);
    for (size_t i = 0 ; i != mAIControllers.size() ; ++i)
    {
        AIControllerFalcon* falcon = dynamic_cast<AIControllerFalcon*>(mAIControllers[i]);
        if (falcon)
        {
            falcon->SetHidden(false);
            // Hidden, it may have "caught" (or hit) the waiting aeroplane meanwhile: that can't count
            falcon->ClearCaught();
            falcon->ClearHit();
        }
        else if (mAIControllers[i]->GetAeroplane() && mAIControllers[i]->GetAeroplane()->GetGraphics())
        {
            mAIControllers[i]->GetAeroplane()->GetGraphics()->SetHidden(false);
        }
    }

    if (relaunch)
    {
        mAeroplane->Launch(PicaSim::GetInstance().GetObserver().GetCameraTransform(0).GetTrans());
        ResetFlight();
    }
}

//======================================================================================================================
void ChallengeFreeFly::PlayRocrowVoice(AudioManager::Sound* sound)
{
    if (mRocrowVoiceChannel == -1 || !sound)
        return;
    AudioManager::GetInstance().StartSoundOnChannel(mRocrowVoiceChannel, sound, false);
    // StartSoundOnChannel resets the channel to silent and fades it in over ~1.5s (fine for ambient loops, but it
    // would swallow the start of a short call-out), so force it straight to full volume
    AudioManager::GetInstance().SetChannelVolumeScale(mRocrowVoiceChannel, 3.0f);
}

//======================================================================================================================
void ChallengeFreeFly::ShowRocrowResult(bool win)
{
    const GameSettings& gs = PicaSim::GetInstance().GetSettings();
    const Language language = gs.mOptions.mLanguage;

    char resultText[256];
    snprintf(resultText, sizeof(resultText), win ? TXT(PS_ROCROWWINTEXT) : TXT(PS_ROCROWLOSETEXT), mRocrowMissionTime);
    const char* title = win ? TXT(PS_ROCROWWIN) : TXT(PS_ROCROWLOSE);

    // Each falconry mode has its own best times
    RocrowRanking ranking(gs.mChallengeSettings.mChallengeID == ChallengeSettings::FALCONRY_LURE_PLANE_ID ?
        RocrowRanking::MODE_LURE_PLANE : RocrowRanking::MODE_FALCONRY_RC);
    ranking.Load();

    int highlight = -1;
    std::string text = resultText;
    // The test pilot's missions (PICASIM_TEST_AUTOPILOT) never go into the best times: they are only for trying
    // changes out, and the ranking is the players' own
    if (win && mTestAutopilotEnabled)
    {
        TRACE("Test pilot's win (%.1f s): not recorded in the best times", mRocrowMissionTime);
    }
    else if (win)
    {
        const int position = ranking.GetQualifyingPosition(mRocrowMissionTime);
        if (position >= 0)
        {
            // Into the best times: ask for the pilot's name (offering the last one used) and record it
            char prompt[512];
            char newRecord[256];
            snprintf(newRecord, sizeof(newRecord), TXT(PS_ROCROWNEWRECORD), position + 1);
            snprintf(prompt, sizeof(prompt), "%s\n\n%s", resultText, newRecord);

            char name[64];
            snprintf(name, sizeof(name), "%s",
                ranking.GetLastName().empty() ? TXT(PS_ROCROWDEFAULTNAME) : ranking.GetLastName().c_str());
            ShowInGameTextInputDialog(0.6f, 0.5f, title, prompt, name, sizeof(name), TXT(PS_OK));

            RocrowRanking::Entry entry;
            entry.mName = RocrowRanking::CleanName(name, TXT(PS_ROCROWDEFAULTNAME));
            entry.mTime = mRocrowMissionTime;
            entry.mAeroplane = gs.mAeroplaneSettings.mTitle;
            entry.mPoints = mRocrowScore.GetPoints();
            entry.mFalcon = gs.mOptions.mFalconSpecies;
            entry.mDate = RocrowRanking::GetToday();
            highlight = ranking.Add(entry);
            ranking.SetLastName(entry.mName);
            ranking.Save();
        }
        else
        {
            text += std::string("\n\n") + TXT(PS_ROCROWNOTINRANKING);
        }
    }

    TRACE("%s", ranking.Format(highlight, language).c_str());
    RocrowResult result;
    result.mWin = win;
    result.mTime = mRocrowMissionTime;
    result.mPoints = mRocrowScore.GetPoints();
    result.mTitle = title;
    result.mText = text;
    result.mHighlight = highlight;
    result.mFalcon = gs.mOptions.mFalconSpecies;
    ShowRocrowResultScreen(result, ranking, language);
}

//======================================================================================================================
void ChallengeFreeFly::StartRocrowLureFall(AIControllerFalcon* falcon, Aeroplane* lure)
{
    // Off the rope (as when it breaks, see AeroplanePhysics), and down it goes with the falcon on it - the aeroplane
    // keeps its controls
    lure->SetLaunchMode(Aeroplane::LAUNCHMODE_NONE);
    mRocrowFalling = true;
    mRocrowFallTime = 0.0f;
    mRocrowGroundContactTime = 0.0f;
    mRocrowFallCanWin = true;
    mRocrowFallOriginalController = nullptr;
    mRocrowFallLure = lure;
    falcon->SetGrabbedOntoPrey(true, lure, true);
}

//======================================================================================================================
void ChallengeFreeFly::StartRocrowFall(AIControllerFalcon* falcon, bool canWin)
{
    // Grabbed! Take away the aeroplane's controls and hold the falcon onto it so they fall together - resolved once
    // they land, in the mRocrowFalling block of UpdateChallenge. The grabbed controller's centred smoke channels are
    // also what makes the aeroplane trail smoke on the way down, and the falcon's weight drags it down so it really
    // falls (near where it was caught) rather than gliding on.
    EndRocrowHit(); // so it's the aeroplane's own controller that is put aside, and given back after
    mRocrowFalling = true;
    mRocrowFallTime = 0.0f;
    mRocrowGroundContactTime = 0.0f;
    mRocrowFallCanWin = canWin;
    mRocrowFallOriginalController = &mAeroplane->GetController();
    mAeroplane->SetController(&sRocrowGrabbedController);
    falcon->SetGrabbedOntoPrey(true, mAeroplane);
}

//======================================================================================================================
namespace
{
    // A blow from the falcon (see ChallengeFreeFly::StartRocrowHit)
    const float sRocrowHitMomentumFraction = 0.3f; ///< The aeroplane is knocked along with this fraction of the falcon's relative velocity...
    const float sRocrowHitMaxSpeedChange = 5.0f;   ///< ... but never by more than this (m/s)
    const float sRocrowHitRollKick = 3.5f;         ///< rad/s - set rolling, the side the falcon struck dropping...
    const float sRocrowHitPitchKick = 1.0f;        ///< ... and pitching nose down
    const float sRocrowHitDuration = 4.0f;         ///< s - its controls take this long to come back fully...
    const float sRocrowHitMinAuthority = 0.3f;     ///< ... from this much of their normal effect
    const float sRocrowHitWobble = 0.3f;           ///< A shaky roll on top, this much aileron at first, dying away...
    const float sRocrowHitWobbleRate = 9.0f;       ///< ... wobbling at this many radians per second
    const float sRocrowHitSmokeTime = 0.6f;        ///< s - the puff of smoke (feathers and bits) flying off it
    const float sRocrowHitFlashDuration = 1.5f;    ///< s - "Hit!" on the screen
}

//======================================================================================================================
float ChallengeFreeFly::RocrowHitController::GetControl(Channel channel) const
{
    const float original = mOriginal ? mOriginal->GetControl(channel) : 0.0f;
    const float recovered = ClampToRange(mTime / sRocrowHitDuration, 0.0f, 1.0f);
    const float authority = Interpolate(sRocrowHitMinAuthority, 1.0f, recovered * recovered);
    switch (channel)
    {
    case CHANNEL_AILERONS:
        return ClampToRange(original * authority + sRocrowHitWobble * (1.0f - recovered) * sinf(mTime * sRocrowHitWobbleRate), -1.0f, 1.0f);
    case CHANNEL_ELEVATOR:
    case CHANNEL_RUDDER:
        return original * authority;
    case CHANNEL_SMOKE1:
    case CHANNEL_SMOKE2:
        // Centred is "on" (see RocrowGrabbedController): a short puff, then whatever the pilot had
        return mTime < sRocrowHitSmokeTime ? 0.0f : original;
    default:
        return original;
    }
}

//======================================================================================================================
void ChallengeFreeFly::StartRocrowHit(const Vector3& falconRelativeVelocity, bool fromLeft)
{
    AeroplanePhysics* physics = mAeroplane->GetPhysics();
    if (!physics)
        return;

    // Knocked along the way the falcon was going, and set rolling (the struck side dropping) and nose down
    Vector3 speedChange = falconRelativeVelocity * sRocrowHitMomentumFraction;
    const float change = speedChange.GetLength();
    if (change > sRocrowHitMaxSpeedChange)
        speedChange *= sRocrowHitMaxSpeedChange / change;
    const Transform& tm = mAeroplane->GetTransform();
    const Vector3 spin = tm.RowX() * (fromLeft ? -sRocrowHitRollKick : sRocrowHitRollKick) + tm.RowY() * sRocrowHitPitchKick;
    physics->SetVelocity(mAeroplane->GetVelocity() + speedChange, mAeroplane->GetAngularVelocity() + spin);

    // Dazed: the controls answer only weakly for a while (starting again if it was still recovering from a last one)
    if (!mRocrowHitActive)
    {
        mRocrowHitController.mOriginal = &mAeroplane->GetController();
        mAeroplane->SetController(&mRocrowHitController);
        mRocrowHitActive = true;
    }
    mRocrowHitController.mTime = 0.0f;
    mRocrowHitFlashTime = sRocrowHitFlashDuration;
    TRACE("ROCROW: the falcon hit the aeroplane - knocked by %.1fm/s, controls weakened for %.0fs",
        speedChange.GetLength(), sRocrowHitDuration);
}

//======================================================================================================================
void ChallengeFreeFly::EndRocrowHit()
{
    if (!mRocrowHitActive)
        return;
    if (&mAeroplane->GetController() == &mRocrowHitController)
        mAeroplane->SetController(mRocrowHitController.mOriginal);
    mRocrowHitController.mOriginal = nullptr;
    mRocrowHitActive = false;
}

//======================================================================================================================
void ChallengeFreeFly::UpdateRocrowCamera(float deltaTime)
{
    // Zoom the camera in when the falcon closes in on the player's aeroplane, smoothly relaxing back out again
    const float zoomTriggerDistance = 30.0f;
    const float zoomAmount = 0.35f;   // fraction the vertical FOV is narrowed by when fully zoomed in (no reframing)
    const float zoomBlendRate = 2.0f; // per second
    const float framingMargin = 2.0f; // room around the pair, so they fill about half the screen, one each side
    const float minFramingSize = 4.5f; // never closer than this many times the bigger model's radius, either side of centre
    const float aimSmoothingTime = 0.25f;   // seconds for the aim to follow the pair's midpoint
    const float widenSmoothingTime = 0.1f;  // seconds to open the shot up (quick, so nobody leaves it)...
    const float narrowSmoothingTime = 0.6f; // ... and to close it in (slow and gentle)

    const Aeroplane* falconAeroplane = nullptr;
    float closestFalconDistance = FLT_MAX;
    for (size_t i = 0 ; i != mAIControllers.size() ; ++i)
    {
        const AIControllerFalcon* falcon = dynamic_cast<const AIControllerFalcon*>(mAIControllers[i]);
        if (!falcon || !falcon->GetAeroplane())
            continue;
        const float dist = (falcon->GetAeroplane()->GetTransform().GetTrans() - mAeroplane->GetTransform().GetTrans()).GetLength();
        if (dist < closestFalconDistance)
        {
            closestFalconDistance = dist;
            falconAeroplane = falcon->GetAeroplane();
        }
    }

    // (the same in every phase, Capture included)
    const float targetZoom = (closestFalconDistance < zoomTriggerDistance) ? 1.0f : 0.0f;
    mCameraZoomFactor += (targetZoom - mCameraZoomFactor) * ClampToRange(deltaTime * zoomBlendRate, 0.0f, 1.0f);

    Camera* camera = PicaSim::GetInstance().GetMainViewport().GetCamera();
    const float baseFOV = camera->GetVerticalFOV(); // as set by PicaSim::HandleMode for the current view this frame

    // However close the aeroplane (or the falcon) comes to the camera, the picture doesn't open out into a fish-eye:
    // auto-zoom and the framings below are held to this field of view
    camera->SetMaxAutoZoomFOV(sRocrowMaxFOV);

    UpdateRocrowCaptureBlend(deltaTime);

    // Reframing only makes sense when the camera is following the player's aeroplane (the ground view with "follow"
    // on, or the chase view). From the cockpit, or while it is following some other aeroplane, it just zooms in.
    const bool followingAeroplane = camera->GetCameraTarget() == mAeroplane;
    if (!followingAeroplane || !falconAeroplane || mCameraZoomFactor < 0.001f)
    {
        mRocrowFramingValid = false;
        camera->SetVerticalFOV(followingAeroplane ? baseFOV : baseFOV * (1.0f - mCameraZoomFactor * zoomAmount));
        return;
    }

    const Vector3 cameraPos = camera->GetTransform().GetTrans();
    float planeRadius = 0.0f;
    float junk;
    const Vector3 planeTarget = mAeroplane->GetCameraTargetPosition(cameraPos, camera->GetUserData(), planeRadius, junk);
    const Vector3 planePos = mAeroplane->GetTransform().GetTrans();
    const Vector3 falconPos = falconAeroplane->GetTransform().GetTrans();
    const float falconRadius = falconAeroplane->GetGraphics() ? falconAeroplane->GetGraphics()->GetRenderBoundingRadius() : planeRadius;

    // Everything below blends in with the zoom factor, starting from exactly the normal shot of the aeroplane (its own
    // target point, radius and field of view), so the switch to and from the reframed shot can't jump
    if (!mRocrowFramingValid)
    {
        mRocrowFrameOffset = Vector3(0, 0, 0);
        mRocrowFramedFOV = baseFOV;
        mRocrowFramingValid = true;
    }

    // Aim at the midpoint of the pair, so one sits on each side of the screen. The aim follows that smoothly rather
    // than snapping to every movement of either of them.
    const Vector3 desiredOffset = ((planePos + falconPos) * 0.5f - planeTarget) * mCameraZoomFactor;
    mRocrowFrameOffset += (desiredOffset - mRocrowFrameOffset) * (1.0f - expf(-deltaTime / aimSmoothingTime));
    const Vector3 framePos = planeTarget + mRocrowFrameOffset;

    // The field of view that just fits the pair (see ComputeFramingFOV), but never wider than the view's own
    const Vector3 positions[2] = {planePos, falconPos};
    const float radii[2] = {planeRadius, falconRadius};
    const float minExtent = minFramingSize * Maximum(planeRadius, falconRadius);
    const float aspectRatio = PicaSim::GetInstance().GetMainViewport().GetAspectRatio();
    float closestDistanceToCamera = FLT_MAX;
    float framedFOV = ComputeFramingFOV(cameraPos, framePos, positions, radii, 2, framingMargin, minExtent, aspectRatio,
        closestDistanceToCamera);
    framedFOV = Minimum(framedFOV, baseFOV);

    // Close in gently, but open out quickly enough that neither of them is ever lost off the edge
    mRocrowFramedFOV = ExponentialApproach(mRocrowFramedFOV, framedFOV, deltaTime,
        framedFOV > mRocrowFramedFOV ? widenSmoothingTime : narrowSmoothingTime);

    // The radius reported to the camera drives auto-zoom, when the player has that on: make it give the same field of
    // view as the framing, so the shot is the same whatever that setting is
    const float frameDist = Maximum((framePos - cameraPos).GetLength(), 0.1f);
    const float framedRadius = FramingRadiusForFOV(mRocrowFramedFOV, frameDist, aspectRatio);

    mRocrowFramingTarget.mPosition = framePos;
    mRocrowFramingTarget.mRadius = Interpolate(planeRadius, framedRadius, mCameraZoomFactor);
    mRocrowFramingTarget.mClosestDistanceToCamera = closestDistanceToCamera;
    camera->SetCameraTarget(&mRocrowFramingTarget);
    camera->SetVerticalFOV(Interpolate(baseFOV, mRocrowFramedFOV, mCameraZoomFactor));
}

//======================================================================================================================
/// Capture, watched from the ground following the aeroplane: eases mRocrowZoneShotBlend in as it starts (and out after),
/// for the combat line the radar draws between the falcon and the aeroplane. The camera itself is left alone: it does
/// in Capture just what it does in the other phases (see UpdateRocrowCamera).
void ChallengeFreeFly::UpdateRocrowCaptureBlend(float deltaTime)
{
    const float sBlendTime = 1.2f;   // seconds to ease in or out
    Camera* camera = PicaSim::GetInstance().GetMainViewport().GetCamera();
    const bool followingAeroplane = camera->GetCameraTarget() == mAeroplane || camera->GetCameraTarget() == &mRocrowFramingTarget;
    const bool wanted = mRocrowPhase == ROCROW_PHASE_CAPTURE && !mRocrowFalling && !mRocrowLurePlane && followingAeroplane &&
        camera->GetUserData() == (void*) CAMERA_GROUND;
    mRocrowZoneShotBlend = ClampToRange(mRocrowZoneShotBlend + (wanted ? 1.0f : -1.0f) * deltaTime / sBlendTime, 0.0f, 1.0f);
}

//======================================================================================================================
void ChallengeFreeFly::Relaunched()
{
    // The player has relaunched (the relaunch button or key, or reloading the aeroplane). In ROCROW that starts a new
    // mission, and every mission opens with the intro - unless it is the intro that is playing, when relaunching is
    // how to skip it (the aeroplane has just been launched, so the mission can start straight away)
    const bool skippingIntro = IsRocrowIntroPlaying();
    FinishRocrowIntro(false);
    ResetFlight();
    if (!skippingIntro)
        StartRocrowIntro();
}

//======================================================================================================================
void ChallengeFreeFly::ResetFlight()
{
    mMaxSpeed = 0.0f;
    mOnGroundTime = 0.0f;
    mSmoothedAscentRate = 0.0f;
    mFalconRespawnPending = false;
    mCameraZoomFactor = 0.0f;
    mRocrowFramingValid = false;

    // ROCROW: the falcon starts the hunt again from behind the relaunched aeroplane, and the climb/dive/evade
    // mission starts over from the climb
    if (PicaSim::GetInstance().GetSettings().mChallengeSettings.mChallengeMode == ChallengeSettings::CHALLENGE_ROCROW)
    {
        // A new mission starts with the aeroplane's controls back to normal
        EndRocrowHit();
        mRocrowHitFlashTime = 0.0f;

        // Safety net: if a manual relaunch ever lands here mid-fall, give the aeroplane its controls back and let
        // go of it rather than leaving it permanently uncontrollable
        if (mRocrowFalling && mRocrowFallOriginalController)
            mAeroplane->SetController(mRocrowFallOriginalController);
        mRocrowFalling = false;
        mRocrowFallTime = 0.0f;
        mRocrowFallCanWin = false;
        mRocrowFallOriginalController = nullptr;
        mRocrowFallLure = nullptr;

        for (size_t i = 0 ; i != mAIControllers.size() ; ++i)
            mAIControllers[i]->Relaunched();

        mRocrowPhase = ROCROW_PHASE_CLIMB;
        mRocrowBlowInCapture = false;
        mRocrowLandedTime = 0.0f;
        mRocrowMissionTime = 0.0f;
        mRocrowScore.Reset();
        mRocrowFalconMisses = -1;
        mRocrowEvadeCountdown = 0.0f;
        mRocrowCaptureGraceRemaining = 0.0f;
        mRocrowCaptureZoneDisplayInside = false;
        mRocrowZoneCalloutTimer = sRocrowZoneCalloutInterval; // the first one as soon as the voice is free
        mRocrowZoneLastCallout = -1;
        mRocrowZoneLastCalloutDistance = 0.0f;
    }
}

//======================================================================================================================
void ChallengeFreeFly::Init(Aeroplane* aeroplane, LoadingScreenHelper* loadingScreen)
{
    TRACE_METHOD_ONLY(ONCE_2);
    mAeroplane = aeroplane;
    RenderManager::GetInstance().RegisterRenderGxObject(this, 0);
    mNeedToCacheText = true;
    mRocrowClimbCompleteSound = nullptr;
    mRocrowEvadeStartSound = nullptr;
    mRocrowCaptureStartSound = nullptr;
    for (int i = 0 ; i != 5 ; ++i)
        mRocrowCountSounds[i] = nullptr;
    for (int i = 0 ; i != sNumRocrowZoneSounds ; ++i)
        mRocrowZoneSounds[i] = nullptr;
    for (int i = 0 ; i != sNumRocrowHitSounds ; ++i)
        mRocrowHitSounds[i] = nullptr;
    mRocrowVoiceChannel = -1;
    mTestAutopilotEnabled = getenv("PICASIM_TEST_AUTOPILOT") != nullptr;

    ResetFlight();

    const GameSettings& gs = PicaSim::GetInstance().GetSettings();
    const AIControllersSettings& aics = gs.mAIControllersSettings;

    int numAIControllers = 0;

    // ROCROW: a single falcon hunts the player, whatever the user's AI settings are
    if (gs.mChallengeSettings.mChallengeMode == ChallengeSettings::CHALLENGE_ROCROW)
    {
        // Spoken call-outs, one per mission moment, normalised so they're clearly audible over the wind/engine
        mRocrowClimbCompleteSound = AudioManager::GetInstance().LoadSound("SystemData/Audio/RocrowClimbComplete22050Mono.raw", 22050, false, false, true);
        mRocrowEvadeStartSound = AudioManager::GetInstance().LoadSound("SystemData/Audio/RocrowEvadeStart22050Mono.raw", 22050, false, false, true);
        mRocrowCaptureStartSound = AudioManager::GetInstance().LoadSound("SystemData/Audio/RocrowCaptureStart22050Mono.raw", 22050, false, false, true);
        bool haveVoiceSound = false;
        for (int i = 0 ; i != 5 ; ++i)
        {
            char file[64];
            snprintf(file, sizeof(file), "SystemData/Audio/RocrowCount%d_22050Mono.raw", i + 1);
            mRocrowCountSounds[i] = AudioManager::GetInstance().LoadSound(file, 22050, false, false, true);
            haveVoiceSound = haveVoiceSound || mRocrowCountSounds[i];
        }
        for (int i = 0 ; i != sNumRocrowZoneSounds ; ++i)
        {
            char file[64];
            GetRocrowZoneSoundFile(i, file, sizeof(file));
            mRocrowZoneSounds[i] = AudioManager::GetInstance().LoadSound(file, 22050, false, false, true);
            haveVoiceSound = haveVoiceSound || mRocrowZoneSounds[i];
        }
        for (int i = 0 ; i != sNumRocrowHitSounds ; ++i)
        {
            char file[64];
            snprintf(file, sizeof(file), "SystemData/Audio/RocrowHit%d_22050Mono.raw", i + 1);
            mRocrowHitSounds[i] = AudioManager::GetInstance().LoadSound(file, 22050, false, false, true);
            haveVoiceSound = haveVoiceSound || mRocrowHitSounds[i];
        }
        mHitBurst = std::make_unique<HitBurst>();
        if (!mHitBurst->Init())
            mHitBurst.reset();
        if (mRocrowClimbCompleteSound || mRocrowEvadeStartSound || mRocrowCaptureStartSound || haveVoiceSound)
            mRocrowVoiceChannel = AudioManager::GetInstance().AllocateSoundChannel(1.0f, false);

        // If the player's aeroplane tows a lure, the lure goes first (it needs the player) and the falcon hunts it
        AIControllerLure* lure = nullptr;
        if (!gs.mAeroplaneSettings.mLureName.empty())
        {
            mLureSetting = AIControllersSettings::AIControllerSetting(gs.mAeroplaneSettings.mLureName);
            mLureSetting.mIncludeInCameraViews = false;
            lure = new AIControllerLure(mLureSetting, 0);
            if (lure->Init(loadingScreen))
            {
                mAIControllers.push_back(lure);
            }
            else
            {
                delete lure;
                lure = nullptr;
            }
        }

        // The falcon the player chose to hunt with (see SelectFalconSpecies in Main.cpp)
        const Options::FalconSpecies species = gs.mOptions.mFalconSpecies;
        mFalconSetting = AIControllersSettings::AIControllerSetting(AIControllerFalcon::GetSettingsFile(species));
        AIControllerFalcon* falcon = new AIControllerFalcon(mFalconSetting, 1);
        falcon->SetSpecies(species);
        if (lure)
            falcon->SetPrey(lure->GetAeroplane());
        if (falcon->Init(loadingScreen))
            mAIControllers.push_back(falcon);
        else
            delete falcon;

        mRocrowLurePlane = lure != nullptr;

        // The opening scene, built now under the loading screen and then played at the start of every mission - but
        // only played now the first time the mission is loaded, not again just for changing the settings
        // (the lure plane mode has its own, with the aeroplane taking off towing its lure)
        mRocrowIntro = std::make_unique<RocrowIntro>();
        if (!mRocrowIntro->Init(loadingScreen, lure != nullptr))
        {
            TRACE("ROCROW intro could not be loaded - the missions will start straight away");
            mRocrowIntro.reset();
        }
        if (!mRocrowIntroPlayed)
            StartRocrowIntro();
        return;
    }

    while (numAIControllers < gs.mOptions.mFreeFlightMaxAI)
    {
        bool gotOne = false;
        for (size_t i = 0 ; i != aics.mAIControllers.size() && numAIControllers < gs.mOptions.mFreeFlightMaxAI; ++i)
        {
            const AIControllersSettings::AIControllerSetting& aic = aics.mAIControllers[i];

            bool available = true;
            AeroplaneSettings as;
            if (!as.LoadFromFile(aic.mAeroplaneFile.c_str()))
            {
                available = false;
            }

            AIController* controller = 0;
            if (available)
            {
                switch (as.mAIType)
                {
                case AeroplaneSettings::AITYPE_GLIDER:
                    controller = new AIControllerGlider(aic, numAIControllers);
                    break;
                case AeroplaneSettings::AITYPE_FALCON:
                    controller = new AIControllerFalcon(aic, numAIControllers);
                    break;
                case AeroplaneSettings::AITYPE_POWERED:
                    controller = new AIControllerPowered(aic, numAIControllers);
                    break;
                default:
                    break;
                }
            }
            if (controller)
            {
                if (controller->Init(loadingScreen))
                {
                    mAIControllers.push_back(controller);

                    ++numAIControllers;
                    gotOne = true;
                }
                else
                {
                    delete controller;
                }
            }
        }

        if (!gotOne)
            break;

        if (!aics.mCreateMaxNumControllers)
            break;
    }
}

//======================================================================================================================
void ChallengeFreeFly::Reset()
{
    for (size_t i = 0 ; i != mAIControllers.size() ; ++i)
    {
        AIController* aic = mAIControllers[i];
        aic->Reset();
    }
}

//======================================================================================================================
void ChallengeFreeFly::Terminate()
{
    TRACE_METHOD_ONLY(ONCE_2);
    RenderManager::GetInstance().UnregisterRenderGxObject(this, 0);

    // Give the player's aeroplane and the camera back if the intro was still playing, and its own controls if it was
    // still dazed by a blow
    FinishRocrowIntro(false);
    EndRocrowHit();
    if (mRocrowIntro)
    {
        mRocrowIntro->Terminate();
        mRocrowIntro.reset();
    }

    // Never leave the camera pointing at our framing target once we're gone
    Camera* camera = PicaSim::GetInstance().GetMainViewport().GetCamera();
    if (camera->GetCameraTarget() == &mRocrowFramingTarget)
        camera->SetCameraTarget(0);

    while (!mAIControllers.empty())
    {
        AIController* controller = mAIControllers.back();
        controller->Terminate();
        delete controller;
        mAIControllers.pop_back();
    }

    if (mRocrowVoiceChannel != -1)
        AudioManager::GetInstance().ReleaseSoundChannel(mRocrowVoiceChannel);
    if (mRocrowClimbCompleteSound)
        AudioManager::GetInstance().UnloadSound(mRocrowClimbCompleteSound);
    if (mRocrowEvadeStartSound)
        AudioManager::GetInstance().UnloadSound(mRocrowEvadeStartSound);
    if (mRocrowCaptureStartSound)
        AudioManager::GetInstance().UnloadSound(mRocrowCaptureStartSound);
    for (int i = 0 ; i != 5 ; ++i)
    {
        if (mRocrowCountSounds[i])
            AudioManager::GetInstance().UnloadSound(mRocrowCountSounds[i]);
    }
    for (int i = 0 ; i != sNumRocrowZoneSounds ; ++i)
    {
        if (mRocrowZoneSounds[i])
            AudioManager::GetInstance().UnloadSound(mRocrowZoneSounds[i]);
        mRocrowZoneSounds[i] = nullptr;
    }
    for (int i = 0 ; i != sNumRocrowHitSounds ; ++i)
    {
        if (mRocrowHitSounds[i])
            AudioManager::GetInstance().UnloadSound(mRocrowHitSounds[i]);
        mRocrowHitSounds[i] = nullptr;
    }
    mHitBurst.reset();
}

//======================================================================================================================
Challenge::ChallengeResult ChallengeFreeFly::UpdateChallenge(float deltaTime)
{
    Challenge::UpdateChallenge(deltaTime);

    GameSettings& gs = PicaSim::GetInstance().GetSettings();

    if (gs.mChallengeSettings.mChallengeMode == ChallengeSettings::CHALLENGE_ROCROW)
    {
        // The player has just been relaunched automatically - after a crash, or once a mission's win or loss has been
        // shown (the CHALLENGE_RELAUNCH returned below): a new mission. PicaSim.cpp only repositions the aeroplane for
        // that, it doesn't call ChallengeFreeFly::Relaunched(), so the falcon's restart and the mission's reset happen
        // here - and, as for every new mission, the intro.
        if (mFalconRespawnPending)
        {
            ResetFlight();
            StartRocrowIntro();
        }

        // The opening scene plays before anything else: the player's aeroplane waits, held out of sight where it was
        // launched, the zoom inset stays off (it would show the empty sky where the aeroplane waits) and the mission
        // doesn't start until it's over
        if (IsRocrowIntroPlaying())
        {
            mAeroplane->SetTransform(mRocrowIntroAeroplaneTM, Vector3(0, 0, 0), Vector3(0, 0, 0));
            PicaSim::GetInstance().GetZoomViewport().Enable(false);
            if (!mRocrowIntro->Update(deltaTime))
                FinishRocrowIntro(true);
            return CHALLENGE_CONTINUE;
        }
        // Between plays its aeroplane is kept parked, out of sight, in the pilot's hand
        if (mRocrowIntro)
            mRocrowIntro->Park();

        if (mRocrowFalling)
        {
            // Grabbed and falling together, out of control, until they land - only then does where they came down
            // decide the win (inside the runway's airfence) or the loss (outside it), unless the grab happened
            // during Evade, which is always a loss (see StartRocrowFall). The safety cap means a fall
            // can never soft-lock the mission if it somehow never settles - it is only a backstop, set well beyond
            // any real fall, so the pair are always seen all the way down to the ground.
            const float rocrowMaxFallTime = 40.0f;
            const float rocrowLandedContactTime = 0.5f;

            // Keep the zoomed shot framing the pair all the way down - or, when it's the lure that falls (with the
            // aeroplane flying on), watch the lure and the falcon on it come down instead of the aeroplane
            if (mRocrowFallLure)
                PicaSim::GetInstance().GetMainViewport().GetCamera()->SetCameraTarget(mRocrowFallLure);
            else
                UpdateRocrowCamera(deltaTime);

            // Landed means touching the ground (or the fence, or anything else) for a moment - but not the falcon
            // gripping the aeroplane, which is in contact with it the whole way down and used to end the fall in
            // mid-air (the aeroplane's own GetContactTime counts every contact, so it can't be used here)
            mRocrowFallTime += deltaTime;
            const AeroplanePhysics* falconPhysics = nullptr;
            for (size_t i = 0 ; i != mAIControllers.size() && !falconPhysics ; ++i)
            {
                const AIControllerFalcon* falcon = dynamic_cast<const AIControllerFalcon*>(mAIControllers[i]);
                if (falcon && falcon->GetAeroplane())
                    falconPhysics = falcon->GetAeroplane()->GetPhysics();
            }
            const Aeroplane* fallen = mRocrowFallLure ? mRocrowFallLure : mAeroplane;
            if (fallen->GetPhysics()->IsInContactIgnoring(falconPhysics))
                mRocrowGroundContactTime += deltaTime;
            else
                mRocrowGroundContactTime = 0.0f;
            const bool landed = mRocrowGroundContactTime > rocrowLandedContactTime;
            if (landed || mRocrowFallTime > rocrowMaxFallTime)
            {
                if (mRocrowFallOriginalController)
                    mAeroplane->SetController(mRocrowFallOriginalController);
                mRocrowFallOriginalController = nullptr;
                for (size_t i = 0 ; i != mAIControllers.size() ; ++i)
                {
                    AIControllerFalcon* falcon = dynamic_cast<AIControllerFalcon*>(mAIControllers[i]);
                    if (falcon)
                        falcon->SetGrabbedOntoPrey(false);
                }

                // (the lure plane mode's lure wins wherever it comes down)
                const bool win = mRocrowFallCanWin &&
                    (mRocrowFallLure || RocrowInsideAirfence(mAeroplane->GetTransform().GetTrans()));
                mRocrowFallLure = nullptr;
                ShowRocrowResult(win);

                mRocrowFalling = false;
                mFalconRespawnPending = true;
                return CHALLENGE_RELAUNCH;
            }
            return CHALLENGE_CONTINUE;
        }

        // The test pilot (PICASIM_TEST_AUTOPILOT), flying the mission by itself: put in charge of the aeroplane
        // whenever nothing else has taken it over (a blow wraps whatever is flying it, and gives it back)
        if (mTestAutopilotEnabled)
        {
            const Vector3 observerPos = PicaSim::GetInstance().GetObserver().GetTransform().GetTrans();
            if (!mRocrowHitActive && &mAeroplane->GetController() != &mTestAutopilot)
                mAeroplane->SetController(&mTestAutopilot);
            mTestAutopilot.Update(deltaTime, *mAeroplane, (int) mRocrowPhase, sRocrowFenceCentre, observerPos);
            mTestAutopilotTraceTimer += deltaTime;
            if (mTestAutopilotTraceTimer > 1.0f)
            {
                mTestAutopilotTraceTimer = 0.0f;
                float falconDistance = -1.0f, falconAltitude = -1.0f;
                for (size_t i = 0 ; i != mAIControllers.size() ; ++i)
                {
                    const AIControllerFalcon* falcon = dynamic_cast<const AIControllerFalcon*>(mAIControllers[i]);
                    if (falcon && falcon->GetAeroplane())
                    {
                        falconDistance = (falcon->GetAeroplane()->GetTransform().GetTrans() - mAeroplane->GetTransform().GetTrans()).GetLength();
                        falconAltitude = falcon->GetAeroplane()->GetTransform().GetTrans().z - observerPos.z;
                    }
                }
                const Vector3 p = mAeroplane->GetTransform().GetTrans();
                TRACE("TESTPILOT t %.0f points %d phase %d pos %.0f %.0f alt %.1f speed %.1f falcon %.1f falconalt %.1f", mRocrowMissionTime, mRocrowScore.GetPoints(),
                    (int) mRocrowPhase, p.x, p.y, p.z - observerPos.z, mAeroplane->GetVelocity().GetLength(), falconDistance, falconAltitude);
            }
        }

        // Climb/dive/evade mission: climb to mRocrowClimbAltitude, dive down to mRocrowDiveAltitude, then evade
        // for mRocrowEvadeDuration seconds before the phase changes to Capture, where being caught is the
        // successful end of the mission rather than a game over
        const float rocrowClimbAltitude = sRocrowClimbAltitude;
        const float rocrowDiveAltitude = sRocrowDiveAltitude;
        const float rocrowEvadeDuration = sRocrowEvadeDuration;
        // No stand-off any more: the last five seconds of Evade are counted down out loud instead, and the falcon
        // attacks as Capture starts, with "Dejate atrapar"
        const float rocrowCaptureGraceDuration = 0.0f;

        const float altitude = mAeroplane->GetTransform().GetTrans().z - PicaSim::GetInstance().GetObserver().GetTransform().GetTrans().z;
        mRocrowMissionTime += deltaTime;

        // Recovering from a blow (see StartRocrowHit)
        mRocrowHitFlashTime = Maximum(mRocrowHitFlashTime - deltaTime, 0.0f);
        if (mRocrowHitActive)
        {
            mRocrowHitController.mTime += deltaTime;
            if (mRocrowHitController.mTime >= sRocrowHitDuration)
            {
                // (a blow that ends in a catch never gets here: the fall puts the controller aside first)
                mRocrowScore.AddBlowSurvived();
                EndRocrowHit();
            }
        }

        // The climb is the falcon's: it is the falcon that has to be brought up to the height (the aeroplane has to go
        // up first, to take it there - it follows the aeroplane's line)
        const AIControllerFalcon* huntingFalcon = FindRocrowFalcon(mAIControllers, mRocrowLurePlane);
        const float climbHeight = huntingFalcon ?
            huntingFalcon->GetAeroplane()->GetTransform().GetTrans().z - PicaSim::GetInstance().GetObserver().GetTransform().GetTrans().z :
            altitude;

        switch (mRocrowPhase)
        {
        case ROCROW_PHASE_CLIMB:
            if (climbHeight >= rocrowClimbAltitude)
            {
                if (mRocrowLurePlane)
                {
                    // The lure plane mode: up at the climb height, the falcon comes for the lure at once
                    mRocrowPhase = ROCROW_PHASE_CAPTURE;
                    mRocrowCaptureGraceRemaining = rocrowCaptureGraceDuration;
                    PlayRocrowVoice(mRocrowCaptureStartSound);
                }
                else
                {
                    mRocrowPhase = ROCROW_PHASE_DIVE;
                    PlayRocrowVoice(mRocrowClimbCompleteSound);
                }
            }
            break;
        case ROCROW_PHASE_DIVE:
            if (altitude <= rocrowDiveAltitude)
            {
                mRocrowPhase = ROCROW_PHASE_EVADE;
                mRocrowEvadeCountdown = rocrowEvadeDuration;
                PlayRocrowVoice(mRocrowEvadeStartSound);
            }
            break;
        case ROCROW_PHASE_EVADE:
        {
            // Count the last five seconds of Evade down out loud, in step with the countdown on screen (which rounds
            // up, see GxRender) - "Cinco" as it shows 5, through to "Uno" - then "Dejate atrapar" at zero, just as
            // Capture starts and the falcon comes for them
            const float previousCountdown = mRocrowEvadeCountdown;
            mRocrowEvadeCountdown -= deltaTime;
            for (int count = 5 ; count >= 1 ; --count)
            {
                if (previousCountdown > count && mRocrowEvadeCountdown <= count)
                    PlayRocrowVoice(mRocrowCountSounds[count - 1]);
            }
            if (mRocrowEvadeCountdown <= 0.0f)
            {
                mRocrowEvadeCountdown = 0.0f;
                mRocrowPhase = ROCROW_PHASE_CAPTURE;
                mRocrowCaptureGraceRemaining = rocrowCaptureGraceDuration;
                PlayRocrowVoice(mRocrowCaptureStartSound);
            }
            break;
        }
        case ROCROW_PHASE_CAPTURE:
            mRocrowCaptureGraceRemaining = Maximum(mRocrowCaptureGraceRemaining - deltaTime, 0.0f);
            break;
        }

        // Capture: say out loud how far the aeroplane is from the zone that decides a win - at most every
        // sRocrowZoneCalloutInterval seconds, and only once it has changed by sRocrowZoneCalloutChange (but always
        // straight away on getting inside it, or leaving it), never over another call-out (e.g. "Dejate atrapar")
        if (mRocrowPhase == ROCROW_PHASE_CAPTURE && !mRocrowFalling && !mRocrowLurePlane)
        {
            mRocrowZoneCalloutTimer += deltaTime;
            const float zoneDistance = RocrowDistanceToAirfence(mAeroplane->GetTransform().GetTrans());
            const int sound = GetRocrowZoneSoundIndex(zoneDistance);
            const bool insideChanged = (sound == sRocrowZoneSoundInside) != (mRocrowZoneLastCallout == sRocrowZoneSoundInside);
            const bool changed = sound != mRocrowZoneLastCallout && (mRocrowZoneLastCallout < 0 || insideChanged ||
                fabsf(zoneDistance - mRocrowZoneLastCalloutDistance) >= sRocrowZoneCalloutChange);
            if (changed && mRocrowZoneCalloutTimer >= sRocrowZoneCalloutInterval && mRocrowZoneSounds[sound] &&
                mRocrowVoiceChannel != -1 && !AudioManager::GetInstance().IsSoundPlayingOnChannel(mRocrowVoiceChannel))
            {
                PlayRocrowVoice(mRocrowZoneSounds[sound]);
                mRocrowZoneCalloutTimer = 0.0f;
                mRocrowZoneLastCallout = sound;
                mRocrowZoneLastCalloutDistance = zoneDistance;
            }
        }

        // Tell the falcon(s) the phase: it chases the same way in all of them, but reaching the aeroplane in Capture is
        // the catch the pilot is after, and before it a blow or the end - see AIControllerFalcon::MissionPhase.
        // Capture holds at Evade strength for its first
        // rocrowCaptureGraceDuration seconds rather than switching to the guaranteed-catch behaviour immediately:
        // the falcon was already hunting at full strength throughout Evade, so without this brief stand-off it can
        // be right on the aeroplane's tail the instant Capture starts, catching it before the pilot has any real
        // chance to fly onto (or away from) the runway - which is also the only window where the radar's landing
        // guide (see FalconRadar::SetCaptureGuide) actually has time to be seen and acted on.
        AIControllerFalcon::MissionPhase falconMissionPhase = AIControllerFalcon::MISSION_EVADE;
        switch (mRocrowPhase)
        {
        case ROCROW_PHASE_CLIMB: falconMissionPhase = AIControllerFalcon::MISSION_CLIMB; break;
        case ROCROW_PHASE_DIVE: falconMissionPhase = AIControllerFalcon::MISSION_DIVE; break;
        case ROCROW_PHASE_EVADE: falconMissionPhase = AIControllerFalcon::MISSION_EVADE; break;
        case ROCROW_PHASE_CAPTURE:
            falconMissionPhase = mRocrowCaptureGraceRemaining > 0.0f ? AIControllerFalcon::MISSION_EVADE : AIControllerFalcon::MISSION_CAPTURE;
            break;
        }

        // The falcon's mission is to touch the aeroplane. Caught during Evade/Capture, it grabs on and they fall
        // together (see mRocrowFalling above) - the outcome is then decided when they land, not this instant, using its
        // own exact (zero-margin) airfence check. The radar light below uses this hysteresis-smoothed value instead
        // - flying right along the fence line would otherwise flip the exact check, and so the light, every frame.
        // The radar's guide is about where the pair would come down if caught now, not where the aeroplane is - that's
        // what decides the outcome, and with the aeroplane's forward speed it can be some way ahead.
        const float lightHysteresis = 1.5f; // metres either side of the fence line where the light holds its state
        const Vector3 predictedLanding = RocrowPredictGrabLanding(*mAeroplane);
        mRocrowCaptureZoneDisplayInside = RocrowInsideAirfence(predictedLanding,
            mRocrowCaptureZoneDisplayInside ? lightHysteresis : -lightHysteresis);
        const bool landingInside = mRocrowCaptureZoneDisplayInside;

        // The points go by what the falcon hunts: the aeroplane itself or, in the lure plane mode, the lure it tows
        const Aeroplane* scoreTarget = mAeroplane;
        for (size_t i = 0 ; i != mAIControllers.size() ; ++i)
        {
            const AIControllerLure* lure = dynamic_cast<const AIControllerLure*>(mAIControllers[i]);
            if (lure && lure->GetAeroplane())
                scoreTarget = lure->GetAeroplane();
        }
        const bool scoringLure = scoreTarget != mAeroplane;
        float scoreFalconDistance = -1.0f; // the closest falcon that is after it
        for (size_t i = 0 ; i != mAIControllers.size() ; ++i)
        {
            AIControllerFalcon* falcon = dynamic_cast<AIControllerFalcon*>(mAIControllers[i]);
            if (!falcon)
                continue;

            if (falcon->IsHuntingLure() == scoringLure && falcon->GetAeroplane())
            {
                const float distance = (falcon->GetAeroplane()->GetTransform().GetTrans() - scoreTarget->GetTransform().GetTrans()).GetLength();
                if (scoreFalconDistance < 0.0f || distance < scoreFalconDistance)
                    scoreFalconDistance = distance;
                // A pass that missed it by a hair scores (the first look at the count, at the start of a mission,
                // only takes note of it)
                const int misses = falcon->GetNumMisses();
                if (mRocrowFalconMisses >= 0 && misses > mRocrowFalconMisses)
                    mRocrowScore.AddMiss(falcon->GetLastMissDistance());
                mRocrowFalconMisses = misses;
            }

            falcon->SetMissionPhase(falconMissionPhase);

            // Struck too fast to take hold: a blow, not a catch - the mission goes on, with the aeroplane knocked about
            // (only if it was the aeroplane it struck, not a lure it tows)
            if (falcon->HasHitPrey())
            {
                if (!falcon->IsHuntingLure())
                {
                    StartRocrowHit(falcon->GetHitRelativeVelocity(), falcon->GetHitFromLeft());
                    if (mRocrowPhase == ROCROW_PHASE_CAPTURE && !mRocrowLurePlane)
                        mRocrowBlowInCapture = true;
                    // Feathers fly, and the voice says so - but not over the countdown at the end of Evade
                    if (mHitBurst)
                        mHitBurst->Burst(falcon->GetHitPosition(), mAeroplane->GetVelocity());
                    const bool counting = mRocrowPhase == ROCROW_PHASE_EVADE && mRocrowEvadeCountdown <= 5.6f;
                    if (!counting)
                    {
                        int sound = rand() % sNumRocrowHitSounds;
                        if (sound == mRocrowLastHitSound)
                            sound = (sound + 1) % sNumRocrowHitSounds;
                        mRocrowLastHitSound = sound;
                        PlayRocrowVoice(mRocrowHitSounds[sound]);
                    }
                }
                falcon->ClearHit();
            }

            if (falcon->HasCaughtPrey())
            {
                falcon->ClearCaught();

                // The lure plane mode, in Capture: the lure comes off and falls with the falcon on it - a win
                if (mRocrowLurePlane && mRocrowPhase == ROCROW_PHASE_CAPTURE && falcon->IsHuntingLure())
                {
                    for (size_t j = 0 ; j != mAIControllers.size() ; ++j)
                    {
                        AIControllerLure* lure = dynamic_cast<AIControllerLure*>(mAIControllers[j]);
                        if (lure && lure->GetAeroplane())
                        {
                            StartRocrowLureFall(falcon, lure->GetAeroplane());
                            return CHALLENGE_CONTINUE;
                        }
                    }
                }

                // Caught during Evade or Capture: the falcon grabs on and they fall together, trailing smoke, exactly
                // the same way in both - but only a Capture grab can still end in a win (see StartRocrowFall)
                if (mRocrowPhase == ROCROW_PHASE_EVADE || mRocrowPhase == ROCROW_PHASE_CAPTURE)
                {
                    StartRocrowFall(falcon, mRocrowPhase == ROCROW_PHASE_CAPTURE);
                    return CHALLENGE_CONTINUE;
                }

                ShowRocrowResult(false);

                mFalconRespawnPending = true;
                return CHALLENGE_RELAUNCH;
            }

            // NB: this used to be gated on "!falcon->IsHuntingLure()" as well, which meant that for any ROCROW
            // aeroplane that tows a lure (e.g. RocrowCessna - see mLureName in its settings) the mission timer, and
            // now the airfence light, were silently never shown at all: the falcon still hunts the lure, but the
            // mission's win/loss and the radar are both about the aeroplane, regardless of what the falcon is
            // chasing, and there is only ever one falcon/radar in ROCROW - so that condition had no valid case to
            // guard against and just turned this whole block off for that aeroplane.
            if (falcon->GetRadar())
            {
                falcon->GetRadar()->SetMissionTime(true, mRocrowMissionTime);
                falcon->GetRadar()->SetScore(mRocrowScore.GetPoints(), mRocrowScore.GetRecentGain());
                falcon->GetRadar()->SetHitFlash(mRocrowHitFlashTime / sRocrowHitFlashDuration);
                falcon->GetRadar()->SetCombatLine(mRocrowZoneShotBlend);

                // The wind gauge beside the radar (in place of the windsock): the wind where the aeroplane is, as seen
                // on the screen - forward is up it
                {
                    const Transform cameraTM = PicaSim::GetInstance().GetMainViewport().GetCamera()->GetTransform();
                    const Vector3 wind = Environment::GetInstance().GetWindAtPosition(mAeroplane->GetTransform().GetTrans(),
                        Environment::WIND_TYPE_SMOOTH | Environment::WIND_TYPE_GUSTY);
                    const float upScreen = wind.Dot(cameraTM.RowX());
                    const float rightScreen = -wind.Dot(cameraTM.RowY());
                    const float horizontal = sqrtf(wind.x * wind.x + wind.y * wind.y);
                    falcon->GetRadar()->SetWind(true, atan2f(rightScreen, upScreen), horizontal);
                }
                // (the lure plane mode has two steps: the climb, then the capture)
                if (mRocrowLurePlane)
                    falcon->GetRadar()->SetMissionPhase((int) mRocrowPhase, mRocrowPhase == ROCROW_PHASE_CAPTURE ? 1 : 0, 2);
                else
                    falcon->GetRadar()->SetMissionPhase((int) mRocrowPhase, (int) mRocrowPhase, 4);
                // The radar light only makes sense once the mission is down to "will the next touch count?" -
                // i.e. Capture phase, where being caught inside/outside the airfence decides a win or a
                // disqualification
                // (none of the zone in the lure plane mode, where the lure wins wherever it is caught)
                falcon->GetRadar()->SetCaptureGuide(mRocrowPhase == ROCROW_PHASE_CAPTURE && !mRocrowLurePlane, landingInside, predictedLanding,
                    sRocrowFenceCentre, sRocrowFenceHalfLength, sRocrowFenceHalfWidth);
                // ... and the zone itself all through the mission, faintly, so the flight can be planned round it
                falcon->GetRadar()->SetShowZone(!mRocrowLurePlane);
                // The marker over the zone on the screen: throughout Capture, and faintly already during the spoken
                // countdown before it, so the pilot can head that way in time
                const float zoneMarkerStrength = mRocrowLurePlane ? 0.0f : mRocrowPhase == ROCROW_PHASE_CAPTURE ? 1.0f :
                    (mRocrowPhase == ROCROW_PHASE_EVADE && mRocrowEvadeCountdown <= 5.0f ? 0.5f : 0.0f);
                falcon->GetRadar()->SetZoneMarker(zoneMarkerStrength, RocrowDistanceToAirfence(mAeroplane->GetTransform().GetTrans()));
            }
        }

        // Capture, after a blow: the aeroplane may be let down on to the ground rather than caught in the air - a win
        // if it comes down inside the runway's airfence (where the falcon takes it), a loss if it comes down outside
        if (mRocrowBlowInCapture && mRocrowPhase == ROCROW_PHASE_CAPTURE && !mRocrowLurePlane)
        {
            const AeroplanePhysics* falconPhysics = huntingFalcon ? huntingFalcon->GetAeroplane()->GetPhysics() : nullptr;
            if (mAeroplane->GetPhysics()->IsInContactIgnoring(falconPhysics))
                mRocrowLandedTime += deltaTime;
            else
                mRocrowLandedTime = 0.0f;
            if (mRocrowLandedTime > sRocrowLandedContactTime)
            {
                ShowRocrowResult(RocrowInsideAirfence(mAeroplane->GetTransform().GetTrans()));
                mRocrowBlowInCapture = false;
                mRocrowLandedTime = 0.0f;
                mFalconRespawnPending = true;
                return CHALLENGE_RELAUNCH;
            }
        }

        mRocrowScore.Update(deltaTime, scoreFalconDistance, -scoreTarget->GetVelocity().z);

        UpdateRocrowCamera(deltaTime);
    }

    // TODO better metric for this
    float speed = mAeroplane->GetVelocity().GetLength();
    bool touching = mAeroplane->GetPhysics()->GetContactTime() > 0.0f;

    if (mAeroplane->GetLaunchMode() == Aeroplane::LAUNCHMODE_AEROTOW)
        touching = false;

    if (speed > mMaxSpeed)
        mMaxSpeed = speed;

    if (speed < 1.0f && touching)
        mOnGroundTime += deltaTime;
    else
        mOnGroundTime = 0.0f;

    if (mOnGroundTime > gs.mAeroplaneSettings.mRelaunchTime && gs.mAeroplaneSettings.mRelaunchWhenStationary)
    {
        mOnGroundTime = 0.0f;
        mFalconRespawnPending = true; // ROCROW: the lure and the falcon start again once the aeroplane has relaunched
        return CHALLENGE_RELAUNCH;
    }

    if (mAeroplane->GetCrashed() && mOnGroundTime > gs.mAeroplaneSettings.mRelaunchTime)
    {
        mOnGroundTime = 0.0f;
        mFalconRespawnPending = true; // ROCROW: the lure and the falcon start again once the aeroplane has relaunched
        return CHALLENGE_RELAUNCH;
    }

    return CHALLENGE_CONTINUE;
}

//======================================================================================================================
const char* GetSpeedUnitText(const Options& options)
{
    switch (options.mFreeFlightUnits)
    {
    case Options::UNITS_MPS:
    default:
        return "m/s";
    case Options::UNITS_KPH:
        return "km/h";
    case Options::UNITS_MPH:
        return "mph";
    }
}

//======================================================================================================================
const float GetSpeed(const Options& options, float speed)
{
    switch (options.mFreeFlightUnits)
    {
    case Options::UNITS_MPS:
    default:
        return speed;
    case Options::UNITS_KPH:
        return speed * 3.6f;
    case Options::UNITS_MPH:
        return speed * 2.23693629f; // to mph
    }
}

//======================================================================================================================
const char* GetAscentRateUnitText(const Options& options)
{
    switch (options.mFreeFlightUnits)
    {
    case Options::UNITS_MPS:
    case Options::UNITS_KPH:
    default:
        return "m/s";
    case Options::UNITS_MPH:
        return "ft/s";
    }
}

//======================================================================================================================
const float GetAscentRate(const Options& options, float speed)
{
    switch (options.mFreeFlightUnits)
    {
    case Options::UNITS_MPS:
    case Options::UNITS_KPH:
    default:
        return speed;
    case Options::UNITS_MPH:
        return speed * 3.2808399f; // to ft/s
    }
}

//======================================================================================================================
const char* GetDistanceUnitText(const Options& options)
{
    switch (options.mFreeFlightUnits)
    {
    case Options::UNITS_MPS:
    case Options::UNITS_KPH:
    default:
        return "m";
    case Options::UNITS_MPH:
        return "ft";
    }
}

//======================================================================================================================
const float GetDistance(const Options& options, float distance)
{
    switch (options.mFreeFlightUnits)
    {
    case Options::UNITS_MPS:
    case Options::UNITS_KPH:
    default:
        return distance;
    case Options::UNITS_MPH:
        return distance * 3.2808399f; // to feet
    }
}

//======================================================================================================================
void ChallengeFreeFly::GxRender(int renderLevel, DisplayConfig& displayConfig)
{
    TRACE_METHOD_ONLY(ONCE_2);
    const GameSettings& gs = PicaSim::GetInstance().GetSettings();
    const Options& options = gs.mOptions;

    // FalconryRC: of the free-flight readouts, only the height - which the mission is all about - and the countdown
    // to Capture. The falcon's radar draws both on cards of its own, with the rest of the HUD (see FalconRadar) -
    // handed them here, every frame, so they are never out of date (and hidden during the intro).
    const bool rocrowHeightOnly = gs.mChallengeSettings.mChallengeMode == ChallengeSettings::CHALLENGE_ROCROW;
    bool rocrowRadarDrawsReadouts = false;
    if (rocrowHeightOnly)
    {
        const bool intro = IsRocrowIntroPlaying();
        const float height = mAeroplane->GetTransform().GetTrans().z - PicaSim::GetInstance().GetObserver().GetTransform().GetTrans().z;
        const Vector3 wind = Environment::GetInstance().GetWindAtPosition(mAeroplane->GetTransform().GetTrans(),
            Environment::WIND_TYPE_SMOOTH | Environment::WIND_TYPE_GUSTY);
        const float airspeed = (mAeroplane->GetVelocity() - wind).GetLength();
        for (size_t i = 0 ; i != mAIControllers.size() ; ++i)
        {
            const AIControllerFalcon* falcon = dynamic_cast<const AIControllerFalcon*>(mAIControllers[i]);
            if (!falcon || !falcon->GetRadar())
                continue;
            rocrowRadarDrawsReadouts = true;
            // (a crashed aeroplane has the crash text in the height's place, below)
            falcon->GetRadar()->SetHeight(!intro && !mAeroplane->GetCrashFlags(), height, GetDistance(options, height),
                GetDistanceUnitText(options), mAeroplane->GetVelocity().z);
            falcon->GetRadar()->SetAirspeed(airspeed, GetSpeed(options, airspeed), GetSpeedUnitText(options));
            const float falconHeight = falcon->GetAeroplane()->GetTransform().GetTrans().z - PicaSim::GetInstance().GetObserver().GetTransform().GetTrans().z;
            falcon->GetRadar()->SetFalconHeight(!intro && falcon->IsHuntingLure() == mRocrowLurePlane, falconHeight,
                GetDistance(options, falconHeight));
            falcon->GetRadar()->SetHeightMarks(sRocrowClimbAltitude, mRocrowLurePlane ? 0.0f : sRocrowDiveAltitude);
            // (caught: the countdown no longer means anything while they fall)
            falcon->GetRadar()->SetEvadeCountdown(!intro && mRocrowPhase == ROCROW_PHASE_EVADE && !mRocrowFalling,
                mRocrowEvadeCountdown, sRocrowEvadeDuration);
        }
    }

    // ROCROW: no HUD during the intro, just how to skip it
    if (IsRocrowIntroPlaying())
    {
        mRocrowIntro->GxRender(displayConfig);
        return;
    }

    // ROCROW: a blow from the falcon (see StartRocrowHit) - big and red across the upper middle of the screen, fading
    // out, whatever else the HUD shows
    if (mRocrowHitFlashTime > 0.0f && PicaSim::GetInstance().GetShowUI())
    {
        FontRenderer& font = FontRenderer::GetInstance();
        const uint32 origColour = font.GetColourABGR();
        // It punches in big and shaking, then settles to its size and fades
        const float since = sRocrowHitFlashDuration - mRocrowHitFlashTime;
        const float punch = ClampToRange(1.0f - since / 0.25f, 0.0f, 1.0f);
        const float scale = 2.5f + 1.8f * punch * punch;
        const uint16 height = (uint16) (font.GetFontHeight() * scale);
        const float shake = punch * font.GetFontHeight() * 0.4f;
        const int16 shakeX = (int16) (shake * sinf(since * 90.0f));
        const int16 shakeY = (int16) (shake * cosf(since * 70.0f));
        font.SetTextScale(scale);
        font.SetRect(displayConfig.mLeft + shakeX, (int16) (displayConfig.mBottom + displayConfig.mHeight * 0.3f - 0.5f * (height - font.GetFontHeight() * 2.5f)) + shakeY,
            (int16) displayConfig.mWidth, height);
        font.SetAlignmentHor(FONT_ALIGN_CENTRE);
        font.SetColour(255, 60, 40, (uint8) (255.0f * ClampToRange(mRocrowHitFlashTime / 0.5f, 0.0f, 1.0f)));
        const Language language = gs.mOptions.mLanguage;
        font.RenderText(TXT(PS_ROCROWHIT));
        font.SetTextScale(1.0f);
        font.SetColourABGR(origColour);
    }

    // Without a radar to draw them (there is always one in play), the height and the evade countdown are text, shown
    // separately from the rest of the HUD text (and independently of it, since the player may have all the other
    // HUD readouts switched off), and bigger
    const bool showRocrowEvadeCountdown =
        rocrowHeightOnly && !rocrowRadarDrawsReadouts &&
        mRocrowPhase == ROCROW_PHASE_EVADE &&
        !mRocrowFalling && // caught: the countdown no longer means anything while they fall
        PicaSim::GetInstance().GetShowUI();
    const float readoutScale = rocrowHeightOnly ? 2.0f : 1.0f;

    if (
        !rocrowHeightOnly &&
        !options.mFreeFlightDisplayAltitude &&
        !options.mFreeFlightDisplayDistance &&
        !options.mFreeFlightDisplayAscentRate &&
        !options.mFreeFlightDisplaySpeed &&
        !options.mFreeFlightDisplayAirSpeed &&
        !options.mFreeFlightDisplayMaxSpeed &&
        !options.mFreeFlightDisplayTime &&
        !mAeroplane->GetCrashed() &&
        !showRocrowEvadeCountdown)
    {
        return;
    }

    if (!PicaSim::GetInstance().GetShowUI())
        return;

    FontRenderer& font = FontRenderer::GetInstance();
    uint32 origColour = font.GetColourABGR();

    if (showRocrowEvadeCountdown)
    {
        uint16 evadeFontHeight = font.GetFontHeight();
        int16 evadeRectY = (int16) (displayConfig.mBottom + evadeFontHeight * 2);
        font.SetRect(displayConfig.mLeft, evadeRectY, (int16) displayConfig.mWidth, evadeFontHeight);
        font.SetAlignmentHor(FONT_ALIGN_CENTRE);
        font.SetColourABGR(mRocrowEvadeCountdown < 10.0f ? 0xff0000ff : 0xff00a5ff);

        const Language language = gs.mOptions.mLanguage;
        char evadeTxt[64];
        // Rounded up, so each number shows for the whole second leading up to it - and changes just as the spoken
        // countdown says it (see UpdateChallenge)
        snprintf(evadeTxt, sizeof(evadeTxt), "%s  %d", TXT(PS_ROCROWEVADE), (int) ceilf(mRocrowEvadeCountdown));
        font.RenderText(evadeTxt);
        font.SetColourABGR(origColour);
    }

    uint16 fontHeight = (uint16) (font.GetFontHeight() * readoutScale);
    int16 textRectY;
    if (PicaSim::GetInstance().GetStatus() == PicaSim::STATUS_FLYING && options.mFreeFlightTextAtTop)
        textRectY = displayConfig.mBottom + fontHeight*1/4;
    else
        textRectY = (int16)(displayConfig.mBottom + displayConfig.mHeight - fontHeight*5/4);
    font.SetRect(displayConfig.mLeft, textRectY, (int16)displayConfig.mWidth, fontHeight);
    font.SetAlignmentHor(FONT_ALIGN_CENTRE);

    IwChar txt[256] = "";
    size_t txtLen = 0;

    const CameraTarget* cameraTarget = PicaSim::GetInstance().GetMainViewport().GetCamera()->GetCameraTarget();
    const Aeroplane* aeroplane = dynamic_cast<const Aeroplane*>(cameraTarget);
    if (!aeroplane)
        aeroplane = dynamic_cast<const Aeroplane*>(PicaSim::GetInstance().GetMainViewport().GetCamera()->GetCameraTransform());
    if (!aeroplane)
        aeroplane = mAeroplane;

    int crashFlags = aeroplane->GetCrashFlags();
    if (crashFlags)
    {
        Language language = options.mLanguage;
        txtLen = snprintf(txt, sizeof(txt), "%s:", TXT(PS_CRASHED));
        if (txtLen < sizeof(txt))
        {
            if (crashFlags & Aeroplane::CRASHFLAG_AIRFRAME)
                txtLen += snprintf(txt + txtLen, sizeof(txt) - txtLen, " %s", TXT(PS_AIRFRAME));
            if (txtLen < sizeof(txt) && (crashFlags & Aeroplane::CRASHFLAG_PROPELLER))
                txtLen += snprintf(txt + txtLen, sizeof(txt) - txtLen, " %s", TXT(PS_PROPELLER));
            if (txtLen < sizeof(txt) && (crashFlags & Aeroplane::CRASHFLAG_UNDERCARRIAGE))
                txtLen += snprintf(txt + txtLen, sizeof(txt) - txtLen, " %s", TXT(PS_UNDERCARRIAGE));
        }
        font.SetColourABGR(0xff0000ff);
    }
    else if (rocrowHeightOnly && rocrowRadarDrawsReadouts)
    {
        txt[0] = 0; // (the radar draws the height)
    }
    else if (rocrowHeightOnly)
    {
        const float z = aeroplane->GetTransform().GetTrans().z;
        const float launchZ = PicaSim::GetInstance().GetObserver().GetTransform().GetTrans().z;
        txtLen = snprintf(txt, sizeof(txt), "%.0f %s", GetDistance(options, z - launchZ), GetDistanceUnitText(options));
        // Green going up, red coming down, as the full readout
        const float ascentRate = aeroplane->GetVelocity().z;
        const float ascentAmount = ClampToRange(0.5f + ascentRate / 12.0f, 0.0f, 1.0f);
        const int r = ClampToRange((int) ((1.0f - ascentAmount) * 255.0f), 0, 255);
        const int g = ClampToRange((int) (ascentAmount * 255.0f), 0, 255);
        font.SetColourABGR(r + (g << 8) + (255 << 24));
    }
    else
    {
        if (options.mFreeFlightDisplayTime)
        {
            float flightTime = aeroplane->GetFlightTime();
            int minutes = (int) (flightTime / 60.0f);
            float seconds = flightTime - minutes * 60.0f;
            if (minutes > 0)
                txtLen += snprintf(txt + txtLen, sizeof(txt) - txtLen, "%dm%04.1fs", minutes, seconds);
            else
                txtLen += snprintf(txt + txtLen, sizeof(txt) - txtLen, "%4.1fs", seconds);
        }

        if (txtLen < sizeof(txt) && options.mFreeFlightDisplaySpeed)
        {
            float speed = aeroplane->GetVelocity().GetLength();
            txtLen += snprintf(txt + txtLen, sizeof(txt) - txtLen, "  %5.1f%s", GetSpeed(options, speed), GetSpeedUnitText(options));
        }

        if (txtLen < sizeof(txt) && options.mFreeFlightDisplayAirSpeed)
        {
            Vector3 windVel = Environment::GetInstance().GetWindAtPosition(aeroplane->GetTransform().GetTrans(), Environment::WIND_TYPE_SMOOTH | Environment::WIND_TYPE_GUSTY);
            float speed = (aeroplane->GetVelocity() - windVel).GetLength();
            txtLen += snprintf(txt + txtLen, sizeof(txt) - txtLen, "  %5.1f%s", GetSpeed(options, speed), GetSpeedUnitText(options));
        }

        if (txtLen < sizeof(txt) && options.mFreeFlightDisplayMaxSpeed)
        {
            txtLen += snprintf(txt + txtLen, sizeof(txt) - txtLen, "  (max %5.1f%s)", GetSpeed(options, mMaxSpeed), GetSpeedUnitText(options));
        }

        float ascentRate = aeroplane->GetVelocity().z;
        mSmoothedAscentRate += (ascentRate - mSmoothedAscentRate) * 0.01f;
        if (txtLen < sizeof(txt) && options.mFreeFlightDisplayAscentRate)
        {
            txtLen += snprintf(txt + txtLen, sizeof(txt) - txtLen, "  %5.2f%s",
                GetAscentRate(options, ascentRate), GetAscentRateUnitText(options));
        }

        if (txtLen < sizeof(txt) && options.mFreeFlightDisplayAltitude)
        {
            float z = aeroplane->GetTransform().GetTrans().z;
            float launchZ = PicaSim::GetInstance().GetObserver().GetTransform().GetTrans().z;
            txtLen += snprintf(txt + txtLen, sizeof(txt) - txtLen, "  %5.1f%s", GetDistance(options, z - launchZ), GetDistanceUnitText(options));
        }

        if (txtLen < sizeof(txt) && options.mFreeFlightDisplayDistance)
        {
            Vector3 delta = aeroplane->GetTransform().GetTrans() - PicaSim::GetInstance().GetObserver().GetTransform().GetTrans();
            float dist = delta.GetLength();
            txtLen += snprintf(txt + txtLen, sizeof(txt) - txtLen, "  %5.1f%s", GetDistance(options, dist), GetDistanceUnitText(options));
        }

        if (options.mFreeFlightColourText)
        {
            // 1 is up, 0 is down
            float ascentAmount = ClampToRange(0.5f + ascentRate / 12.0f, 0.0f, 1.0f);
            int r = ClampToRange((int) ((1.0f - ascentAmount)*255.0f), 0, 255);
            int g = ClampToRange((int) (ascentAmount * 255.0f), 0, 255);
            int b = 0;  
            int32 col = r + (g << 8) + (b << 16) + (255 << 24);
            font.SetColourABGR(col);
        }
        else
        {
            font.SetColourABGR(0xff000000);
        }
    }

    // Text background
    if (options.mFreeFlightTextBackgroundOpacity > 0.0f)
    {
        uint32 w = displayConfig.mWidth;
        uint32 rectW = (uint32) (strlen(txt) * fontHeight * 1 / 2);
        uint32 rectX = (w - rectW) / 2;
        float c = options.mFreeFlightTextBackgroundColour;
        float a = options.mFreeFlightTextBackgroundOpacity;

        // Draw filled rectangle using OpenGL
        DisableDepthTest disableDepthTest;
        DisableDepthMask disableDepthMask;
        EnableBlend enableBlend;
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        // Get viewport height for coordinate conversion
        GLint viewport[4];
        glGetIntegerv(GL_VIEWPORT, viewport);
        int viewportHeight = viewport[3];

        // Convert from screen coordinates (Y=0 at top) to GL coordinates (Y=0 at bottom)
        float x0 = (float)rectX;
        float x1 = x0 + (float)rectW;
        float y0 = (float)(viewportHeight - (textRectY + fontHeight));  // Bottom of rect in GL coords
        float y1 = y0 + fontHeight * 1.2f;                              // Top of rect in GL coords

        GLfloat pts[] = {
            x0, y0, 0,
            x1, y0, 0,
            x1, y1, 0,
            x0, y1, 0,
        };

        const ControllerShader* shader = (ControllerShader*) ShaderManager::GetInstance().GetShader(SHADER_CONTROLLER);
        shader->Use();
        glBindBuffer(GL_ARRAY_BUFFER, 0); // Ensure no VBO bound before client-side arrays
        glVertexAttribPointer(shader->a_position, 3, GL_FLOAT, GL_FALSE, 0, pts);
        glEnableVertexAttribArray(shader->a_position);
        glUniform4f(shader->u_colour, c, c, c, a);
        esSetModelViewProjectionMatrix(shader->u_mvpMatrix);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
        glDisableVertexAttribArray(shader->a_position);
    }
    font.SetTextScale(readoutScale);
    font.RenderText(txt);
    font.SetTextScale(1.0f);
    fontHeight = font.GetFontHeight();

    if (gs.mOptions.mDisplayFPS)
    {
        int16 fpsInsetX = (int16)Platform::GetSafeAreaInsetX();
        font.SetRect(displayConfig.mLeft + fpsInsetX,(int16)(displayConfig.mBottom + displayConfig.mHeight - fontHeight*5/4),(int16)(displayConfig.mWidth - 2 * fpsInsetX),fontHeight);
        font.SetAlignmentHor(FONT_ALIGN_RIGHT);
        sprintf(txt, "%ld", std::lround(gs.mStatistics.mSmoothedFPS));
        font.SetColourABGR(0xff00ffff);
        font.RenderText(txt);
    }

    if (mNeedToCacheText)
    {
        font.SetColourABGR(0x00ffffff);
        font.RenderText("0123456789.");
        mNeedToCacheText = false;
    }

    font.SetColourABGR(origColour);
}

