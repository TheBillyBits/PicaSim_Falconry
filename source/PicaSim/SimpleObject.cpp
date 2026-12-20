#include "SimpleObject.h"

#include "PicaSim.h"
#include "ShaderManager.h"
#include "Framework.h"
#include "Shaders.h"

#include "../Platform/S3ECompat.h"
#include <cmath>
#include <vector>

//======================================================================================================================
BoxObject::BoxObject(const Vector3& extents,
                     const Transform& tm,
                     const Vector3& colour,
                     const char* textureFile,
                     float mass,
                     bool enableRender,
                     bool enableShadows,
                     bool visible,
                     bool shadowVisible)
    : 
    mExtents(extents), mTM(tm), mInitialTM(tm), mColour(colour), mWireframe(false), mTextureFile(textureFile ? textureFile : ""), 
    mMass(mass), mRenderEnabled(enableRender), mShadowsEnabled(enableShadows), mVisible(visible), mShadowVisible(shadowVisible)
{
    if (textureFile)
    {
        LoadTextureFromFile(mTexture, textureFile);
        mTexture.SetClamping(true);
        mTexture.SetMipMapping(true);
        mTexture.Upload();
        TRACE_FILE_IF(ONCE_2) TRACE("Uploaded texture %s id %d", textureFile, mTexture.mHWID);

        if (mTexture.GetFlags() & Texture::UPLOADED_F)
        {
            // As with the runway texture, letting the platform layer handle filtering/clamping doesn't reliably
            // work, so force it manually and re-upload
            glBindTexture(GL_TEXTURE_2D, mTexture.mHWID);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            ApplyAnisotropicFiltering();
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            mTexture.Upload();
        }
    }

    // Create the physics representation

    mCollisionShape = new btBoxShape(Vector3ToBulletVector3(extents * 0.5f));

    btVector3 localInertia(0,0,0);
    if (mass > 0.0f)
        mCollisionShape->calculateLocalInertia(mass, localInertia);
    btRigidBody::btRigidBodyConstructionInfo rbInfo(mass,0,mCollisionShape,localInertia);
    rbInfo.m_startWorldTransform = TransformToBulletTransform(tm);
    mRigidBody = new btRigidBody(rbInfo);

    mRigidBody->setFlags(BT_ENABLE_GYROSCOPIC_FORCE_IMPLICIT_CATTO); // Same as BODY

    EntityManager::GetInstance().GetDynamicsWorld().addRigidBody(mRigidBody);

    SetExtents(mExtents);

    if (mRenderEnabled)
    {
        int level = mVisible ? RENDER_LEVEL_OBJECTS : RENDER_LEVEL_OBJECTS_BACKGROUND;
        RenderManager::GetInstance().RegisterRenderObject(this, level);
    }
    if (mShadowsEnabled)
        RenderManager::GetInstance().RegisterShadowCasterObject(this);
    if (mMass > 0.0f)
        EntityManager::GetInstance().RegisterEntity(this, ENTITY_LEVEL_POST_PHYSICS);
}

//======================================================================================================================
BoxObject::~BoxObject()
{
    if (mRenderEnabled)
    {
        int level = mVisible ? RENDER_LEVEL_OBJECTS : RENDER_LEVEL_OBJECTS_BACKGROUND;
        RenderManager::GetInstance().UnregisterRenderObject(this, level);
    }
    if (mShadowsEnabled)
        RenderManager::GetInstance().UnregisterShadowCasterObject(this);
    if (mMass > 0.0f)
        EntityManager::GetInstance().UnregisterEntity(this, ENTITY_LEVEL_POST_PHYSICS);

    delete mRigidBody->getMotionState();
    EntityManager::GetInstance().GetDynamicsWorld().removeCollisionObject(mRigidBody);
    delete mRigidBody;
    delete mCollisionShape;
}

//======================================================================================================================
void BoxObject::SetVisible(bool visible) 
{
    if (visible == mVisible || !mRenderEnabled)
        return;

    int oldLevel = mVisible ? RENDER_LEVEL_OBJECTS : RENDER_LEVEL_OBJECTS_BACKGROUND;
    RenderManager::GetInstance().UnregisterRenderObject(this, oldLevel);

    mVisible = visible;

    int newLevel = mVisible ? RENDER_LEVEL_OBJECTS : RENDER_LEVEL_OBJECTS_BACKGROUND;
    RenderManager::GetInstance().RegisterRenderObject(this, newLevel);
}

// points for the top face
static const float d = 0.5f;
static GLfloat boxPoints[] = {
    -d, -d,  d,
      d, -d,  d, 
      d,  d,  d, 
    -d,  d,  d, 
};

// V is flipped relative to the vertex order (0,1,1,0) because images are loaded top-row-first without
// flipping, unlike AC3D models where RenderModel.cpp flips V on load
static GLfloat uvs[] = {
    0, 1,
    1, 1,
    1, 0,
    0, 0,
};

//======================================================================================================================
void BoxObject::RenderUpdate(class Viewport* viewport, int renderLevel)
{
    if (mNetFence)
    {
        // Netting casts no solid shadow
        if (renderLevel != RENDER_LEVEL_TERRAIN_SHADOW && mVisible)
            RenderNetFence(viewport);
        return;
    }

    if (renderLevel == RENDER_LEVEL_TERRAIN_SHADOW && (!mVisible || !mShadowVisible))
        return;

    EnableCullFace enableCullFace(GL_BACK);

    if (!mVisible)
    {
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    }

    const bool hasTexture = (mTexture.GetFlags() & Texture::UPLOADED_F) != 0;

    const Options& options = PicaSim::GetInstance().GetSettings().mOptions;
    const TexturedModelShader* texturedModelShader = 0;
    const ModelShader* modelShader;
    if (hasTexture)
    {
        texturedModelShader = (TexturedModelShader*) ShaderManager::GetInstance().GetShader(SHADER_TEXTUREDMODEL);
        modelShader = texturedModelShader;
    }
    else
    {
        modelShader = (ModelShader*) ShaderManager::GetInstance().GetShader(SHADER_MODEL);
    }
    modelShader->Use();
    glUniform1f(modelShader->u_specularExponent, 100.0f);

    glBindBuffer(GL_ARRAY_BUFFER, 0); // Ensure no VBO bound before client-side arrays

    glDisableVertexAttribArray(modelShader->a_normal);

    glEnableVertexAttribArray(modelShader->a_position);
    glDisableVertexAttribArray(modelShader->a_colour);

    if (hasTexture)
    {
        glUniform1i(texturedModelShader->u_texture, 0);
        glUniform1f(texturedModelShader->u_texBias, -0.5f);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, mTexture.mHWID);
        glEnableVertexAttribArray(texturedModelShader->a_texCoord);
        glVertexAttribPointer(texturedModelShader->a_texCoord, 2, GL_FLOAT, GL_FALSE, 0, (GLvoid*) uvs);
    }

    esSetLighting(modelShader->lightShaderInfo);
    if (renderLevel == RENDER_LEVEL_TERRAIN_SHADOW)
    {
        for (int i = 0 ; i != 5 ; ++i)
        {
            if (i == 0)
                glUniform4f(modelShader->lightShaderInfo[i].u_lightAmbientColour, 1.0f, 1.0f, 1.0f, 1.0f);
            else
                glUniform4f(modelShader->lightShaderInfo[i].u_lightAmbientColour, 0.0f, 0.0f, 0.0f, 1.0f);
            glUniform4f(modelShader->lightShaderInfo[i].u_lightDiffuseColour, 0.0f, 0.0f, 0.0f, 1.0f);
            glUniform4f(modelShader->lightShaderInfo[i].u_lightSpecularColour, 0.0f, 0.0f, 0.0f, 1.0f);
        }
    }

    PushMatrix pushMatrix;

    GLMat44 glTM;
    ConvertTransformToGLMat44(mTM, glTM);
    esMultMatrixf(&glTM[0][0]);

    esScalef(mExtents.x, mExtents.y, mExtents.z);

    glVertexAttribPointer(modelShader->a_position, 3, GL_FLOAT, GL_FALSE, 0, (GLvoid*) boxPoints);
    glVertexAttrib3f(modelShader->a_normal, 0, 0, 1.0f/mExtents.z);


    // draw the top and then round the sides
    if (renderLevel == RENDER_LEVEL_TERRAIN_SHADOW)
    {
        float c = ClampToRange(1.0f - mShadowAmount, 0.0f, 1.0f);
        glVertexAttrib4f(modelShader->a_colour, c, c, c, 1.0f);
    }
    else
    {
        glVertexAttrib4f(modelShader->a_colour, mColour.x, mColour.y, mColour.z, 1.0f);
    }
    esSetModelViewProjectionAndNormalMatrix(modelShader->u_mvpMatrix, modelShader->u_normalMatrix, modelShader->u_mvMatrix);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

    // Sides
    glVertexAttrib3f(modelShader->a_normal, 0, 0, 1.0f/mExtents.y);

    ROTATE_90_X;
    esSetModelViewProjectionAndNormalMatrix(modelShader->u_mvpMatrix, modelShader->u_normalMatrix, modelShader->u_mvMatrix);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

    glVertexAttrib3f(modelShader->a_normal, 0, 0, 1.0f/mExtents.x);

    ROTATE_90_Y;
    esSetModelViewProjectionAndNormalMatrix(modelShader->u_mvpMatrix, modelShader->u_normalMatrix, modelShader->u_mvMatrix);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

    glVertexAttrib3f(modelShader->a_normal, 0, 0, 1.0f/mExtents.y);

    ROTATE_90_Y;
    esSetModelViewProjectionAndNormalMatrix(modelShader->u_mvpMatrix, modelShader->u_normalMatrix, modelShader->u_mvMatrix);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

    glVertexAttrib3f(modelShader->a_normal, 0, 0, 1.0f/mExtents.x);

    ROTATE_90_Y;
    esSetModelViewProjectionAndNormalMatrix(modelShader->u_mvpMatrix, modelShader->u_normalMatrix, modelShader->u_mvMatrix);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

    glVertexAttrib3f(modelShader->a_normal, 0, 0, 1.0f/mExtents.z);

    ROTATE_90_X;
    esSetModelViewProjectionAndNormalMatrix(modelShader->u_mvpMatrix, modelShader->u_normalMatrix, modelShader->u_mvMatrix);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

    if (mWireframe)
    {
        RenderManager::GetInstance().GetDebugRenderer().DrawBox(mTM, mExtents);
    }

    if (hasTexture)
    {
        glDisableVertexAttribArray(texturedModelShader->a_texCoord);
    }

    if (!mVisible)
    {
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    }
}

//======================================================================================================================
/// The netting and post textures, shared by every fence and loaded the first time one is drawn
static Texture* LoadFenceTexture(const char* file)
{
    Texture* texture = new Texture;
    texture->LoadFromFile(file);
    texture->SetFormatHW(CIwImage::RGBA_8888);
    texture->SetMipMapping(true);
    texture->Upload();
    if (texture->GetFlags() & Texture::UPLOADED_F)
    {
        glBindTexture(GL_TEXTURE_2D, texture->mHWID);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        ApplyAnisotropicFiltering();
    }
    return texture;
}

//======================================================================================================================
/// A fence along the box's longer horizontal side, standing on its base and as tall as it: galvanised posts every
/// couple of metres, a tensioning wire along the top and the bottom, and green safety netting between them - each
/// strand of it seen up close, a see-through green veil from afar (the netting's mipmaps). Lit by the sun, simply:
/// each face by how squarely it faces it.
void BoxObject::RenderNetFence(Viewport* viewport)
{
    static Texture* netTexture = nullptr;
    static Texture* postTexture = nullptr;
    if (!netTexture)
    {
        netTexture = LoadFenceTexture("SystemData/Textures/RocrowFenceNet.png");
        postTexture = LoadFenceTexture("SystemData/Textures/RocrowFencePost.png");
    }
    if (!(netTexture->GetFlags() & Texture::UPLOADED_F) || !(postTexture->GetFlags() & Texture::UPLOADED_F))
        return;

    // The fence's line: along the box's longer horizontal axis, through its middle, from its base up
    const bool alongX = mExtents.x >= mExtents.y;
    const float length = alongX ? mExtents.x : mExtents.y;
    const float height = mExtents.z;
    const Vector3 along = alongX ? mTM.RowX() : mTM.RowY();
    const Vector3 across = alongX ? mTM.RowY() : mTM.RowX();
    const Vector3 up = mTM.RowZ();
    const Vector3 start = mTM.GetTrans() - along * (0.5f * length) - up * (0.5f * height);

    const Vector3 sunDir = -RenderManager::GetInstance().GetLightingDirection().GetNormalised();
    const Vector3 ambient = RenderManager::GetInstance().GetLightingAmbientColour();
    const Vector3 diffuse = RenderManager::GetInstance().GetLightingDiffuseColour();
    auto lit = [&](const Vector3& normal, bool twoSided)
    {
        float d = normal.Dot(sunDir);
        if (twoSided)
            d = fabsf(d);
        return ambient + diffuse * Maximum(d, 0.0f);
    };

    std::vector<GLfloat> positions, uvs, colours;
    auto vertex = [&](const Vector3& p, float u, float v, const Vector3& c, float a)
    {
        positions.push_back(p.x); positions.push_back(p.y); positions.push_back(p.z);
        uvs.push_back(u); uvs.push_back(v);
        colours.push_back(ClampToRange(c.x, 0.0f, 1.0f));
        colours.push_back(ClampToRange(c.y, 0.0f, 1.0f));
        colours.push_back(ClampToRange(c.z, 0.0f, 1.0f));
        colours.push_back(a);
    };
    // A quad as two triangles: corners p0..p3 going round, with their texture coordinates
    auto quad = [&](const Vector3& p0, const Vector3& p1, const Vector3& p2, const Vector3& p3,
        float u0, float v0, float u1, float v1, const Vector3& c, float a)
    {
        vertex(p0, u0, v0, c, a); vertex(p1, u1, v0, c, a); vertex(p2, u1, v1, c, a);
        vertex(p0, u0, v0, c, a); vertex(p2, u1, v1, c, a); vertex(p3, u0, v1, c, a);
    };

    const SpriteShader* shader = (const SpriteShader*) ShaderManager::GetInstance().GetShader(SHADER_SPRITE);
    shader->Use();
    glUniform1i(shader->u_texture, 0);
    esSetModelViewProjectionMatrix(shader->u_mvpMatrix);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glActiveTexture(GL_TEXTURE0);

    auto draw = [&](Texture* texture)
    {
        if (positions.empty())
            return;
        glBindTexture(GL_TEXTURE_2D, texture->mHWID);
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

    // Posts: square steel posts, a little taller than the netting, every couple of metres
    const float postSpacing = 2.5f;
    const float postHalf = 0.035f;
    const float postHeight = height + 0.12f;
    const int numPosts = Maximum(2, (int) ceilf(length / postSpacing) + 1);
    const Vector3 faces[4] = {across, along, -across, -along};
    for (int i = 0 ; i != numPosts ; ++i)
    {
        const Vector3 base = start + along * (length * i / (numPosts - 1));
        for (int f = 0 ; f != 4 ; ++f)
        {
            const Vector3 n = faces[f];
            const Vector3 side = faces[(f + 1) % 4];
            const Vector3 centre = base + n * postHalf;
            quad(centre - side * postHalf, centre + side * postHalf, centre + side * postHalf + up * postHeight,
                centre - side * postHalf + up * postHeight, 0.0f, 0.0f, 0.25f, 1.0f, lit(n, false) * 0.95f, 1.0f);
        }
        const Vector3 top = base + up * postHeight;
        quad(top + (-along - across) * postHalf, top + (along - across) * postHalf, top + (along + across) * postHalf,
            top + (-along + across) * postHalf, 0.0f, 0.0f, 0.25f, 0.1f, lit(up, false) * 0.95f, 1.0f);
    }
    {
        EnableCullFace enableCullFace(GL_BACK);
        draw(postTexture);
    }

    // Tensioning wires along the top and bottom of the netting: thin dark strips, seen from either side
    const Vector3 wireColour = lit(across, true) * 0.35f;
    for (float z : {0.04f, height - 0.02f})
    {
        const Vector3 a = start + up * z;
        quad(a - up * 0.008f, a + along * length - up * 0.008f, a + along * length + up * 0.008f, a + up * 0.008f,
            0.0f, 0.0f, 0.25f, 0.05f, wireColour, 1.0f);
    }
    draw(postTexture);

    // The netting: one metre of the texture per metre of fence, both ways, blended so its holes show through
    {
        EnableBlend enableBlend;
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        const float netBottom = 0.05f;
        quad(start + up * netBottom, start + along * length + up * netBottom, start + along * length + up * height,
            start + up * height, 0.0f, 0.0f, length, height - netBottom, lit(across, true), 1.0f);
        draw(netTexture);
    }
}


//======================================================================================================================
void BoxObject::EntityUpdate(float deltaTime, int entityLevel)
{
    btTransform tm = mRigidBody->getWorldTransform();
    mTM = BulletTransformToTransform(tm);
}

//======================================================================================================================
void BoxObject::SetTM(const Transform& tm)
{
    mTM = tm;
    mRigidBody->setWorldTransform(TransformToBulletTransform(tm));
}

//======================================================================================================================
void BoxObject::SetExtents(const Vector3& extents)
{
    mExtents = extents;
    Vector3 margin = Vector3(1,1,1) * mCollisionShape->getMargin();
    mCollisionShape->setImplicitShapeDimensions(Vector3ToBulletVector3(extents * 0.5f - margin));
    mRenderBoundingRadius = 1.3f * (0.5f * extents).GetLength();

    if (GetMass() > 0.0f)
    {
        btVector3 localInertia(0,0,0);
        mCollisionShape->calculateLocalInertia(GetMass(), localInertia);
        mRigidBody->setMassProps(GetMass(), localInertia);
    }
}
