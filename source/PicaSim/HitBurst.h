#ifndef HITBURST_H
#define HITBURST_H

#include "Framework.h"

#include <vector>

//======================================================================================================================
/// FalconryRC: the burst that flies off the crow when the falcon strikes it - black feathers that tumble out, then
/// flutter and sway down, and a puff of down and dust that spreads and fades (sprites from
/// tools/generate_rocrow_feathers.py), carried along a little with the aeroplane and drifting with the wind.
class HitBurst : public RenderObject, public Entity
{
public:
    HitBurst();
    ~HitBurst();

    bool Init();
    void Terminate();

    /// A burst at pos; preyVelocity is how the struck aeroplane was moving (the bits are flung along with it)
    void Burst(const Vector3& pos, const Vector3& preyVelocity);
    /// Clears away any bits still about (e.g. when the mission restarts)
    void Clear() {mBits.clear();}

    void EntityUpdate(float deltaTime, int entityLevel) OVERRIDE;
    void RenderUpdate(class Viewport* viewport, int renderLevel) OVERRIDE;

private:
    struct Bit
    {
        Vector3 mPos;
        Vector3 mVel;
        float mAge;
        float mLife;
        float mSize;        ///< m: half the sprite's height
        float mSizeGrowth;  ///< m/s (the puffs spread out)
        float mRotation;    ///< radians, in the plane of the screen
        float mSpin;
        float mSwayPhase;
        float mShade;       ///< 0..1 brightness
        bool mFeather;      ///< a feather, or a puff of down
    };

    float Random(float a, float b);

    Texture* mTexture;
    std::vector<Bit> mBits;
    unsigned int mSeed;
    bool mInitialised;
};

#endif
