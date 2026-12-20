#include "TreeField.h"
#include "Environment.h"
#include "PicaSim.h"
#include "RenderManager.h"
#include "ShaderManager.h"
#include "Shaders.h"
#include "Terrain.h"
#include "Viewport.h"
#include "EntityManager.h"

#include <algorithm>
#include <cmath>

//======================================================================================================================
/// The pictures in the atlas (tools/generate_rocrow_trees.py), and what each tree of them is like
struct TreeKind
{
    float minHeight, maxHeight;   ///< m
    float contentFraction;        ///< How much of its square picture the tree's height takes up
    float trunkRadius;            ///< Collision, as fractions of the tree's height: the trunk's radius...
    float trunkHeight;            ///< ... and height...
    float crownRadius;            ///< ... and the crown, a sphere with this radius...
    float crownCentre;            ///< ... centred this high
    float shadowRadius;           ///< The shadow's width across, from the crown's
    bool collides;
};

static const TreeKind kKinds[7] =
{
    {9.0f, 15.0f, 0.94f, 0.028f, 0.60f, 0.29f, 0.62f, 0.36f, true},    // 0-2: broadleaf
    {9.0f, 15.0f, 0.94f, 0.028f, 0.60f, 0.29f, 0.62f, 0.36f, true},
    {9.0f, 15.0f, 0.94f, 0.028f, 0.60f, 0.29f, 0.62f, 0.36f, true},
    {13.0f, 19.0f, 0.94f, 0.020f, 0.45f, 0.12f, 0.54f, 0.17f, true},   // 3: poplar
    {10.0f, 17.0f, 0.94f, 0.025f, 0.35f, 0.18f, 0.50f, 0.22f, true},   // 4-5: pines
    {10.0f, 17.0f, 0.94f, 0.025f, 0.35f, 0.18f, 0.50f, 0.22f, true},
    {1.3f, 2.3f, 0.37f, 0.0f, 0.0f, 0.0f, 0.0f, 0.90f, false},         // 6: bush
};
static const float kPictureBottom = 0.015f; ///< The ground is this far (fraction of the picture) above its bottom edge

//======================================================================================================================
static float SmoothStep(float e0, float e1, float x)
{
    const float t = ClampToRange((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

//======================================================================================================================
TreeField::TreeField()
    : mCentre(0, 0, 0), mWind(0, 0, 0), mTexture(nullptr), mShadowTexture(nullptr), mSeed(4321), mTime(0.0f),
      mInitialised(false)
{
}

//======================================================================================================================
TreeField::~TreeField()
{
    Terminate();
}

//======================================================================================================================
float TreeField::Random(float a, float b)
{
    mSeed = mSeed * 1664525u + 1013904223u;
    return a + (b - a) * ((mSeed >> 8) & 0xFFFFFF) / 16777216.0f;
}

//======================================================================================================================
static Texture* LoadTexture(const char* file)
{
    Texture* texture = new Texture;
    texture->LoadFromFile(file);
    texture->SetFormatHW(CIwImage::RGBA_8888);
    texture->SetMipMapping(true);
    texture->Upload();
    if (!(texture->GetFlags() & Texture::UPLOADED_F))
    {
        TRACE_FILE_IF(ONCE_1) TRACE("TreeField: failed to load %s", file);
        delete texture;
        return nullptr;
    }
    return texture;
}

//======================================================================================================================
/// Puts a tree down at x, y if there is room: not within the clear radius of the pilot, and not closer than spacing to
/// another tree
bool TreeField::Place(int kind, float x, float y, const Terrain& terrain, float spacing)
{
    const float dx = x - mCentre.x;
    const float dy = y - mCentre.y;
    if (dx * dx + dy * dy < mParams.mClearRadius * mParams.mClearRadius)
        return false;
    for (const Tree& other : mTrees)
    {
        const float ox = other.mPos.x - x;
        const float oy = other.mPos.y - y;
        if (ox * ox + oy * oy < spacing * spacing)
            return false;
    }

    const TreeKind& info = kKinds[kind];
    Tree tree;
    tree.mKind = kind;
    tree.mHeight = Random(info.minHeight, info.maxHeight);
    tree.mSize = tree.mHeight / info.contentFraction;
    tree.mPos = Vector3(x, y, terrain.GetTerrainHeight(x, y, true));
    tree.mBrightness = Random(0.78f, 0.97f);
    tree.mPhase = Random(0.0f, 2.0f * PI);
    tree.mFlip = Random(0.0f, 1.0f) < 0.5f;
    tree.mBody = nullptr;
    tree.mCrown = nullptr;
    tree.mTrunk = nullptr;
    tree.mShape = nullptr;
    AddBody(tree, kind);
    mTrees.push_back(tree);
    return true;
}

//======================================================================================================================
/// Its collision: a trunk, and the crown on it, fixed in place
void TreeField::AddBody(Tree& tree, int kind)
{
    const TreeKind& info = kKinds[kind];
    if (!info.collides)
        return;

    const float height = tree.mHeight;
    tree.mShape = new btCompoundShape();
    tree.mTrunk = new btCylinderShapeZ(btVector3(info.trunkRadius * height, info.trunkRadius * height,
        0.5f * info.trunkHeight * height));
    tree.mCrown = new btSphereShape(info.crownRadius * height);
    btTransform trunkTM = btTransform::getIdentity();
    trunkTM.setOrigin(btVector3(0, 0, 0.5f * info.trunkHeight * height));
    btTransform crownTM = btTransform::getIdentity();
    crownTM.setOrigin(btVector3(0, 0, info.crownCentre * height));
    tree.mShape->addChildShape(trunkTM, tree.mTrunk);
    tree.mShape->addChildShape(crownTM, tree.mCrown);

    btRigidBody::btRigidBodyConstructionInfo rbInfo(0.0f, 0, tree.mShape, btVector3(0, 0, 0));
    btTransform tm = btTransform::getIdentity();
    tm.setOrigin(Vector3ToBulletVector3(tree.mPos));
    rbInfo.m_startWorldTransform = tm;
    tree.mBody = new btRigidBody(rbInfo);
    EntityManager::GetInstance().GetDynamicsWorld().addRigidBody(tree.mBody);
}

//======================================================================================================================
bool TreeField::Init(const Params& params, const Vector3& centre, const Terrain& terrain, const Vector3& windVelocity)
{
    TRACE_METHOD_ONLY(ONCE_1);
    Terminate();
    mParams = params;
    mCentre = centre;
    mWind = Vector3(windVelocity.x, windVelocity.y, 0.0f);

    mTexture = LoadTexture("SystemData/Textures/Trees.png");
    mShadowTexture = LoadTexture("SystemData/Textures/TreeShadow.png");
    if (!mTexture || !mShadowTexture)
    {
        delete mTexture;
        delete mShadowTexture;
        mTexture = nullptr;
        mShadowTexture = nullptr;
        return false;
    }

    // The forest first - its trees, packed close, in a ragged oval wider across the view than it is deep - then the lone
    // trees scattered about wherever there is room
    const float forestAngle = DegreesToRadians(mParams.mForestAngle);
    const Vector3 radial(cosf(forestAngle), sinf(forestAngle), 0.0f);
    const Vector3 tangent(-radial.y, radial.x, 0.0f);
    const Vector3 forestCentre = mCentre + radial * mParams.mForestDistance;
    mTrees.reserve(mParams.mNumTrees + mParams.mForestTrees);
    int placed = 0;
    for (int attempt = 0 ; attempt != mParams.mForestTrees * 12 && placed != mParams.mForestTrees ; ++attempt)
    {
        const float a = Random(0.0f, 2.0f * PI);
        const float r = sqrtf(Random(0.0f, 1.0f));
        // thinner towards the edge, and a ragged edge
        if (r > 0.75f && Random(0.0f, 1.0f) < (r - 0.75f) * 3.0f)
            continue;
        const float u = cosf(a) * r * mParams.mForestRadius * 0.8f;
        const float v = sinf(a) * r * mParams.mForestRadius * 1.6f;
        const Vector3 pos = forestCentre + radial * u + tangent * v;
        const float pick = Random(0.0f, 1.0f);
        const int kind = pick < 0.12f ? 0 : pick < 0.25f ? 1 : pick < 0.33f ? 2 : pick < 0.40f ? 3 :
            pick < 0.72f ? 4 : pick < 0.88f ? 5 : 6;
        if (Place(kind, pos.x, pos.y, terrain, kind == 6 ? 2.5f : 4.5f))
            ++placed;
    }
    const int forestPlaced = placed;

    placed = 0;
    for (int attempt = 0 ; attempt != mParams.mNumTrees * 12 && placed != mParams.mNumTrees ; ++attempt)
    {
        const float a = Random(0.0f, 2.0f * PI);
        const float r = mParams.mClearRadius + 15.0f + (mParams.mRange - mParams.mClearRadius) * sqrtf(Random(0.0f, 1.0f));
        const float pick = Random(0.0f, 1.0f);
        const int kind = pick < 0.20f ? 0 : pick < 0.40f ? 1 : pick < 0.55f ? 2 : pick < 0.70f ? 3 :
            pick < 0.82f ? 4 : pick < 0.90f ? 5 : 6;
        if (Place(kind, mCentre.x + cosf(a) * r, mCentre.y + sinf(a) * r, terrain, 14.0f))
            ++placed;
    }

    RenderManager::GetInstance().RegisterRenderObject(this, RENDER_LEVEL_TREES);
    EntityManager::GetInstance().RegisterEntity(this, ENTITY_LEVEL_POST_PHYSICS);
    mInitialised = true;
    TRACE_FILE_IF(ONCE_1) TRACE("TreeField: %d trees in the forest, %d on their own", forestPlaced, placed);
    return true;
}

//======================================================================================================================
void TreeField::Terminate()
{
    if (mInitialised)
    {
        RenderManager::GetInstance().UnregisterRenderObject(this, RENDER_LEVEL_TREES);
        EntityManager::GetInstance().UnregisterEntity(this, ENTITY_LEVEL_POST_PHYSICS);
    }
    for (Tree& tree : mTrees)
    {
        if (tree.mBody)
        {
            EntityManager::GetInstance().GetDynamicsWorld().removeCollisionObject(tree.mBody);
            delete tree.mBody;
        }
        delete tree.mShape;
        delete tree.mTrunk;
        delete tree.mCrown;
    }
    mTrees.clear();
    delete mTexture;
    delete mShadowTexture;
    mTexture = nullptr;
    mShadowTexture = nullptr;
    mInitialised = false;
}

//======================================================================================================================
void TreeField::EntityUpdate(float deltaTime, int entityLevel)
{
    mTime += deltaTime;
}

//======================================================================================================================
void TreeField::RenderUpdate(Viewport* viewport, int renderLevel)
{
    if (!mInitialised || !mTexture || !mShadowTexture)
        return;

    const Transform cameraTM = viewport->GetCamera()->GetTransform();
    const Vector3 cameraPos = cameraTM.GetTrans();
    const Vector3 lookDir = cameraTM.RowX();

    // The sun's direction along the ground, for the shadows, and how long they are
    Vector3 lightDir = RenderManager::GetInstance().GetLightingDirection();
    Vector3 shadowDir(lightDir.x, lightDir.y, 0.0f);
    const float shadowHorizontal = shadowDir.GetLength();
    SafeNormalise(shadowDir, Vector3(1, 0, 0));
    const float shadowPerHeight = ClampToRange(shadowHorizontal / Maximum(fabsf(lightDir.z), 0.05f), 0.15f, 1.2f);

    // Wind: which way they lean, and how far
    Vector3 windDir = mWind;
    const float windSpeed = windDir.GetLength();
    SafeNormalise(windDir, Vector3(1, 0, 0));
    const float swayScale = 0.006f + 0.012f * ClampToRange(windSpeed / 4.0f, 0.0f, 1.0f);

    struct Item
    {
        int mIndex;
        float mDistance;
    };
    static std::vector<Item> items;
    items.clear();
    for (size_t i = 0 ; i != mTrees.size() ; ++i)
    {
        const Tree& tree = mTrees[i];
        const Vector3 toTree = tree.mPos - cameraPos;
        // Behind the camera, or so close that its picture would be a flat sheet across the view
        if (toTree.Dot(lookDir) < -tree.mSize)
            continue;
        const float distance = (toTree + Vector3(0, 0, tree.mHeight * 0.5f)).GetLength();
        if (distance < tree.mSize * 0.25f)
            continue;
        items.push_back({(int) i, distance});
    }
    if (items.empty())
        return;
    // Back to front
    std::sort(items.begin(), items.end(), [](const Item& a, const Item& b) {return a.mDistance > b.mDistance;});

    static std::vector<GLfloat> positions, uvs, colours;
    const SpriteShader* shader = (const SpriteShader*) ShaderManager::GetInstance().GetShader(SHADER_SPRITE);
    shader->Use();
    DisableDepthMask disableDepthMask;
    EnableBlend enableBlend;
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(shader->u_texture, 0);
    esSetModelViewProjectionMatrix(shader->u_mvpMatrix);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    auto draw = [&](unsigned int texture)
    {
        if (positions.empty())
            return;
        glBindTexture(GL_TEXTURE_2D, texture);
        glVertexAttribPointer(shader->a_position, 3, GL_FLOAT, GL_FALSE, 0, positions.data());
        glEnableVertexAttribArray(shader->a_position);
        glVertexAttribPointer(shader->a_texCoord, 2, GL_FLOAT, GL_FALSE, 0, uvs.data());
        glEnableVertexAttribArray(shader->a_texCoord);
        glVertexAttribPointer(shader->a_colour, 4, GL_FLOAT, GL_FALSE, 0, colours.data());
        glEnableVertexAttribArray(shader->a_colour);
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei) (positions.size() / 3));
        glDisableVertexAttribArray(shader->a_position);
        glDisableVertexAttribArray(shader->a_texCoord);
        glDisableVertexAttribArray(shader->a_colour);
        positions.clear();
        uvs.clear();
        colours.clear();
    };
    auto vertex = [&](const Vector3& p, float u, float v, float r, float g, float b, float a)
    {
        positions.push_back(p.x);
        positions.push_back(p.y);
        positions.push_back(p.z);
        uvs.push_back(u);
        uvs.push_back(v);
        colours.push_back(r);
        colours.push_back(g);
        colours.push_back(b);
        colours.push_back(a);
    };

    // The shadows, flat on the ground: stretched out along the sun's direction, soft, fading with distance
    positions.clear();
    uvs.clear();
    colours.clear();
    for (const Item& item : items)
    {
        const Tree& tree = mTrees[item.mIndex];
        const TreeKind& info = kKinds[tree.mKind];
        const float alpha = 0.5f * (1.0f - SmoothStep(500.0f, 1400.0f, item.mDistance));
        if (alpha < 0.01f)
            continue;
        const float length = tree.mHeight * shadowPerHeight;
        const float across = Maximum(info.shadowRadius * tree.mHeight, 0.4f);
        const float along = across + length * 0.5f;
        const Vector3 centre = tree.mPos + shadowDir * (length * 0.5f) + Vector3(0, 0, 0.06f);
        const Vector3 axisA = shadowDir * along;
        const Vector3 axisB = Vector3(-shadowDir.y, shadowDir.x, 0.0f) * across;
        const Vector3 pp = centre - axisA + axisB, pn = centre - axisA - axisB;
        const Vector3 np = centre + axisA + axisB, nn = centre + axisA - axisB;
        vertex(pn, 0, 0, 1, 1, 1, alpha);
        vertex(np, 1, 1, 1, 1, 1, alpha);
        vertex(nn, 1, 0, 1, 1, 1, alpha);
        vertex(pn, 0, 0, 1, 1, 1, alpha);
        vertex(pp, 0, 1, 1, 1, 1, alpha);
        vertex(np, 1, 1, 1, 1, 1, alpha);
    }
    draw(mShadowTexture->mHWID);

    // The trees, turned to face the camera, far ones first
    const float uvInset = 0.0015f;
    for (const Item& item : items)
    {
        const Tree& tree = mTrees[item.mIndex];
        const Vector3 toCamera(cameraPos.x - tree.mPos.x, cameraPos.y - tree.mPos.y, 0.0f);
        Vector3 facing = toCamera;
        SafeNormalise(facing, Vector3(-1, 0, 0));
        const Vector3 right(-facing.y, facing.x, 0.0f);
        const float half = tree.mSize * 0.5f;
        const float sway = tree.mSize * swayScale * (sinf(mTime * 1.3f + tree.mPhase) + 0.4f * sinf(mTime * 3.1f + tree.mPhase * 2.3f));
        const Vector3 bottom = tree.mPos - Vector3(0, 0, tree.mSize * kPictureBottom);
        const Vector3 topOffset = Vector3(0, 0, tree.mSize) + windDir * sway;
        const Vector3 bl = bottom - right * half, br = bottom + right * half;
        const Vector3 tl = bl + topOffset, tr = br + topOffset;

        // In the distance they fade into the haze, and very close up thin out rather than fill the view
        const float haze = SmoothStep(250.0f, 2200.0f, item.mDistance) * 0.55f;
        const float tone = tree.mBrightness;
        const float cr = tone + (mParams.mHazeColour.x - tone) * haze;
        const float cg = tone + (mParams.mHazeColour.y - tone) * haze;
        const float cb = tone + (mParams.mHazeColour.z - tone) * haze;
        const float alpha = SmoothStep(tree.mSize * 0.25f, tree.mSize * 0.8f, item.mDistance);

        const float u0 = (tree.mKind % 4) * 0.25f + uvInset;
        const float u1 = u0 + 0.25f - 2.0f * uvInset;
        const float v0 = (tree.mKind / 4) * 0.5f + uvInset;
        const float v1 = v0 + 0.5f - 2.0f * uvInset;
        const float uLeft = tree.mFlip ? u1 : u0;
        const float uRight = tree.mFlip ? u0 : u1;

        vertex(br, uRight, v1, cr, cg, cb, alpha);
        vertex(bl, uLeft, v1, cr, cg, cb, alpha);
        vertex(tl, uLeft, v0, cr, cg, cb, alpha);
        vertex(br, uRight, v1, cr, cg, cb, alpha);
        vertex(tl, uLeft, v0, cr, cg, cb, alpha);
        vertex(tr, uRight, v0, cr, cg, cb, alpha);
    }
    draw(mTexture->mHWID);
}
