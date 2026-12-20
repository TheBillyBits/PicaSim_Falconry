#include "RocrowScore.h"

#include <cmath>

static const float sChaseRange = 30.0f;            ///< m: the falcon this close counts as a chase...
static const float sChaseDelay = 2.0f;             ///< ... which only scores after this many seconds running...
static const float sChasePointsPerSecond = 1.0f;   ///< ... and then at this rate
static const float sDiveMinDescentRate = 10.0f;    ///< m/s: a dive...
static const float sDivePointsPerSecond = 2.0f;    ///< ... scores this much a second (on top of the chase) while the falcon is close...
static const float sDiveMinDuration = 1.5f;        ///< ... and when it has lasted this long...
static const float sDiveBonus = 5.0f;              ///< ... a bonus as it ends
static const float sCloseMissDistance = 6.0f;      ///< m: a miss this close...
static const float sCloseMissPoints = 3.0f;        ///< ... scores this
static const float sBlowSurvivedPoints = 5.0f;
static const float sGainShowTime = 1.5f;           ///< s: how long a gain stays up on the screen

//======================================================================================================================
void RocrowScore::Reset()
{
    *this = RocrowScore();
}

//======================================================================================================================
void RocrowScore::Update(float deltaTime, float falconDistance, float descentRate)
{
    mRecentGainAge += deltaTime;

    const bool close = falconDistance >= 0.0f && falconDistance < sChaseRange;
    mChaseTime = close ? mChaseTime + deltaTime : 0.0f;
    if (mChaseTime > sChaseDelay)
        Add(deltaTime * sChasePointsPerSecond);

    if (close && descentRate > sDiveMinDescentRate)
    {
        mDiveTime += deltaTime;
        Add(deltaTime * sDivePointsPerSecond);
    }
    else
    {
        if (mDiveTime >= sDiveMinDuration)
            Add(sDiveBonus);
        mDiveTime = 0.0f;
    }
}

//======================================================================================================================
void RocrowScore::AddMiss(float missDistance)
{
    if (missDistance < sCloseMissDistance)
        Add(sCloseMissPoints);
}

//======================================================================================================================
void RocrowScore::AddBlowSurvived()
{
    Add(sBlowSurvivedPoints);
}

//======================================================================================================================
int RocrowScore::GetPoints() const
{
    return (int) floorf(mPoints + 0.0001f);
}

//======================================================================================================================
int RocrowScore::GetRecentGain() const
{
    return mRecentGainAge < sGainShowTime ? mRecentGain : 0;
}

//======================================================================================================================
void RocrowScore::Add(float points)
{
    const int before = GetPoints();
    mPoints += points;
    const int gain = GetPoints() - before;
    if (gain > 0)
    {
        if (mRecentGainAge >= sGainShowTime)
            mRecentGain = 0;
        mRecentGain += gain;
        mRecentGainAge = 0.0f;
    }
}
