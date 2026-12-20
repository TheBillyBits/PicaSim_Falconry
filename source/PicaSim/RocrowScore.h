#ifndef ROCROW_SCORE_H
#define ROCROW_SCORE_H

//======================================================================================================================
/// The points of a FalconryRC mission, earned for the pilot's skill at being hunted (the ranking is still ordered by
/// time; the points sit beside it). "The aeroplane" below is whatever the falcon hunts: in the lure plane mode, the
/// lure the aeroplane tows.
///  - Chase: with the falcon within sChaseRange of the aeroplane for more than sChaseDelay seconds running, a point
///    for every further second.
///  - Dive: diving fast with the falcon that close, more points a second, and a bonus when a long enough dive ends.
///  - Close miss: the falcon misses it by a hair.
///  - A blow survived: the falcon strikes it, and it recovers without being caught.
class RocrowScore
{
public:
    void Reset();

    /// Call every frame of the mission. falconDistance is how far the falcon is from the aeroplane (negative if there
    /// is none), descentRate how fast the aeroplane is going down (m/s, negative if climbing).
    void Update(float deltaTime, float falconDistance, float descentRate);
    /// The falcon has just missed it, by this much at its closest
    void AddMiss(float missDistance);
    /// The aeroplane has just recovered from a blow
    void AddBlowSurvived();

    int GetPoints() const;
    /// The points gained in the last moment (for a "+5" on the screen), or 0 once it has been up long enough
    int GetRecentGain() const;

private:
    void Add(float points);

    float mPoints = 0.0f;
    float mChaseTime = 0.0f;     ///< Seconds the falcon has been within range without a break
    float mDiveTime = 0.0f;      ///< Seconds the current dive has lasted
    int mRecentGain = 0;
    float mRecentGainAge = 1000.0f;
};

#endif
