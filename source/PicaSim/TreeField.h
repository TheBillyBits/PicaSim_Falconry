#ifndef TREEFIELD_H
#define TREEFIELD_H

#include "Framework.h"

#include <vector>

class Terrain;

//======================================================================================================================
/// Trees scattered over the scenery, and a small forest: broadleaf trees, poplars, pines and the odd bush, none within
/// mClearRadius of the pilot (the airstrip and its fence are in there). Each is a picture of a tree (see
/// tools/generate_rocrow_trees.py) standing on the ground, turned to face the camera, swaying a little in the wind, with
/// a soft shadow on the ground beside it, and fading into the haze with distance. It also collides: a trunk and a crown
/// as static physics shapes, so an aeroplane that hits one crashes as it would on a fence.
/// Where they stand comes from a fixed seed, so the field is the same every time.
class TreeField : public RenderObject, public Entity
{
public:
    struct Params
    {
        int mNumTrees = 120;             ///< Standing about on their own...
        int mForestTrees = 260;          ///< ... and in the forest
        float mForestAngle = 0.0f;       ///< Degrees from the +x axis towards +y: which way the forest lies from the pilot...
        float mForestDistance = 250.0f;  ///< ... how far off its centre is (m)...
        float mForestRadius = 100.0f;    ///< ... and how big it is
        float mClearRadius = 100.0f;     ///< No tree this close to the pilot
        float mRange = 900.0f;           ///< The lone trees are no further out than this
        Vector3 mHazeColour = Vector3(0.73f, 0.87f, 0.95f); ///< What they fade into in the distance
    };

    TreeField();
    ~TreeField();

    /// centre: where the pilot stands
    bool Init(const Params& params, const Vector3& centre, const Terrain& terrain, const Vector3& windVelocity);
    void Terminate();

    void EntityUpdate(float deltaTime, int entityLevel) OVERRIDE;
    void RenderUpdate(class Viewport* viewport, int renderLevel) OVERRIDE;

private:
    struct Tree
    {
        Vector3 mPos;          ///< Where it stands, on the ground
        int mKind;             ///< Which picture in the atlas (see kKinds in TreeField.cpp)
        float mHeight;         ///< m
        float mSize;           ///< m: the side of its square picture
        float mBrightness;
        float mPhase;          ///< Of its swaying
        bool mFlip;            ///< The picture mirrored
        btRigidBody* mBody;
        btCollisionShape* mCrown;
        btCollisionShape* mTrunk;
        btCompoundShape* mShape;
    };

    float Random(float a, float b);
    bool Place(int kind, float x, float y, const Terrain& terrain, float spacing);
    void AddBody(Tree& tree, int kind);

    Params mParams;
    Vector3 mCentre;
    Vector3 mWind;
    Texture* mTexture;
    Texture* mShadowTexture;
    std::vector<Tree> mTrees;
    unsigned int mSeed;
    float mTime;
    bool mInitialised;
};

#endif
