#ifndef HAND_LAUNCHED_AEROPLANE_H
#define HAND_LAUNCHED_AEROPLANE_H

#include "Controller.h"
#include "Framework.h"

#include <memory>

class Aeroplane;

//======================================================================================================================
/// ROCROW intro: an aeroplane held up in someone's hand and then thrown into the air, the way an RC aeroplane is hand
/// launched. While held it is fixed to the hand every frame (call Hold as the hand moves), with the engine idle; once
/// thrown (Release) it flies itself at full power, straight and level - neither climbing nor sinking - holding its
/// wings level and its flight path horizontal (call Update every frame for that). It is its own controller.
/// Or, for an aeroplane with wheels: set down on the ground (PlaceOnGround), engine idle, and then taking off by itself
/// (StartTakeoff) - a run along the ground at full power, lifting off once fast enough and climbing away gently.
///
/// It is just a prop for the intro, separate from the player's aeroplane: it isn't a camera target, nothing hunts it,
/// and the game never relaunches it.
class HandLaunchedAeroplane : public Controller
{
public:
    HandLaunchedAeroplane();
    ~HandLaunchedAeroplane();

    /// Loads the aeroplane from its settings (e.g. "SystemSettings/Aeroplane/RocrowCrow.xml")
    bool Init(const char* aeroplaneSettingsFile, LoadingScreenHelper* loadingScreen);
    void Terminate();

    /// Holds it with its belly resting on handPos, its nose along the horizontal direction fwd, pitched up by
    /// noseUpAngle (radians)
    void Hold(const Vector3& handPos, const Vector3& fwd, float noseUpAngle);
    /// Lets go of it, thrown at speed (m/s) straight along its nose, from wherever it was last held - then flying off
    /// climbing at climbAngle (radians; 0: straight and level)
    void Release(float speed, float climbAngle = 0.0f);

    /// Sets it down on the ground at pos (projected down onto the terrain), its nose along the horizontal direction
    /// fwd, standing still with the engine idle
    void PlaceOnGround(const Vector3& pos, const Vector3& fwd);
    /// From the ground: full power, wings level, keeping straight on the way it points with the rudder (on the ground
    /// a crosswind would swing it round into the wind), and once faster than rotateSpeed (m/s through the air) a climb
    /// at climbAngle (radians)
    void StartTakeoff(float rotateSpeed, float climbAngle);
    bool IsReleased() const {return mReleased;}

    /// Once thrown, flies it straight and level (see above)
    void Update(float deltaTime);

    /// While hidden it isn't drawn
    void SetHidden(bool hidden);

    Aeroplane* GetAeroplane() {return mAeroplane.get();}
    const Aeroplane* GetAeroplane() const {return mAeroplane.get();}

    float GetControl(Channel channel) const OVERRIDE;

private:
    std::unique_ptr<Aeroplane> mAeroplane;
    Transform mHeldTM;
    bool mReleased;
    float mElevator;  ///< Once thrown: what Update is flying it with
    float mAilerons;
    float mRotateSpeed = 0.0f; ///< Taking off: holds the flight path level until this fast (0 when thrown)...
    float mClimbAngle = 0.0f;  ///< ... then climbs at this (radians; when thrown, as Release was given)
    bool mHoldHeading = false; ///< Taking off: steers with the rudder to keep going this way
    Vector3 mHeading = Vector3(1, 0, 0);
    float mRudder = 0.0f;
};

#endif
