#ifndef HINGE_ROTATION_H
#define HINGE_ROTATION_H

#include "Helpers.h"

//======================================================================================================================
/// Rotation by angle (radians) about the axis through hingePoint1 and hingePoint2 - right-handed about the direction
/// from hingePoint1 to hingePoint2. This is how a named part of a model is swung about its hinge (see
/// RenderModel::SetComponentTM): an aeroplane's control surfaces and propeller, a bird's wings, a doll's arm.
inline Transform HingeRotation(const Vector3& hingePoint1, const Vector3& hingePoint2, float angle)
{
    Transform T = Transform::g_Identity;
    T.SetTrans(hingePoint1);
    Transform TInv = Transform::g_Identity;
    TInv.SetTrans(-hingePoint1);
    Transform R = Transform::g_Identity;
    R.SetAxisAngle((hingePoint2 - hingePoint1).GetNormalised(), angle);
    return TInv * R * T;
}

#endif
