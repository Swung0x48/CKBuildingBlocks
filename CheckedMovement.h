#pragma once

#include "VxScalar.h"

#if defined(CKBB_X87_KERNELS) && CKBB_X87_KERNELS && VXMATH_ENABLE_X87_EMULATION
#define CKBB_CHECK_MOVEMENT 1
#include "VxFPUControlWord.h"
#include "VxVector.h"
#include <cfloat>
#include <cmath>
#if defined(_M_X64) || defined(__x86_64__)
#include <xmmintrin.h>
#elif defined(_M_ARM64)
#include <intrin.h>
#endif

namespace
{
// Capture the precision alongside the scalar context, before calling into CK.
// Check the host environment again where each shortcut is used.
class MovementContext : public VxScalarContext
{
    const int mode = VxGetFPUControlWord() & 0x0f00;

    bool Enabled() const
    {
        if (mode != 0 && mode != 0x0300) // nearest, 24 or 64 significant bits
            return false;
#if FLT_EVAL_METHOD != 0 || defined(__FAST_MATH__) || defined(_M_FP_FAST)
        return false;
#elif defined(_M_X64) || defined(__x86_64__)
        return (_mm_getcsr() & 0xffc0) == 0x1f80; // nearest, masked, no FTZ or DAZ
#elif defined(_M_ARM64)
        return (_ReadStatusReg(ARM64_FPCR) & 0x1c09f07) == 0;
#elif defined(__aarch64__)
        uint64_t control;
        __asm__ __volatile__("mrs %0, fpcr" : "=r"(control));
        return (control & 0x1c09f07) == 0;
#else
        return false;
#endif
    }

    // Inputs are multiples of 2^-47. The smallest nonzero product
    // is bounded below by 2^-47 * 2^-24 * 2^-24 * 2^-10 (dynamic
    // position), and the largest is at most 2^73. Sums in the
    // subnormal range are exact. With 24-bit precision and contraction
    // disabled by VxMath, float therefore preserves every rounding.
    static bool InRange(float x)
    {
        return x == 0 || (std::fabs(x) >= 0x1p-24f && std::fabs(x) <= 0x1p24f);
    }

    static bool InRange(const VxVector &v)
    {
        return InRange(v.x) && InRange(v.y) && InRange(v.z);
    }

    // At precision 64 compare both ends of an error interval at the
    // float store. With u = 2^-53 each term has at most three roundings,
    // then two sums. 8u covers these, the much smaller x87 errors and
    // rounding the endpoints. Reject cancellation to an uncertain zero.
    static bool StoreSum(double a, double b, double p, float &out)
    {
        const double sum = a + b + p;
        const double error = (std::fabs(a) + std::fabs(b) + std::fabs(p)) * 0x1p-50;
        out = float(sum);
        return (out != 0 || error == 0) && float(sum - error) == float(sum + error);
    }

public:
    bool TryWithin(const VxVector &a, const VxVector &b, float limit, bool &out) const
    {
        if (!Enabled() || !InRange(a) || !InRange(b) || !InRange(limit))
            return false;
        if (mode == 0)
        {
            const float x = b.x - a.x, y = b.y - a.y, z = b.z - a.z;
            out = z * z + y * y + x * x <= limit;
            return true;
        }
        // No store. Each difference counts twice, then a square and two sums.
        const double x = double(b.x) - a.x, y = double(b.y) - a.y, z = double(b.z) - a.z;
        const double d = z * z + y * y + x * x;
        out = d * (1 + 0x1p-50) <= limit;
        return out || d * (1 - 0x1p-50) > limit;
    }

    bool TryRadius(const VxVector &p, VxVector &out) const
    {
        if (!Enabled() || !InRange(p) || (p.x == 0 && p.y == 0 && p.z == 0))
            return false;
        if (mode == 0)
        {
            const float r = 1.0f / std::sqrt(p.z * p.z + p.y * p.y + p.x * p.x);
            out.Set(2 * (r * p.x), 2 * (r * p.y), 2 * (r * p.z));
            return true;
        }
        // Exact squares, two sums, sqrt, reciprocal and product cost
        // less than 5u. Doubling is exact in this range, so it commutes
        // with the X/Y stores. For length 2 the same bounds enclose p.
        const double x = p.x, y = p.y, z = p.z;
        const double scale = 2 / std::sqrt(z * z + y * y + x * x);
        for (int i = 0; i < 3; ++i)
        {
            const double value = scale * p[i];
            if (float(value * (1 - 0x1p-50)) != float(value * (1 + 0x1p-50)))
                return false;
            out[i] = float(value);
        }
        return true;
    }

    bool TryFlyAway(const VxVector &pos, const VxVector &oldPos, const VxVector &center,
                    float damping, float force, VxVector &out) const
    {
        if (!Enabled() || !InRange(pos) || !InRange(oldPos) || !InRange(center) ||
            !InRange(damping) || !InRange(force))
            return false;
        for (int i = 0; i < 3; ++i)
        {
            if (mode == 0)
                out[i] = (pos[i] - oldPos[i]) * damping + (pos[i] - center[i]) * force + pos[i];
            else
            {
                // A difference of two floats rounded to 64 bits and then
                // stored rounds as a float subtraction. Only X is unstored.
                const double p = pos[i];
                const double distance = i == 0 ? p - center[i] : double(pos[i] - center[i]);
                if (!StoreSum((p - oldPos[i]) * damping, distance * force, p, out[i]))
                    return false;
            }
        }
        return true;
    }

    bool TryFollow(float target, float p, float old, float force, float time, float damping, float &out) const
    {
        if (!Enabled() || !InRange(target) || !InRange(p) || !InRange(old) ||
            !InRange(force) || !InRange(time) || !InRange(damping))
            return false;
        if (mode != 0)
            return StoreSum((double(target) - p) * force * time, (double(p) - old) * damping, p, out);
        out = (target - p) * force * time + (p - old) * damping + p;
        return true;
    }

    bool TryDynamic(float dt, float target, float distance, float offset, float force,
                    float delta, float damping, float &out) const
    {
        if (!Enabled() || !InRange(dt) || !InRange(target) || !InRange(distance) ||
            !InRange(offset) || !InRange(force) || !InRange(delta) || !InRange(damping))
            return false;
        if (mode == 0)
        {
            const float scaled = dt * 0.001f * force;
            out = (distance - offset) * scaled + delta * damping + target;
            return true;
        }
        // The first product is exact. Check the force store before using it.
        const double scaled = double(dt) * 0.001f * force;
        if (float(scaled * (1 - 0x1p-51)) != float(scaled * (1 + 0x1p-51)))
            return false;
        return StoreSum((double(distance) - offset) * float(scaled), double(delta) * damping, target, out);
    }
};
}
#else
#define CKBB_CHECK_MOVEMENT 0
using MovementContext = VxScalarContext;
#endif
