#ifndef AEROPLANE_GRAPHICS_H
#define AEROPLANE_GRAPHICS_H

#include "RenderModel.h"

#include "Framework.h"
#include "Entity.h"
#include "GameSettings.h"

#include <vector>

class AeroplaneGraphics : public RenderObject, Entity
{
public:
    void Init(class TiXmlDocument& aeroplaneDoc, class Aeroplane* aeroplane);
    void Terminate();

    void RenderUpdate(Viewport* viewport, int renderLevel) OVERRIDE;
    void EntityUpdate(float deltaTime, int entityLevel) OVERRIDE;

    const Transform& GetTM() const OVERRIDE;

    float GetRenderBoundingRadius() const OVERRIDE;
    /// Radius of the 3D model alone (no propeller disks): what the eye sees as the size of the aeroplane
    float GetModelBoundingRadius() const {return mRenderModel.GetBoundingRadius();}

    /// While hidden it isn't drawn at all (nor its shadow) - e.g. the player's aeroplane during the ROCROW intro
    /// Flapping wings: if >= 0, whether to beat them (1) or glide (0) - for a bird whose controller knows when it would
    /// flap. Otherwise (the default, -1) they beat in bursts, more often the harder the throttle is pushed.
    void SetFlapCommand(float command) {mFlapCommand = command;}
    void SetHidden(bool hidden) {mHidden = hidden;}
    bool GetHidden() const {return mHidden;}

private:
    struct Box
    {
        void SetWingColours();
        void SetGrey();
        void SetBlack();
        void SetRed();
        Transform mTM;
        Vector3 mExtents;
        Vector3 mColourTop;
        Vector3 mColourSides;
        Vector3 mColourFront;
        Vector3 mColourBottom;
        std::string mName;
    };

    struct PropDisk
    {
        PropDisk() : mTM(Transform::g_Identity), mRadius(0.0f), mColour(0,0,0,0) {}
        Transform mTM;
        float mRadius;
        Vector4 mColour;
        std::string mName;
    };

    struct ControlSurface
    {
        ControlSurface() : mHingePoint1(0,1,2), mHingePoint2(2,1,0), mAngleMultiplier(1.0f), mFlapFrequency(0.0f), mFlapAmplitude(0.0f), mFlapPhase(0.0f),
            mFlapGlideAngle(0.0f), mFlapSweepAmplitude(0.0f), mChannel(-1), mChannelAngle(0.0f) {}
        std::string mName;
        std::string mSource;
        Vector3 mHingePoint1;
        Vector3 mHingePoint2;
        float mAngleMultiplier;
        /// If mFlapFrequency > 0 the surface just flaps about its hinge (a bird's wing) instead of following its
        /// source: mFlapAmplitude is in degrees. The waveform is asymmetric (fast/strong downstroke, slower recovery
        /// upstroke) rather than a plain sine, so a wingtip segment can be given a small lag (a negative mFlapPhase,
        /// in seconds) behind its wing root segment to read as a flexing wrist rather than a rigid flap. +ve flap
        /// angles (times mAngleMultiplier) are the top of the stroke. Like a real bird, it flaps in bursts between
        /// glides, the less often the lower the throttle (see UpdateFlapIntensity), resting at mFlapGlideAngle while
        /// gliding.
        float mFlapFrequency;   ///< Hz
        float mFlapAmplitude;   ///< degrees
        float mFlapPhase;       ///< seconds, added to mAeroplane->GetFlightTime() (so negative is a lag)
        float mFlapGlideAngle;  ///< degrees, in the same sense as the flap angle (+ve is the top of the stroke)
        /// degrees: during each upstroke a flapping surface also folds this far about the vertical (AC +y) through
        /// mHingePoint2, as a bird's hand folds back to recover. Signed, right-handed about +y: +ve folds a left
        /// wing (AC -x) back, -ve a right wing.
        float mFlapSweepAmplitude;
        /// If set, the name of another surface (listed before this one) that this one is attached to: its own
        /// movement is applied on top of that surface's, so e.g. a hand stays joined to the arm it hangs from
        std::string mParent;
        /// If >= 0, the surface follows this controller channel instead of a source: no rotation at -1, rotating
        /// about its hinge by mChannelAngle degrees at +1 (e.g. a falcon's legs reaching forward to strike)
        int mChannel;
        float mChannelAngle;
    };

    /// See ControlSurface::mFlapFrequency: 0 while gliding, 1 while flapping, easing between the two
    void UpdateFlapIntensity();
    float mFlapIntensity = 1.0f;
    float mFlapCommand = -1.0f;   ///< See SetFlapCommand
    float mLastFlapUpdateTime = 0.0f;
    bool mHidden = false; ///< See SetHidden

    void RenderUpdateComponents(Viewport* viewport, int renderLevel);
    void RenderUpdatePropDisks(Viewport* viewport, int renderLevel);
    void RenderUpdate3DS(Viewport* viewport, int renderLevel);
    void RenderDebug(Viewport* viewport, int renderLevel);
    Aeroplane* mAeroplane;

    /// Used to set the graphical control surfaces
    typedef std::vector<ControlSurface> ControlSurfaces;
    ControlSurfaces mControlSurfaces;

    /// Use to render the components
    typedef std::vector<Box> Boxes;
    Boxes mBoxes;

    typedef std::vector<PropDisk> PropDisks;
    PropDisks mPropDisks;

    RenderModel mRenderModel;

    static const int mNumPropDiskPoints = 16;
    static GLfloat mPropDiskPoints[mNumPropDiskPoints * 2];

    float mLastGraphPointTime;

    int mSmokeEmitterIDs[AeroplaneSettings::MAX_NUM_SMOKES_PER_PLANE];
    float mSmokeHueOffset[AeroplaneSettings::MAX_NUM_SMOKES_PER_PLANE];
};

#endif
