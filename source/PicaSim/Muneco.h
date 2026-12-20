#ifndef MUNECO_H
#define MUNECO_H

#include "RenderModel.h"
#include "Framework.h"

#include <string>
#include <vector>

//======================================================================================================================
/// A simple figure standing in the scenery - a doll ("muneco") made of a few geometric shapes, such as the falconer
/// and the RC pilot of the ROCROW intro. It has no skeleton and no physics: its AC3D model has a few named parts, each
/// swung rigidly about its own hinge, just like an aeroplane's control surfaces (see RenderModel::SetComponentTM and
/// HingeRotation).
///
/// It is described by a small XML file, written by tools/generate_munecos.py alongside the model, in the doll's own
/// frame: metres, X forward, Y left, Z up, with the origin on the ground between its feet.
///   <Muneco model="SystemData/Objects/Munecos/X.ac">
///     <Part name="ArmLeft" hingePoint1X=".." hingePoint1Y=".." hingePoint1Z=".." hingePoint2X=".." ... />
///     <Point name="Fist" part="ArmLeft" x=".." y=".." z=".." />
///   </Muneco>
/// A Part's hinge runs from hingePoint1 to hingePoint2, and its angle turns it right-handed about that direction. A
/// Part can hang from another (parent="..."), which must come before it in the file: it is carried along by its
/// parent's movement as well as turning on its own hinge (given with everything at rest) - a forearm on its elbow,
/// carried by the upper arm on its shoulder, carried by the upper body turning at the waist. A Point moves with its
/// part (or stays put with the body, if it has no part), so whatever the doll holds can follow its hand.
class Muneco : public RenderObject
{
public:
    Muneco();

    /// Loads the description and its model, and starts drawing it. Returns false (and draws nothing) on failure.
    bool Init(const char* descriptionFile);
    void Terminate();

    /// Stands it on the ground at pos (projected down onto the terrain), facing along the horizontal direction fwd
    void SetPlacement(const Vector3& pos, const Vector3& fwd);
    const Transform& GetTransform() const {return mTM;}

    /// Swings a part about its hinge: angle is in radians, right-handed about the hinge's direction (see above). The
    /// parts hanging from it move with it.
    void SetPartAngle(const std::string& partName, float angle);

    /// Where a named point is in the world right now, moving with its part
    Vector3 GetPointPosition(const std::string& pointName) const;

    /// While hidden it isn't drawn (nor its shadow)
    void SetHidden(bool hidden) {mHidden = hidden;}

    void RenderUpdate(Viewport* viewport, int renderLevel) OVERRIDE;
    const Transform& GetTM() const OVERRIDE {return mTM;}
    float GetRenderBoundingRadius() const OVERRIDE {return mRenderModel.GetBoundingRadius();}
    /// It casts a shadow on the ground, like the aeroplanes (see Terrain::RenderShadow)
    bool GetShadowVisible() const OVERRIDE {return mInitialised && !mHidden;}

private:
    struct Part
    {
        std::string mName;
        int mParent = -1;   ///< Index of the part it hangs from, or -1
        Vector3 mHingePoint1;
        Vector3 mHingePoint2;
        float mAngle = 0.0f;
        Transform mTM;      ///< The part's current movement (its own and its parents'), in the doll's own frame...
        Transform mModelTM; ///< ... and in the model's frame
    };
    struct Point
    {
        std::string mName;
        std::string mPart;  ///< Empty if it is fixed to the body
        Vector3 mPosition;  ///< In the doll's own frame, with its part at rest
    };

    const Part* FindPart(const std::string& name) const;
    /// Works out every part's movement from the angles, parents first, and passes them to the model
    void UpdatePartTMs();

    RenderModel mRenderModel;
    std::vector<Part> mParts;
    std::vector<Point> mPoints;
    Transform mTM;
    bool mInitialised;
    bool mHidden;
};

#endif
