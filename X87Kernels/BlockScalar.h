#pragma once

#include "x87_kernels.h"
#include "VxScalar.h"

// The scalar operations and their original single precision store boundaries.
namespace BlockScalar
{
inline VxScalar Difference(VxScalarContext &arithmetic, float first, float second)
{
    return VxScalarSubtract(arithmetic, VxScalarLoad(arithmetic, first), VxScalarLoad(arithmetic, second));
}

inline VxScalar Product(VxScalarContext &arithmetic, float first, float second)
{
    return VxScalarMultiply(arithmetic, VxScalarLoad(arithmetic, first), VxScalarLoad(arithmetic, second));
}

// 0x10002360: compares (dz^2 + dy^2) + dx^2 without storing it. A NaN counts as within.
inline bool IsWithinSquare(VxScalarContext &arithmetic, const VxVector &first, const VxVector &second, float limit)
{
    const VxScalar x = Difference(arithmetic, second.x, first.x);
    const VxScalar y = Difference(arithmetic, second.y, first.y);
    const VxScalar z = Difference(arithmetic, second.z, first.z);
    const VxScalar square = VxScalarAdd(arithmetic,
                                        VxScalarAdd(arithmetic, VxScalarMultiply(arithmetic, z, z),
                                                    VxScalarMultiply(arithmetic, y, y)),
                                        VxScalarMultiply(arithmetic, x, x));
    return VxScalarCompare(arithmetic, square, VxScalarLoad(arithmetic, limit)) != VXSCALAR_GREATER;
}

// 0x10002768: rotates the position and puts it back at distance 2 from the center.
inline VxVector RotateIdlePosition(VxScalarContext &arithmetic, const VxVector &position, const VxMatrix &rotation)
{
    VxVector result;
    for (int i = 0; i < 3; ++i) // each operation of Vx3DRotateVector is stored
    {
        const float x = VxScalarStore(arithmetic, Product(arithmetic, position.x, rotation[0][i]));
        const float y = VxScalarStore(arithmetic, Product(arithmetic, position.y, rotation[1][i]));
        const float z = VxScalarStore(arithmetic, Product(arithmetic, position.z, rotation[2][i]));
        const float sum = VxScalarStore(
            arithmetic, VxScalarAdd(arithmetic, VxScalarLoad(arithmetic, x), VxScalarLoad(arithmetic, y)));
        result[i] = VxScalarStore(
            arithmetic, VxScalarAdd(arithmetic, VxScalarLoad(arithmetic, sum), VxScalarLoad(arithmetic, z)));
    }

    const VxScalar square = VxScalarAdd(arithmetic,
                                        VxScalarAdd(arithmetic, Product(arithmetic, result.z, result.z),
                                                    Product(arithmetic, result.y, result.y)),
                                        Product(arithmetic, result.x, result.x));
    const VxScalar length = VxScalarSquareRoot(arithmetic, square);
    const VxScalarRelation relation = VxScalarCompare(arithmetic, length, VxScalarLoad(arithmetic, 2.0f));
    if (relation == VXSCALAR_EQUAL || relation == VXSCALAR_UNORDERED)
        return result;

    // The halves of x and y are stored before they are doubled, the half of z is not.
    const VxScalar inverse = VxScalarDivide(arithmetic, VxScalarLoad(arithmetic, 1.0f), length);
    const float x =
        VxScalarStore(arithmetic, VxScalarMultiply(arithmetic, inverse, VxScalarLoad(arithmetic, result.x)));
    const float y =
        VxScalarStore(arithmetic, VxScalarMultiply(arithmetic, VxScalarLoad(arithmetic, result.y), inverse));
    const VxScalar z = VxScalarMultiply(arithmetic, inverse, VxScalarLoad(arithmetic, result.z));
    result.x =
        VxScalarStore(arithmetic, VxScalarAdd(arithmetic, VxScalarLoad(arithmetic, x), VxScalarLoad(arithmetic, x)));
    result.y =
        VxScalarStore(arithmetic, VxScalarAdd(arithmetic, VxScalarLoad(arithmetic, y), VxScalarLoad(arithmetic, y)));
    result.z = VxScalarStore(arithmetic, VxScalarAdd(arithmetic, z, z));
    return result;
}

// 0x100029A5: ((position - oldPosition) * damping + away * force) + position.
inline float FlyAway(VxScalarContext &arithmetic, float position, float oldPosition, const VxScalar &away,
                     float damping, float force)
{
    const VxScalar momentum = VxScalarMultiply(arithmetic, Difference(arithmetic, position, oldPosition),
                                               VxScalarLoad(arithmetic, damping));
    const VxScalar push = VxScalarMultiply(arithmetic, away, VxScalarLoad(arithmetic, force));
    return VxScalarStore(arithmetic, VxScalarAdd(arithmetic, VxScalarAdd(arithmetic, momentum, push),
                                                 VxScalarLoad(arithmetic, position)));
}

// 0x10002D35: (((target - position) * force) * time + (position - oldPosition) * damping) + position.
inline float FollowBall(VxScalarContext &arithmetic, float target, float position, float oldPosition, float force,
                        float time, float damping)
{
    const VxScalar pull = VxScalarMultiply(arithmetic,
                                           VxScalarMultiply(arithmetic, Difference(arithmetic, target, position),
                                                            VxScalarLoad(arithmetic, force)),
                                           VxScalarLoad(arithmetic, time));
    const VxScalar momentum = VxScalarMultiply(arithmetic, Difference(arithmetic, position, oldPosition),
                                               VxScalarLoad(arithmetic, damping));
    return VxScalarStore(arithmetic, VxScalarAdd(arithmetic, VxScalarAdd(arithmetic, pull, momentum),
                                                 VxScalarLoad(arithmetic, position)));
}

inline float AdvanceDynamicPosition(VxScalarContext &arithmetic, float target, float distance, float offset,
                                    float force, float delta, float damping)
{
    const VxScalar error =
        VxScalarSubtract(arithmetic, VxScalarLoad(arithmetic, distance), VxScalarLoad(arithmetic, offset));
    const VxScalar response = VxScalarMultiply(arithmetic, error, VxScalarLoad(arithmetic, force));
    const VxScalar momentum =
        VxScalarMultiply(arithmetic, VxScalarLoad(arithmetic, delta), VxScalarLoad(arithmetic, damping));
    return VxScalarStore(arithmetic, VxScalarAdd(arithmetic, VxScalarAdd(arithmetic, response, momentum),
                                                 VxScalarLoad(arithmetic, target)));
}

inline VxVector Follow(VxScalarContext &arithmetic, const X87Follow &in)
{
    const VxScalar time = VxScalarMultiply(arithmetic, VxScalarLoad(arithmetic, in.time),
                                         VxScalarLoad(arithmetic, 0.001f));
    VxVector result;
    for (int i = 0; i < 3; ++i)
    {
        const float force = VxScalarStore(arithmetic, VxScalarMultiply(arithmetic, time,
                                          VxScalarLoad(arithmetic, in.force[i])));
        result[i] = AdvanceDynamicPosition(arithmetic, in.target[i], in.position[i], in.offset[i],
                                           force, in.delta[i], in.damping[i]);
    }
    return result;
}

inline VxVector Flight(VxScalarContext &arithmetic, const X87Flight &in)
{
    VxVector result;
    for (int i = 0; i < 3; ++i)
    {
        VxScalar away = Difference(arithmetic, in.position[i], in.other[i]);
        if (i != 0)
            away = VxScalarLoad(arithmetic, VxScalarStore(arithmetic, away));
        result[i] = FlyAway(arithmetic, in.position[i], in.previous[i], away, in.damping, in.force);
    }
    return result;
}

inline VxVector Chase(VxScalarContext &arithmetic, const X87Flight &in)
{
    VxVector result;
    for (int i = 0; i < 3; ++i)
        result[i] = FollowBall(arithmetic, in.other[i], in.position[i], in.previous[i], in.force,
                               in.time, in.damping);
    return result;
}
} // namespace BlockScalar
