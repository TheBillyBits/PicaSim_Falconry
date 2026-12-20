#ifndef AI_CONTROLLERFALCON_H
#define AI_CONTROLLERFALCON_H

#include "AIController.h"
#include "FalconRadar.h"
#include "GameSettings.h"

#include <deque>

//======================================================================================================================
/// A falcon that hunts the player's aeroplane. It flies with the normal aeroplane physics (the falcon is just an
/// Aeroplane), and this controller supplies the "hunting brain": not artificial intelligence of any kind, just a short
/// script of game logic that runs every frame (see UpdateChase) - in the Climb it flies at the prey's speed, gains height
/// behind it weaving gently from side to side and stoops on it from above; in the Dive it flies down the prey's own line, closing
/// in along it; in Evade and Capture it chases 30% faster than the prey. It climbs slower than it, and if it overshoots it in an attack it turns straight back and takes up the chase again.
///
/// The falcon starts a little behind the prey and goes after it straight away. What the mission phase changes (see
/// MissionPhase/SetMissionPhase, which ROCROW drives from the climb/dive/evade/capture state of the mission) is what
/// reaching the prey does.
class AIControllerFalcon : public AIController
{
public:
    AIControllerFalcon(const AIControllersSettings::AIControllerSetting& aiController, int AIControllerIndex);
    bool Init(LoadingScreenHelper* loadingScreen) OVERRIDE;
    void Terminate() OVERRIDE;
    void Reset() OVERRIDE;
    void EntityUpdate(float deltaTime, int entityLevel) OVERRIDE;
    void Relaunched() OVERRIDE;

    /// True once the falcon has touched the aeroplane, until ClearCaught() is called
    bool HasCaughtPrey() const {return mPreyCaught;}
    float GetSurvivalTime() const {return mSurvivalTime;}
    void ClearCaught() {mPreyCaught = false;}

    /// True once the falcon has struck the aeroplane too fast to take hold of it - it has hit it instead (in any
    /// mission phase but Capture, where it always takes hold) and bounced off, rather than catching it - until
    /// ClearHit() is called. The challenge decides
    /// what the blow does to the aeroplane: relativeVelocity is the falcon's velocity relative to it at the moment of
    /// the blow, and fromLeft whether the falcon was on its left.
    bool HasHitPrey() const {return mPreyHit;}
    const Vector3& GetHitRelativeVelocity() const {return mHitRelativeVelocity;}
    bool GetHitFromLeft() const {return mHitFromLeft;}
    /// Where the blow landed (between the two, nearer the prey), e.g. for the burst of feathers
    const Vector3& GetHitPosition() const {return mHitPosition;}
    void ClearHit() {mPreyHit = false;}

    /// How many times it has missed the prey so far (a pass that ended without a catch or a blow), and by how much
    /// the last one missed - for scoring a close miss
    int GetNumMisses() const {return mNumMisses;}
    float GetLastMissDistance() const {return mLastMissDistance;}

    /// ROCROW Capture: once caught, the challenge can hold the falcon onto its prey (rather than resetting it
    /// immediately) so they fall together and where they land decides the outcome. While grabbed, the falcon stops
    /// hunting entirely and instead just rides along, matching the prey's position and orientation (offset up a
    /// little, as if gripping it) every frame - the prey's own controls are up to the challenge (e.g. taking them
    /// away). If dragDown is given, the falcon's weight also pulls that aeroplane down and checks its forward speed
    /// every physics substep, so the pair really fall rather than gliding a long way off with the aeroplane's lift.
    /// Call with false to let go and resume the normal hunt. With smoke, the falcon trails smoke while it holds on.
    void SetGrabbedOntoPrey(bool grabbed, Aeroplane* dragDown = nullptr, bool smoke = false);
    /// Per second: how quickly a grabbed prey's horizontal speed dies away - e.g. to predict where it will come down
    static float GetGrabForwardDamping();

    /// Which falcon this is (see Options::FalconSpecies) - call before Init, and build it from GetSettingsFile(species).
    /// Defaults to the peregrine.
    void SetSpecies(Options::FalconSpecies species) {mSpecies = species;}
    /// The aeroplane settings each species flies with
    static const char* GetSettingsFile(Options::FalconSpecies species);

    /// Hunt this aeroplane instead of the player's (e.g. the lure the player tows)
    void SetPrey(const Aeroplane* prey) {mPreyOverride = prey;}
    bool IsHuntingLure() const {return mPreyOverride != nullptr;}

    /// So the challenge can show mission status (e.g. ROCROW's climb/dive/evade timer) alongside the radar
    FalconRadar* GetRadar() const {return mRadar.get();}

    /// ROCROW's climb/dive/evade/capture mission state. The chase is the same in every phase (see UpdateChase); what
    /// changes is what reaching the prey does: in Capture the falcon always takes hold of it (from a little further
    /// out, and looking ahead to the closest it will come), the catch the pilot is after; in the others, reaching it too
    /// fast is a blow (see HasHitPrey), and slowly enough to take hold, a catch that ends the mission.
    enum MissionPhase {MISSION_CLIMB, MISSION_DIVE, MISSION_EVADE, MISSION_CAPTURE};
    /// Defaults to MISSION_EVADE, so a falcon used outside ROCROW (e.g. a generic free-flight AI) hunts at full
    /// strength unless told otherwise.
    void SetMissionPhase(MissionPhase phase);

    /// ROCROW intro: call before Init. The intro's falcon is built at a real falcon's size - its model radius (about
    /// half its wingspan) resized to modelRadius - instead of being resized to look as big as the aeroplane it hunts:
    /// it sits on a falconer's fist, next to a person. And it has no radar.
    void SetIntroFalcon(bool introFalcon, float modelRadius) {mIntroFalcon = introFalcon; mIntroModelRadius = modelRadius;}

    /// ROCROW intro: sit on a falconer's fist, upright with the talons (legs swung down) at talonPos, facing along the
    /// horizontal direction fwd. Like SetGrabbedOntoPrey it is then held there every frame instead of flying - call
    /// this every frame as the fist moves - until Release.
    void SetPerch(const Vector3& talonPos, const Vector3& fwd);
    /// Leaves the perch with this velocity and takes off: it climbs away straight ahead, beating its wings at full
    /// power, for takeoffDuration seconds (if < 0, sTakeoffDuration), and then starts the normal hunt. Climbing out
    /// for longer than it takes to get there, it circles the point it was climbing towards. If chase is given it
    /// flies straight off after that aeroplane instead, at its height however low it is, closing in to a little way
    /// behind it and following it there.
    void Release(const Vector3& velocity, float takeoffDuration = -1.0f, const Aeroplane* chase = nullptr);
    bool IsPerched() const {return mState == STATE_PERCHED;}

    /// ROCROW intro: the hunt's own falcon is kept out of sight, radar and all, while the intro plays
    void SetHidden(bool hidden);

private:
    /// PERCHED and TAKEOFF are only for the ROCROW intro (see SetPerch and Release)
    enum State {STATE_WAIT, STATE_CHASE, STATE_PERCHED, STATE_TAKEOFF};

    Vector3 GetLaunchPos() const;
    void SpawnBehindPrey();
    void PickDiveAttackAngle();
    void RecordPreyTrail(float deltaTime);
    Vector3 TrailPointBehind(float gap) const;
    bool IsPlayerAirborne() const;
    void UpdateWaiting(float deltaTime);
    void UpdateChase(float deltaTime);
    void UpdateTakeoff(float deltaTime);
    void EnterState(State state);
    void EnterHuntState();
    void UpdatePrey(const Aeroplane* prey);
    void EndAttack(float missDistance, bool strike, bool blow = false);
    void ApplyGrabDrag();
    void ApplyAirBrake();
    void UpdateLegs(float deltaTime);
    float GetStrikeDistance() const;
    /// contactFraction: of the sum of the two models' radii (0 for the usual sHitContactFraction)
    bool IsTouchingPrey(const Vector3& relPos, float contactFraction = 0.0f) const;
    const Aeroplane* GetPrey() const;
    void Fly(float deltaTime, const Vector3& targetPos, float maxDescentAngle, float maxClimbAngle, float throttle,
        float aggression, float maxBankOverride = -1.0f, float minAltitude = 8.0f, float bankGain = 1.0f);
    static const char* GetStateName(State state);
    static const char* GetMissionPhaseName(MissionPhase phase);

    const AIControllersSettings::AIControllerSetting& mAIControllerSetting;
    const Aeroplane* mPreyOverride;
    std::unique_ptr<FalconRadar> mRadar;

    State mState;
    Vector3 mTargetPos;         ///< Where the flight controller is currently steering
    Vector3 mPreyPos;
    Vector3 mPreyVel;
    Vector3 mPreyFwd;           ///< Horizontal unit direction the prey is heading
    bool  mHavePrey;
    float mMinDistThisAttack;
    float mBestSpeed;           ///< Peak speed in the current attack
    float mDiagTimer;
    bool  mWaiting;             ///< Holding off at a distance until the player's aeroplane is flying
    float mAirborneTime;        ///< How long the player has been airborne while we wait
    float mSpeedIntegral;       ///< Integral term of the speed governor
    float mAttack;              ///< 0..1: how close the chase is to its hold distance (diagnostic only)
    MissionPhase mMissionPhase; ///< Driven by ROCROW; see SetMissionPhase
    float mHuntTime = 0.0f;            ///< Seconds since it started the hunt (see sHuntStartGrace)
    float mPreyClimbRef = 3.0f;        ///< The prey's recent rate of climb (m/s), which the falcon's own is a share of
    float mAirBrakeDecel = 0.0f;       ///< m/s/s: spreading its wings and tail to slow down (see ApplyAirBrake)
    bool  mRecovering = false;         ///< Turning back after the prey, having overtaken it (see UpdateChase)...
    float mRecoverTime = 0.0f;         ///< ... for this long...
    float mRecoverStartHeight = 0.0f;  ///< ... from this height (for the trace)
    float mPhaseTime = 0.0f;           ///< Seconds in the mission phase it is in
    float mDiveHoldHeight = 0.0f;      ///< Its height as the Dive began (the gyrfalcon holds it a while, see UpdateChase)
    float mGyrDiveAttackAngle = 0.0f;  ///< Radians: the gyrfalcon waits in the Dive until the prey is this far below it (see PickDiveAttackAngle)
    /// The Climb's stoops (see UpdateChase): flying along at the prey's speed, stooping on it, or zooming back up after one
    enum ClimbStoop {STOOP_NONE, STOOP_DIVING, STOOP_ZOOMING};
    ClimbStoop mClimbStoop = STOOP_NONE;
    float mClimbCeiling = 0.0f;        ///< The height (m) it may climb no higher than in the Climb, rising steadily...
    bool  mClimbCeilingValid = false;  ///< ... from where it was when the hunt started
    float mStoopTime = 0.0f;           ///< Seconds in the stoop or zoom it is in
    float mStoopCooldown = 0.0f;       ///< Seconds until it may stoop again
    bool  mRingingUp = false;          ///< The Climb: well below the prey, gaining height behind it, weaving from side to side...
    float mWeaveTime = 0.0f;           ///< ... for this long (s)
    float mClimbLimit = 0.0f;          ///< Radians: the steepest it may climb, followed smoothly (see UpdateChase)
    bool  mGliding = false;            ///< Diving steeply, wings still (see UpdateChase)...
    float mBeatTime = 0.0f;            ///< ... but beating them for this long yet (s): as a dive starts, or for a burst of speed...
    float mSprintCooldown = 0.0f;      ///< ... the next burst not for this long (s)
    float mPrevSpeed = 0.0f;           ///< m/s, last frame...
    float mAccel = 0.0f;               ///< ... and how fast it is speeding up (m/s/s, smoothed)
    std::deque<Vector3> mPreyTrail;    ///< Where the prey has been lately, newest last, every sTrailInterval (see TrailPointBehind)
    float mTrailTimer = 0.0f;
    bool  mDiveOnLine = false;         ///< The Dive: on the prey's line, closing in along it...
    float mDiveGap = 0.0f;             ///< ... to this far behind it, measured along its path (m), shrinking steadily
    int   mNumAttacks;
    int   mNumStrikes;
    int   mNumMisses = 0;       ///< See GetNumMisses
    float mLastMissDistance = 0.0f;
    bool  mPreyCaught;
    float mSurvivalTime;        ///< Flight time of the prey when it was caught
    bool  mGrabbedOntoPrey;     ///< See SetGrabbedOntoPrey
    bool  mGrabSmoke = false;   ///< See SetGrabbedOntoPrey
    Aeroplane* mDraggedPrey;    ///< See SetGrabbedOntoPrey: non-null while the physics substeps should drag it down
    bool  mPrePhysicsRegistered; ///< Registered for the physics substeps (for ApplyGrabDrag)
    bool  mPreyHit;             ///< See HasHitPrey
    Vector3 mHitRelativeVelocity;
    Vector3 mHitPosition = Vector3(0, 0, 0);
    bool  mHitFromLeft;
    float mHitCooldown;         ///< Seconds after a blow before it can strike (hit or catch) again
    Vector3 mPrevRelPos;        ///< Last frame's prey position relative to the falcon (see IsTouchingPrey)...
    Vector3 mPrevRelVel;        ///< ... and the falcon's velocity relative to the prey then, before any collision since
    bool  mHavePrevRel;
    float mLegsExtension;       ///< 0 = legs tucked up, 1 = swung forward to strike/hold (see UpdateLegs)
    bool  mIntroFalcon;         ///< See SetIntroFalcon
    float mIntroModelRadius;    ///< See SetIntroFalcon
    Options::FalconSpecies mSpecies; ///< See SetSpecies
    bool  mHidden;              ///< See SetHidden
    Transform mPerchTM;         ///< Where it is held while perched (see SetPerch)
    Vector3 mTakeoffTarget;     ///< Where it climbs towards after leaving the perch (see Release)
    float mTakeoffTimer;        ///< Seconds of the takeoff climb left
    const Aeroplane* mTakeoffChase; ///< What it flies straight off after instead of climbing away, if anything (see Release)
};

#endif
