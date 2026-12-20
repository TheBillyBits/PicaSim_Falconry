#ifndef ROCROW_INTRO_H
#define ROCROW_INTRO_H

#include "Muneco.h"
#include "HandLaunchedAeroplane.h"
#include "CameraFraming.h"
#include "GameSettings.h"
#include "Framework.h"

#include <memory>

class AIControllerFalcon;
class AIControllerLure;

//======================================================================================================================
/// ROCROW's opening scene, played in the game's own engine before the mission starts, as one continuous shot:
///   1. The RC pilot stands out in front, holding the aeroplane (always the ROCROW Crow, whatever the player flies) up
///      in his right hand, transmitter in the left, with the falconer further out in front of him, the falcon on his
///      gloved fist. The pilot winds up and throws the aeroplane...
///   2. ... the shot follows it out past the falconer, who, once it has gone by, lifts his arm and lets the falcon go
///      after it...
///   3. ... and the shot follows the falcon chasing the aeroplane away.
/// The lure plane mode has its own scene instead (see Init), the same way round: the pilot, transmitter in hand, with
/// the aeroplane (the Cessna) standing on the ground out in front and the lure lying behind it on its rope; the
/// aeroplane takes off across the view and climbs away towing the lure, and once it is up the falconer lets the
/// falcon go after the lure, and the shot follows the falcon chasing it.
/// The dolls are Muneco, the falcon its own AIControllerFalcon (perched, then released - see SetPerch/Release) built at
/// a real falcon's size, and the aeroplane a HandLaunchedAeroplane. None of them is the game's: the hunt's falcon and the
/// player's aeroplane are kept out of the way by ChallengeFreeFly while this plays, and all of these are hidden again at
/// the end. Everything is laid out ahead of the player's launch point, and thrown into the wind like the game's own
/// launch. The camera stands where the player does (the panorama photo only lines up with the ground from there),
/// only turning and zooming - and never zooming in very far.
///
/// It runs on game time (so pausing pauses it) and can be skipped (SPACE, or a tap on the screen).
///
/// It is played at the start of every mission, so the scene is built just once (with the mission, under its loading
/// screen - loading textured models in the middle of a game isn't safe, see PicaSim's "L" key) and then played over
/// and over: between plays everything in it is hidden and parked (Park), held still where it starts from.
class RocrowIntro
{
public:
    RocrowIntro();
    ~RocrowIntro();

    /// Builds the scene, hidden and parked. Returns false - so there's no intro - if any of it can't be loaded.
    /// lurePlane: the lure plane mode's scene, with the challenge's own aeroplane taking off towing its lure.
    bool Init(LoadingScreenHelper* loadingScreen, bool lurePlane);
    void Terminate();

    /// Sets the scene up afresh (into the wind as it is now) and starts playing it from the beginning
    void Start();
    /// Stops playing it (if it is) and hides and parks it all again
    void Stop();
    bool IsPlaying() const {return mInitialised && mPhase != PHASE_FINISHED;}
    /// Between plays, keeps the hidden aeroplane parked in the pilot's hand (the falcon stays on the fist by itself).
    /// Call every frame while it isn't playing.
    void Park();

    /// Plays the next deltaTime seconds (0 while paused) and points the main camera at the shot - needed every frame,
    /// as PicaSim::HandleMode resets the camera at the start of each one. Returns false once it has finished or been
    /// skipped; the caller should then Stop it and put the camera back before it is drawn.
    bool Update(float deltaTime);

    /// The "how to skip" hint along the bottom of the screen
    void GxRender(DisplayConfig& displayConfig) const;

    /// The camera position and target the intro points the main camera at (so they can be replaced once it's gone)
    const CameraTransform* GetCameraTransform() const {return &mCameraTransform;}
    const CameraTarget* GetCameraTarget() const {return &mCameraTarget;}

private:
    /// The parts of the one continuous shot
    enum Phase
    {
        PHASE_THROW,    ///< The pilot (with the falconer beyond him) winds up and throws the aeroplane (or it takes off)
        PHASE_RELEASE,  ///< Following the aeroplane out past the falconer, until he lets the falcon go after it
        PHASE_CHASE,    ///< Following the falcon chasing the aeroplane (or its lure) away
        PHASE_FINISHED
    };

    void UpdatePilot(float deltaTime);
    void UpdateFalconer(float deltaTime);
    /// Where they look - the head and shoulders turning after what they are watching - and their breathing
    void UpdateLooks(float deltaTime);
    /// Both dolls standing at rest
    void ResetPoses();
    void UpdateCamera(float deltaTime);
    /// The pilot, the falconer, the aeroplane and the falcon: their positions and sizes, for framing
    void GetPilot(Vector3& position, float& radius) const;
    void GetFalconer(Vector3& position, float& radius) const;
    void GetAeroplane(Vector3& position, float& radius) const;
    void GetFalcon(Vector3& position, float& radius) const;
    void GetLure(Vector3& position, float& radius) const;
    /// Where the aeroplane stands on the ground before it takes off, in the lure plane scene
    Vector3 GetTakeoffPosition() const;
    /// The field of view that just fits the subjects, seen from the camera aimed at mAim
    float FitFOV(const Vector3* positions, const float* radii, int num, float minExtent, float& closestDistanceToCamera) const;
    /// Moves the aim towards aimTarget (taking aimTime) and the field of view towards fovTarget (taking fovTime, or
    /// the usual quick widening/gentle narrowing if fovTime < 0) - except straight after a cut, when they snap - and
    /// sets the camera target to match
    void SetFraming(float deltaTime, const Vector3& aimTarget, float aimTime, float fovTarget, float fovTime,
        float closestDistanceToCamera);
    /// Frames all the given subjects, aimed at their middle
    void FrameSubjects(float deltaTime, const Vector3* positions, const float* radii, int num, float minExtent,
        float aimTime);
    void ApplyCamera();
    bool CheckSkip(float deltaTime);
    void SetHidden(bool hidden);
    /// Stands the dolls out in front of the observer, into the wind as it is now, and the camera at the observer's eye
    void Place();

    Muneco mCetrero;
    Muneco mPiloto;
    AIControllersSettings::AIControllerSetting mFalconSetting; ///< The falcon keeps a reference to this
    std::unique_ptr<AIControllerFalcon> mFalcon;
    HandLaunchedAeroplane mAeroplane;
    bool mLurePlane;     ///< See Init
    AIControllersSettings::AIControllerSetting mLureSetting; ///< The lure keeps a reference to this
    std::unique_ptr<AIControllerLure> mLure; ///< The lure plane scene's lure, towed by mAeroplane
    float mTakeoffHeight = 0.0f; ///< The lure plane scene: the height the aeroplane stood at before taking off

    FixedCameraTransform mCameraTransform;
    FramingCameraTarget mCameraTarget;
    Vector3 mCameraPos;  ///< Where the camera stands for the whole shot (it only turns and zooms)
    Vector3 mAim;        ///< Smoothed point the camera looks at
    float mFOV;          ///< Smoothed vertical field of view (radians)
    bool mCameraValid;   ///< False at the start, so the first framing snaps rather than easing in

    Vector3 mFwd;        ///< Horizontal: into the wind
    Vector3 mLeft;
    Vector3 mPilotFwd = Vector3(1, 0, 0);   ///< The way the pilot faces (and throws)...
    Vector3 mCetreroFwd = Vector3(1, 0, 0); ///< ... and the falconer
    float mPilotThrowTurn = 0.0f;           ///< degrees - the pilot's shoulders turning with the throw (see UpdatePilot)
    float mPilotLookTurn = 0.0f, mPilotLookHead = 0.0f;     ///< degrees - where they look (see UpdateLooks)
    float mCetreroLookTurn = 0.0f, mCetreroLookHead = 0.0f;
    bool mLooksValid = false;               ///< False at the start, so they look straight at it rather than turning
    Phase mPhase;
    float mTime;         ///< Seconds into the intro
    bool mFalconReleased;
    float mFalconReleaseTime;  ///< mTime when the falcon left the fist
    bool mFalconerCued;        ///< The falconer has started to lift his arm to let the falcon go...
    float mFalconerCueTime;    ///< ... at this mTime
    bool mAeroplaneReleased;
    float mAeroplaneReleaseTime; ///< mTime when the aeroplane left the pilot's hand
    float mPlayTime;     ///< Seconds the intro has been playing (not paused), so a stray tap right at the start can't skip it
    int mUpdatesSinceStart; ///< ... nor a key press still being reported from just before it started
    int mPrevTouchCount;
    bool mInitialised;
};

#endif
