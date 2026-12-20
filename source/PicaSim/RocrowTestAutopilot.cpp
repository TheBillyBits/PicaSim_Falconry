#include "RocrowTestAutopilot.h"
#include "Aeroplane.h"

#include <cmath>

static const float sOrbitRadius = 100.0f;      ///< m: circling round the field's centre...
static const float sClimbTarget = 140.0f;      ///< ... climbing to this far above the pilot (the climb ends when the falcon is at 120 m)...
static const float sDiveTarget = 18.0f;        ///< ... diving to this (the dive ends at 30 m)...
static const float sEvadeHeight = 55.0f;       ///< ... and circling at this while the falcon attacks
static const float sPassLength = 160.0f;       ///< Capture: passes this far either side of the zone's centre...
static const float sPassHeight = 14.0f;        ///< ... this high over the zone...
static const float sPassApproachHeight = 30.0f; ///< ... coming down from this

//======================================================================================================================
void RocrowTestAutopilot::Update(float deltaTime, const Aeroplane& aeroplane, int phase, const Vector3& zoneCentre,
    const Vector3& observerPos)
{
    const Vector3 pos = aeroplane.GetTransform().GetTrans();
    Vector3 target;
    float throttle = 1.0f;
    float maxBank = 40.0f;
    float maxDescent = 0.35f;
    mTime += deltaTime;

    if (phase <= 2)
    {
        // Circle the field anticlockwise: head along the circle, steering in or out towards its radius
        Vector3 out(pos.x - zoneCentre.x, pos.y - zoneCentre.y, 0.0f);
        const float distance = out.GetLength();
        SafeNormalise(out, Vector3(1, 0, 0));
        const Vector3 along = Vector3(0, 0, 1).Cross(out);
        const float correction = ClampToRange((sOrbitRadius - distance) / sOrbitRadius * 1.5f, -1.0f, 1.0f);
        Vector3 dir = GetSafeNormalised(along + out * correction);
        const float height = phase == 0 ? sClimbTarget : (phase == 1 ? sDiveTarget : sEvadeHeight);
        if (phase == 1)
        {
            // A steep, fast dive, as a pilot shaking the falcon off would
            maxDescent = 0.9f;
            throttle = 0.7f;
        }
        else if (phase == 2)
        {
            // Evading: fast, jinking hard one way then the other every few seconds
            const float jink = fmodf(mTime, 12.0f) < 6.0f ? 0.6f : -0.6f;
            const float c = cosf(jink), s = sinf(jink);
            dir = GetSafeNormalised(Vector3(dir.x * c - dir.y * s, dir.x * s + dir.y * c, 0.0f) + out * correction);
            throttle = 1.0f;
            maxBank = 45.0f;
        }
        target = pos + dir * 40.0f;
        target.z = observerPos.z + height;
        if (phase == 0)
            throttle = 1.0f;
    }
    else
    {
        // Capture: slow, low passes along the runway (along x), turning round at either end
        const float along = (pos.x - zoneCentre.x) * mPassDirection;
        if (along > sPassLength)
            mPassDirection = -mPassDirection;
        const float alongNow = (pos.x - zoneCentre.x) * mPassDirection;
        target = Vector3(zoneCentre.x + mPassDirection * (alongNow + 40.0f), zoneCentre.y, 0.0f);
        const float nearZone = ClampToRange(1.0f - (fabsf(alongNow) - 30.0f) / 60.0f, 0.0f, 1.0f);
        target.z = observerPos.z + Interpolate(sPassApproachHeight, sPassHeight, nearZone);
        throttle = 0.45f;
        maxBank = 35.0f;
    }
    Fly(deltaTime, aeroplane, target, throttle, maxBank, maxDescent);
}

//======================================================================================================================
/// Steers at target as the falcon's own AI does (see AIControllerFalcon::Fly): roll to turn towards it, pitch to hold
/// the flight path angle that reaches its height, and some more back pressure in a bank
void RocrowTestAutopilot::Fly(float deltaTime, const Aeroplane& aeroplane, const Vector3& target, float throttle,
    float maxBankDegrees, float maxDescent)
{
    const Transform tm = aeroplane.GetTransform();
    const Vector3 pos = tm.GetTrans();
    const Vector3 vel = aeroplane.GetVelocity();
    Vector3 horVel(vel.x, vel.y, 0.0f);
    const float horSpeed = horVel.GetLength();
    Vector3 horFwd(tm.RowX().x, tm.RowX().y, 0.0f);
    SafeNormalise(horFwd, Vector3(1, 0, 0));
    const Vector3 headingVec = horSpeed > 3.0f ? horVel : horFwd;

    const Vector3 delta = target - pos;
    const Vector3 horDelta(delta.x, delta.y, 0.0f);
    const float horDist = Maximum(horDelta.GetLength(), 1.0f);

    const float heading = atan2f(headingVec.x, headingVec.y);
    const float desiredHeading = atan2f(horDelta.x, horDelta.y);
    const float headingChange = WrapToRange(desiredHeading - heading, -PI, PI);
    const float maxBank = DegreesToRadians(maxBankDegrees);
    const float desiredRoll = ClampToRange(headingChange * 1.0f, -maxBank, maxBank);
    const float currentRoll = asinf(ClampToRange(tm.RowY().z, -1.0f, 1.0f));
    const float roll = ClampToRange(RadiansToDegrees(desiredRoll - currentRoll) * 0.04f, -1.0f, 1.0f);

    // Pitch (+ve is down)
    const float desiredGamma = ClampToRange(atan2f(delta.z, horDist), -maxDescent, 0.3f);
    const float currentGamma = atan2f(vel.z, Maximum(horSpeed, 0.1f));
    float pitch = -RadiansToDegrees(fabsf(currentRoll)) * 0.012f;
    pitch -= (desiredGamma - currentGamma) * 2.5f;
    pitch = ClampToRange(pitch, -1.0f, 1.0f);

    mOutput[CHANNEL_AILERONS] = ExponentialApproach(mOutput[CHANNEL_AILERONS], roll, deltaTime, 0.1f);
    mOutput[CHANNEL_ELEVATOR] = ExponentialApproach(mOutput[CHANNEL_ELEVATOR], pitch, deltaTime, 0.05f);
    mOutput[CHANNEL_THROTTLE] = ExponentialApproach(mOutput[CHANNEL_THROTTLE], throttle, deltaTime, 0.5f);
    mOutput[CHANNEL_RUDDER] = 0.0f;
}

//======================================================================================================================
float RocrowTestAutopilot::GetControl(Channel channel) const
{
    switch (channel)
    {
    case CHANNEL_AILERONS:
    case CHANNEL_ELEVATOR:
    case CHANNEL_RUDDER:
    case CHANNEL_THROTTLE:
        return mOutput[channel];
    case CHANNEL_SMOKE1:
    case CHANNEL_SMOKE2:
        return -1.0f; // off (centred is on)
    default:
        return 0.0f;
    }
}
