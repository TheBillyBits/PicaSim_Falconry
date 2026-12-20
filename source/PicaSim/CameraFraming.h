#ifndef CAMERA_FRAMING_H
#define CAMERA_FRAMING_H

#include "Framework.h"

//======================================================================================================================
/// A camera target at a point chosen every frame, with a radius - so a shot can be aimed and sized by hand rather than
/// just following one aeroplane: ROCROW's zoom framing the falcon and the aeroplane together, and the ROCROW intro's
/// shots of the dolls. The radius drives the camera's auto-zoom, when that is on, so give it FramingRadiusForFOV of
/// the field of view the shot wants.
struct FramingCameraTarget : public CameraTarget
{
    Vector3 mPosition = Vector3(0, 0, 0);
    float mRadius = 1.0f;
    float mClosestDistanceToCamera = 1.0f;
    Vector3 GetCameraTargetPosition(const Vector3& cameraPosition, const void* cameraUserData,
        float& targetRadius, float& closestDistanceToCamera) const OVERRIDE;
};

//======================================================================================================================
/// A camera standing still somewhere in the scenery (e.g. on a tripod for the ROCROW intro). With a camera target it
/// is only its position that matters; without one it looks along its own forward direction.
struct FixedCameraTransform : public CameraTransform
{
    Transform mTM = Transform::g_Identity;
    /// Puts it at position, looking towards lookAt with the horizon level
    void Set(const Vector3& position, const Vector3& lookAt);
    Transform GetCameraTransform(void* cameraUserData) const OVERRIDE {return mTM;}
};

//======================================================================================================================
/// The vertical field of view (radians) that just fits num objects - at positions, with radii - seen from cameraPos
/// and aimed at framePos: how far each one is from the aim point along the screen's horizontal and vertical directions,
/// plus its size, times framingMargin for room around them, and never less than minExtent either side of the aim
/// point. It makes use of the full width of the screen at aspectRatio (see Camera::SetupCameraProjection for how the
/// horizontal field of view follows from the vertical one in landscape and portrait). closestDistanceToCamera is set
/// to how close the nearest of their surfaces comes to the camera.
float ComputeFramingFOV(const Vector3& cameraPos, const Vector3& framePos, const Vector3* positions, const float* radii,
    int num, float framingMargin, float minExtent, float aspectRatio, float& closestDistanceToCamera);

/// The target radius that, reported to a camera with auto-zoom on (see FramingCameraTarget), gives the same field of
/// view as the vertical fov, for a target frameDist from the camera
float FramingRadiusForFOV(float fov, float frameDist, float aspectRatio);

#endif
