#include "HandLaunchedAeroplane.h"
#include "Aeroplane.h"
#include "AeroplanePhysics.h"
#include "AeroplaneGraphics.h"
#include "GameSettings.h"
#include "PicaSim.h"

static const float sBellyHeight = 0.08f;    ///< How far its centre sits above the hand, as a fraction of its model radius
static const float sRefSpeed = 15.0f;       ///< Speed at which the level-flight gains are as given (as the AI pilots)
static const float sLevelPitchGain = 3.5f;  ///< Elevator per radian of flight path angle (as AIControllerFalcon::Fly)
static const float sHeadingRudderGain = 3.0f; ///< Taking off: rudder per radian off the heading

//======================================================================================================================
HandLaunchedAeroplane::HandLaunchedAeroplane() : mReleased(false), mElevator(0.0f), mAilerons(0.0f)
{
    mHeldTM.SetIdentity();
}

//======================================================================================================================
HandLaunchedAeroplane::~HandLaunchedAeroplane()
{
    Terminate();
}

//======================================================================================================================
bool HandLaunchedAeroplane::Init(const char* aeroplaneSettingsFile, LoadingScreenHelper* loadingScreen)
{
    TRACE_METHOD_ONLY(ONCE_2);
    Terminate();

    AeroplaneSettings as;
    if (!as.LoadFromFile(aeroplaneSettingsFile))
    {
        TRACE("HandLaunchedAeroplane::Init - failed to load %s", aeroplaneSettingsFile);
        return false;
    }

    // Start it off beside the observer, sitting on the ground, until it is first held
    const Vector3 observerPos = PicaSim::GetInstance().GetObserver().GetCameraTransform(0).GetTrans();
    mAeroplane = std::make_unique<Aeroplane>(*this);
    mAeroplane->Init(as, &observerPos, loadingScreen);
    mAeroplane->LaunchAtPosition(observerPos, Vector3(1, 0, 0));
    mHeldTM = mAeroplane->GetTransform();
    mReleased = false;
    return true;
}

//======================================================================================================================
void HandLaunchedAeroplane::Terminate()
{
    if (mAeroplane)
    {
        mAeroplane->Terminate();
        mAeroplane.reset();
    }
    mReleased = false;
}

//======================================================================================================================
void HandLaunchedAeroplane::Hold(const Vector3& handPos, const Vector3& fwd, float noseUpAngle)
{
    if (!mAeroplane)
        return;

    Vector3 horFwd(fwd.x, fwd.y, 0.0f);
    SafeNormalise(horFwd, Vector3(1, 0, 0));
    const Vector3 left = Vector3(0, 0, 1).Cross(horFwd);
    const Vector3 nose = horFwd * cosf(noseUpAngle) + Vector3(0, 0, sinf(noseUpAngle));
    Transform tm;
    SetRowX(tm, nose);
    SetRowY(tm, left);
    SetRowZ(tm, nose.Cross(left));
    const float radius = mAeroplane->GetGraphics() ? mAeroplane->GetGraphics()->GetModelBoundingRadius() : 0.5f;
    tm.SetTrans(handPos + tm.RowZ() * (sBellyHeight * radius));
    mHeldTM = tm;

    // In the hand, nothing pushes it about (it overlaps the hand that holds it), and it doesn't fall or fly
    if (mAeroplane->GetPhysics())
        mAeroplane->GetPhysics()->SetContactResponse(false);
    mAeroplane->SetTransform(mHeldTM, Vector3(0, 0, 0), Vector3(0, 0, 0));
    mReleased = false;
}

//======================================================================================================================
void HandLaunchedAeroplane::Release(float speed, float climbAngle)
{
    if (!mAeroplane || mReleased)
        return;

    // A fresh launch (flight time, crash state, physics) from exactly where it was held, at the throw's speed
    const Vector3 dir = mHeldTM.RowX();
    mAeroplane->LaunchAtPosition(mHeldTM.GetTrans(), dir);
    mAeroplane->SetTransform(mHeldTM, dir * speed, Vector3(0, 0, 0));
    if (mAeroplane->GetPhysics())
        mAeroplane->GetPhysics()->SetContactResponse(true);
    mReleased = true;
    mElevator = 0.0f;
    mAilerons = 0.0f;
    mRotateSpeed = 0.0f;
    mClimbAngle = climbAngle;
    mHoldHeading = false;
    mRudder = 0.0f;
}

//======================================================================================================================
void HandLaunchedAeroplane::PlaceOnGround(const Vector3& pos, const Vector3& fwd)
{
    if (!mAeroplane)
        return;
    // A fresh launch, standing on its wheels (see Aeroplane::LaunchAtPosition), with the engine idle until it takes off
    mAeroplane->LaunchAtPosition(pos, fwd);
    if (mAeroplane->GetPhysics())
        mAeroplane->GetPhysics()->SetContactResponse(true);
    mHeldTM = mAeroplane->GetTransform();
    mReleased = false;
    mElevator = 0.0f;
    mAilerons = 0.0f;
}

//======================================================================================================================
void HandLaunchedAeroplane::StartTakeoff(float rotateSpeed, float climbAngle)
{
    if (!mAeroplane || mReleased)
        return;
    mReleased = true;
    mElevator = 0.0f;
    mAilerons = 0.0f;
    mRotateSpeed = rotateSpeed;
    mClimbAngle = climbAngle;
    mHoldHeading = true;
    mHeading = Vector3(mAeroplane->GetTransform().RowX().x, mAeroplane->GetTransform().RowX().y, 0.0f);
    SafeNormalise(mHeading, Vector3(1, 0, 0));
    mRudder = 0.0f;
}

//======================================================================================================================
/// Straight and level, the way the AI pilots fly towards a target at their own height (see AIControllerFalcon::Fly):
/// the elevator answers any climb or sink in the flight path (-ve elevator is nose up), with the gains eased off at
/// speed, where the controls bite harder, and a little extra up elevator to hold the nose up if it banks; the ailerons
/// hold the wings level. Taking off, the flight path it holds is level until it is fast enough, then the climb.
void HandLaunchedAeroplane::Update(float deltaTime)
{
    if (!mAeroplane || !mReleased || deltaTime <= 0.0f)
        return;

    const AIAeroplaneSettings& aias = mAeroplane->GetAeroplaneSettings().mAIAeroplaneSettings;
    const Transform& tm = mAeroplane->GetTransform();
    const Vector3 vel = mAeroplane->GetVelocity();
    const float horSpeed = sqrtf(vel.x * vel.x + vel.y * vel.y);
    const float flightPathAngle = atan2f(vel.z, Maximum(horSpeed, 0.1f));
    const float roll = asinf(ClampToRange(tm.RowY().z, -1.0f, 1.0f));
    const float speedGainScale = ClampToRange(sRefSpeed / Maximum(vel.Dot(tm.RowX()), 1.0f), 0.3f, 1.0f);

    const float airSpeed = vel.Dot(tm.RowX());
    const float wantedFlightPathAngle = airSpeed >= mRotateSpeed ? mClimbAngle : 0.0f;
    float pitchControl = (flightPathAngle - wantedFlightPathAngle) * sLevelPitchGain * speedGainScale -
        RadiansToDegrees(fabsf(roll)) * aias.mControlPitchControlPerRollAngle * speedGainScale;
    pitchControl = ClampToRange(pitchControl, -1.0f, 1.0f) * aias.mControlMaxPitchControl;
    const float rollControl = ClampToRange(RadiansToDegrees(-roll) * aias.mControlRollControlPerRollAngle, -1.0f, 1.0f) *
        aias.mControlMaxRollControl;

    mElevator = ExponentialApproach(mElevator, pitchControl, deltaTime, aias.mControlPitchTimeScale);
    mAilerons = ExponentialApproach(mAilerons, rollControl, deltaTime, aias.mControlRollTimeScale);

    // Taking off: the rudder (and nose wheel) keep its nose the way it set off (+ve rudder turns it right, clockwise
    // from above, like +ve aileron)
    if (mHoldHeading)
    {
        const float heading = atan2f(tm.RowX().x, tm.RowX().y);
        const float wantedHeading = atan2f(mHeading.x, mHeading.y);
        const float turnRight = WrapToRange(wantedHeading - heading, -PI, PI);
        mRudder = ExponentialApproach(mRudder, ClampToRange(turnRight * sHeadingRudderGain, -1.0f, 1.0f), deltaTime, 0.1f);
    }
}

//======================================================================================================================
void HandLaunchedAeroplane::SetHidden(bool hidden)
{
    if (mAeroplane && mAeroplane->GetGraphics())
        mAeroplane->GetGraphics()->SetHidden(hidden);
}

//======================================================================================================================
float HandLaunchedAeroplane::GetControl(Channel channel) const
{
    switch (channel)
    {
    case CHANNEL_THROTTLE:
        return mReleased ? 1.0f : 0.0f;
    case CHANNEL_ELEVATOR:
        return mReleased ? mElevator : 0.0f;
    case CHANNEL_AILERONS:
        return mReleased ? mAilerons : 0.0f;
    case CHANNEL_RUDDER:
        return mReleased && mHoldHeading ? mRudder : 0.0f;
    case CHANNEL_SMOKE1:
    case CHANNEL_SMOKE2:
    case CHANNEL_HOOK:
        return -1.0f;
    default:
        return 0.0f;
    }
}
