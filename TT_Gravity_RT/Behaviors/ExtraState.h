#pragma once

#include "CKAll.h"
#include "ExtraRotation.h"
#include "../../CKLent.h"

namespace TTExtra
{
struct SmallBall
{
    // Split the handle into fields to keep its alignment padding out of snapshots.
    CKQWORD lifetime;
    CK_ID ball;
    VxVector position;
    float force;
    CKBOOL flag;
    IdleRotation rotation;

    CK3dEntity *Resolve(CKContext *context) const
    {
        // Only a child entity can initialize this handle. Reusing its ID changes the lifetime.
        return static_cast<CK3dEntity *>(context->m_ObjectManager->GetObjectByHandle({ball, lifetime}));
    }
};

struct SmallBalls
{
    static constexpr int Capacity = 9;
    CK_ID owner;
    int count;
    SmallBall items[Capacity];

    // An old map's local has its saved pointer type, regardless of the prototype.
    static void Set(CKParameterLocal *local, const SmallBalls &balls)
    {
        if (local)
        {
            local->SetGUID(CKPGUID_VOIDBUF);
            local->SetValue(&balls, sizeof(balls));
        }
    }

    static CKLent<SmallBalls> Get(CKParameterLocal *local, CK_ID block)
    {
        if (!local || local->GetDataSize() != sizeof(SmallBalls) || local->GetGUID() != CKPGUID_VOIDBUF)
            return {};
        return CKWrite<SmallBalls>(local).If([=](const SmallBalls &balls) { return balls.Valid(block); });  // by hand
    }

    bool Valid(CK_ID block) const
    {
        return owner == block && count > 0 && count <= Capacity;
    }
};

#if VXMATH_ENABLE_X87_EMULATION
static_assert(sizeof(IdleRotation) == 72);
#else
static_assert(sizeof(IdleRotation) == 64);
#endif
static_assert(sizeof(SmallBall) == 32 + sizeof(IdleRotation));
static_assert(sizeof(SmallBalls) == 8 + SmallBalls::Capacity * sizeof(SmallBall));
} // namespace TTExtra
