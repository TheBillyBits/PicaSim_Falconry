#include "RocrowIntro.h"
#include "AIControllerFalcon.h"
#include "AIControllerLure.h"
#include "Aeroplane.h"
#include "AeroplaneGraphics.h"
#include "PicaSim.h"
#include "Environment.h"

#include "../Platform/S3ECompat.h"
#include "../Platform/Input.h"
#include "../Platform/FontRenderer.h"

namespace
{
    // Where everything stands, relative to the observer (the player's launch point) and the wind: forward is into the
    // wind, as the game launches. Facings are in degrees from forward, +ve to the left. The camera can't move (see
    // Place), so the dolls are turned to be seen from the side or three-quarters on rather than from behind.
    // FalconryRC: the pilot stands out in front, a little to the left, turned to his right, and throws the aeroplane
    // across the view from left to right - seen from the side, his throwing arm towards the camera. The falconer stands
    // beyond the aeroplane's line, turned three-quarters towards the camera: it flies past a few metres in front of him,
    // to his left - the side the falcon is on, on his fist - and he turns after it and tosses the falcon off.
    const float sPilotForward = 6.0f;
    const float sPilotLeft = 3.0f;
    const float sPilotFacing = -60.0f;
    const float sFalconerForward = 16.0f;
    const float sFalconerLeft = -8.0f;
    const float sFalconerFacing = -150.0f;
    // The lure plane scene: the pilot to the right and the falconer further out, the aeroplane taking off across the
    // view between them (see below); both turned to their left, the way it goes, seen from the side
    const float sLurePilotForward = 6.0f;
    const float sLurePilotLeft = -3.0f;
    const float sLurePilotFacing = 60.0f;
    const float sLureFalconerForward = 20.0f;
    const float sLureFalconerLeft = 3.0f;
    const float sLureFalconerFacing = 90.0f;

    // The pilot's throw (seconds into the intro; arm angles in degrees, +ve back, -ve forward; turns +ve to his left).
    // He winds up - turning his shoulders away, the arm back and the elbow and wrist cocked behind his head - then
    // whips it through: the shoulders turn back, the arm comes over, the elbow straightens late and the wrist flicks last
    const float sPilotWindUpStart = 1.0f;
    const float sPilotWindUpDuration = 0.8f;
    const float sPilotWindUpShoulder = 25.0f;
    const float sPilotWindUpElbow = 55.0f;
    const float sPilotWindUpWrist = 0.0f;        // (the hand is already bent right back, palm up under the aeroplane:
                                                 // the wrist can't go any further back - +ve bends it forward)
    const float sPilotWindUpTurn = -25.0f;
    const float sPilotThrowStart = 2.0f;
    const float sPilotThrowDuration = 0.35f;
    const float sPilotThrowEndAngle = -75.0f;    // the arm, well forward of his head...
    const float sPilotThrowEndWrist = 50.0f;     // the wrist snaps forward
    const float sPilotThrowEndTurn = 20.0f;
    const float sPilotReleaseAngle = -30.0f;     // ... letting go of the aeroplane as the arm passes this...
    const float sPilotFollowThroughAngle = -100.0f; // ... and on into the follow-through
    const float sPilotFollowThroughElbow = 20.0f;
    const float sPilotFollowThroughWrist = 30.0f;
    const float sPilotFollowThroughDuration = 0.6f;
    // Then he takes the transmitter in both hands: the arm down in front of him and the forearm across to it (also how
    // he stands in the lure plane scene)
    const float sPilotToSticksStart = 3.1f;
    const float sPilotToSticksDuration = 0.8f;
    const float sPilotSticksShoulder = -160.0f;
    const float sPilotSticksElbow = 80.0f;
    const float sPilotSticksWrist = 45.0f;
    const float sAeroplaneNoseUp = 0.0f;         // degrees: held, and thrown, level...
    const float sAeroplaneReleaseSpeed = 12.0f;  // m/s - the ROCROW Crow's own hand launch speed (mLaunchSpeed)...
    const float sAeroplaneClimbAngle = 12.0f;    // ... and then it climbs away at this (degrees): flying on level at the
                                                 // height of the hand it went into the field's fence, 50 m out

    // The falconer (seconds after his cue: the aeroplane gone past in front of him, or in the lure plane scene the
    // aeroplane up and away). He dips the fist, then tosses the falcon up and forward off it with the whole arm,
    // letting go of it near the top, and lowers the arm again
    const float sFalconerPassedBy = 1.0f;        // FalconryRC: the cue is the aeroplane this far past his front, to his left (m)...
    const float sFalconerCueTimeout = 2.5f;      // ... or anyway this long after the throw
    const float sFalconerDipDuration = 0.22f;
    const float sFalconerDipShoulder = -6.0f;
    const float sFalconerDipElbow = -18.0f;
    const float sFalconerTossDuration = 0.30f;
    const float sFalconerTossShoulder = 42.0f;
    const float sFalconerTossElbow = 24.0f;
    const float sFalconerReleaseTime = 0.40f;
    const float sFalconerLowerDuration = 0.9f;
    const float sFalconReleaseSpeed = 11.0f;     // m/s - launched off the fist after the aeroplane...
    const float sFalconReleaseAngleUp = 10.0f;   // ... a little upwards (degrees)
    const float sFalconTakeoffDuration = 60.0f;  // flying out for longer than the intro: it never turns back to hunt
    const float sFalconModelRadius = 0.55f;      // m - a real peregrine's size beside the falconer: about 1m wingspan
    const float sChaseDuration = 3.5f;           // the intro ends this long after the falcon was let go

    // Framing: loosely, and never zoomed in too far - the dolls are best seen from a little way off, and close in the
    // panorama photo behind them (only a backdrop, see Skybox) would no longer line up with the ground they stand on
    const float sFramingMargin = 2.0f;
    const float sMinFOV = DegreesToRadians(20.0f);
    const float sMaxFOV = DegreesToRadians(60.0f);
    const float sFollowDelay = 0.3f;             // seconds after the throw before the shot leaves the pilot to follow the aeroplane
    const float sChaseMinExtent = 4.0f;          // following the chase, never closer in than this many times the aeroplane's size
    const float sWidenTime = 0.1f;               // seconds to open the shot up (quick, so nobody leaves it)...
    const float sNarrowTime = 0.6f;              // ... and to close it in (slow and gentle)

    const float sMinPlayTimeBeforeTapSkip = 0.5f;

    // Where they look: the head turns towards what they are watching and the shoulders turn a little with it, both
    // smoothly...
    const float sLookTurnShare = 0.35f;
    const float sLookMaxTurn = 30.0f;            // degrees
    const float sLookMaxHead = 75.0f;
    const float sLookTime = 0.25f;               // seconds
    // ... and they breathe: a slow, slight sway of the shoulders and the head
    const float sBreathPeriod = 4.2f;
    const float sBreathTurn = 1.2f;
    const float sBreathHead = 1.5f;

    //==================================================================================================================
    /// A doll's part to an angle in degrees
    void SetDegrees(Muneco& doll, const char* part, float degrees)
    {
        doll.SetPartAngle(part, DegreesToRadians(degrees));
    }

    // The lure plane scene: the aeroplane stands on the ground out in front, off to the right, and takes off across the
    // view from right to left, between the pilot and the falconer - always about the same distance from the camera,
    // which can't move (taking off into the wind, straight away from it, it was soon only a dot)
    const float sTakeoffForward = 15.0f;
    const float sTakeoffLeft = -24.0f;
    const float sTakeoffStart = 1.0f;               // seconds into the intro: full power...
    const float sTakeoffRotateSpeed = 11.0f;        // m/s: ... lifting off once this fast...
    const float sTakeoffClimbAngle = 15.0f;         // ... and climbing away at this (degrees)
    const float sTakeoffFollowDelay = 2.0f;         // seconds after the start of the run before the shot leaves the pilot
    const float sTakeoffCueHeight = 5.0f;           // the falconer lets the falcon go once the aeroplane has climbed this high...
    const float sLureCueTimeout = 10.0f;            // ... or, whatever happens, this long after the start of the run
}

//======================================================================================================================
RocrowIntro::RocrowIntro()
    : mCameraPos(0, 0, 0), mAim(0, 0, 0), mFOV(sMaxFOV), mCameraValid(false),
      mLurePlane(false), mFwd(1, 0, 0), mLeft(0, 1, 0), mPhase(PHASE_FINISHED), mTime(0.0f),
      mFalconReleased(false), mFalconReleaseTime(0.0f), mFalconerCued(false), mFalconerCueTime(0.0f),
      mAeroplaneReleased(false), mAeroplaneReleaseTime(0.0f),
      mPlayTime(0.0f), mUpdatesSinceStart(0), mPrevTouchCount(0), mInitialised(false)
{
}

//======================================================================================================================
RocrowIntro::~RocrowIntro()
{
    Terminate();
}

//======================================================================================================================
bool RocrowIntro::Init(LoadingScreenHelper* loadingScreen, bool lurePlane)
{
    TRACE_METHOD_ONLY(ONCE_2);
    Terminate();
    mLurePlane = lurePlane;

    if (loadingScreen) loadingScreen->Update("Intro");
    if (!mCetrero.Init("SystemData/Objects/Munecos/Cetrero.xml") || !mPiloto.Init("SystemData/Objects/Munecos/Piloto.xml"))
    {
        Terminate();
        return false;
    }

    // The falcon at its own size, sitting on the falconer's fist - the one the player chose to hunt with. Not one of
    // the views the player can switch to.
    const Options::FalconSpecies species = PicaSim::GetInstance().GetSettings().mOptions.mFalconSpecies;
    mFalconSetting = AIControllersSettings::AIControllerSetting(AIControllerFalcon::GetSettingsFile(species));
    mFalconSetting.mIncludeInCameraViews = false;
    mFalcon = std::make_unique<AIControllerFalcon>(mFalconSetting, 2);
    mFalcon->SetSpecies(species);
    mFalcon->SetIntroFalcon(true, sFalconModelRadius);
    if (!mFalcon->Init(loadingScreen))
    {
        mFalcon.reset();
        Terminate();
        return false;
    }

    const GameSettings& gs = PicaSim::GetInstance().GetSettings();
    if (mLurePlane)
    {
        // The lure plane scene: the challenge's own aeroplane, and the lure it tows, on its rope behind it
        const std::string& aeroplaneFile = gs.mChallengeSettings.mAeroplaneSettingsFile;
        if (aeroplaneFile.empty() || gs.mAeroplaneSettings.mLureName.empty() ||
            !mAeroplane.Init(aeroplaneFile.c_str(), loadingScreen))
        {
            Terminate();
            return false;
        }
        mLureSetting = AIControllersSettings::AIControllerSetting(gs.mAeroplaneSettings.mLureName);
        mLureSetting.mIncludeInCameraViews = false;
        mLure = std::make_unique<AIControllerLure>(mLureSetting, 3);
        mLure->SetTug(mAeroplane.GetAeroplane());
        if (!mLure->Init(loadingScreen))
        {
            mLure.reset();
            Terminate();
            return false;
        }
    }
    // Otherwise, whatever the player flies, it's the ROCROW Crow that is thrown here
    else if (!mAeroplane.Init("SystemSettings/Aeroplane/RocrowCrow.xml", loadingScreen))
    {
        Terminate();
        return false;
    }

    mInitialised = true;
    Place();
    Stop();
    return true;
}

//======================================================================================================================
void RocrowIntro::Place()
{
    // Forward is into the wind, as for the game's own launch (see Aeroplane::LaunchNormal)
    mFwd = -Environment::GetInstance().GetWindDirection(Environment::WIND_TYPE_SMOOTH | Environment::WIND_TYPE_GUSTY);
    mFwd.z = 0.0f;
    SafeNormalise(mFwd, Vector3(1, 0, 0));
    mLeft = Vector3(0, 0, 1).Cross(mFwd);

    auto turned = [this](float degrees)
    {
        const float a = DegreesToRadians(degrees);
        return mFwd * cosf(a) + mLeft * sinf(a);
    };
    const Vector3 observerPos = PicaSim::GetInstance().GetObserver().GetTransform().GetTrans();
    if (mLurePlane)
    {
        mPilotFwd = turned(sLurePilotFacing);
        mCetreroFwd = turned(sLureFalconerFacing);
        mPiloto.SetPlacement(observerPos + mFwd * sLurePilotForward + mLeft * sLurePilotLeft, mPilotFwd);
        mCetrero.SetPlacement(observerPos + mFwd * sLureFalconerForward + mLeft * sLureFalconerLeft, mCetreroFwd);
    }
    else
    {
        mPilotFwd = turned(sPilotFacing);
        mCetreroFwd = turned(sFalconerFacing);
        mPiloto.SetPlacement(observerPos + mFwd * sPilotForward + mLeft * sPilotLeft, mPilotFwd);
        mCetrero.SetPlacement(observerPos + mFwd * sFalconerForward + mLeft * sFalconerLeft, mCetreroFwd);
    }
    // The camera stands where the player does, at the observer's eye, for the whole shot, only turning and zooming:
    // the panorama photo was taken from there, so only from there does the ground line up with the photo behind it
    mCameraPos = PicaSim::GetInstance().GetObserver().GetCameraTransform(0).GetTrans();
}

//======================================================================================================================
void RocrowIntro::Start()
{
    if (!mInitialised)
        return;

    Place();
    mTime = 0.0f;
    mPlayTime = 0.0f;
    mUpdatesSinceStart = 0;
    mPrevTouchCount = Input::GetInstance().GetTouchCount();
    mPhase = PHASE_THROW;
    mFalconReleased = false;
    mFalconerCued = false;
    mAeroplaneReleased = false;
    mCameraValid = false;

    // Everyone back in place - standing at rest, the falcon back on the fist and the aeroplane back in the pilot's
    // hand (or on the ground, with its lure behind it), wherever they flew off to last time - ready for the first frame
    ResetPoses();
    mPilotLookTurn = mPilotLookHead = mCetreroLookTurn = mCetreroLookHead = 0.0f;
    mLooksValid = false;
    mFalcon->SetPerch(mCetrero.GetPointPosition("Puno"), mCetreroFwd);
    if (mLurePlane)
    {
        SetDegrees(mPiloto, "BrazoDer", sPilotSticksShoulder);
        SetDegrees(mPiloto, "AntebrazoDer", sPilotSticksElbow);
        SetDegrees(mPiloto, "ManoDer", sPilotSticksWrist);
        mAeroplane.PlaceOnGround(GetTakeoffPosition(), mLeft);
        mLure->Reset();
        mTakeoffHeight = mAeroplane.GetAeroplane()->GetTransform().GetTrans().z;
    }
    else
    {
        mAeroplane.Hold(mPiloto.GetPointPosition("Mano"), mPilotFwd, DegreesToRadians(sAeroplaneNoseUp));
    }
    UpdateLooks(0.0f);
    mCameraTransform.Set(mCameraPos, mPiloto.GetPointPosition("Mano"));
    SetHidden(false);
}

//======================================================================================================================
void RocrowIntro::Stop()
{
    mPhase = PHASE_FINISHED;
    if (!mInitialised)
        return;
    SetHidden(true);
    ResetPoses();
    // Back on the fist, where it holds itself still (see AIControllerFalcon::SetPerch), out of the way until next time
    mFalcon->SetPerch(mCetrero.GetPointPosition("Puno"), mCetreroFwd);
    // The lure plane scene's aeroplane waits on the ground, engine idle, with its lure behind it
    if (mLurePlane)
    {
        mAeroplane.PlaceOnGround(GetTakeoffPosition(), mLeft);
        mLure->Reset();
    }
    Park();
}

//======================================================================================================================
void RocrowIntro::ResetPoses()
{
    for (const char* part : {"Tronco", "Cabeza", "BrazoIzq", "AntebrazoIzq"})
        mCetrero.SetPartAngle(part, 0.0f);
    for (const char* part : {"Tronco", "Cabeza", "BrazoDer", "AntebrazoDer", "ManoDer"})
        mPiloto.SetPartAngle(part, 0.0f);
    mPilotThrowTurn = 0.0f;
}

//======================================================================================================================
Vector3 RocrowIntro::GetTakeoffPosition() const
{
    const Vector3 observerPos = PicaSim::GetInstance().GetObserver().GetTransform().GetTrans();
    return observerPos + mFwd * sTakeoffForward + mLeft * sTakeoffLeft;
}

//======================================================================================================================
void RocrowIntro::Park()
{
    // Held still in the hand, engine idle, so it doesn't fly off (or make a sound) unseen (the lure plane scene's just
    // sits on the ground)
    if (mInitialised && !IsPlaying() && !mLurePlane)
        mAeroplane.Hold(mPiloto.GetPointPosition("Mano"), mPilotFwd, DegreesToRadians(sAeroplaneNoseUp));
}

//======================================================================================================================
void RocrowIntro::SetHidden(bool hidden)
{
    mCetrero.SetHidden(hidden);
    mPiloto.SetHidden(hidden);
    if (mFalcon)
        mFalcon->SetHidden(hidden);
    mAeroplane.SetHidden(hidden);
    if (mLure && mLure->GetAeroplane() && mLure->GetAeroplane()->GetGraphics())
        mLure->GetAeroplane()->GetGraphics()->SetHidden(hidden);
}

//======================================================================================================================
void RocrowIntro::Terminate()
{
    TRACE_METHOD_ONLY(ONCE_2);
    if (mFalcon)
    {
        mFalcon->Terminate();
        mFalcon.reset();
    }
    // (the lure before the aeroplane that tows it)
    if (mLure)
    {
        mLure->Terminate();
        mLure.reset();
    }
    mAeroplane.Terminate();
    mCetrero.Terminate();
    mPiloto.Terminate();
    mPhase = PHASE_FINISHED;
    mInitialised = false;
}

//======================================================================================================================
bool RocrowIntro::Update(float deltaTime)
{
    if (!mInitialised || mPhase == PHASE_FINISHED)
        return false;

    if (CheckSkip(deltaTime))
    {
        mPhase = PHASE_FINISHED;
        return false;
    }

    mTime += deltaTime;
    UpdatePilot(deltaTime);
    UpdateFalconer(deltaTime);
    UpdateLooks(deltaTime);
    mAeroplane.Update(deltaTime);
    if (mFalconReleased && mTime >= mFalconReleaseTime + sChaseDuration)
        mPhase = PHASE_FINISHED;
    if (mPhase == PHASE_FINISHED)
        return false;

    UpdateCamera(deltaTime);
    ApplyCamera();
    return true;
}

//======================================================================================================================
void RocrowIntro::GetPilot(Vector3& position, float& radius) const
{
    // All of him, with the aeroplane held up over his head
    position = mPiloto.GetTransform().GetTrans() + Vector3(0, 0, 1.1f);
    radius = 1.1f;
}

//======================================================================================================================
void RocrowIntro::GetFalconer(Vector3& position, float& radius) const
{
    position = mCetrero.GetTransform().GetTrans() + Vector3(0, 0, 0.9f);
    radius = 1.0f;
}

//======================================================================================================================
void RocrowIntro::GetAeroplane(Vector3& position, float& radius) const
{
    const Aeroplane* aeroplane = mAeroplane.GetAeroplane();
    position = aeroplane ? aeroplane->GetTransform().GetTrans() : mPiloto.GetPointPosition("Mano");
    radius = aeroplane && aeroplane->GetGraphics() ? aeroplane->GetGraphics()->GetModelBoundingRadius() : 0.5f;
}

//======================================================================================================================
void RocrowIntro::GetFalcon(Vector3& position, float& radius) const
{
    const Aeroplane* falcon = mFalcon ? mFalcon->GetAeroplane() : nullptr;
    position = falcon ? falcon->GetTransform().GetTrans() : mCetrero.GetPointPosition("Puno");
    radius = falcon && falcon->GetGraphics() ? falcon->GetGraphics()->GetModelBoundingRadius() : 0.5f;
}

//======================================================================================================================
void RocrowIntro::GetLure(Vector3& position, float& radius) const
{
    const Aeroplane* lure = mLure ? mLure->GetAeroplane() : nullptr;
    if (!lure)
    {
        GetAeroplane(position, radius);
        return;
    }
    position = lure->GetTransform().GetTrans();
    radius = lure->GetGraphics() ? lure->GetGraphics()->GetModelBoundingRadius() : 0.5f;
}

//======================================================================================================================
void RocrowIntro::UpdatePilot(float deltaTime)
{
    if (mLurePlane)
    {
        // Hands on the transmitter, he opens the throttle and the aeroplane takes off
        if (!mAeroplaneReleased && mTime >= sTakeoffStart)
        {
            mAeroplane.StartTakeoff(sTakeoffRotateSpeed, DegreesToRadians(sTakeoffClimbAngle));
            mAeroplaneReleased = true;
            mAeroplaneReleaseTime = mTime;
            mPhase = PHASE_RELEASE;
        }
        return;
    }

    // The throw (see the constants), in degrees: the arm at the shoulder, the elbow, the wrist, and the turn of his
    // shoulders (added to where he looks, see UpdateLooks)
    const float t = mTime;
    float shoulder, elbow, wrist, turn;
    if (t < sPilotThrowStart)
    {
        // Winding up, and holding it cocked
        const float f = SmoothStep((t - sPilotWindUpStart) / sPilotWindUpDuration);
        shoulder = sPilotWindUpShoulder * f;
        elbow = sPilotWindUpElbow * f;
        wrist = sPilotWindUpWrist * f;
        turn = sPilotWindUpTurn * f;
    }
    else if (t < sPilotThrowStart + sPilotThrowDuration)
    {
        // The whip: the arm speeding up all the way, the elbow straightening in the second half and the wrist last
        const float f = (t - sPilotThrowStart) / sPilotThrowDuration;
        shoulder = Interpolate(sPilotWindUpShoulder, sPilotThrowEndAngle, f * f);
        elbow = sPilotWindUpElbow * (1.0f - SmoothStep((f - 0.25f) / 0.6f));
        wrist = Interpolate(sPilotWindUpWrist, sPilotThrowEndWrist, f * f * f);
        turn = Interpolate(sPilotWindUpTurn, sPilotThrowEndTurn, SmoothStep(f));
    }
    else if (t < sPilotToSticksStart)
    {
        // Following through, the arm coming on down and the elbow and wrist easing off
        const float f = SmoothStep((t - sPilotThrowStart - sPilotThrowDuration) / sPilotFollowThroughDuration);
        shoulder = Interpolate(sPilotThrowEndAngle, sPilotFollowThroughAngle, f);
        elbow = sPilotFollowThroughElbow * f;
        wrist = Interpolate(sPilotThrowEndWrist, sPilotFollowThroughWrist, f);
        turn = Interpolate(sPilotThrowEndTurn, sPilotThrowEndTurn * 0.5f, f);
    }
    else
    {
        // And the hand to the transmitter
        const float f = SmoothStep((t - sPilotToSticksStart) / sPilotToSticksDuration);
        shoulder = Interpolate(sPilotFollowThroughAngle, sPilotSticksShoulder, f);
        elbow = Interpolate(sPilotFollowThroughElbow, sPilotSticksElbow, f);
        wrist = Interpolate(sPilotFollowThroughWrist, sPilotSticksWrist, f);
        turn = sPilotThrowEndTurn * 0.5f * (1.0f - f);
    }
    SetDegrees(mPiloto, "BrazoDer", shoulder);
    SetDegrees(mPiloto, "AntebrazoDer", elbow);
    SetDegrees(mPiloto, "ManoDer", wrist);
    mPilotThrowTurn = turn;

    if (!mAeroplaneReleased)
    {
        mAeroplane.Hold(mPiloto.GetPointPosition("Mano"), mPilotFwd, DegreesToRadians(sAeroplaneNoseUp));
        if (t >= sPilotThrowStart && shoulder <= sPilotReleaseAngle)
        {
            mAeroplane.Release(sAeroplaneReleaseSpeed, DegreesToRadians(sAeroplaneClimbAngle));
            mAeroplaneReleased = true;
            mAeroplaneReleaseTime = t;
            mPhase = PHASE_RELEASE;
        }
    }
}

//======================================================================================================================
void RocrowIntro::UpdateFalconer(float deltaTime)
{
    // The cue: once the aeroplane has been thrown and has flown past him - or, in the lure plane scene, once it has
    // taken off and is climbing away with the lure (or anyway after a while)
    if (mAeroplaneReleased && !mFalconerCued)
    {
        bool cue;
        if (mLurePlane)
        {
            Vector3 planePos;
            float junk;
            GetAeroplane(planePos, junk);
            cue = planePos.z - mTakeoffHeight > sTakeoffCueHeight ||
                mTime - mAeroplaneReleaseTime > sLureCueTimeout;
        }
        else
        {
            // The aeroplane gone past in front of him, to his left
            Vector3 planePos;
            float junk;
            GetAeroplane(planePos, junk);
            const Vector3 left = Vector3(0, 0, 1).Cross(mCetreroFwd);
            cue = (planePos - mCetrero.GetTransform().GetTrans()).Dot(left) > sFalconerPassedBy ||
                mTime - mAeroplaneReleaseTime > sFalconerCueTimeout;
        }
        if (cue)
        {
            mFalconerCued = true;
            mFalconerCueTime = mTime;
        }
    }

    // The arm: still until the cue, then the dip and the toss, then lowered again
    float shoulder = 0.0f, elbow = 0.0f;
    if (mFalconerCued)
    {
        const float t = mTime - mFalconerCueTime;
        if (t < sFalconerDipDuration)
        {
            const float f = SmoothStep(t / sFalconerDipDuration);
            shoulder = sFalconerDipShoulder * f;
            elbow = sFalconerDipElbow * f;
        }
        else if (t < sFalconerDipDuration + sFalconerTossDuration)
        {
            const float f = SmoothStep((t - sFalconerDipDuration) / sFalconerTossDuration);
            shoulder = Interpolate(sFalconerDipShoulder, sFalconerTossShoulder, f);
            elbow = Interpolate(sFalconerDipElbow, sFalconerTossElbow, f);
        }
        else
        {
            const float f = 1.0f - SmoothStep((t - sFalconerDipDuration - sFalconerTossDuration) / sFalconerLowerDuration);
            shoulder = sFalconerTossShoulder * f;
            elbow = sFalconerTossElbow * f;
        }
    }
    SetDegrees(mCetrero, "BrazoIzq", shoulder);
    SetDegrees(mCetrero, "AntebrazoIzq", elbow);

    if (!mFalcon || mFalconReleased)
        return;
    mFalcon->SetPerch(mCetrero.GetPointPosition("Puno"), mCetreroFwd);
    if (mFalconerCued && mTime - mFalconerCueTime >= sFalconerReleaseTime)
    {
        // Off after the aeroplane (or its lure): towards where it is now, a little upwards, and then straight after
        // it, low down at its height (rather than climbing away to hunt)
        Vector3 falconPos, aeroplanePos;
        float junk;
        GetFalcon(falconPos, junk);
        if (mLurePlane)
            GetLure(aeroplanePos, junk);
        else
            GetAeroplane(aeroplanePos, junk);
        Vector3 dir = aeroplanePos - falconPos;
        dir.z = 0.0f;
        SafeNormalise(dir, mCetreroFwd);
        const float angleUp = DegreesToRadians(sFalconReleaseAngleUp);
        mFalcon->Release((dir * cosf(angleUp) + Vector3(0, 0, sinf(angleUp))) * sFalconReleaseSpeed, sFalconTakeoffDuration,
            mLurePlane && mLure ? mLure->GetAeroplane() : mAeroplane.GetAeroplane());
        mFalconReleased = true;
        mFalconReleaseTime = mTime;
        mPhase = PHASE_CHASE;
    }
}

//======================================================================================================================
void RocrowIntro::UpdateLooks(float deltaTime)
{
    // What each of them watches: the pilot, where he is about to throw and then the aeroplane; the falconer, the
    // aeroplane (or its lure) and then his falcon
    Vector3 aeroplanePos, lurePos, falconPos;
    float junk;
    GetAeroplane(aeroplanePos, junk);
    GetLure(lurePos, junk);
    GetFalcon(falconPos, junk);
    const Vector3 pilotTarget = mLurePlane || mAeroplaneReleased ? aeroplanePos :
        mPiloto.GetTransform().GetTrans() + mPilotFwd * 30.0f;
    const Vector3 falconerTarget = mFalconReleased ? falconPos : (mLurePlane ? lurePos : aeroplanePos);

    // How far round to their left (degrees) the target is, from where the body faces
    auto bearing = [](const Muneco& doll, const Vector3& target)
    {
        const Transform& tm = doll.GetTransform();
        Vector3 d = target - tm.GetTrans();
        d.z = 0.0f;
        return RadiansToDegrees(atan2f(d.Dot(tm.RowY()), d.Dot(tm.RowX())));
    };
    // The shoulders turn a share of the way, the head the rest (both limited), easing towards it
    auto look = [&](float rel, float extraTurn, float& turn, float& head)
    {
        const float wantedTurn = ClampToRange(rel * sLookTurnShare, -sLookMaxTurn, sLookMaxTurn);
        const float wantedHead = ClampToRange(rel - wantedTurn - extraTurn, -sLookMaxHead, sLookMaxHead);
        if (!mLooksValid)
        {
            turn = wantedTurn;
            head = wantedHead;
        }
        else
        {
            turn = ExponentialApproach(turn, wantedTurn, deltaTime, sLookTime);
            head = ExponentialApproach(head, wantedHead, deltaTime, sLookTime);
        }
    };
    look(bearing(mPiloto, pilotTarget), mPilotThrowTurn, mPilotLookTurn, mPilotLookHead);
    look(bearing(mCetrero, falconerTarget), 0.0f, mCetreroLookTurn, mCetreroLookHead);
    mLooksValid = true;

    // And their breathing, out of step with each other
    const float breath = sinf(2.0f * PI * mTime / sBreathPeriod);
    const float breath2 = sinf(2.0f * PI * mTime / sBreathPeriod + 1.3f);
    SetDegrees(mPiloto, "Tronco", mPilotLookTurn + mPilotThrowTurn + sBreathTurn * breath);
    SetDegrees(mPiloto, "Cabeza", mPilotLookHead + sBreathHead * breath2);
    SetDegrees(mCetrero, "Tronco", mCetreroLookTurn + sBreathTurn * breath2);
    SetDegrees(mCetrero, "Cabeza", mCetreroLookHead + sBreathHead * breath);
}

//======================================================================================================================
void RocrowIntro::UpdateCamera(float deltaTime)
{
    // The camera stays where it stands for the whole shot, turning and zooming to keep what matters in it
    mCameraTransform.Set(mCameraPos, mAim);

    Vector3 positions[4];
    float radii[4];
    int num = 0;
    float minExtent = 0.0f;
    if (mLurePlane)
    {
        if (mPhase == PHASE_THROW || mTime < mAeroplaneReleaseTime + sTakeoffFollowDelay)
        {
            // The pilot at the transmitter, the aeroplane on the ground in front of him and the falconer waiting
            GetPilot(positions[num], radii[num]); ++num;
            GetAeroplane(positions[num], radii[num]); ++num;
            GetFalconer(positions[num], radii[num]); ++num;
        }
        else if (mPhase == PHASE_RELEASE)
        {
            // The lure going up past the falconer behind the aeroplane, as he gets ready to let the falcon go (the
            // aeroplane itself is well out ahead by now)
            GetLure(positions[num], radii[num]); ++num;
            GetFalconer(positions[num], radii[num]); ++num;
            GetFalcon(positions[num], radii[num]); ++num;
        }
        else
        {
            // The falcon chasing the lure, with the aeroplane towing it
            GetLure(positions[num], radii[num]); ++num;
            GetFalcon(positions[num], radii[num]); ++num;
            GetAeroplane(positions[num], radii[num]); ++num;
            minExtent = sChaseMinExtent * radii[0];
        }
        FrameSubjects(deltaTime, positions, radii, num, minExtent, 0.25f);
        return;
    }

    if (mPhase == PHASE_THROW || mTime < mAeroplaneReleaseTime + sFollowDelay)
    {
        // The pilot with the aeroplane held up, and the falconer waiting out in front of him
        GetPilot(positions[num], radii[num]); ++num;
        GetAeroplane(positions[num], radii[num]); ++num;
        GetFalconer(positions[num], radii[num]); ++num;
    }
    else if (mPhase == PHASE_RELEASE)
    {
        // The aeroplane flying out past the falconer, as he gets ready to let the falcon go
        GetAeroplane(positions[num], radii[num]); ++num;
        GetFalconer(positions[num], radii[num]); ++num;
        GetFalcon(positions[num], radii[num]); ++num;
    }
    else
    {
        // The falcon chasing the aeroplane
        GetAeroplane(positions[num], radii[num]); ++num;
        GetFalcon(positions[num], radii[num]); ++num;
        minExtent = sChaseMinExtent * radii[0];
    }
    FrameSubjects(deltaTime, positions, radii, num, minExtent, 0.25f);
}

//======================================================================================================================
float RocrowIntro::FitFOV(const Vector3* positions, const float* radii, int num, float minExtent,
    float& closestDistanceToCamera) const
{
    const float aspectRatio = PicaSim::GetInstance().GetMainViewport().GetAspectRatio();
    return ComputeFramingFOV(mCameraTransform.mTM.GetTrans(), mAim, positions, radii, num, sFramingMargin, minExtent,
        aspectRatio, closestDistanceToCamera);
}

//======================================================================================================================
void RocrowIntro::SetFraming(float deltaTime, const Vector3& aimTarget, float aimTime, float fovTarget, float fovTime,
    float closestDistanceToCamera)
{
    fovTarget = ClampToRange(fovTarget, sMinFOV, sMaxFOV);
    if (!mCameraValid)
    {
        mAim = aimTarget;
        mFOV = fovTarget;
        mCameraValid = true;
    }
    else
    {
        if (deltaTime > 0.0f)
            mAim += (aimTarget - mAim) * (1.0f - expf(-deltaTime / aimTime));
        if (fovTime < 0.0f)
            fovTime = fovTarget > mFOV ? sWidenTime : sNarrowTime;
        mFOV = ExponentialApproach(mFOV, fovTarget, deltaTime, fovTime);
    }

    const Vector3 cameraPos = mCameraTransform.mTM.GetTrans();
    const float aspectRatio = PicaSim::GetInstance().GetMainViewport().GetAspectRatio();
    const float frameDist = Maximum((mAim - cameraPos).GetLength(), 0.1f);
    mCameraTarget.mPosition = mAim;
    mCameraTarget.mRadius = FramingRadiusForFOV(mFOV, frameDist, aspectRatio);
    mCameraTarget.mClosestDistanceToCamera = Maximum(closestDistanceToCamera, 0.1f);
}

//======================================================================================================================
void RocrowIntro::FrameSubjects(float deltaTime, const Vector3* positions, const float* radii, int num, float minExtent,
    float aimTime)
{
    Vector3 centre(0, 0, 0);
    for (int i = 0 ; i != num ; ++i)
        centre += positions[i];
    centre *= 1.0f / num;
    if (!mCameraValid)
        mAim = centre;
    float closestDistanceToCamera = FLT_MAX;
    // Aim first, then the field of view that fits them around where the camera is actually aimed
    if (mCameraValid && deltaTime > 0.0f)
        mAim += (centre - mAim) * (1.0f - expf(-deltaTime / aimTime));
    const float fov = FitFOV(positions, radii, num, minExtent, closestDistanceToCamera);
    SetFraming(deltaTime, mAim, aimTime, fov, -1.0f, closestDistanceToCamera);
}

//======================================================================================================================
void RocrowIntro::ApplyCamera()
{
    // PicaSim::HandleMode set the camera up for the player's view at the start of this frame: take it over
    Camera* camera = PicaSim::GetInstance().GetMainViewport().GetCamera();
    camera->SetUserData((void*) CAMERA_GROUND); // it is a camera standing on the ground, whatever view the player has
    camera->SetCameraTransform(&mCameraTransform);
    camera->SetCameraTarget(&mCameraTarget);
    camera->DisableAutoZoom();
    camera->SetVerticalFOV(mFOV);
}

//======================================================================================================================
bool RocrowIntro::CheckSkip(float deltaTime)
{
    if (deltaTime > 0.0f)
        mPlayTime += deltaTime;
    ++mUpdatesSinceStart;

    // Not a key press still being reported from the frame it started (e.g. the one that closed the last mission's
    // result dialog)
    if (mUpdatesSinceStart > 1 && (Input::GetInstance().GetKeyState(SDLK_SPACE) & KEY_STATE_PRESSED))
        return true;

    // A new tap on the screen - but not one that was already down when the intro started playing (e.g. the tap on
    // the play button that started it), and not while paused, when taps are for the pause menu's buttons
    const int touchCount = Input::GetInstance().GetTouchCount();
    const bool newTouch = touchCount > mPrevTouchCount;
    mPrevTouchCount = touchCount;
    return newTouch && deltaTime > 0.0f && mPlayTime > sMinPlayTimeBeforeTapSkip;
}

//======================================================================================================================
void RocrowIntro::GxRender(DisplayConfig& displayConfig) const
{
    if (!mInitialised || mPhase == PHASE_FINISHED || !PicaSim::GetInstance().GetShowUI())
        return;

    const Language language = PicaSim::GetInstance().GetSettings().mOptions.mLanguage;
    FontRenderer& font = FontRenderer::GetInstance();
    const uint32 origColour = font.GetColourABGR();
    const uint16 fontHeight = font.GetFontHeight();
    // Along the bottom of the screen (y runs down from mBottom, see ChallengeFreeFly::GxRender)
    font.SetRect(displayConfig.mLeft, (int16) (displayConfig.mBottom + displayConfig.mHeight - fontHeight * 3 / 2),
        (int16) displayConfig.mWidth, fontHeight);
    font.SetAlignmentHor(FONT_ALIGN_CENTRE);
    font.SetColourABGR(0xc0ffffff);
    font.RenderText(TXT(PS_ROCROWSKIPINTRO));
    font.SetColourABGR(origColour);
}
