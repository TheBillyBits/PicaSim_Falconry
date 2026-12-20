#include "Muneco.h"
#include "HingeRotation.h"
#include "GameSettings.h"
#include "PicaSim.h"
#include "Environment.h"
#include "tinyxml.h"

namespace
{
    //======================================================================================================================
    /// The doll's description is in its own physics-style frame (X forward, Y left, Z up), but its model's parts move
    /// in the AC3D model's frame (x right, y up, z back) - the same conversion as the generators in tools/ make, so
    /// it is drawn exactly like an aeroplane's model (see AeroplaneGraphics::RenderUpdate3DS)
    Vector3 ToModelFrame(const Vector3& p)
    {
        return Vector3(-p.y, p.z, -p.x);
    }

    //======================================================================================================================
    Vector3 ReadVector(TiXmlElement* element, const char* xName, const char* yName, const char* zName)
    {
        Vector3 v(0, 0, 0);
        element->QueryFloatAttribute(xName, &v.x);
        element->QueryFloatAttribute(yName, &v.y);
        element->QueryFloatAttribute(zName, &v.z);
        return v;
    }
}

//======================================================================================================================
Muneco::Muneco() : mInitialised(false), mHidden(false)
{
    mTM.SetIdentity();
}

//======================================================================================================================
bool Muneco::Init(const char* descriptionFile)
{
    TRACE_METHOD_ONLY(ONCE_2);
    Terminate();

    TiXmlDocument doc(descriptionFile);
    if (!doc.LoadFile())
    {
        TRACE("Muneco::Init - failed to load %s", descriptionFile);
        return false;
    }
    TiXmlElement* root = doc.FirstChildElement("Muneco");
    if (!root || !root->Attribute("model"))
    {
        TRACE("Muneco::Init - %s has no Muneco model", descriptionFile);
        return false;
    }
    const std::string modelFile = root->Attribute("model");

    NamedComponents namedComponents;
    for (TiXmlElement* element = root->FirstChildElement("Part") ; element ; element = element->NextSiblingElement("Part"))
    {
        Part part;
        part.mName = element->Attribute("name") ? element->Attribute("name") : "";
        part.mHingePoint1 = ReadVector(element, "hingePoint1X", "hingePoint1Y", "hingePoint1Z");
        part.mHingePoint2 = ReadVector(element, "hingePoint2X", "hingePoint2Y", "hingePoint2Z");
        part.mTM.SetIdentity();
        part.mModelTM.SetIdentity();
        if (part.mName.empty() || (part.mHingePoint2 - part.mHingePoint1).GetLength() < 0.0001f)
        {
            TRACE("Muneco::Init - bad Part in %s", descriptionFile);
            continue;
        }
        if (const char* parent = element->Attribute("parent"))
        {
            for (size_t i = 0 ; i != mParts.size() ; ++i)
            {
                if (mParts[i].mName == parent)
                    part.mParent = (int) i;
            }
            if (part.mParent < 0)
                TRACE("Muneco::Init - %s's parent %s isn't before it in %s", part.mName.c_str(), parent, descriptionFile);
        }
        mParts.push_back(part);
        namedComponents.push_back(part.mName);
    }
    for (TiXmlElement* element = root->FirstChildElement("Point") ; element ; element = element->NextSiblingElement("Point"))
    {
        Point point;
        point.mName = element->Attribute("name") ? element->Attribute("name") : "";
        point.mPart = element->Attribute("part") ? element->Attribute("part") : "";
        point.mPosition = ReadVector(element, "x", "y", "z");
        mPoints.push_back(point);
    }

    ACModel model;
    if (!ACLoadModel(model, modelFile.c_str()))
    {
        TRACE("Muneco::Init - failed to load %s", modelFile.c_str());
        mParts.clear();
        mPoints.clear();
        return false;
    }
    const GameSettings& gs = PicaSim::GetInstance().GetSettings();
    // Not culling back faces: the generator makes every face two-sided, as for the ROCROW aeroplanes
    mRenderModel.Init(model, modelFile, Vector3(0, 0, 0), 0.0f, Vector3(1, 1, 1), false, gs.mOptions.m16BitTextures,
        &namedComponents);

    RenderManager::GetInstance().RegisterRenderObject(this, RENDER_LEVEL_OBJECTS);
    RenderManager::GetInstance().RegisterShadowCasterObject(this);
    mInitialised = true;
    return true;
}

//======================================================================================================================
void Muneco::Terminate()
{
    TRACE_METHOD_ONLY(ONCE_2);
    if (mInitialised)
    {
        RenderManager::GetInstance().UnregisterRenderObject(this, RENDER_LEVEL_OBJECTS);
        RenderManager::GetInstance().UnregisterShadowCasterObject(this);
        mRenderModel.Terminate();
        mInitialised = false;
    }
    mParts.clear();
    mPoints.clear();
}

//======================================================================================================================
void Muneco::SetPlacement(const Vector3& pos, const Vector3& fwd)
{
    Vector3 horFwd(fwd.x, fwd.y, 0.0f);
    SafeNormalise(horFwd, Vector3(1, 0, 0));
    const Vector3 up(0, 0, 1);
    SetRowX(mTM, horFwd);
    SetRowY(mTM, up.Cross(horFwd));
    SetRowZ(mTM, up);
    Vector3 p = pos;
    p.z = Environment::GetInstance().GetTerrain().GetTerrainHeight(p.x, p.y, true);
    mTM.SetTrans(p);
}

//======================================================================================================================
const Muneco::Part* Muneco::FindPart(const std::string& name) const
{
    for (const Part& part : mParts)
    {
        if (part.mName == name)
            return &part;
    }
    return nullptr;
}

//======================================================================================================================
void Muneco::SetPartAngle(const std::string& partName, float angle)
{
    for (Part& part : mParts)
    {
        if (part.mName != partName)
            continue;
        if (part.mAngle != angle)
        {
            part.mAngle = angle;
            UpdatePartTMs();
        }
        return;
    }
}

//======================================================================================================================
void Muneco::UpdatePartTMs()
{
    // Parents come first, so theirs are always up to date by the time their children's are worked out
    for (Part& part : mParts)
    {
        part.mTM = HingeRotation(part.mHingePoint1, part.mHingePoint2, part.mAngle);
        // The conversion to the model's frame is a pure rotation, so the same angle about the converted hinge
        part.mModelTM = HingeRotation(ToModelFrame(part.mHingePoint1), ToModelFrame(part.mHingePoint2), part.mAngle);
        if (part.mParent >= 0)
        {
            // Its own turn first, then carried along by its parent (see AeroplaneGraphics' control surfaces)
            part.mTM = part.mTM * mParts[part.mParent].mTM;
            part.mModelTM = part.mModelTM * mParts[part.mParent].mModelTM;
        }
        if (mInitialised)
            mRenderModel.SetComponentTM(part.mName, part.mModelTM);
    }
}

//======================================================================================================================
Vector3 Muneco::GetPointPosition(const std::string& pointName) const
{
    for (const Point& point : mPoints)
    {
        if (point.mName != pointName)
            continue;
        const Part* part = point.mPart.empty() ? nullptr : FindPart(point.mPart);
        const Vector3 local = part ? part->mTM.TransformVec(point.mPosition) : point.mPosition;
        return mTM.TransformVec(local);
    }
    TRACE("Muneco::GetPointPosition - no point called %s", pointName.c_str());
    return mTM.GetTrans();
}

//======================================================================================================================
void Muneco::RenderUpdate(Viewport* viewport, int renderLevel)
{
    TRACE_METHOD_ONLY(ONCE_2);
    if (mHidden || !mRenderModel.IsCreated())
        return;

    const Options& options = PicaSim::GetInstance().GetSettings().mOptions;
    glDisable(GL_BLEND);

    esPushMatrix();
    GLMat44 glTM;
    ConvertTransformToGLMat44(mTM, glTM);
    esMultMatrixf(&glTM[0][0]);

    // From the model's AC3D axes to the doll's frame, as for an aeroplane
    ROTATE_90_X;
    ROTATE_270_Y;
    if (renderLevel == RENDER_LEVEL_TERRAIN_SHADOW)
    {
        // Its shadow: drawn in a flat grey as dark as the terrain asks for (see Terrain::RenderShadow)
        const float c = ClampToRange(1.0f - mShadowAmount, 0.0f, 1.0f);
        Vector4 colour(c, c, c, 1.0f);
        mRenderModel.Render(&colour, true, false);
    }
    else
    {
        mRenderModel.Render(0, false, options.mSeparateSpecular);
    }

    esPopMatrix();
}
