#include "CameraFraming.h"

//======================================================================================================================
Vector3 FramingCameraTarget::GetCameraTargetPosition(const Vector3& cameraPosition, const void* cameraUserData,
    float& targetRadius, float& closestDistanceToCamera) const
{
    targetRadius = mRadius;
    closestDistanceToCamera = mClosestDistanceToCamera;
    return mPosition;
}

//======================================================================================================================
void FixedCameraTransform::Set(const Vector3& position, const Vector3& lookAt)
{
    Vector3 fwd = lookAt - position;
    SafeNormalise(fwd, Vector3(1, 0, 0));
    Vector3 left = Vector3(0, 0, 1).Cross(fwd);
    SafeNormalise(left, Vector3(0, 1, 0));
    SetRowX(mTM, fwd);
    SetRowY(mTM, left);
    SetRowZ(mTM, fwd.Cross(left));
    mTM.SetTrans(position);
}

//======================================================================================================================
float ComputeFramingFOV(const Vector3& cameraPos, const Vector3& framePos, const Vector3* positions, const float* radii,
    int num, float framingMargin, float minExtent, float aspectRatio, float& closestDistanceToCamera)
{
    // How much of the screen the objects need, across and up, as seen from the camera: how far each one is from the
    // aim point along the screen's horizontal and vertical directions, plus its size
    Vector3 lineOfSight = framePos - cameraPos;
    const float frameDist = Maximum(lineOfSight.GetLength(), 0.1f);
    lineOfSight /= frameDist;
    Vector3 screenRight = lineOfSight.Cross(Vector3(0, 0, 1));
    SafeNormalise(screenRight, Vector3(1, 0, 0));
    const Vector3 screenUp = screenRight.Cross(lineOfSight);
    float extentAcross = minExtent;
    float extentUp = minExtent;
    closestDistanceToCamera = FLT_MAX;
    for (int i = 0 ; i != num ; ++i)
    {
        const Vector3 delta = positions[i] - framePos;
        extentAcross = Maximum(extentAcross, (fabsf(delta.Dot(screenRight)) + radii[i]) * framingMargin);
        extentUp = Maximum(extentUp, (fabsf(delta.Dot(screenUp)) + radii[i]) * framingMargin);
        closestDistanceToCamera = Minimum(closestDistanceToCamera, (positions[i] - cameraPos).GetLength() - radii[i]);
    }

    // The (vertical) field of view that just fits that, making use of the full width of the screen
    if (aspectRatio >= 1.0f)
        return 2.0f * atanf(Maximum(extentUp, extentAcross / aspectRatio) / frameDist);
    return 2.0f * atanf(Maximum(extentAcross, extentUp * aspectRatio) / frameDist) / aspectRatio;
}

//======================================================================================================================
float FramingRadiusForFOV(float fov, float frameDist, float aspectRatio)
{
    const float autoZoomAngle = aspectRatio >= 1.0f ? fov : fov * aspectRatio;
    return frameDist * tanf(0.5f * autoZoomAngle);
}
