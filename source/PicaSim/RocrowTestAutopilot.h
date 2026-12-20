#ifndef ROCROW_TEST_AUTOPILOT_H
#define ROCROW_TEST_AUTOPILOT_H

#include "Controller.h"
#include "Framework.h"

class Aeroplane;

//======================================================================================================================
/// A test pilot for FalconryRC, for trying the mission out without anyone at the controls: it flies the player's
/// aeroplane through the whole mission by itself - circling up to above the climb height, a steep fast dive, jinking
/// hard round the field while the falcon attacks, then slow, low passes along the runway to be caught over it. Only
/// used when the environment variable PICASIM_TEST_AUTOPILOT is set (see ChallengeFreeFly), in place of the player's
/// own controller (which is left untouched); never in normal play.
class RocrowTestAutopilot : public Controller
{
public:
    /// The mission phase, as ChallengeFreeFly::RocrowPhase: 0 climb, 1 dive, 2 evade, 3 capture
    void Update(float deltaTime, const Aeroplane& aeroplane, int phase, const Vector3& zoneCentre,
        const Vector3& observerPos);

    float GetControl(Channel channel) const OVERRIDE;

private:
    void Fly(float deltaTime, const Aeroplane& aeroplane, const Vector3& target, float throttle, float maxBankDegrees,
        float maxDescent);

    float mOutput[MAX_CHANNELS] = {};
    float mPassDirection = 1.0f;    ///< Capture: which way along the runway the current pass goes
    float mTime = 0.0f;
};

#endif
