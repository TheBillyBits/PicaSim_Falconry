#include "AIControllerFalcon.h"
#include "Menus/PicaDialog.h"
#include "AeroplanePhysics.h"
#include "AeroplaneGraphics.h"
#include "PicaSim.h"

static const float sMinStrikeDistance = 2.5f;   ///< Touching distance is derived from the two aeroplanes' sizes, within this range
static const float sMaxStrikeDistance = 5.0f;
static const float sRefSpeed = 15.0f;           ///< Speed at which the pitch/roll gains were tuned

// The chase script (see UpdateChase)
/// How hard it chases, by mission phase: how many times the prey's speed it flies at, how much harder it catches up when
/// dropped back (a factor on sCatchUpSpeed) and how many times the prey's rate of climb it climbs at (a bird can't climb
/// like a powered aeroplane)
struct ChaseStrength
{
    float speedRatio;
    float catchUpScale;
    float climbRatio;
};
static const ChaseStrength sClimbChase = {1.0f, 0.0f, 0.8f};  ///< Climb: the prey's own speed - its advantage is height (see the stoops below)
static const ChaseStrength sDiveChase = {1.2f, 1.0f, 0.8f};    ///< Dive: 20% faster, and what it builds going down
static const ChaseStrength sAttackChase = {1.3f, 1.3f, 1.04f}; ///< Evade and Capture: 30% faster, and fiercer all round

// The Climb: it flies at the prey's speed, climbing no faster than a ceiling that rises at sClimbCeilingRate from where it
// started (so it can't get to 120 m in under 45 seconds or so, whatever it does), and when it has height on the prey it stoops
// on it, building speed with gravity, and zooms back up to the ceiling with it
static const float sClimbCeilingRate = 2.6f;      ///< m/s the ceiling rises at
static const float sCeilingCatchUpGain = 0.5f;    ///< Below the ceiling it may climb this much (m/s per m) faster than that...
static const float sZoomClimbRate = 10.0f;        ///< ... up to this (m/s)
static const float sStoopMinHeightAbove = 15.0f;  ///< It stoops on the prey once it is this far above it (m)...
static const float sStoopMinAngle = 12.0f;        ///< ... and it is this far below the horizontal from the falcon (degrees)...
static const float sStoopMaxRange = 120.0f;       ///< ... and within this horizontal range (m)...
static const float sStoopCooldown = 4.0f;         ///< ... and it has not stooped for this long (s)
static const float sZoomSpeedRatio = 1.3f;        ///< Zooming back up after a stoop it goes after the prey this many times its speed, to get back on it quickly
static const float sStoopMaxTime = 6.0f;          ///< A stoop ends once it is within sStoopEndDistance (m) of the prey, or after this long (s)...
static const float sStoopEndDistance = 10.0f;
static const float sZoomMaxTime = 8.0f;           ///< ... and the zoom, back up to the ceiling, once it gets there or is spent, or after this long (s)
static const float sStoopThrottle = 0.3f;         ///< In a stoop it beats its wings no harder than this: the speed is gravity's
static const float sStoopBrakeExcess = 12.0f;     ///< In a stoop and the zoom after it the air brake only starts this far (m/s) over its speed
static const float sRingUpBelow = 8.0f;           ///< With the prey more than this far above it (m) it gains height behind it, on its
static const float sRingUpLevel = 3.0f;           ///< line, weaving from side to side - until it is within this of the prey's height...
static const float sWeaveBehind = 25.0f;          ///< ... that far (m) behind it along the path it has flown, never under it...
static const float sWeaveWidth = 12.0f;           ///< ... swinging this far (m) either side of it...
static const float sWeavePeriod = 7.0f;           ///< ... and back, over this long (s): short turns, never wide circles that lose it
static const float sWeaveCatchUpGain = 0.25f;     ///< m/s faster per m it is behind its place there...
static const float sWeaveMaxCatchUp = 4.0f;       ///< ... up to this, so it keeps up with the prey while it climbs
static const float sClimbLimitSmoothing = 0.8f;   ///< s: how gently the limit on its climb follows what it should be - no bobbing
static const float sTargetBelowMargin = 1.5f;     ///< The target counts as below it only once it is this much lower (m)
static const float sPitchDamping = 0.6f;          ///< Elevator per rad/s of pitching: how strongly Fly damps the nose bobbing up and down

// The wings: it beats them climbing and in level flight, and glides with them still in a dive - except for a few beats
// as the dive starts, to get going, and when an attack needs a burst of speed
static const float sGlideDiveAngle = 15.0f;       ///< degrees: diving at least this steeply it glides...
static const float sFlapDiveAngle = 8.0f;         ///< ... and beats them again once it is no steeper than this
static const float sDiveStartBeats = 0.8f;        ///< s of beating as a dive starts
static const float sSprintSpeedShort = 3.0f;      ///< In an attack, this much (m/s) slower than it wants to go...
static const float sSprintRange = 60.0f;          ///< ... within this far of the prey, it beats them to catch up...
static const float sSprintMinTime = 0.7f;         ///< ... for this long - but only when gravity alone isn't speeding it up
static const float sSprintMaxAccel = 2.0f;        ///< (gaining less than this, m/s/s) - and then not again for...
static const float sSprintCooldown = 2.5f;        ///< ... this long (s)

// The Dive: once it goes for the prey it flies down its line - the path the prey has just flown - closing in along it
// steadily, so that it comes up right behind it rather than shooting past
static const float sTrailInterval = 0.1f;         ///< s between the points of the prey's trail...
static const int sTrailPoints = 150;              ///< ... and how many are kept (15 s)
static const float sDiveCloseRate = 3.0f;         ///< m/s: how quickly the gap behind the prey shrinks, steadily...
static const float sDiveCloseFraction = 0.15f;    ///< ... and by this fraction of what is left of it per second besides, so a long way back it still gets there
static const float sDiveSpeedGain = 0.6f;         ///< m/s more (or less) per m it is behind (or ahead of) its place on the line...
static const float sDiveMaxGain = 12.0f;          ///< ... but no more than this faster than the prey, or...
static const float sDiveMaxShed = 6.0f;           ///< ... this slower
static const float sDiveNoPassing = 2.0f;         ///< Closer than this (m) to being level with the prey, it brakes hard: it never passes it
static const float sMinChaseSpeed = 10.0f;      ///< It never slows below this (m/s)...
static const float sMaxLeadTime = 1.5f;         ///< ... aims for where the prey will be in this long at most (s)...
static const float sCatchUpSpeed = 10.0f;       ///< ... and, dropped well back - from sCatchUpRange to twice that - goes up to
static const float sCatchUpRange = 30.0f;       ///< this much (m/s) faster again, to get back on it quickly
static const float sPreyClimbSmoothing = 1.5f;  ///< The prey's rate of climb it goes by is its recent average, over about this long (s)...
static const float sMinPreyClimbRate = 3.0f;    ///< ... but never taken to be less than this (m/s), or it would never get up to a prey that levels off
static const float sMinClimbRate = 1.5f;        ///< Its own climb is never held below this (m/s)
static const float sMaxDiveAngle = 1.2f;        ///< It dives no steeper than this (radians)...
static const float sAboveMaxDiveAngle = 0.15f;  ///< ... and, the prey above it, hardly at all: turns don't take it down
static const float sStoopSpeedGain = 0.6f;      ///< In the Dive its speed builds by this much (m/s) per m/s it is going down
static const float sChaseMinAltitude = 3.0f;    ///< It keeps this clear of the ground
static const float sHuntStartGrace = 5.0f;      ///< For this long after it starts the hunt it can neither strike nor take hold
static const float sTurnSlowCos = 0.866f;       ///< More than 30 degrees off where it is heading...
static const float sTurnSlowFullCos = 0.0f;     ///< ... and up to 90, it slows down to turn tighter...
static const float sTurnSpeed = 18.0f;          ///< ... down to this (m/s)...
static const float sTurnBank = 20.0f;           ///< ... and banks harder, by up to this many degrees
static const float sChaseBankGain = 2.0f;       ///< Chasing, it banks this many times as steeply for a heading error (see Fly)
static const float sOvertakeMargin = 3.0f;      ///< Having got this far (m) ahead of the prey...
static const float sOvertakeRange = 60.0f;      ///< ... close to it, it breaks off the attack and turns straight back after it, tight,
static const float sRecoveredCos = 0.7071f;     ///< until it is behind it again, heading within 45 degrees of it...
static const float sMaxRecoverTime = 6.0f;      ///< ... or for this long at most (s)
static const float sAirBrakeGain = 2.0f;        ///< Too fast: it spreads its wings and tail to shed speed (see ApplyAirBrake), at this
                                                ///< many m/s/s per m/s over its chase speed...
static const float sAirBrakeMaxDecel = 9.0f;    ///< ... up to this many m/s/s...
static const float sAirBrakeExcess = 3.0f;      ///< ... once it is this much over it (m/s) - or this much in the Dive, where it stoops:
static const float sAirBrakeExcessDive = 8.0f;
static const float sGyrDiveWaitTime = 8.0f;     ///< The gyrfalcon, in the Dive, holds the height it was at at first, sizing the prey up, for this long (s) at most...
static const float sGyrDiveMinAttackAngle = 25.0f; ///< ... or until the prey is far enough below it to stoop at: this angle below the
static const float sGyrDiveMaxAttackAngle = 60.0f; ///< horizontal (degrees), different every game, somewhere between these two...
static const float sGyrDiveStoopGain = 1.6f;    ///< ... then stoops harder, building this many times the speed going down...
static const float sGyrDiveMaxAngle = 1.45f;    ///< ... and steeper (radians)
static const float sCaptureStrikeScale = 1.6f;       ///< Capture: grabs from further out than the usual touching distance...
static const float sCaptureLookAheadRange = 2.0f;    ///< ... and within this many times that, looks ahead to the closest it will come
static const float sHitContactFraction = 1.0f;       ///< Too fast to take hold (see the species' hitSpeed), it hits the prey only once
                                                     ///< it really touches it: the physics has them in contact, or
                                                     ///< their centres come within this fraction of the sum of their model radii...
static const float sHitReboundFraction = 0.25f;     ///< ... back off it at this fraction of the speed it hit it with...
static const float sHitCooldown = 2.0f;              ///< ... and can't strike again for this long (s)
static const float sGrabWeightFraction = 0.8f;      ///< Grabbed: extra downward pull on the prey, as a fraction of its own weight
static const float sGrabForwardDamping = 0.8f;       ///< Grabbed: per second - how quickly the prey's horizontal speed is checked
static const float sLegsReachGap = 3.0f;            ///< Chasing: with less than this gap left to the prey (beyond the touching
                                                     ///< distance, see GetStrikeDistance), the falcon swings its legs forward to strike...
static const float sLegsSwingTime = 0.15f;          ///< ... taking about this long (s) to swing them out or tuck them away again -
                                                     ///< quick, as the last 3 m of a strike only take a fraction of a second
static const float sGripTalonDepth = 0.21f;         ///< Grabbed: how far below the falcon's centre its outstretched talons reach,
                                                     ///< as a fraction of its model radius (from tools/generate_falcon_model.py)
static const float sGripPreyTop = 0.08f;            ///< Grabbed: roughly where the top of the prey's fuselage is, above its centre,
                                                     ///< as a fraction of its model radius - where the talons take hold
static const float sSpawnBehindDistance = 50.0f;
static const float sSpawnAbovePrey = 0.0f;      ///< Same height as the prey
static const float sMinSpawnSpeed = 16.0f;
static const float sAirborneHeight = 2.0f;      ///< The player counts as flying above this height and off the ground (a hand launch is only ~5 m up)
static const float sReleaseDelay = 1.5f;        ///< ... for this long, and then the falcon starts the hunt
static const float sHoldRadius = 140.0f;        ///< While waiting the falcon circles the player at this distance
static const float sHoldHeight = 40.0f;         ///< ... and this height above the ground
static const float sHoldSpeed = 18.0f;
static const float sPerchPitchUp = 20.0f;        ///< degrees - perched on the fist it sits a little nose-up, more upright than in flight
static const float sTakeoffDuration = 6.0f;      ///< ROCROW intro: seconds of climbing away from the fist before the hunt starts...
static const float sTakeoffTargetDistance = 80.0f; ///< ... towards a point this far ahead of where it was released...
static const float sTakeoffTargetHeight = 25.0f; ///< ... and this much higher
static const float sTakeoffMaxClimbAngle = 30.0f; ///< degrees - a bird's climb out on a diagonal (Fly's ground avoidance can still steepen it)
static const float sTakeoffChaseBehind = 4.0f;   ///< Taking off after an aeroplane instead (see Release): closing in to this far behind it...
static const float sTakeoffChaseSlowDistance = 10.0f; ///< ... easing off the wingbeat within this far of that point...
static const float sTakeoffChaseMinThrottle = 0.3f;   ///< ... down to this...
static const float sTakeoffChaseMinAltitude = 1.0f;   ///< ... and keeping off the ground only by this much, to stay down at its height

//======================================================================================================================
/// What sets the two falcons apart (see Options::FalconSpecies). Both chase by the same script (UpdateChase); the
/// peregrine is the lighter, quicker airframe (SystemSettings/Aeroplane/Falcon.xml) with a shallower bank; the gyrfalcon
/// is bigger and heavier (Gyrfalcon.xml), banks harder, reaches further and hardly ever fails to take hold.
struct FalconSpeciesProfile
{
    const char* settingsFile;
    float sizeFactor;         ///< Model size relative to the aeroplane it hunts (or, in the intro, to a peregrine's)
    float maxBank;            ///< degrees: the steepest it banks in the chase
    float reachScale;         ///< Scales how far it can grab the prey from (see GetStrikeDistance)
    float hitSpeed;           ///< Striking the prey faster than this (m/s, relative to it) it can't take hold - a blow instead
};

static const FalconSpeciesProfile sSpeciesProfiles[Options::FALCON_MAX] =
{
    // Peregrine
    {"SystemSettings/Aeroplane/Falcon.xml",    1.0f, 60.0f, 1.0f, 10.0f},
    // Gyrfalcon
    {"SystemSettings/Aeroplane/Gyrfalcon.xml", 1.15f, 75.0f, 1.4f, 14.0f},
};

static const FalconSpeciesProfile& GetSpeciesProfile(Options::FalconSpecies species)
{
    return sSpeciesProfiles[species >= 0 && species < Options::FALCON_MAX ? species : Options::FALCON_PEREGRINE];
}

//======================================================================================================================
const char* AIControllerFalcon::GetSettingsFile(Options::FalconSpecies species)
{
    return GetSpeciesProfile(species).settingsFile;
}

//======================================================================================================================
Vector3 AIControllerFalcon::GetLaunchPos() const
{
    const GameSettings& gs = PicaSim::GetInstance().GetSettings();
    const AIControllersSettings& aics = gs.mAIControllersSettings;

    Vector3 observerCameraPosition = PicaSim::GetInstance().GetObserver().GetCameraTransform(0).GetTrans();
    float altitude = observerCameraPosition.z - Environment::GetInstance().GetTerrain().GetTerrainHeight(observerCameraPosition.x, observerCameraPosition.y, true);

    const Vector3 windVel = Environment::GetInstance().GetWindAtPosition(observerCameraPosition, Environment::WIND_TYPE_SMOOTH);
    Vector3 horWindDir(windVel.x, windVel.y, 0.0f);
    SafeNormalise(horWindDir, Vector3(1, 0, 0));
    const Vector3 horWindLeftDir = horWindDir.Cross(Vector3(0.0f, 0.0f, 1.0f));

    Quat q(horWindDir, -(1.0f + aics.mLaunchDirection) * PI * 0.5f);
    const Vector3 launchDir = q.RotateVector(horWindLeftDir);

    Vector3 launchPos = observerCameraPosition + launchDir * aics.mLaunchSeparationDistance * float(mAIControllerIndex + 2);
    launchPos.z = Maximum(launchPos.z, altitude + Environment::GetInstance().GetTerrain().GetTerrainHeight(launchPos.x, launchPos.y, true));
    return launchPos;
}

//======================================================================================================================
AIControllerFalcon::AIControllerFalcon(const AIControllersSettings::AIControllerSetting& aiControllerSetting, int AIControllerIndex)
    : mAIControllerSetting(aiControllerSetting), mPreyOverride(nullptr), mState(STATE_CHASE),
      mTargetPos(0, 0, 0), mPreyPos(0, 0, 0), mPreyVel(0, 0, 0), mPreyFwd(1, 0, 0), mHavePrey(false),
      mMinDistThisAttack(1e6f), mBestSpeed(0.0f), mDiagTimer(0.0f), mWaiting(false), mAirborneTime(0.0f),
      mSpeedIntegral(0.0f), mAttack(0.0f), mMissionPhase(MISSION_EVADE),
      mNumAttacks(0), mNumStrikes(0), mPreyCaught(false), mSurvivalTime(0.0f), mGrabbedOntoPrey(false),
      mDraggedPrey(nullptr), mLegsExtension(0.0f), mIntroFalcon(false), mIntroModelRadius(0.5f), mSpecies(Options::FALCON_PEREGRINE), mHidden(false), mTakeoffTarget(0, 0, 0), mTakeoffTimer(0.0f), mTakeoffChase(nullptr),
      mPrePhysicsRegistered(false), mPreyHit(false), mHitRelativeVelocity(0, 0, 0),
      mHitFromLeft(false), mHitCooldown(0.0f), mPrevRelPos(0, 0, 0), mPrevRelVel(0, 0, 0), mHavePrevRel(false)
{
    mPerchTM.SetIdentity();
    mAeroplane = 0;
    mAIControllerIndex = AIControllerIndex;
}

//======================================================================================================================
bool AIControllerFalcon::Init(LoadingScreenHelper* loadingScreen)
{
    const GameSettings& gs = PicaSim::GetInstance().GetSettings();

    for (unsigned int i = 0 ; i != MAX_CHANNELS ; ++i)
        mOutputControls[i] = 0.0f;

    EntityManager::GetInstance().RegisterEntity(this, ENTITY_LEVEL_CONTROL);
    // For the forces that have to be applied every physics substep (forces only last one step): dragging down a
    // grabbed prey. Registered for good here, as it mustn't be done during an entity update.
    if (!mPrePhysicsRegistered)
    {
        EntityManager::GetInstance().RegisterEntity(this, ENTITY_LEVEL_LOOP_PRE_PHYSICS);
        mPrePhysicsRegistered = true;
    }

    AeroplaneSettings as;
    if (!as.LoadFromFile(mAIControllerSetting.mAeroplaneFile.c_str()))
    {
        const Language language = gs.mOptions.mLanguage;
        ShowDialog("PicaSim", "Failed to load AI controller", TXT(PS_OK));
        return false;
    }
    as.mColourOffset += mAIControllerSetting.mColourOffset;

    if (!mIntroFalcon)
        mRadar = std::make_unique<FalconRadar>();

    Vector3 launchPos = GetLaunchPos();
    mAeroplane = std::make_unique<Aeroplane>(*this);
    mAeroplane->Init(as, &launchPos, loadingScreen);

    // The falcon looks exactly as big as the aeroplane it hunts, so the player can judge how far away it is: match the
    // size of the 3D models (what the eye sees), not the physics, and rebuild the falcon if it came out different.
    // The intro's falcon is resized to a real falcon's size instead, to sit on a falconer's fist (see SetIntroFalcon).
    const Aeroplane* prey = GetPrey();
    const bool matchPrey = !mIntroFalcon && prey && prey->GetGraphics();
    if ((mIntroFalcon || matchPrey) && mAeroplane->GetGraphics())
    {
        // The gyrfalcon is a bigger bird than the peregrine (see FalconSpeciesProfile::sizeFactor)
        const float targetRadius = GetSpeciesProfile(mSpecies).sizeFactor *
            (mIntroFalcon ? mIntroModelRadius : prey->GetGraphics()->GetModelBoundingRadius());
        const float falconRadius = Maximum(mAeroplane->GetGraphics()->GetModelBoundingRadius(), 0.01f);
        const float ratio = targetRadius / falconRadius;
        TRACE("Falcon size: model radius %.3f, target %.3f, ratio %.3f", falconRadius, targetRadius, ratio);
        if (fabsf(ratio - 1.0f) > 0.02f)
        {
            as.mSizeScale *= ClampToRange(ratio, 0.2f, 5.0f);
            mAeroplane->Terminate();
            mAeroplane = std::make_unique<Aeroplane>(*this);
            mAeroplane->Init(as, &launchPos, loadingScreen);
            TRACE("Falcon rebuilt at size scale %.3f: model radius now %.3f", as.mSizeScale,
                mAeroplane->GetGraphics()->GetModelBoundingRadius());
        }
    }

    Reset();
    return true;
}

//======================================================================================================================
const Aeroplane* AIControllerFalcon::GetPrey() const
{
    return mPreyOverride ? mPreyOverride : PicaSim::GetInstance().GetPlayerAeroplane();
}

//======================================================================================================================
/// Put the falcon a little behind (and just above) the player's aeroplane, flying the same way, so the hunt starts
/// straight away.
void AIControllerFalcon::SpawnBehindPrey()
{
    const Aeroplane* prey = GetPrey();
    const Terrain& terrain = Environment::GetInstance().GetTerrain();

    Vector3 fwd(1, 0, 0);
    Vector3 pos;
    float speed = sMinSpawnSpeed;

    // If the player's aeroplane is still on the ground (e.g. on the runway), the falcon starts well away, circling,
    // and only starts the hunt once the aeroplane is flying
    mWaiting = !IsPlayerAirborne();
    mAirborneTime = 0.0f;
    const Aeroplane* player = PicaSim::GetInstance().GetPlayerAeroplane();
    if (mWaiting && player)
    {
        const Vector3 playerPos = player->GetTransform().GetTrans();
        Vector3 playerFwd(player->GetTransform().RowX().x, player->GetTransform().RowX().y, 0.0f);
        SafeNormalise(playerFwd, Vector3(1, 0, 0));
        const Vector3 fromPlayer = Quat(Vector3(0, 0, 1), DegreesToRadians(120.0f)).RotateVector(-playerFwd); // behind, to one side
        pos = playerPos + fromPlayer * sHoldRadius;
        pos.z = terrain.GetTerrainHeight(pos.x, pos.y, true) + sHoldHeight;
        fwd = Vector3(0, 0, 1).Cross(fromPlayer);   // tangent: the direction to circle in
        speed = sHoldSpeed;
    }
    else if (prey)
    {
        fwd = Vector3(prey->GetTransform().RowX().x, prey->GetTransform().RowX().y, 0.0f);
        SafeNormalise(fwd, Vector3(1, 0, 0));
        pos = prey->GetTransform().GetTrans() - fwd * sSpawnBehindDistance;
        pos.z = prey->GetTransform().GetTrans().z + sSpawnAbovePrey;
        speed = Maximum(prey->GetVelocity().GetLength() * 1.15f, sMinSpawnSpeed);
    }
    else
    {
        pos = GetLaunchPos();
    }
    pos.z = Maximum(pos.z, terrain.GetTerrainHeight(pos.x, pos.y, true) + 3.0f);

    mSpeedIntegral = 0.0f;
    mPreyClimbRef = sMinPreyClimbRate;
    mHuntTime = 0.0f;
    mRecovering = false;
    mClimbStoop = STOOP_NONE;
    mClimbCeilingValid = false;
    mStoopCooldown = 0.0f;
    mRingingUp = false;
    mGliding = false;
    mBeatTime = 0.0f;
    mSprintCooldown = 0.0f;
    mClimbLimit = 0.0f;
    mPreyTrail.clear();
    mTrailTimer = 0.0f;
    mDiveOnLine = false;
    mAeroplane->LaunchAtPosition(pos, fwd);
    mAeroplane->SetTransform(mAeroplane->GetTransform(), fwd * speed, Vector3(0, 0, 0));
}

//======================================================================================================================
/// A new game: the angle of attack the gyrfalcon waits for in the Dive (see UpdateChase) is a different one every time
void AIControllerFalcon::PickDiveAttackAngle()
{
    const float t = float(rand() % 1001) / 1000.0f;
    mGyrDiveAttackAngle = DegreesToRadians(sGyrDiveMinAttackAngle + t * (sGyrDiveMaxAttackAngle - sGyrDiveMinAttackAngle));
    TRACE("Falcon: dive angle of attack for this game %.0f degrees", RadiansToDegrees(mGyrDiveAttackAngle));
}

//======================================================================================================================
bool AIControllerFalcon::IsPlayerAirborne() const
{
    const Aeroplane* player = PicaSim::GetInstance().GetPlayerAeroplane();
    if (!player || !player->GetPhysics())
        return true;
    const Vector3 p = player->GetTransform().GetTrans();
    const float agl = p.z - Environment::GetInstance().GetTerrain().GetTerrainHeightFast(p.x, p.y, true);
    return agl > sAirborneHeight && player->GetPhysics()->GetContactTime() <= 0.0f;
}

//======================================================================================================================
/// Circle the player at a safe distance, high up, until their aeroplane has taken off
void AIControllerFalcon::UpdateWaiting(float deltaTime)
{
    const Terrain& terrain = Environment::GetInstance().GetTerrain();
    const Aeroplane* player = PicaSim::GetInstance().GetPlayerAeroplane();
    const Vector3 pos = mAeroplane->GetTransform().GetTrans();
    const float speed = mAeroplane->GetVelocity().GetLength();

    mAirborneTime = IsPlayerAirborne() ? mAirborneTime + deltaTime : 0.0f;
    if (mAirborneTime > sReleaseDelay || !player)
    {
        // The aeroplane is flying: start the hunt
        mWaiting = false;
        mSpeedIntegral = 0.0f;
        EnterHuntState();
        return;
    }

    // Target: a point ahead of us on a circle around the player
    const Vector3 playerPos = player->GetTransform().GetTrans();
    Vector3 fromPlayer(pos.x - playerPos.x, pos.y - playerPos.y, 0.0f);
    SafeNormalise(fromPlayer, Vector3(1, 0, 0));
    const Vector3 ahead = Quat(Vector3(0, 0, 1), DegreesToRadians(-30.0f)).RotateVector(fromPlayer);
    mTargetPos = playerPos + ahead * sHoldRadius;
    mTargetPos.z = terrain.GetTerrainHeightFast(mTargetPos.x, mTargetPos.y, true) + sHoldHeight;

    const float speedError = sHoldSpeed - speed;
    mSpeedIntegral = ClampToRange(mSpeedIntegral + speedError * deltaTime, -6.0f, 6.0f);
    const float throttle = ClampToRange(0.4f + speedError * 0.15f + mSpeedIntegral * 0.08f, 0.0f, 1.0f);
    Fly(deltaTime, mTargetPos, 0.4f, 0.5f, throttle, 0.5f);
}

//======================================================================================================================
void AIControllerFalcon::Reset()
{
    SpawnBehindPrey();
    PickDiveAttackAngle();
    mNumAttacks = 0;
    mNumStrikes = 0;
    mPreyCaught = false;
    mHavePrey = false;
    SetGrabbedOntoPrey(false);
    for (unsigned int i = 0 ; i != MAX_CHANNELS ; ++i)
        mOutputControls[i] = 0.0f;
    EnterHuntState();
}

//======================================================================================================================
void AIControllerFalcon::Relaunched()
{
    // The player has been relaunched: start the hunt again from behind them
    SpawnBehindPrey();
    PickDiveAttackAngle();
    mHavePrey = false;
    mPreyHit = false;
    mHitCooldown = 0.0f;
    SetGrabbedOntoPrey(false);
    EnterHuntState();
}

//======================================================================================================================
void AIControllerFalcon::SetGrabbedOntoPrey(bool grabbed, Aeroplane* dragDown, bool smoke)
{
    mGrabbedOntoPrey = grabbed;
    mGrabSmoke = grabbed && smoke;
    // Riding on the prey with its talons on the fuselage, the falcon's body overlaps it: don't let the physics push
    // the two apart while it holds on
    if (mAeroplane && mAeroplane->GetPhysics())
        mAeroplane->GetPhysics()->SetContactResponse(!grabbed);

    // The drag is applied from the physics substeps (see ApplyGrabDrag)
    mDraggedPrey = grabbed ? dragDown : nullptr;
}

//======================================================================================================================
void AIControllerFalcon::SetPerch(const Vector3& talonPos, const Vector3& fwd)
{
    if (!mAeroplane)
        return;
    if (mState != STATE_PERCHED)
    {
        EnterState(STATE_PERCHED);
        // Sitting on the fist, it overlaps whatever holds it up: like a grab (SetGrabbedOntoPrey), don't let the
        // physics push it about while it is held
        if (mAeroplane->GetPhysics())
            mAeroplane->GetPhysics()->SetContactResponse(false);
        for (unsigned int i = 0 ; i != MAX_CHANNELS ; ++i)
            mOutputControls[i] = 0.0f;
        mOutputControls[Controller::CHANNEL_THROTTLE] = 0.0f; // resting: no wingbeat
        mOutputControls[Controller::CHANNEL_SMOKE1] = -1.0f;
        mOutputControls[Controller::CHANNEL_SMOKE2] = -1.0f;
        mOutputControls[Controller::CHANNEL_HOOK] = -1.0f;
    }

    // Upright on the fist, a little nose-up, with the talons (which reach sGripTalonDepth of its model radius below its
    // centre once the legs are down, see UpdateLegs) on talonPos
    Vector3 horFwd(fwd.x, fwd.y, 0.0f);
    SafeNormalise(horFwd, Vector3(1, 0, 0));
    const Vector3 left = Vector3(0, 0, 1).Cross(horFwd);
    const float pitch = DegreesToRadians(sPerchPitchUp);
    const Vector3 bodyFwd = horFwd * cosf(pitch) + Vector3(0, 0, sinf(pitch));
    Transform tm;
    SetRowX(tm, bodyFwd);
    SetRowY(tm, left);
    SetRowZ(tm, bodyFwd.Cross(left));
    const float falconRadius = mAeroplane->GetGraphics() ? mAeroplane->GetGraphics()->GetModelBoundingRadius() : 0.5f;
    tm.SetTrans(talonPos + tm.RowZ() * (sGripTalonDepth * falconRadius));
    mPerchTM = tm;
    // Straight away too (not just in the next EntityUpdate), so it never lags behind a moving fist
    mAeroplane->SetTransform(mPerchTM, Vector3(0, 0, 0), Vector3(0, 0, 0));
}

//======================================================================================================================
void AIControllerFalcon::Release(const Vector3& velocity, float takeoffDuration, const Aeroplane* chase)
{
    if (!mAeroplane || mState != STATE_PERCHED)
        return;
    if (mAeroplane->GetPhysics())
        mAeroplane->GetPhysics()->SetContactResponse(true);
    // Off the fist facing the way it is thrown, wings level: on the fist it faced wherever the falconer did, and
    // launched sideways to that it flew crabwise, stalled and dropped to the ground
    Transform tm = mAeroplane->GetTransform();
    Vector3 fwd = velocity;
    SafeNormalise(fwd, tm.RowX());
    Vector3 left = Vector3(0, 0, 1).Cross(fwd);
    SafeNormalise(left, tm.RowY());
    SetRowX(tm, fwd);
    SetRowY(tm, left);
    SetRowZ(tm, fwd.Cross(left));
    mAeroplane->SetTransform(tm, velocity, Vector3(0, 0, 0));

    // Climb away straight ahead, the way it was thrown, beating its wings hard from the very start
    Vector3 dir(velocity.x, velocity.y, 0.0f);
    SafeNormalise(dir, Vector3(mPerchTM.RowX().x, mPerchTM.RowX().y, 0.0f));
    mTakeoffTarget = mAeroplane->GetTransform().GetTrans() + dir * sTakeoffTargetDistance +
        Vector3(0, 0, sTakeoffTargetHeight);
    mTakeoffTimer = takeoffDuration < 0.0f ? sTakeoffDuration : takeoffDuration;
    mTakeoffChase = chase;
    mSpeedIntegral = 0.0f;
    mOutputControls[Controller::CHANNEL_THROTTLE] = 1.0f;
    EnterState(STATE_TAKEOFF);
}

//======================================================================================================================
/// Just off the fist: fly out ahead and up at full power - Fly's ground avoidance pulls up hard while it is still low,
/// which is what lifts it away from the falconer - and then go on to the normal hunt. Or, taking off after an
/// aeroplane, straight after it at its height, closing in to just behind it.
void AIControllerFalcon::UpdateTakeoff(float deltaTime)
{
    mTakeoffTimer -= deltaTime;
    if (mTakeoffChase)
    {
        const Transform& chaseTM = mTakeoffChase->GetTransform();
        Vector3 chaseFwd = mTakeoffChase->GetVelocity();
        chaseFwd.z = 0.0f;
        SafeNormalise(chaseFwd, Vector3(chaseTM.RowX().x, chaseTM.RowX().y, 0.0f));
        const Vector3 target = chaseTM.GetTrans() - chaseFwd * sTakeoffChaseBehind;
        const float distance = (target - mAeroplane->GetTransform().GetTrans()).GetLength();
        const float throttle = ClampToRange(distance / sTakeoffChaseSlowDistance, sTakeoffChaseMinThrottle, 1.0f);
        Fly(deltaTime, target, 0.2f, DegreesToRadians(sTakeoffMaxClimbAngle), throttle, 0.3f, -1.0f,
            sTakeoffChaseMinAltitude);
    }
    else
    {
        Fly(deltaTime, mTakeoffTarget, 0.2f, DegreesToRadians(sTakeoffMaxClimbAngle), 1.0f, 0.3f);
    }
    if (mTakeoffTimer <= 0.0f)
        EnterHuntState();
}

//======================================================================================================================
void AIControllerFalcon::SetHidden(bool hidden)
{
    mHidden = hidden;
    if (mAeroplane && mAeroplane->GetGraphics())
        mAeroplane->GetGraphics()->SetHidden(hidden);
    if (mRadar)
        mRadar->SetVisible(!hidden && mHavePrey);
}

//======================================================================================================================
float AIControllerFalcon::GetGrabForwardDamping()
{
    return sGrabForwardDamping;
}

//======================================================================================================================
/// Grabbed: the falcon's weight hangs off the prey and it no longer flies it forwards, so pull it down and check its
/// horizontal speed - without this the aeroplane, with its controls centred, just glides on with its own lift and can
/// take far longer to come down than the fall is allowed, ending the mission in mid-air
void AIControllerFalcon::ApplyGrabDrag()
{
    AeroplanePhysics* physics = mDraggedPrey ? mDraggedPrey->GetPhysics() : nullptr;
    if (!physics)
        return;
    const float mass = physics->GetMass();
    const Vector3 vel = mDraggedPrey->GetVelocity();
    const Vector3 horVel(vel.x, vel.y, 0.0f);
    physics->ApplyWorldForceAtCoM(Vector3(0.0f, 0.0f, -sGrabWeightFraction * mass * 9.81f) - horVel * (mass * sGrabForwardDamping));
}

//======================================================================================================================
/// Like a real falcon, spread the wings and tail to shed speed (mAirBrakeDecel, worked out in UpdateChase): too fast,
/// it couldn't turn after the prey - at 40 m/s its turns were 100 m across - and dropped far behind
void AIControllerFalcon::ApplyAirBrake()
{
    AeroplanePhysics* physics = mAeroplane ? mAeroplane->GetPhysics() : nullptr;
    if (!physics || mAirBrakeDecel <= 0.0f || mGrabbedOntoPrey)
        return;
    Vector3 dir = mAeroplane->GetVelocity();
    if (dir.GetLength() < 1.0f)
        return;
    SafeNormalise(dir, Vector3(1, 0, 0));
    physics->ApplyWorldForceAtCoM(-dir * (physics->GetMass() * mAirBrakeDecel));
}

//======================================================================================================================
void AIControllerFalcon::Terminate()
{
    TRACE_METHOD_ONLY(ONCE_2);
    SetGrabbedOntoPrey(false);
    EntityManager::GetInstance().UnregisterEntity(this, ENTITY_LEVEL_CONTROL);
    if (mPrePhysicsRegistered)
    {
        EntityManager::GetInstance().UnregisterEntity(this, ENTITY_LEVEL_LOOP_PRE_PHYSICS);
        mPrePhysicsRegistered = false;
    }
    PicaSim::GetInstance().RemoveCameraTarget(mAeroplane.get());
    mRadar.reset();

    if (mAeroplane)
    {
        mAeroplane->Terminate();
        mAeroplane.reset();
    }
}

//======================================================================================================================
const char* AIControllerFalcon::GetStateName(State state)
{
    switch (state)
    {
    case STATE_CHASE: return "CHASE";
    case STATE_WAIT: return "WAIT";
    case STATE_PERCHED: return "PERCHED";
    case STATE_TAKEOFF: return "TAKEOFF";
    }
    return "?";
}

//======================================================================================================================
const char* AIControllerFalcon::GetMissionPhaseName(MissionPhase phase)
{
    switch (phase)
    {
    case MISSION_CLIMB: return "climb";
    case MISSION_DIVE: return "dive";
    case MISSION_EVADE: return "evade";
    case MISSION_CAPTURE: return "capture";
    }
    return "?";
}

//======================================================================================================================
void AIControllerFalcon::EnterState(State state)
{
    mState = state;
    mHavePrevRel = false;
    // (out of the chase, the wings beat in bursts again, by the throttle - the chase says when to beat them)
    if (state != STATE_CHASE && mAeroplane && mAeroplane->GetGraphics())
        mAeroplane->GetGraphics()->SetFlapCommand(-1.0f);
    if (state == STATE_CHASE)
    {
        mMinDistThisAttack = 1e6f;
        mBestSpeed = 0.0f;
    }
}

//======================================================================================================================
/// Hold off while the player is still on the ground, otherwise go straight into the chase
void AIControllerFalcon::EnterHuntState()
{
    EnterState(mWaiting ? STATE_WAIT : STATE_CHASE);
}

//======================================================================================================================
void AIControllerFalcon::UpdatePrey(const Aeroplane* prey)
{
    if (prey)
    {
        mPreyPos = prey->GetTransform().GetTrans();
        mPreyVel = prey->GetVelocity();
        mHavePrey = true;
    }
    else
    {
        // No aeroplane to hunt (e.g. still loading): hover around the observer
        mPreyPos = PicaSim::GetInstance().GetObserver().GetCameraTransform(0).GetTrans() + Vector3(0, 0, 20);
        mPreyVel = Vector3(0, 0, 0);
        mHavePrey = false;
    }

    Vector3 horVel(mPreyVel.x, mPreyVel.y, 0.0f);
    if (horVel.GetLength() > 2.0f || !prey)
    {
        SafeNormalise(horVel, mPreyFwd);
        mPreyFwd = horVel;
    }
    else
    {
        Vector3 f(prey->GetTransform().RowX().x, prey->GetTransform().RowX().y, 0.0f);
        SafeNormalise(f, mPreyFwd);
        mPreyFwd = f;
    }
}

//======================================================================================================================
/// The falcon has "touched" the aeroplane when the centres are within roughly the sum of the two bounding radii
float AIControllerFalcon::GetStrikeDistance() const
{
    float d = 3.0f;
    const Aeroplane* prey = GetPrey();
    if (prey && prey->GetPhysics() && mAeroplane->GetPhysics())
        d = prey->GetPhysics()->getAABBRadius() + mAeroplane->GetPhysics()->getAABBRadius();
    d = ClampToRange(d, sMinStrikeDistance, sMaxStrikeDistance);
    // (the gyrfalcon, in Capture, takes hold from just as far as the peregrine does)
    d *= GetSpeciesProfile(mSpecies == Options::FALCON_GYRFALCON && mMissionPhase == MISSION_CAPTURE ?
        Options::FALCON_PEREGRINE : mSpecies).reachScale;
    return mMissionPhase == MISSION_CAPTURE ? d * sCaptureStrikeScale : d;
}

//======================================================================================================================
/// Whether the falcon is really touching the prey (relPos is where the prey is relative to it now): the physics has
/// them in contact, or their centres came within touching distance of their models at some point since last frame -
/// checked along the way, so that a fast pass that goes right through it between two frames still counts
bool AIControllerFalcon::IsTouchingPrey(const Vector3& relPos, float contactFraction) const
{
    const Aeroplane* prey = GetPrey();
    if (!prey)
        return false;
    if (mAeroplane->GetPhysics() && mAeroplane->GetPhysics()->IsInContactWith(prey->GetPhysics()))
        return true;

    const float falconRadius = mAeroplane->GetGraphics() ? mAeroplane->GetGraphics()->GetModelBoundingRadius() : 0.5f;
    const float preyRadius = prey->GetGraphics() ? prey->GetGraphics()->GetModelBoundingRadius() : 0.5f;
    const float touchDistance = (contactFraction > 0.0f ? contactFraction : sHitContactFraction) * (falconRadius + preyRadius);
    // The closest point to the falcon on the line from last frame's relative position to this one's
    const Vector3 from = mHavePrevRel ? mPrevRelPos : relPos;
    const Vector3 along = relPos - from;
    const float lengthSq = along.Dot(along);
    const float t = lengthSq > 1e-6f ? ClampToRange(-from.Dot(along) / lengthSq, 0.0f, 1.0f) : 1.0f;
    return (from + along * t).GetLength() < touchDistance;
}

//======================================================================================================================
void AIControllerFalcon::EndAttack(float missDistance, bool strike, bool blow)
{
    ++mNumAttacks;
    if (!strike && !blow)
    {
        ++mNumMisses;
        mLastMissDistance = missDistance;
    }
    if (strike)
    {
        ++mNumStrikes;
        // The mission is complete: the falcon has touched the aeroplane
        const Aeroplane* prey = GetPrey();
        mSurvivalTime = prey ? prey->GetFlightTime() : 0.0f;
        mPreyCaught = true;
    }
    TRACE("Falcon attack %d (%s): %s, min distance %.1fm, peak speed %.1fm/s", mNumAttacks,
        GetMissionPhaseName(mMissionPhase), strike ? "STRIKE" : "miss", missDistance, mBestSpeed);

    mMinDistThisAttack = 1e6f;
    mBestSpeed = 0.0f;
}

//======================================================================================================================
/// Steer at targetPos. The pitch command tracks the flight path angle towards the target, limited to
/// [-maxDescentAngle, +maxClimbAngle] (radians), and roll tracks the heading error like the other AI controllers.
/// maxBankOverride, if >= 0, replaces the normal aggression-derived bank limit outright (radians) - used for a
/// shallower, energy-conserving recovery turn rather than the usual high-G chase bank. bankGain scales how steeply it
/// banks for a given heading error (the aeroplane settings' mControlBankAnglePerHeadingChange).
void AIControllerFalcon::Fly(float deltaTime, const Vector3& targetPos, float maxDescentAngle, float maxClimbAngle, float throttle,
    float aggression, float maxBankOverride, float minAltitude, float bankGain)
{
    const AIAeroplaneSettings& aias = mAeroplane->GetAeroplaneSettings().mAIAeroplaneSettings;
    const Terrain& terrain = Environment::GetInstance().GetTerrain();

    const Transform tm = mAeroplane->GetTransform();
    const Vector3 pos = tm.GetTrans();
    const Vector3 vel = mAeroplane->GetVelocity();
    const Vector3 windVel = Environment::GetInstance().GetWindAtPosition(pos, Environment::WIND_TYPE_GUSTY);
    const Vector3 velRelWind = vel - windVel;
    const float fwdSpeedRelAir = Maximum(velRelWind.Dot(tm.RowX()), 1.0f);
    const float altitude = pos.z - terrain.GetTerrainHeightFast(pos.x, pos.y, true);

    Vector3 horVel(vel.x, vel.y, 0.0f);
    const float horSpeed = horVel.GetLength();
    // In near-vertical dives the velocity heading is noisy, so fall back to where the body points
    Vector3 horFwd(tm.RowX().x, tm.RowX().y, 0.0f);
    SafeNormalise(horFwd, Vector3(1, 0, 0));
    const Vector3 headingVec = horSpeed > 3.0f ? horVel : horFwd;

    Vector3 deltaToTarget = targetPos - pos;
    Vector3 horDelta(deltaToTarget.x, deltaToTarget.y, 0.0f);
    const float horDist = horDelta.GetLength();

    float desiredGamma = atan2f(deltaToTarget.z, Maximum(horDist, 1.0f));
    desiredGamma = ClampToRange(desiredGamma, -maxDescentAngle, maxClimbAngle);
    float throttleOut = throttle;

    // Never fly into the ground or into rising terrain ahead of us (keeping well clear: minAltitude above the ground,
    // half as much again above the ground ahead)
    const float descentRate = Maximum(-vel.z, 0.0f);
    const Vector3 ahead = pos + horVel * 3.0f;
    const float aheadClearance = pos.z - terrain.GetTerrainHeightFast(ahead.x, ahead.y, true);
    if (altitude < minAltitude + descentRate * 1.5f || aheadClearance < minAltitude * 1.5f)
    {
        desiredGamma = Maximum(desiredGamma, 0.5f);
        throttleOut = 1.0f;
    }

    // Heading -> bank
    const float heading = atan2f(headingVec.x, headingVec.y);
    const float desiredHeading = atan2f(horDelta.x, horDelta.y);
    float headingChange = WrapToRange(desiredHeading - heading, -PI, PI);
    // Small heading errors are just noise from the prey's own movements: ignore them, or the falcon zig-zags
    {
        const float deadBand = DegreesToRadians(2.0f);
        const float mag = Maximum(fabsf(headingChange) - deadBand, 0.0f);
        headingChange = headingChange < 0.0f ? -mag : mag;
    }
    // A fast falcon needs a steep bank to turn round in a sensible distance (radius = v^2 / (g tan(bank))). A caller
    // recovering from an overshoot can override this with something much shallower - trading turn radius for
    // altitude/energy - rather than snapping to a high-G bank it can't actually hold height in.
    const float maxBank = maxBankOverride >= 0.0f ? maxBankOverride : DegreesToRadians(55.0f + 25.0f * aggression);
    // Pointing well away from the target: don't add speed, it only widens the turn
    if (fabsf(headingChange) > DegreesToRadians(100.0f))
        throttleOut = Minimum(throttleOut, 0.4f);
    float desiredRoll = ClampToRange(headingChange * aias.mControlBankAnglePerHeadingChange * bankGain, -maxBank, maxBank);
    desiredRoll *= ClampToRange(horDist / 15.0f, 0.0f, 1.0f); // Target nearly overhead/underneath: stop twitching
    // The full bank angle, -180 to 180 degrees: asin(RowY.z) alone can't tell upright from upside down, and once a hard
    // push over into a steep dive had rolled it past the vertical, it kept rolling round and round (still pushing,
    // which upside down took it up) - the "circling and falling away" in the Dive
    const float currentRoll = atan2f(tm.RowY().z, tm.RowZ().z);
    float rollControl = ClampToRange(RadiansToDegrees(desiredRoll - currentRoll) * aias.mControlRollControlPerRollAngle, -1.0f, 1.0f);

    // Pitch (+ve is down). Gains are reduced at high speed, where the control surfaces are much more powerful
    const float currentGamma = atan2f(vel.z, Maximum(horSpeed, 0.1f));
    const float speedGainScale = ClampToRange(sRefSpeed / fwdSpeedRelAir, 0.3f, 1.0f);
    const float pitchGain = (2.5f + 2.0f * aggression) * speedGainScale;
    float pitchControl = -RadiansToDegrees(fabsf(currentRoll)) * aias.mControlPitchControlPerRollAngle * speedGainScale;
    pitchControl -= (desiredGamma - currentGamma) * pitchGain;
    // Damped by how fast its nose is pitching (about its wings' axis; nose down is +ve, as the control is), so it settles
    // onto the climb or dive it wants instead of bobbing about it - a falcon flies a smooth line
    const float pitchRate = mAeroplane->GetAngularVelocity().Dot(tm.RowY());
    pitchControl -= pitchRate * sPitchDamping * speedGainScale;
    pitchControl = ClampToRange(pitchControl, -1.0f, 1.0f) * aias.mControlMaxPitchControl;
    // Upside down, pitching would only take it the wrong way: roll upright first
    if (fabsf(currentRoll) > DegreesToRadians(100.0f))
        pitchControl = 0.0f;
    rollControl *= aias.mControlMaxRollControl;

    mOutputControls[Controller::CHANNEL_AILERONS] = ExponentialApproach(
        mOutputControls[Controller::CHANNEL_AILERONS], rollControl, deltaTime, aias.mControlRollTimeScale);
    mOutputControls[Controller::CHANNEL_ELEVATOR] = ExponentialApproach(
        mOutputControls[Controller::CHANNEL_ELEVATOR], pitchControl, deltaTime, aias.mControlPitchTimeScale);
    mOutputControls[Controller::CHANNEL_THROTTLE] = ExponentialApproach(
        mOutputControls[Controller::CHANNEL_THROTTLE], ClampToRange(throttleOut, 0.0f, 1.0f), deltaTime, 0.5f);
    mOutputControls[Controller::CHANNEL_RUDDER] = 0.0f;
    mOutputControls[Controller::CHANNEL_SMOKE1] = -1.0f;
    mOutputControls[Controller::CHANNEL_SMOKE2] = -1.0f;
    mOutputControls[Controller::CHANNEL_HOOK] = -1.0f;
    mOutputControls[Controller::CHANNEL_AUX1] = mLegsExtension * 2.0f - 1.0f; // the legs - see UpdateLegs
}

//======================================================================================================================
/// Tucked up in normal flight, the legs swing forward and down, talons reaching, for the last few metres of a strike
/// (only when it is really trying to catch the prey) and while holding on to it. The distance is the gap still to
/// close before it can grab - between the centres it grabs from a few metres away, as they are both that big - so
/// the talons come out at the last moment rather than never. Drives the "Legs" graphics, through the AUX1 channel
/// (see Falcon/Aeroplane.xml), which nothing in the falcon's physics uses.
void AIControllerFalcon::UpdateLegs(float deltaTime)
{
    // Holding on, to the prey or to the falconer's fist
    bool reaching = mGrabbedOntoPrey || mState == STATE_PERCHED;
    const Aeroplane* prey = GetPrey();
    if (!reaching && prey && mState == STATE_CHASE)
    {
        const float dist = (prey->GetTransform().GetTrans() - mAeroplane->GetTransform().GetTrans()).GetLength();
        reaching = dist - GetStrikeDistance() < sLegsReachGap;
    }
    mLegsExtension = ExponentialApproach(mLegsExtension, reaching ? 1.0f : 0.0f, deltaTime, sLegsSwingTime);
    mOutputControls[Controller::CHANNEL_AUX1] = mLegsExtension * 2.0f - 1.0f;
}

//======================================================================================================================
void AIControllerFalcon::SetMissionPhase(MissionPhase phase)
{
    if (phase == mMissionPhase)
        return;
    if (mAeroplane && mHavePrey)
        TRACE("Falcon: %s -> %s, %.0fm from the prey, %+.0fm above it", GetMissionPhaseName(mMissionPhase),
            GetMissionPhaseName(phase), (mPreyPos - mAeroplane->GetTransform().GetTrans()).GetLength(),
            mAeroplane->GetTransform().GetTrans().z - mPreyPos.z);
    mMissionPhase = phase;
    mPhaseTime = 0.0f;
    mDiveHoldHeight = mAeroplane ? mAeroplane->GetTransform().GetTrans().z : 0.0f;
    mClimbStoop = STOOP_NONE;
    mClimbCeilingValid = false;
    mRingingUp = false;
    mDiveOnLine = false;
}

//======================================================================================================================
/// Keeps the prey's trail: where it has been, a point every sTrailInterval, for the last few seconds
void AIControllerFalcon::RecordPreyTrail(float deltaTime)
{
    mTrailTimer += deltaTime;
    if (mTrailTimer < sTrailInterval && !mPreyTrail.empty())
        return;
    mTrailTimer = 0.0f;
    mPreyTrail.push_back(mPreyPos);
    while ((int) mPreyTrail.size() > sTrailPoints)
        mPreyTrail.pop_front();
}

//======================================================================================================================
/// The point gap metres behind the prey along the path it has flown (beyond the end of the trail, straight on back
/// along its course)
Vector3 AIControllerFalcon::TrailPointBehind(float gap) const
{
    Vector3 from = mPreyPos;
    float left = gap;
    for (int i = (int) mPreyTrail.size() - 1 ; i >= 0 ; --i)
    {
        const Vector3 to = mPreyTrail[i];
        const float length = (to - from).GetLength();
        if (length >= left && length > 1e-4f)
            return from + (to - from) * (left / length);
        left -= length;
        from = to;
    }
    Vector3 back = -mPreyVel;
    SafeNormalise(back, -mPreyFwd);
    return from + back * left;
}

//======================================================================================================================
/// The chase: a short script, run every frame, in every mission phase - plain game logic, no learning or planning:
///  1. Aim. Straight at where the prey will be in a moment (it flies at the prey's position plus its velocity times the
///     time it will take to get there), or, after overshooting it, at the prey itself.
///  2. Speed. The prey's own in the Climb (30% more zooming back up after a stoop), 30% more in Evade and Capture
///     (ChaseStrength), more again if it has dropped well back (not in the Climb). In the Dive, once it goes for the prey,
///     it flies down the prey's own line - the path it has just flown (see TrailPointBehind) - at the prey's speed and a
///     little more, coming up on it only as fast as the gap behind it shrinks, and braking hard rather than pass it. It
///     slows down to turn tight, and spreads its wings and tail (ApplyAirBrake) if it is going faster than it should.
///  3. Climb. Slower than the prey (80% of its recent rate of climb; in the Climb never above a ceiling that rises at
///     sClimbCeilingRate, in the Dive none at all - it holds its height until the prey is below it) - a bird can't climb
///     like a powered aeroplane. In the Climb, well below the prey, it gains height behind it - on its path, a little
///     way back, weaving gently from side to side, never right under it - and with height on the prey it stoops on
///     it, going down at it with gravity's speed, and zooms back up to the ceiling with it.
///  5. Wings. It beats them climbing and in level flight and glides with them still in a dive, but for a few beats as
///     the dive starts and a short burst in an attack when gravity alone isn't bringing it up to speed (see
///     AeroplaneGraphics::SetFlapCommand). It flies a smooth line: the limit on its climb is followed smoothly and Fly
///     damps the pitching of its nose.
///  4. Overshoot. If it gets ahead of the prey in an attack, it breaks off at once: slows down, banks hard round, holds
///     its height and flies straight back after it, going back to the chase as soon as it is behind it again. Not in
///     Capture: there it just comes straight round and attacks again, every time it can.
/// Reaching the prey is then the strike below: in Capture it always takes hold, in the other phases reaching it too fast
/// (the species' hitSpeed) is a blow.
void AIControllerFalcon::UpdateChase(float deltaTime)
{
    const Terrain& terrain = Environment::GetInstance().GetTerrain();
    // The gyrfalcon, in Evade and Capture, goes after the aeroplane just as the peregrine does, only in its own, heavier
    // airframe and, in Evade, with its own reach and way of taking hold
    const bool gyrfalcon = mSpecies == Options::FALCON_GYRFALCON;
    const FalconSpeciesProfile& profile = GetSpeciesProfile(gyrfalcon && (mMissionPhase == MISSION_EVADE ||
        mMissionPhase == MISSION_CAPTURE) ? Options::FALCON_PEREGRINE : mSpecies);
    const Vector3 ownPos = mAeroplane->GetTransform().GetTrans();
    const Vector3 ownVel = mAeroplane->GetVelocity();
    const float speed = ownVel.GetLength();
    const float dist = (mPreyPos - ownPos).GetLength();
    mHuntTime += deltaTime;
    mPhaseTime += deltaTime;
    const ChaseStrength& strength = mMissionPhase == MISSION_CLIMB ? sClimbChase :
        (mMissionPhase == MISSION_DIVE ? sDiveChase : sAttackChase);

    // The prey's course and speed, how far behind it the falcon is along its course (less than nothing: ahead of it), and
    // its recent rate of climb
    Vector3 preyDir = mPreyVel;
    SafeNormalise(preyDir, mPreyFwd);
    const float preySpeed = mPreyVel.GetLength();
    const float behind = (mPreyPos - ownPos).Dot(preyDir);
    mPreyClimbRef = ExponentialApproach(mPreyClimbRef, Maximum(mPreyVel.z, sMinPreyClimbRate), deltaTime, sPreyClimbSmoothing);
    RecordPreyTrail(deltaTime);

    // 4. Overshoot
    Vector3 ownDir(ownVel.x, ownVel.y, 0.0f);
    SafeNormalise(ownDir, Vector3(1, 0, 0));
    Vector3 toPrey = mPreyPos - ownPos;
    toPrey.z = 0.0f;
    SafeNormalise(toPrey, ownDir);
    // (not while it is ringing up: circling off to one side it isn't attacking, so getting ahead isn't overshooting - nor
    // in Capture, where it doesn't stand off at all after a pass: it comes straight round for the prey again, attacking
    // every time it can)
    const bool capture = mMissionPhase == MISSION_CAPTURE;
    if (capture)
        mRecovering = false;
    if (!capture && !mRecovering && !mRingingUp && behind < -sOvertakeMargin && dist < sOvertakeRange && ownDir.Dot(preyDir) > 0.0f)
    {
        mRecovering = true;
        mRecoverTime = 0.0f;
        mRecoverStartHeight = ownPos.z;
        TRACE("Falcon overtook the prey (%s) %.1fm ahead, at %.1fm/s (prey %.1fm/s) - turning back", GetMissionPhaseName(
            mMissionPhase), -behind, speed, preySpeed);
    }
    else if (mRecovering)
    {
        mRecoverTime += deltaTime;
        if ((behind > 0.0f && ownDir.Dot(toPrey) > sRecoveredCos) || mRecoverTime > sMaxRecoverTime)
        {
            mRecovering = false;
            TRACE("Falcon back after the prey in %.1fs, %.0fm from it, height %+.1fm", mRecoverTime, dist,
                ownPos.z - mRecoverStartHeight);
        }
    }

    // The Climb's stoops: the ceiling it climbs under rises steadily; with height on the prey it stoops on it, and then
    // zooms back up to the ceiling with the speed it has built
    const float preyHorDist = Vector3(mPreyPos.x - ownPos.x, mPreyPos.y - ownPos.y, 0.0f).GetLength();
    const float preyDepressionAngle = atan2f(ownPos.z - mPreyPos.z, Maximum(preyHorDist, 1.0f));
    const bool climbing = mMissionPhase == MISSION_CLIMB;
    if (climbing)
    {
        if (!mClimbCeilingValid)
        {
            mClimbCeiling = ownPos.z;
            mClimbCeilingValid = true;
        }
        mClimbCeiling += sClimbCeilingRate * deltaTime;
        mStoopCooldown = Maximum(mStoopCooldown - deltaTime, 0.0f);
        mStoopTime += deltaTime;
        if (mClimbStoop == STOOP_NONE)
        {
            if (mStoopCooldown <= 0.0f && !mRecovering && mHuntTime >= sHuntStartGrace &&
                ownPos.z - mPreyPos.z >= sStoopMinHeightAbove && preyDepressionAngle >= DegreesToRadians(sStoopMinAngle) &&
                preyHorDist < sStoopMaxRange)
            {
                mClimbStoop = STOOP_DIVING;
                mStoopTime = 0.0f;
                TRACE("Falcon stoops on the prey: %.0fm above it, %.0fm away, at %.1fm/s", ownPos.z - mPreyPos.z, preyHorDist, speed);
            }
        }
        else if (mClimbStoop == STOOP_DIVING)
        {
            if (mRecovering || dist < sStoopEndDistance || preyDepressionAngle < 0.0f || mStoopTime > sStoopMaxTime)
            {
                mClimbStoop = STOOP_ZOOMING;
                mStoopTime = 0.0f;
                TRACE("Falcon ends its stoop at %.1fm/s, %.0fm from the prey - zooming up", speed, dist);
            }
        }
        else if (ownPos.z >= mClimbCeiling - 2.0f || mStoopTime > sZoomMaxTime || speed < preySpeed + 3.0f)
        {
            mClimbStoop = STOOP_NONE;
            mStoopCooldown = sStoopCooldown;
        }
    }
    else
    {
        mClimbStoop = STOOP_NONE;
    }

    // The Climb: well below the prey it doesn't go straight for it - flying at its speed that only put it right
    // underneath it - but gains height behind it, on its path, weaving gently from side to side, and goes after it
    // again once it is about as high (and stoops on it once it is above)
    if (climbing && mClimbStoop == STOOP_NONE && !mRecovering)
    {
        const float below = mPreyPos.z - ownPos.z;
        if (!mRingingUp && below > sRingUpBelow)
        {
            mRingingUp = true;
            mWeaveTime = 0.0f;
            TRACE("Falcon climbs behind the prey: %.0fm below it", below);
        }
        else if (mRingingUp && below < sRingUpLevel)
        {
            mRingingUp = false;
            TRACE("Falcon level with the prey again (%.0fm below it) - after it", below);
        }
    }
    else
    {
        mRingingUp = false;
    }

    // 1. Aim
    const float closingSpeed = Maximum(speed - mPreyVel.Dot(mPreyPos - ownPos) / Maximum(dist, 1.0f), 8.0f);
    const float leadTime = Minimum(dist / closingSpeed, sMaxLeadTime);
    mTargetPos = mRecovering ? mPreyPos : mPreyPos + mPreyVel * leadTime;
    // (the gyrfalcon, in the Dive, holds the height it had, sizing the prey up as it comes down, until it is below it at the
    // angle of attack it has chosen for this game - or the wait runs out - and only then stoops. The peregrine stoops
    // as soon as the prey is below it.)
    const bool holdingDive = gyrfalcon && mMissionPhase == MISSION_DIVE && mPhaseTime < sGyrDiveWaitTime &&
        preyDepressionAngle < mGyrDiveAttackAngle;
    if (holdingDive)
        mTargetPos.z = Maximum(mTargetPos.z, mDiveHoldHeight);
    // The Dive: as soon as it goes for the prey (it is below it, and the gyrfalcon has done waiting) it gets onto its
    // line and stays on it, aiming at a point on the path the prey has just flown, a gap behind it that keeps shrinking
    if (mMissionPhase == MISSION_DIVE && !mDiveOnLine && !holdingDive && mPreyPos.z < ownPos.z)
    {
        mDiveOnLine = true;
        mDiveGap = Maximum(dist - GetStrikeDistance(), 0.0f);
        TRACE("Falcon onto the prey's line in the Dive, %.0fm behind it", mDiveGap);
    }
    const bool onLine = mDiveOnLine && !mRecovering;
    if (onLine)
    {
        mDiveGap = Maximum(mDiveGap - (sDiveCloseRate + sDiveCloseFraction * mDiveGap) * deltaTime, 0.0f);
        mTargetPos = TrailPointBehind(mDiveGap + 0.5f * GetStrikeDistance());
    }
    // (climbing behind the prey, it aims at a point on the prey's path a little behind it, swinging gently from side to
    // side of it, and up to the ceiling)
    if (mRingingUp)
    {
        mWeaveTime += deltaTime;
        const Vector3 onPath = TrailPointBehind(sWeaveBehind);
        const Vector3 across(-preyDir.y, preyDir.x, 0.0f);
        Vector3 side = across;
        SafeNormalise(side, Vector3(-mPreyFwd.y, mPreyFwd.x, 0.0f));
        mTargetPos = onPath + side * (sWeaveWidth * sinf(2.0f * PI * mWeaveTime / sWeavePeriod));
        mTargetPos.z = mClimbCeiling;
    }
    // (zooming up after a stoop, it aims at the ceiling)
    const bool zooming = mClimbStoop == STOOP_ZOOMING;
    if (zooming)
        mTargetPos.z = Maximum(mTargetPos.z, mClimbCeiling);
    mTargetPos.z = Maximum(mTargetPos.z, terrain.GetTerrainHeightFast(mTargetPos.x, mTargetPos.y, true) + 2.0f);

    // 2. Speed
    const bool diving = mMissionPhase == MISSION_DIVE;
    const float stoopGain = sStoopSpeedGain * (gyrfalcon && diving ? sGyrDiveStoopGain : 1.0f);
    const bool stooping = mClimbStoop == STOOP_DIVING;
    const float stoop = (diving && !onLine) || stooping ? Maximum(-ownVel.z, 0.0f) * stoopGain : 0.0f;
    const float catchUp = sCatchUpSpeed * ClampToRange((dist - sCatchUpRange) / sCatchUpRange, 0.0f, 1.0f);
    const float speedRatio = zooming ? Maximum(strength.speedRatio, sZoomSpeedRatio) : strength.speedRatio;
    float speedCmd = Maximum(preySpeed * speedRatio + catchUp * strength.catchUpScale + stoop, sMinChaseSpeed);
    // Climbing behind the prey: its speed, and a little more to keep its place behind it
    if (mRingingUp)
    {
        const float lag = (mTargetPos - ownPos).Dot(preyDir);
        speedCmd = Maximum(preySpeed + ClampToRange(lag * sWeaveCatchUpGain, 0.0f, sWeaveMaxCatchUp), sMinChaseSpeed);
    }
    // On the prey's line in the Dive: its speed, and a little more or less to keep to its place on the line - which
    // comes up on the prey only as fast as the gap shrinks. Almost level with it, it brakes hard rather than pass it.
    const bool noPassing = onLine && behind < sDiveNoPassing;
    if (onLine)
    {
        const float alongLine = (mTargetPos - ownPos).Dot(preyDir);  // > 0: behind its place on the line
        speedCmd = Maximum(preySpeed + ClampToRange(alongLine * sDiveSpeedGain, -sDiveMaxShed, sDiveMaxGain), sMinChaseSpeed);
        if (noPassing)
            speedCmd = Minimum(speedCmd, Maximum(preySpeed - sDiveMaxShed, sMinChaseSpeed));
    }
    // Having to turn well round to where it is heading, it slows down to turn tight - its turns grow with the square of
    // its speed - and only then speeds up again
    Vector3 heading(ownVel.x, ownVel.y, 0.0f);
    Vector3 toTarget = mTargetPos - ownPos;
    toTarget.z = 0.0f;
    SafeNormalise(heading, Vector3(1, 0, 0));
    SafeNormalise(toTarget, heading);
    float headingCos = heading.Dot(toTarget);
    if (onLine)
    {
        // (on the prey's line, which can go straight down, how far round it has to turn is taken in three dimensions -
        // the horizontal heading means nothing in a vertical stoop)
        Vector3 dir3 = ownVel;
        Vector3 to3 = mTargetPos - ownPos;
        SafeNormalise(dir3, Vector3(1, 0, 0));
        SafeNormalise(to3, dir3);
        headingCos = dir3.Dot(to3);
    }
    const float turn = mRecovering ? 1.0f :
        ClampToRange((sTurnSlowCos - headingCos) / (sTurnSlowCos - sTurnSlowFullCos), 0.0f, 1.0f);
    if (turn > 0.0f)
        speedCmd += (Minimum(speedCmd, sTurnSpeed) - speedCmd) * turn;
    const float speedError = speedCmd - speed;
    const float brakeExcess = noPassing ? 0.0f : (onLine ? sAirBrakeExcess : (diving ? sAirBrakeExcessDive :
        (mClimbStoop != STOOP_NONE ? sStoopBrakeExcess : sAirBrakeExcess))) * (1.0f - turn);
    mAirBrakeDecel = ClampToRange((speed - speedCmd - brakeExcess) * sAirBrakeGain, 0.0f, sAirBrakeMaxDecel);
    mSpeedIntegral = ClampToRange(mSpeedIntegral + speedError * deltaTime, -6.0f, 6.0f);
    float throttle = ClampToRange(0.4f + speedError * 0.15f + mSpeedIntegral * 0.08f, 0.0f, 1.0f);
    if (stooping)
        throttle = Minimum(throttle, sStoopThrottle);
    mAttack = ClampToRange(1.0f - dist / 100.0f, 0.0f, 1.0f);

    // 3. Climb: no faster than the phase's share of the prey's.
    const bool targetBelow = mTargetPos.z < ownPos.z - sTargetBelowMargin;
    float maxClimbRate = targetBelow ? sMinClimbRate : Maximum(strength.climbRatio * mPreyClimbRef, sMinClimbRate);
    if (climbing)
    {
        // Never above the ceiling: held to its rate of rise at the ceiling, and quicker the further it is below it, which is
        // how it zooms back up to it after a stoop
        const float ceilingRate = ClampToRange(sClimbCeilingRate + (mClimbCeiling - ownPos.z) * sCeilingCatchUpGain,
            sMinClimbRate, sZoomClimbRate);
        maxClimbRate = zooming ? ceilingRate : Minimum(maxClimbRate, ceilingRate);
    }
    // The Dive: with the prey still above it, it stays at the height it is at - and stoops from there once the prey drops below
    if (diving && !targetBelow)
        maxClimbRate = 0.0f;
    // (followed smoothly, and nothing else done about it: cutting the wingbeat and aiming lower whenever it climbed a
    // little too fast, then letting go again, made it bob up and down)
    const float wantedClimbAngle = asinf(ClampToRange(maxClimbRate / Maximum(speed, 1.0f), -1.0f, 1.0f));
    mClimbLimit = ExponentialApproach(mClimbLimit, wantedClimbAngle, deltaTime, sClimbLimitSmoothing);
    const float maxClimbAngle = mClimbLimit;

    // Banking as steeply as the species does - and harder, up to sTurnBank more, the further round it has to turn. With
    // the prey above it, its turns don't take it down; after an overshoot it holds its height.
    const float maxDiveAngle = mRecovering ? 0.0f : (!targetBelow ? sAboveMaxDiveAngle :
        ((gyrfalcon && diving) || onLine ? sGyrDiveMaxAngle : sMaxDiveAngle));
    // The wings: beating climbing and in level flight, still in a dive - but a few beats as a dive starts, and in an
    // attack whenever it needs a burst of speed. Gliding, they give it nothing: the speed is gravity's.
    const float pathAngle = RadiansToDegrees(atan2f(ownVel.z, Maximum(Vector3(ownVel.x, ownVel.y, 0.0f).GetLength(), 0.1f)));
    if (!mGliding && pathAngle < -sGlideDiveAngle)
    {
        mGliding = true;
        mBeatTime = sDiveStartBeats;
    }
    else if (mGliding && pathAngle > -sFlapDiveAngle)
    {
        mGliding = false;
    }
    const bool attacking = mMissionPhase != MISSION_CLIMB || stooping;
    mAccel = ExponentialApproach(mAccel, (speed - mPrevSpeed) / Maximum(deltaTime, 0.001f), deltaTime, 0.3f);
    mPrevSpeed = speed;
    mSprintCooldown = Maximum(mSprintCooldown - deltaTime, 0.0f);
    if (mGliding && attacking && mBeatTime <= 0.0f && mSprintCooldown <= 0.0f && dist < sSprintRange &&
        speedCmd - speed > sSprintSpeedShort && mAccel < sSprintMaxAccel)
    {
        mBeatTime = sSprintMinTime;
        mSprintCooldown = sSprintMinTime + sSprintCooldown;
    }
    mBeatTime = Maximum(mBeatTime - deltaTime, 0.0f);
    const bool beating = !mGliding || mBeatTime > 0.0f;
    if (!beating)
        throttle = 0.0f;
    else if (mGliding)
        throttle = 1.0f;   // the beats in a dive are hard ones
    if (mAeroplane->GetGraphics())
        mAeroplane->GetGraphics()->SetFlapCommand(beating ? 1.0f : 0.0f);

    Fly(deltaTime, mTargetPos, maxDiveAngle, maxClimbAngle, throttle, 1.0f,
        DegreesToRadians(profile.maxBank + sTurnBank * turn), sChaseMinAltitude, sChaseBankGain);

    mBestSpeed = Maximum(mBestSpeed, speed);
    if (dist > 80.0f)
        mMinDistThisAttack = 1e6f; // Not close enough to count as a pass yet
    if (dist < mMinDistThisAttack)
        mMinDistThisAttack = dist;

    bool struck = dist < GetStrikeDistance();
    // Capture: look ahead to the closest the two will come on their current courses - if that is within reach in
    // the next moment, take it now, rather than letting a pass that grazes the prey between two frames (or a last
    // jink by the prey) turn into a miss and another lap
    // (only close in: from further off, coming at it head-on fast, that took hold of it from many metres away)
    if (!struck && mMissionPhase == MISSION_CAPTURE && dist < sCaptureLookAheadRange * GetStrikeDistance())
    {
        const float lookAheadTime = 0.5f;
        const Vector3 relPos = mPreyPos - mAeroplane->GetTransform().GetTrans();
        const Vector3 relVel = mPreyVel - mAeroplane->GetVelocity();
        const float relSpeedSq = relVel.Dot(relVel);
        if (relSpeedSq > 1.0f)
        {
            const float timeToClosest = -relPos.Dot(relVel) / relSpeedSq;
            if (timeToClosest > 0.0f && timeToClosest < lookAheadTime)
                struck = (relPos + relVel * timeToClosest).GetLength() < GetStrikeDistance();
        }
    }
    // Just after a blow, it is still sorting itself out: no striking again straight away - nor in the first moments of
    // the hunt, still getting going (the player's aeroplane only just thrown, slow and low)
    mHitCooldown = Maximum(mHitCooldown - deltaTime, 0.0f);
    if (mHitCooldown > 0.0f || mHuntTime < sHuntStartGrace)
        struck = false;

    // Too fast to take hold of it: it can't catch it at all then - only hit it, once it really touches it (not just
    // within the catching reach above). A blow instead of a catch, in any phase but Capture; slower, it takes hold - in
    // Capture the catch the pilot is after, before that the end of the mission. It bounces back off the prey
    // (the challenge decides what the blow does to the prey, see HasHitPrey) and has to come round for another go.
    // How fast it struck is taken from just before any collision this frame, which the physics may already have
    // bounced them apart from.
    const Vector3 falconPos = mAeroplane->GetTransform().GetTrans();
    const Vector3 falconVel = mAeroplane->GetVelocity();
    const Vector3 relPos = mPreyPos - falconPos;
    Vector3 relVel = falconVel - mPreyVel;
    if (mHavePrevRel && mPrevRelVel.GetLength() > relVel.GetLength())
        relVel = mPrevRelVel;
    // Except in Capture: the final attack always takes hold, however fast, so the pilot can be caught over the zone
    const bool tooFastToHold = mMissionPhase != MISSION_CAPTURE && relVel.GetLength() > GetSpeciesProfile(mSpecies).hitSpeed;
    bool touching = tooFastToHold && mHitCooldown <= 0.0f && mHuntTime >= sHuntStartGrace && IsTouchingPrey(relPos);
    mPrevRelPos = relPos;
    mPrevRelVel = falconVel - mPreyVel;
    mHavePrevRel = true;
    if (tooFastToHold)
        struck = false;

    if (touching)
    {
        const Aeroplane* prey = GetPrey();
        const Vector3 blow = relVel;
        mPreyHit = true;
        mHitRelativeVelocity = blow;
        mHitPosition = mPreyPos - relPos * 0.4f;
        mHitFromLeft = prey && (falconPos - mPreyPos).Dot(prey->GetTransform().RowY()) > 0.0f;
        mHitCooldown = sHitCooldown;
        mAeroplane->SetTransform(mAeroplane->GetTransform(), mPreyVel - blow * sHitReboundFraction,
            mAeroplane->GetAngularVelocity());
        TRACE("Falcon HIT the prey at %.1fm/s relative (%s), %.1fm apart", relVel.GetLength(),
            GetMissionPhaseName(mMissionPhase), relPos.GetLength());
        EndAttack(mMinDistThisAttack, false, true);
        return;
    }

    const bool passed = mMinDistThisAttack < 30.0f && dist > mMinDistThisAttack + 8.0f;
    if (struck || passed)
        EndAttack(mMinDistThisAttack, struck);
}

//======================================================================================================================
void AIControllerFalcon::EntityUpdate(float deltaTime, int entityLevel)
{
    if (entityLevel == ENTITY_LEVEL_LOOP_PRE_PHYSICS)
    {
        ApplyGrabDrag();
        ApplyAirBrake();
        return;
    }
    mAirBrakeDecel = 0.0f; // only while chasing - UpdateChase sets it

    const GameSettings& gs = PicaSim::GetInstance().GetSettings();
    const AIControllersSettings& aics = gs.mAIControllersSettings;
    const Terrain& terrain = Environment::GetInstance().GetTerrain();

    PicaSim::GetInstance().AddRemoveCameraTarget(mAeroplane.get(), aics.mIncludeInCameraViews && mAIControllerSetting.mIncludeInCameraViews);

    UpdateLegs(deltaTime);

    // ROCROW Capture: caught and holding on. Stop hunting entirely and just ride along with the prey - matching its
    // position and orientation every frame, offset up a little as if gripping it - until the challenge lets go.
    if (mGrabbedOntoPrey)
    {
        // Its smoke (centred is on) - and back off once it lets go, as the chase sets it every frame
        mOutputControls[Controller::CHANNEL_SMOKE1] = mGrabSmoke ? 0.0f : -1.0f;
        mOutputControls[Controller::CHANNEL_SMOKE2] = mGrabSmoke ? 0.0f : -1.0f;
        const Aeroplane* prey = GetPrey();
        if (prey)
        {
            // Sit so the talons (legs swung down, see UpdateLegs) rest on top of the prey's fuselage: they reach
            // sGripTalonDepth of the falcon's model radius below its centre, and the top of a fuselage is roughly
            // sGripPreyTop of the prey's model radius above its centre. Along the prey's own up axis, so it stays
            // on its back however the prey tumbles on the way down.
            Transform tm = prey->GetTransform();
            const float falconRadius = mAeroplane->GetGraphics() ? mAeroplane->GetGraphics()->GetModelBoundingRadius() : 0.5f;
            const float preyRadius = prey->GetGraphics() ? prey->GetGraphics()->GetModelBoundingRadius() : falconRadius;
            const float gripHeight = sGripTalonDepth * falconRadius + sGripPreyTop * preyRadius;
            tm.SetTrans(tm.GetTrans() + tm.RowZ() * gripHeight);
            mAeroplane->SetTransform(tm, prey->GetVelocity(), prey->GetAngularVelocity());
        }
        return;
    }

    // ROCROW intro: sitting on the falconer's fist, held where SetPerch last put it - not flying at all
    if (mState == STATE_PERCHED)
    {
        mAeroplane->SetTransform(mPerchTM, Vector3(0, 0, 0), Vector3(0, 0, 0));
        return;
    }

    // ROCROW intro: just thrown off the fist. Not the hunt yet, so none of its checks (it starts out low on purpose)
    if (mState == STATE_TAKEOFF)
    {
        UpdateTakeoff(deltaTime);
        return;
    }

    const Vector3 pos = mAeroplane->GetTransform().GetTrans();
    const float speed = mAeroplane->GetVelocity().GetLength();
    const float altitude = pos.z - terrain.GetTerrainHeightFast(pos.x, pos.y, true);

    // Crashed or sitting on the ground (no undercarriage): start again from behind the prey
    if (mAeroplane->GetPhysics()->GetContactTime() > 3.0f && altitude < mAeroplane->GetPhysics()->getAABBRadius() * 2.0f)
    {
        SpawnBehindPrey();
        EnterHuntState();
        return;
    }

    UpdatePrey(GetPrey());
    if (mRadar)
    {
        Vector3 falconFwd(mAeroplane->GetTransform().RowX().x, mAeroplane->GetTransform().RowX().y, 0.0f);
        SafeNormalise(falconFwd, Vector3(1, 0, 0));
        mRadar->SetVisible(mHavePrey && !mHidden);
        mRadar->SetState(mPreyPos, atan2f(mPreyFwd.x, mPreyFwd.y), pos, atan2f(falconFwd.x, falconFwd.y));
    }

    const float dist = (mPreyPos - pos).GetLength();

    // Log the chase every couple of seconds so it can be tuned from the trace file
    mDiagTimer += deltaTime;
    if (mDiagTimer > 2.0f)
    {
        mDiagTimer = 0.0f;
        Vector3 preyDir = mPreyVel;
        SafeNormalise(preyDir, mPreyFwd);
        TRACE("Falcon: %s/%s dist %.0fm falcon %.1fm/s prey %.1fm/s above %.0fm throttle %.2f attack %.2f furthest %.0fm "
            "behind %.0fm to target %.0fm brake %.1f%s", GetMissionPhaseName(mMissionPhase), GetStateName(mState), dist, speed,
            mPreyVel.GetLength(), pos.z - mPreyPos.z, mOutputControls[Controller::CHANNEL_THROTTLE], mAttack,
            dist, (mPreyPos - pos).Dot(preyDir), (mTargetPos - pos).GetLength(), mAirBrakeDecel,
            mRecovering ? " TURNING BACK" : "");
    }

    if (mState == STATE_WAIT)
        UpdateWaiting(deltaTime);
    else
        UpdateChase(deltaTime);

    if (aics.mEnableDebugDraw && mAIControllerSetting.mEnableDebugDraw)
    {
        RenderManager::GetInstance().GetDebugRenderer().DrawPoint(mTargetPos, 3.0f, Vector3(1, 0, 0));
        RenderManager::GetInstance().GetDebugRenderer().DrawLine(pos, mTargetPos, Vector3(1, 1, 1));

        if (
            PicaSim::GetInstance().GetMainViewport().GetCamera()->GetCameraTarget() == mAeroplane.get() ||
            PicaSim::GetInstance().GetMainViewport().GetCamera()->GetCameraTransform() == mAeroplane.get()
            )
        {
            char txt[256];
            const float startY = 0.25f;
            const float deltaY = 0.05f;
            const float x = 0.05f;
            int iY = 0;
            snprintf(txt, sizeof(txt), "falcon: %s / %s  attacks %d  strikes %d", GetMissionPhaseName(mMissionPhase),
                GetStateName(mState), mNumAttacks, mNumStrikes);
            RenderManager::GetInstance().GetDebugRenderer().DrawText2D(txt, Vector2(x, startY + iY++ * deltaY), Vector3(1, 1, 1));
            snprintf(txt, sizeof(txt), "speed %5.1f m/s  above prey %5.1f m  dist %5.1f m", speed, pos.z - mPreyPos.z, dist);
            RenderManager::GetInstance().GetDebugRenderer().DrawText2D(txt, Vector2(x, startY + iY++ * deltaY), Vector3(1, 1, 1));
        }
    }
}
