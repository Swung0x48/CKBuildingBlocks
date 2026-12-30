#pragma once

#include "CKAll.h"
#include "ExtraRotation.h"

namespace TTExtra
{
struct SmallBall
{
    CK_ID ball;
    VxVector position;
    float force;
    CKBOOL flag;
    IdleRotation rotation;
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

    static SmallBalls *Get(CKParameterLocal *local, CK_ID block)
    {
        if (!local || local->GetDataSize() != sizeof(SmallBalls) || local->GetGUID() != CKPGUID_VOIDBUF)
            return nullptr;
        auto *data = static_cast<SmallBalls *>(local->GetWriteDataPtr());
        if (!data || data->owner != block || data->count <= 0 || data->count > Capacity)
            return nullptr;
        return data;
    }
};

#if VXMATH_ENABLE_X87_EMULATION
static_assert(sizeof(IdleRotation) == 76);
#else
static_assert(sizeof(IdleRotation) == 64);
#endif
static_assert(sizeof(SmallBall) == 24 + sizeof(IdleRotation));
static_assert(sizeof(SmallBalls) == 8 + SmallBalls::Capacity * sizeof(SmallBall));
} // namespace TTExtra
