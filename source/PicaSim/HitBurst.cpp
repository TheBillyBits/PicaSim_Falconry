#include "HitBurst.h"
#include "Environment.h"
#include "RenderManager.h"
#include "ShaderManager.h"
#include "Shaders.h"
#include "Viewport.h"
#include "EntityManager.h"

#include <SDL.h>
#include <algorithm>
#include <cmath>

static const int sNumFeathers = 26;
static const int sNumPuffs = 7;

//======================================================================================================================
HitBurst::HitBurst() : mTexture(nullptr), mSeed(4242), mInitialised(false)
{
}

//======================================================================================================================
HitBurst::~HitBurst()
{
    Terminate();
}

//======================================================================================================================
float HitBurst::Random(float a, float b)
{
    mSeed = mSeed * 1664525u + 1013904223u;
    return a + (b - a) * ((mSeed >> 8) & 0xFFFFFF) / 16777216.0f;
}

//======================================================================================================================
bool HitBurst::Init()
{
    Terminate();
    mTexture = new Texture;
    mTexture->LoadFromFile("SystemData/Textures/RocrowFeathers.png");
    mTexture->SetFormatHW(CIwImage::RGBA_8888);
    mTexture->SetMipMapping(true);
    mTexture->Upload();
    if (!(mTexture->GetFlags() & Texture::UPLOADED_F))
    {
        TRACE_FILE_IF(ONCE_1) TRACE("HitBurst: failed to load the feather sprites");
        delete mTexture;
        mTexture = nullptr;
        return false;
    }
    RenderManager::GetInstance().RegisterRenderObject(this, RENDER_LEVEL_TRANSPARENT);
    EntityManager::GetInstance().RegisterEntity(this, ENTITY_LEVEL_POST_PHYSICS);
    mSeed ^= (unsigned int) SDL_GetTicks();
    mInitialised = true;
    return true;
}

//======================================================================================================================
void HitBurst::Terminate()
{
    if (mInitialised)
    {
        RenderManager::GetInstance().UnregisterRenderObject(this, RENDER_LEVEL_TRANSPARENT);
        EntityManager::GetInstance().UnregisterEntity(this, ENTITY_LEVEL_POST_PHYSICS);
    }
    delete mTexture;
    mTexture = nullptr;
    mBits.clear();
    mInitialised = false;
}

//======================================================================================================================
void HitBurst::Burst(const Vector3& pos, const Vector3& preyVelocity)
{
    if (!mInitialised)
        return;
    for (int i = 0 ; i != sNumFeathers + sNumPuffs ; ++i)
    {
        Bit bit;
        bit.mFeather = i < sNumFeathers;
        // Out in every direction, a little more upwards, and along with the aeroplane
        Vector3 dir(Random(-1.0f, 1.0f), Random(-1.0f, 1.0f), Random(-0.6f, 1.0f));
        SafeNormalise(dir, Vector3(0, 0, 1));
        const float speed = bit.mFeather ? Random(4.0f, 11.0f) : Random(1.0f, 3.0f);
        bit.mPos = pos + dir * Random(0.0f, 0.3f);
        bit.mVel = dir * speed + preyVelocity * Random(0.3f, 0.6f);
        bit.mAge = 0.0f;
        bit.mLife = bit.mFeather ? Random(5.0f, 9.0f) : Random(0.9f, 1.6f);
        bit.mSize = bit.mFeather ? Random(0.09f, 0.16f) : Random(0.35f, 0.6f);
        bit.mSizeGrowth = bit.mFeather ? 0.0f : Random(1.2f, 2.2f);
        bit.mRotation = Random(0.0f, 2.0f * PI);
        bit.mSpin = Random(-9.0f, 9.0f);
        bit.mSwayPhase = Random(0.0f, 2.0f * PI);
        bit.mShade = bit.mFeather ? Random(0.7f, 1.0f) : Random(0.75f, 0.95f);
        mBits.push_back(bit);
    }
}

//======================================================================================================================
void HitBurst::EntityUpdate(float deltaTime, int entityLevel)
{
    if (!mInitialised || deltaTime <= 0.0f || mBits.empty())
        return;
    const Vector3 wind = Environment::GetInstance().GetWindAtPosition(mBits[0].mPos, Environment::WIND_TYPE_SMOOTH);
    for (size_t i = 0 ; i < mBits.size() ; )
    {
        Bit& b = mBits[i];
        b.mAge += deltaTime;
        if (b.mAge >= b.mLife)
        {
            b = mBits.back();
            mBits.pop_back();
            continue;
        }
        // The air soon stops them (feathers almost at once), then they ride the wind; feathers sink slowly, swaying
        // from side to side and tumbling, as feathers do
        const float drag = expf(-deltaTime / (b.mFeather ? 0.35f : 0.5f));
        const Vector3 air = wind + (b.mFeather ? Vector3(0, 0, -0.9f) : Vector3(0, 0, 0.2f));
        b.mVel = air + (b.mVel - air) * drag;
        Vector3 sway(0, 0, 0);
        if (b.mFeather)
        {
            const float s = sinf(b.mAge * 3.2f + b.mSwayPhase);
            sway = Vector3(cosf(b.mSwayPhase), sinf(b.mSwayPhase), 0.0f) * (s * 0.8f);
            b.mRotation += b.mSpin * deltaTime;
            b.mSpin *= expf(-deltaTime / 2.5f);
        }
        b.mPos += (b.mVel + sway) * deltaTime;
        b.mSize += b.mSizeGrowth * deltaTime;
        ++i;
    }
}

//======================================================================================================================
void HitBurst::RenderUpdate(Viewport* viewport, int renderLevel)
{
    if (!mInitialised || mBits.empty())
        return;

    const Transform cameraTM = viewport->GetCamera()->GetTransform();
    const Vector3 cameraPos = cameraTM.GetTrans();
    const Vector3 left = cameraTM.RowY();
    const Vector3 up = cameraTM.RowZ();

    // Back to front
    static std::vector<int> order;
    order.resize(mBits.size());
    for (size_t i = 0 ; i != order.size() ; ++i)
        order[i] = (int) i;
    const std::vector<Bit>& bits = mBits;
    std::sort(order.begin(), order.end(), [&](int a, int b)
        {return (bits[a].mPos - cameraPos).GetLengthSquared() > (bits[b].mPos - cameraPos).GetLengthSquared();});

    static std::vector<GLfloat> positions, uvs, colours;
    positions.clear();
    uvs.clear();
    colours.clear();
    static const float corner[6][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, -1}, {1, 1}, {-1, 1}};
    for (int index : order)
    {
        const Bit& b = mBits[index];
        const float f = b.mAge / b.mLife;
        // Feathers stay until near the end of their fall; the puff fades as it spreads
        const float alpha = b.mFeather ? 1.0f - powf(f, 4.0f) : 0.85f * powf(1.0f - f, 1.5f);
        const float c = cosf(b.mRotation), s = sinf(b.mRotation);
        // A feather is a tall, thin sprite; a puff a square one
        const float width = b.mFeather ? b.mSize * 0.5f : b.mSize;
        const Vector3 axisX = (left * c + up * s) * width;
        const Vector3 axisY = (up * c - left * s) * b.mSize;
        const float u0 = b.mFeather ? 0.0f : 0.5f;
        const float shade = b.mShade;
        for (int k = 0 ; k != 6 ; ++k)
        {
            const Vector3 p = b.mPos + axisX * corner[k][0] + axisY * corner[k][1];
            positions.push_back(p.x);
            positions.push_back(p.y);
            positions.push_back(p.z);
            uvs.push_back(u0 + 0.25f * (1.0f - corner[k][0]));
            uvs.push_back(0.5f * (1.0f - corner[k][1]));
            colours.push_back(shade);
            colours.push_back(shade);
            colours.push_back(shade);
            colours.push_back(alpha);
        }
    }

    const SpriteShader* shader = (const SpriteShader*) ShaderManager::GetInstance().GetShader(SHADER_SPRITE);
    shader->Use();
    DisableDepthMask disableDepthMask;
    EnableBlend enableBlend;
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mTexture->mHWID);
    glUniform1i(shader->u_texture, 0);
    esSetModelViewProjectionMatrix(shader->u_mvpMatrix);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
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
}
