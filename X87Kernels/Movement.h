#pragma once

#include "x87_kernels.h"

#if defined(CKBB_X87_KERNELS) && VXMATH_ENABLE_X87_EMULATION
// The fast entry points only create a scalar context on fallback.
struct TTMovementStep
{
    VxVector Follow(const X87Follow &in) const { return X87FollowStep(in); }
    VxVector Orbit(const VxVector &p, const VxMatrix &m) const { return X87OrbitStep(p, m); }
    VxVector Flight(const X87Flight &in) const { return X87FlyAwayStep(in); }
    VxVector Chase(const X87Flight &in) const { return X87ChaseStep(in); }
    bool Within(const VxVector &a, const VxVector &b, float limit) const { return X87WithinSquare(a, b, limit); }
};
#else
#include "BlockScalar.h"

// Keep the original one context per update, shared by all linked balls.
class TTMovementStep
{
public:
    VxVector Follow(const X87Follow &in) const { return BlockScalar::Follow(m_Context, in); }
    VxVector Orbit(const VxVector &p, const VxMatrix &m) const { return BlockScalar::Orbit(m_Context, p, m); }
    VxVector Flight(const X87Flight &in) const { return BlockScalar::FlyAwayPosition(m_Context, in); }
    VxVector Chase(const X87Flight &in) const { return BlockScalar::Chase(m_Context, in); }
    bool Within(const VxVector &a, const VxVector &b, float limit) const
    {
        return BlockScalar::IsWithinSquare(m_Context, a, b, limit);
    }

private:
    const VxScalarContext m_Context;
};
#endif
