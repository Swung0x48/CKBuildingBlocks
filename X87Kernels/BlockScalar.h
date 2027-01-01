#pragma once

#include "x87_kernels.h"
#include "VxScalar.h"

// The expressions of TT Extra and TT Set Dynamic Position as upstream writes them in the two blocks.
namespace BlockScalar
{
// The original compares the squared distance before storing it. NaN is within range.
inline bool IsWithinSquare(const VxScalarContext &math, const VxVector &first, const VxVector &second, float limit)
{
    const VxScalar x = math.Load(second.x) - first.x;
    const VxScalar y = math.Load(second.y) - first.y;
    const VxScalar z = math.Load(second.z) - first.z;
    return !(z * z + y * y + x * x > limit);
}

inline VxVector AdjustOrbitRadius(const VxScalarContext &math, const VxVector &pos)
{
    const VxScalar x = math.Load(pos.x);
    const VxScalar y = math.Load(pos.y);
    const VxScalar z = math.Load(pos.z);
    const VxScalar length = (z * z + y * y + x * x).SquareRoot();
    const VxScalarRelation relation = length.Compare(math.Load(2.0f));
    if (relation == VXSCALAR_EQUAL || relation == VXSCALAR_UNORDERED)
        return pos;

    // Only X and Y are stored before doubling the unit vector.
    const VxScalar inverse = 1.0f / length;
    const VxScalar nx = math.Load((inverse * x).ToFloat());
    const VxScalar ny = math.Load((y * inverse).ToFloat());
    const VxScalar nz = inverse * z;
    return VxVector((nx + nx).ToFloat(), (ny + ny).ToFloat(), (nz + nz).ToFloat());
}

inline float FlyAway(const VxScalar &position, float oldPosition, const VxScalar &distance,
                     const VxScalar &damping, const VxScalar &force)
{
    const VxScalar momentum = (position - oldPosition) * damping;
    return (momentum + distance * force + position).ToFloat();
}

inline VxVector FlyAwayPosition(const VxScalarContext &math, const VxVector &pos, const VxVector &oldPos,
                                const VxVector &center, float damping, float force)
{
    const VxScalar x = math.Load(pos.x);
    const VxScalar y = math.Load(pos.y);
    const VxScalar z = math.Load(pos.z);
    const VxScalar drag = math.Load(damping);
    const VxScalar push = math.Load(force);

    // Only the X distance remains in the register.
    const VxScalar dx = x - center.x;
    const float dy = (y - center.y).ToFloat();
    const float dz = (z - center.z).ToFloat();
    return VxVector(FlyAway(x, oldPos.x, dx, drag, push),
                    FlyAway(y, oldPos.y, math.Load(dy), drag, push),
                    FlyAway(z, oldPos.z, math.Load(dz), drag, push));
}

inline float FollowBall(const VxScalarContext &math, float target, float position, float oldPosition,
                        float force, float time, float damping)
{
    const VxScalar p = math.Load(position);
    const VxScalar pull = (target - p) * force * time;
    const VxScalar momentum = (p - oldPosition) * damping;
    return (pull + momentum + p).ToFloat();
}

inline VxVector Orbit(const VxScalarContext &math, const VxVector &position, const VxMatrix &rotation)
{
    VxVector pos;
    Vx3DRotateVector(&pos, rotation, &position);
    return AdjustOrbitRadius(math, pos);
}

inline VxVector FlyAwayPosition(const VxScalarContext &math, const X87Flight &in)
{
    return FlyAwayPosition(math, in.position, in.previous, in.other, in.damping, in.force);
}

inline VxVector Chase(const VxScalarContext &math, const X87Flight &in)
{
    VxVector result;
    for (int i = 0; i < 3; ++i)
        result[i] = FollowBall(math, in.other[i], in.position[i], in.previous[i], in.force, in.time, in.damping);
    return result;
}

inline float AdvanceDynamicPosition(const VxScalarContext &math, float target, float distance, float offset,
                                    float force, float delta, float damping)
{
    const VxScalar response = (math.Load(distance) - offset) * force;
    const VxScalar momentum = math.Load(delta) * damping;
    return (response + momentum + target).ToFloat();
}

inline VxVector Follow(const VxScalarContext &math, const X87Follow &in)
{
    const VxScalar time = math.Load(in.time) * 0.001f;
    VxVector result;
    for (int i = 0; i < 3; ++i)
        result[i] = AdvanceDynamicPosition(math, in.target[i], in.position[i], in.offset[i],
                                           (time * in.force[i]).ToFloat(), in.delta[i], in.damping[i]);
    return result;
}
} // namespace BlockScalar
