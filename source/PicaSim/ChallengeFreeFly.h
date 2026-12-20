#ifndef CHALLENGEFREEFLY_H
#define CHALLENGEFREEFLY_H

#include "Challenge.h"
#include "HitBurst.h"
#include "RocrowTestAutopilot.h"
#include "AIController.h"
#include "CameraFraming.h"
#include "RocrowIntro.h"
#include "RocrowScore.h"
#include "Framework.h"

#include <memory>

class ChallengeFreeFly : public Challenge, public RenderGxObject
{
public:
    ChallengeFreeFly() {}
    /// ROCROW: also applies the challenge's environment, lighting and wind settings
    explicit ChallengeFreeFly(GameSettings& gameSettings) : Challenge(gameSettings) {}

    void Init(class Aeroplane* aeroplane, LoadingScreenHelper* loadingScreen) OVERRIDE;
    void Terminate() OVERRIDE;
    void Reset() OVERRIDE;

    void GxRender(int renderLevel, DisplayConfig& displayConfig) OVERRIDE;

    ChallengeResult UpdateChallenge(float deltaTime) OVERRIDE;

    void Relaunched() OVERRIDE;

    void Validate() OVERRIDE {}

    bool IsPlayingCutscene() const OVERRIDE {return IsRocrowIntroPlaying();}

private:
    /// Starts one of the ROCROW mission call-outs on mRocrowVoiceChannel at full volume immediately (no fade-in)
    void PlayRocrowVoice(AudioManager::Sound* sound);
    /// The falcon has caught the aeroplane: it grabs on and the pair fall together (see mRocrowFalling). canWin is
    /// whether landing inside the airfence can still win (Capture), or the fall always ends in a loss (Evade).
    void StartRocrowFall(class AIControllerFalcon* falcon, bool canWin);
    /// The lure plane mode's catch: the lure comes off its rope and falls with the falcon on it, trailing smoke, while
    /// the aeroplane flies on in the player's hands - the mission is won once the lure lands (see mRocrowFalling)
    void StartRocrowLureFall(class AIControllerFalcon* falcon, Aeroplane* lure);
    /// The falcon has struck the aeroplane too fast to take hold of it (see AIControllerFalcon::HasHitPrey): the blow
    /// knocks it off its path and sets it rolling, a puff of smoke flies off it, and for a few seconds its controls
    /// answer much less (see RocrowHitController) - but the mission goes on
    void StartRocrowHit(const Vector3& falconRelativeVelocity, bool fromLeft);
    /// The aeroplane's controls back to normal after a blow (if they aren't already)
    void EndRocrowHit();

    /// Fitted to the aeroplane for a few seconds after a blow, in front of its own controller: the control surfaces
    /// answer only weakly at first, coming back over the time, with a wobble in the roll, and it trails a puff of smoke
    struct RocrowHitController : public Controller
    {
        float GetControl(Channel channel) const OVERRIDE;
        float GetElevatorTrim() const OVERRIDE {return mOriginal ? mOriginal->GetElevatorTrim() : 0.0f;}
        void SetInputControl(int control, float value) OVERRIDE {if (mOriginal) mOriginal->SetInputControl(control, value);}
        float GetInputControl(int control) const OVERRIDE {return mOriginal ? mOriginal->GetInputControl(control) : 0.0f;}
        Controller* mOriginal = nullptr; ///< The aeroplane's own controller, given back afterwards
        float mTime = 0.0f;              ///< Seconds since the blow
    };
    RocrowHitController mRocrowHitController;

    /// With PICASIM_TEST_AUTOPILOT set in the environment, a test pilot flies the mission instead of the player (for
    /// trying it out - see RocrowTestAutopilot); the player's own controller is left as it is
    RocrowTestAutopilot mTestAutopilot;
    bool mTestAutopilotEnabled = false;
    float mTestAutopilotTraceTimer = 0.0f;
    bool mRocrowHitActive = false;
    float mRocrowHitFlashTime = 0.0f; ///< Seconds left of the "Hit!" on the screen

    /// The mission is over: shows the win/loss dialog with the best times (see RocrowRanking), first asking for the
    /// pilot's name if a win is fast enough to get in (never for the test pilot's: those aren't recorded)
    void ShowRocrowResult(bool win);
    /// Zooms the camera in while the falcon is close, reframing so the falcon and the aeroplane sit on either side of
    /// the screen (see mRocrowFramingTarget)
    void UpdateRocrowCamera(float deltaTime);
    /// Capture: a wider shot keeping the landing zone in view along with the aeroplane. Returns false if not in use.
    void UpdateRocrowCaptureBlend(float deltaTime);

    /// Resets everything for a new flight - and in ROCROW, a new mission: the falcon starts again behind the aeroplane
    /// and the mission starts over from the climb. (Relaunched, which PicaSim calls when the player relaunches, also
    /// plays the intro.)
    void ResetFlight();

    /// ROCROW's opening scene (see RocrowIntro), played at the start of every mission: when the mission is first
    /// loaded, whenever the player relaunches and after every automatic relaunch (a crash, or after a win or a loss) -
    /// but not again just for changing the settings. While it plays the player's aeroplane is held where it was
    /// launched, out of sight and with its controls taken away, the hunt's falcon (and anything else the challenge
    /// flies) is hidden, radar and all, and the mission - its timer, its phases, the HUD and the zoom inset - waits.
    void StartRocrowIntro();
    /// The intro has finished, been skipped, or must stop: gives everything back. If relaunch, the aeroplane is then
    /// launched afresh and the mission starts (false when that has just happened anyway, see Relaunched).
    void FinishRocrowIntro(bool relaunch);
    /// From StartRocrowIntro until FinishRocrowIntro (the intro itself may already have reached its end)
    bool IsRocrowIntroPlaying() const {return mRocrowIntroActive;}
    bool mRocrowIntroActive = false;
    std::unique_ptr<RocrowIntro> mRocrowIntro;        ///< Built with the mission, and kept to play at each new one
    bool mRocrowIntroPlayed = false;                  ///< Played when the mission was first loaded (see Init)
    Transform mRocrowIntroAeroplaneTM;                ///< Where the player's aeroplane is held while it plays
    Controller* mRocrowIntroOriginalController = nullptr; ///< The player's aeroplane's own controller, given back after

    /// While ROCROW's camera zoom is active this replaces the camera's usual target (the aeroplane) for the frame -
    /// PicaSim::HandleMode puts the aeroplane back at the start of every frame - so the camera looks at a point
    /// between the aeroplane and the falcon, with a radius covering both (which also keeps auto-zoom framing both)
    FramingCameraTarget mRocrowFramingTarget;
    Vector3 mRocrowFrameOffset = Vector3(0, 0, 0); ///< Smoothed offset of the aim point from the aeroplane's own target
    float mRocrowFramedFOV = 0.0f;                 ///< Smoothed field of view that just fits the pair
    bool mRocrowFramingValid = false;              ///< False until the reframing starts, so it eases in from the normal shot
    /// Capture, watched from the ground: 0..1, eased in and out, for the combat line (see UpdateRocrowCaptureBlend)
    float mRocrowZoneShotBlend = 0.0f;

    float mOnGroundTime;
    float mMaxSpeed;
    float mSmoothedAscentRate;
    bool mFalconRespawnPending; ///< ROCROW: respawn the falcon once the player has been relaunched
    float mCameraZoomFactor; ///< ROCROW: 0 = normal FOV, 1 = fully zoomed in on a close falcon (see UpdateRocrowCamera)

    /// ROCROW mission: climb until the FALCON (not the aeroplane) has been brought up to mRocrowClimbAltitude, dive
    /// the aeroplane back down to mRocrowDiveAltitude, then evade for mRocrowEvadeDuration seconds before finally
    /// letting the falcon catch the aeroplane. Being caught during Climb/Dive is a normal game-over, decided the
    /// instant it happens.
    /// Being caught during Evade or Capture instead grabs the aeroplane (see mRocrowFalling): the pair fall together,
    /// out of control. In Evade that fall always ends in a loss; in Capture only where they land decides a win
    /// (inside the runway's airfence) or a loss (outside it). Capture has a second way to win: after a blow (see
    /// mRocrowBlowInCapture) the aeroplane may be let down on to the ground instead, a win if it lands inside the
    /// airfence too (see UpdateChallenge).
    enum RocrowPhase {ROCROW_PHASE_CLIMB, ROCROW_PHASE_DIVE, ROCROW_PHASE_EVADE, ROCROW_PHASE_CAPTURE};
    RocrowPhase mRocrowPhase;
    float mRocrowMissionTime;      ///< Seconds since the climb started (shown above the radar); reset on relaunch
    RocrowScore mRocrowScore;      ///< The mission's points (see RocrowScore); reset on relaunch
    int mRocrowFalconMisses = -1;  ///< The falcon's count of misses as last looked at (-1: not looked at yet this mission)
    float mRocrowEvadeCountdown;   ///< Seconds remaining in the evade phase (shown separately once it starts)
    /// Seconds left of a brief stand-off at the start of Capture: the falcon was already hunting at full strength
    /// throughout Evade, so without this it can be right on the aeroplane the instant Capture starts, catching it
    /// before the pilot has any chance to fly onto (or away from) the runway. While this counts down the falcon
    /// still hunts (Evade strength), and only presses in for the guaranteed catch once it reaches zero. (Currently
    /// set to zero length: the spoken countdown at the end of Evade gives the pilot that warning instead.)
    float mRocrowCaptureGraceRemaining;

    /// Hysteresis-smoothed version of "would the pair come down inside the airfence if caught now?" (see
    /// RocrowPredictGrabLanding and RocrowInsideAirfence's margin parameter), used only to drive the radar's
    /// Capture-phase landing guide - not the actual win/loss check, which always uses where they really land and the
    /// exact boundary. Without this, flying right along the line would flip the guide every frame. Reset alongside
    /// mRocrowPhase.
    bool mRocrowCaptureZoneDisplayInside = false;

    /// True from the moment the falcon grabs the aeroplane during Evade/Capture until they land together and the mission
    /// resolves. The aeroplane's own controls are taken away (see mRocrowFallOriginalController) so it falls under
    /// gravity and whatever trim it has, and the falcon rides along (AIControllerFalcon::SetGrabbedOntoPrey) rather
    /// than independently flying, so they come down as one.
    // Default-initialised in-class (rather than in Relaunched(), like the rest of this group): Relaunched() itself
    // reads mRocrowFalling before it would otherwise have been set, to restore the aeroplane's controller if a
    // manual relaunch ever lands mid-fall, and that read must never see indeterminate memory on the very first call
    // (from Init(), before anything has caught anything).
    bool mRocrowFalling = false;
    bool mRocrowBlowInCapture = false; ///< The falcon has struck the aeroplane (a blow, not a catch) during Capture this mission
    float mRocrowLandedTime = 0.0f;    ///< ... and how long the aeroplane has been on the ground since
    float mRocrowFallTime = 0.0f;  ///< Time spent falling so far; a safety cap in case it somehow never settles
    float mRocrowGroundContactTime = 0.0f; ///< How long the falling aeroplane has been touching something other than the falcon
    bool mRocrowFallCanWin = false; ///< See StartRocrowFall: false if the grab happened during Evade
    Controller* mRocrowFallOriginalController = nullptr; ///< The aeroplane's controller from just before it was grabbed, restored on landing
    Aeroplane* mRocrowFallLure = nullptr; ///< See StartRocrowLureFall: the lure that is falling (null when it's the aeroplane)

    /// The lure plane mode (the aeroplane tows a lure that the falcon hunts): its mission is only the climb to the
    /// climb height and then the capture, straight away - no dive, no evade - and it is the lure that is caught and
    /// falls, anywhere, not the aeroplane over the runway
    bool mRocrowLurePlane = false;

    /// Spoken call-outs for each mission moment, all played on the same channel (they never overlap)
    AudioManager::Sound* mRocrowClimbCompleteSound;   ///< "Altura alcanzada. Comienza el picado."
    AudioManager::Sound* mRocrowEvadeStartSound;      ///< "Esquiva al halcon."
    AudioManager::Sound* mRocrowCaptureStartSound;    ///< "Dejate atrapar." - as Capture starts, at the end of the countdown
    /// "Uno." to "Cinco." (index 0 to 4): the countdown to the falcon's final attack, over the last five seconds of
    /// Evade, in step with the countdown on screen
    AudioManager::Sound* mRocrowCountSounds[5];
    /// Capture: how far the aeroplane is from the zone that decides a win - "Diez metros de la pista" ... "Doscientos
    /// metros de la pista" in tens, then in fifties to "Quinientos metros de la pista", "Mas de quinientos metros de la
    /// pista" and "Dentro del area" (see
    /// GetRocrowZoneSoundIndex), called out every few seconds as it changes
    static const int sNumRocrowZoneSounds = 28;
    AudioManager::Sound* mRocrowZoneSounds[sNumRocrowZoneSounds];
    float mRocrowZoneCalloutTimer = 0.0f;         ///< Seconds since the last distance call-out
    int mRocrowZoneLastCallout = -1;              ///< Which one that was (-1 for none yet this mission)
    float mRocrowZoneLastCalloutDistance = 0.0f;  ///< ... and the distance when it was made
    AudioManager::SoundChannel mRocrowVoiceChannel;
    /// "Golpe!", "Te ha dado!", "Otra vez!", "Aguanta!": one of them, at random, when the falcon strikes the aeroplane
    static const int sNumRocrowHitSounds = 4;
    AudioManager::Sound* mRocrowHitSounds[sNumRocrowHitSounds];
    int mRocrowLastHitSound = -1;                 ///< (so the same one isn't said twice running)
    std::unique_ptr<HitBurst> mHitBurst;    ///< The feathers flying off the aeroplane when the falcon strikes it

    bool mNeedToCacheText;
    AIControllers mAIControllers;
    AIControllersSettings::AIControllerSetting mFalconSetting; ///< Used by ROCROW; controllers keep a reference to it
    AIControllersSettings::AIControllerSetting mLureSetting;   ///< Used by ROCROW when the aeroplane tows a lure
};

#endif
