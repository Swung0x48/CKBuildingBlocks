#pragma once

#include "CKAll.h"

struct SimpleShadowStruct
{
    static constexpr int MaxFloors = 50;

    CK_ID owner;
    CK_ID matID;
    CK_ID texID;
    float zoom;
    CK_ID floor[MaxFloors];
    int nb_floors_under;

    // A file supplies its own local type. The pointer saver drops even an oversized value.
    static void Set(CKParameterLocal *local, const SimpleShadowStruct &data)
    {
        if (local)
        {
            local->SetGUID(CKPGUID_VOIDBUF);
            local->SetValue(&data, sizeof(data));
        }
    }

    // A copied local must never release the original block's material.
    static SimpleShadowStruct *Get(CKParameterLocal *local, CK_ID block)
    {
        if (!local || local->GetDataSize() != sizeof(SimpleShadowStruct) || local->GetGUID() != CKPGUID_VOIDBUF)
            return nullptr;
        auto *data = static_cast<SimpleShadowStruct *>(local->GetWriteDataPtr());
        if (!data || data->owner != block || !data->matID ||
            data->nb_floors_under < 0 || data->nb_floors_under > MaxFloors)
            return nullptr;
        return data;
    }
};

static_assert(sizeof(SimpleShadowStruct) == (SimpleShadowStruct::MaxFloors + 5) * 4);

CK_ID GetTTSimpleShadowMaterialID(CKBehavior *beh);
CKMaterial *CreateTTSimpleShadowMaterial(CKBehavior *beh);
