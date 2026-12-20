#ifndef FALCON_RADAR_H
#define FALCON_RADAR_H

#include "RenderOverlayObject.h"
#include "RenderManager.h"
#include "Framework.h"

//======================================================================================================================
/// The HUD of the falconry modes (FalconryRC and the lure plane). Its heart is a small on-screen radar at the bottom
/// centre of the screen. The player's aeroplane is at the centre,
/// pointing up; the falcon is drawn where it is relative to the aeroplane (so a falcon on your tail appears below the
/// centre). The range adapts (50/100/200/400/800 m) so the falcon is always on the radar; if it is further away it is
/// pinned to the edge. The falcon blip is red when it is above the aeroplane, yellow when it is below, orange when
/// level. Styled like a modern radar: a dark glass screen with a glowing rim, a rotating sweep with a fading trail
/// that makes the blip flare as it passes, alarm pings rippling from the falcon within 50 m, and the whole radar
/// pulsing red within 20 m.
///
/// The rest of the HUD is built round it, in the same dark glass: a small slanted tab down the left, under the zoom
/// view, with the mission's numbers (the phase, the time, the points and, in Evade, the countdown to Capture), and
/// along the bottom of the display, on a binnacle of the same dark glass shaped round the dials like a sports car's, a
/// row of instruments - from the left an analog altimeter (its scale marked with
/// the heights of the mission), the runway (an arrow to it and how far it is - in Capture, the landing lamp), the radar
/// with the falcon's distance under it, the wind and an analog speedometer.
/// Every number has its name beside or above it (in the language chosen in the settings), so what each one is can't
/// be mistaken; the names are in brass, the numbers in the colour of what they say.
class FalconRadar : public RenderOverlayObject, public RenderGxObject
{
public:
    /// Registers with the render manager on creation
    FalconRadar();
    ~FalconRadar();

    /// Headings are in radians measured clockwise from +Y (north), as atan2(x, y)
    void SetState(const Vector3& preyPos, float preyHeading, const Vector3& falconPos, float falconHeading);
    void SetVisible(bool visible) {mVisible = visible;}

    /// ROCROW: elapsed mission time, shown on its own just under the zoom view (the inset close-up of the aeroplane).
    /// Pass haveTime = false to hide it.
    void SetMissionTime(bool haveTime, float missionTime) {mHaveMissionTime = haveTime; mMissionTime = missionTime;}
    /// The aeroplane's height above the launch point (metres, for the altimeter's needle, and the same in the unit
    /// being displayed, with that unit's text) and how fast it climbs (m/s, for the arrow and the colour). They
    /// are shown on the altimeter, and the speed (SetAirspeed) on the speedometer, either side of the radar's row of
    /// instruments. show = false hides both. They show whether or not the radar itself does.
    void SetHeight(bool show, float metres, float displayValue, const char* unit, float ascentRate);

    /// The aeroplane's airspeed (m/s, for the speedometer's needle, and the same in the unit being displayed, with its text)
    void SetAirspeed(float metresPerSecond, float displayValue, const char* unit);

    /// The falcon's height above the launch point (metres, for its column's height, and the same in the unit being
    /// displayed) - the climb is the falcon's to make. show = false hides its column.
    void SetFalconHeight(bool show, float metres, float displayValue)
    {
        mFalconHeightShown = show; mFalconHeightMetres = metres; mFalconHeight = displayValue;
    }

    /// The heights the mission is about, as marks on the altimeter's scale: the one to climb to and the one to dive
    /// to (metres; 0 for none)
    void SetHeightMarks(float climb, float dive) {mClimbMark = climb; mDiveMark = dive;}

    /// ROCROW Evade: the seconds left before Capture, in the left column under the height, with a ring that empties
    /// (total is how long the phase lasts). show = false hides it. Shows whether or not the radar itself does.
    void SetEvadeCountdown(bool show, float secondsLeft, float total)
    {
        mEvadeShown = show; mEvadeSecondsLeft = secondsLeft; mEvadeTotal = total;
    }

    /// The mission's points, shown beside the time, with the points just gained (0 for none) at the corner, with the points just gained (0 for none) beside them
    void SetScore(int points, int recentGain) {mScorePoints = points; mScoreRecentGain = recentGain;}

    /// ROCROW: which part of the mission is under way (0 = climb, 1 = dive, 2 = evade, 3 = capture), shown as a
    /// small sign under the mission time, with a 4-step progress bar. -1 hides it.
    /// step and numSteps: which of how many steps the mission is at, for the sign's "1/4" and its progress bar (the
    /// lure plane mode has only the climb and the capture)
    void SetMissionPhase(int phase, int step, int numSteps) {mMissionPhase = phase; mMissionStep = step; mNumMissionSteps = numSteps;}

    /// ROCROW Capture phase landing guide, which only exists while active = true. The radar shows the runway's
    /// airfence (the zone that decides a win, centred on zoneCentre with the given half-extents along x and y) and
    /// the predicted landing point - where the pair would come down if the falcon caught the aeroplane now - and a
    /// big lamp beside it says whether that is inside the zone (green, "let it catch you now") or outside (red).
    void SetCaptureGuide(bool active, bool landingInside, const Vector3& predictedLanding, const Vector3& zoneCentre,
        float zoneHalfX, float zoneHalfY)
    {
        mCaptureZoneActive = active;
        mCaptureZoneOverRunway = landingInside;
        mPredictedLanding = predictedLanding;
        mZoneCentre = zoneCentre;
        mZoneHalfX = zoneHalfX;
        mZoneHalfY = zoneHalfY;
    }

    /// ROCROW: a marker on the screen over the landing zone (the one given to SetCaptureGuide) - a diamond over its
    /// middle, or, while it's out of view, an arrow at the edge of the screen pointing the way to it - labelled with
    /// how far the aeroplane is from it (distanceToZone: horizontally, to its nearest edge; 0 inside it). strength 0
    /// hides it and 1 shows it fully, anything in between more faintly. The distance is also what the runway card
    /// beside the radar shows (when SetShowZone is on), so pass it every frame, whatever the strength.
    void SetZoneMarker(float strength, float distanceToZone) {mZoneMarkerStrength = strength; mZoneDistance = distanceToZone;}

    /// The wind gauge to the right of the radar: where the wind is blowing, as seen on the screen (screenAngle: radians
    /// clockwise from straight up the screen) and how hard (m/s). show = false hides it.
    void SetWind(bool show, float screenAngle, float speed) {mWindVisible = show; mWindAngle = screenAngle; mWindSpeed = speed;}

    /// A blow from the falcon: the edges of the screen flash red, strength 1 just after it, fading to 0
    void SetHitFlash(float strength) {mHitFlash = strength;}

    /// Capture's wide shot: a combat line on the screen from the falcon to the aeroplane, so the two aren't lost when
    /// they look small - it thickens and goes from green to red as the falcon closes in, with chevrons streaming along
    /// it faster the faster it does. strength 0 hides it, 1 shows it fully.
    void SetCombatLine(float strength) {mCombatLine = strength;}

    /// The landing zone on the radar outside the Capture phase too, faintly (the zone given to SetCaptureGuide): its
    /// outline when it is in range, otherwise a notch on the rim pointing the way to it
    /// Also shows the runway gauge beside the radar (see SetZoneMarker) - in every phase.
    void SetShowZone(bool show) {mShowZone = show;}

    void RenderOverlayUpdate(int renderLevel, DisplayConfig& displayConfig) OVERRIDE;
    /// Draws the distance text under the radar
    void GxRender(int renderLevel, DisplayConfig& displayConfig) OVERRIDE;

    float GetRangeMetres() const {return mRange;}

private:
    struct ColumnLayout;
    bool GetColumnLayout(const DisplayConfig& displayConfig, ColumnLayout& layout) const;
    void RenderRadarCluster(const class ControllerShader* shader, const DisplayConfig& displayConfig, float time) const;
    void RenderBottomPanel(const class ControllerShader* shader, const DisplayConfig& displayConfig) const;
    void RenderFalconCard(const class ControllerShader* shader, const DisplayConfig& displayConfig, float alert) const;
    void RenderColumn(const class ControllerShader* shader, const DisplayConfig& displayConfig, float time) const;
    void RenderRunwayGauge(const class ControllerShader* shader, const DisplayConfig& displayConfig, float time) const;
    void RenderFlightGauges(const class ControllerShader* shader, const DisplayConfig& displayConfig, float time) const;
    void RenderWindGauge(const class ControllerShader* shader, const DisplayConfig& displayConfig, float time) const;
    void RenderHitFlash(const class ControllerShader* shader, const DisplayConfig& displayConfig) const;
    void RenderCombatLine(const class ControllerShader* shader, const DisplayConfig& displayConfig, float time) const;
    void RenderZoneMarker(const class ControllerShader* shader, const DisplayConfig& displayConfig, float time) const;
    /// Where the zone marker goes (overlay coordinates, up from the bottom): returns true with (x, y) over the zone if
    /// it's in view, or false with (x, y) at the edge of the screen and (dirX, dirY) the unit direction to it
    bool GetZoneMarkerLayout(const DisplayConfig& displayConfig, float& x, float& y, float& dirX, float& dirY) const;

    bool  mVisible;
    bool  mHaveState;
    Vector3 mPreyPos;
    Vector3 mFalconPos;
    float mPreyHeading;
    float mFalconHeading;
    float mRange;   ///< Metres from the centre to the edge of the radar
    float mDistance; ///< 3D distance between the falcon and the aeroplane
    float mClosingRate = 0.0f;      ///< m/s the falcon is closing in on the aeroplane, smoothed (negative: falling behind)
    double mClosingRateTime = -1.0; ///< When it was last worked out (seconds; negative: never)

    bool mHaveMissionTime;
    float mMissionTime;
    int mScorePoints = 0;
    int mScoreRecentGain = 0;
    int mMissionPhase = -1;
    int mMissionStep = 0;
    int mNumMissionSteps = 4;

    bool mHeightShown = false;  ///< See SetHeight
    float mHeightMetres = 0.0f;
    float mHeight = 0.0f;
    float mAscentRate = 0.0f;
    char mHeightUnit[8] = "m";
    float mAirspeedMetres = 0.0f; ///< See SetAirspeed
    float mAirspeed = 0.0f;
    char mSpeedUnit[8] = "m/s";
    bool mFalconHeightShown = false; ///< See SetFalconHeight
    float mFalconHeightMetres = 0.0f;
    float mFalconHeight = 0.0f;
    float mClimbMark = 0.0f;      ///< See SetHeightMarks
    float mDiveMark = 0.0f;
    bool mEvadeShown = false;   ///< See SetEvadeCountdown
    float mEvadeSecondsLeft = 0.0f;
    float mEvadeTotal = 30.0f;

    bool mCaptureZoneActive;
    bool mCaptureZoneOverRunway;    ///< Whether the predicted landing is inside the zone (see SetCaptureGuide)
    Vector3 mPredictedLanding = Vector3(0, 0, 0);
    Vector3 mZoneCentre = Vector3(0, 0, 0);
    float mZoneHalfX = 0.0f;
    float mZoneHalfY = 0.0f;
    float mZoneMarkerStrength = 0.0f; ///< See SetZoneMarker
    float mZoneDistance = 0.0f;

    float mHitFlash = 0.0f;     ///< See SetHitFlash
    float mCombatLine = 0.0f;   ///< See SetCombatLine
    bool mShowZone = false;      ///< See SetShowZone
    bool mWindVisible = false;  ///< See SetWind
    float mWindAngle = 0.0f;
    float mWindSpeed = 0.0f;
};

#endif
