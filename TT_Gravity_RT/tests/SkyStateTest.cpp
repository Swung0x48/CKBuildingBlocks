#include "../../tests/BehaviorTest.h"

#include <math.h>
#include <string.h>

PLUGIN_EXPORT CKPluginInfo *CKGet_CK2_3D_PluginInfo(int index);
CKERROR CreateSkyProto(CKBehaviorPrototype **prototype);

static CKBOOL RecordProjection(CKRenderContext *dev, CKRenderObject *, void *arg)
{
    *(VxMatrix *)arg = dev->GetProjectionTransformationMatrix();
    return TRUE;
}

// Skyaround is copied as a whole, including the alignment gaps on 64-bit hosts.
struct SkyLocal
{
    float effect;
    float projection[4][4];
    CK3dEntity *entity;
    CK3dEntity *orientation;
    CKBOOL on;
};

static bool CheckSkyLocal(CKParameterLocal *local, const SkyLocal &expected)
{
    CHECK_BEHAVIOR(local && local->GetGUID() == CKPGUID_VOIDBUF && local->GetDataSize() == sizeof(expected));
    const CKBYTE *data = (const CKBYTE *)local->GetReadDataPtr();
    const CKBYTE *bytes = (const CKBYTE *)&expected;
    CHECK_BEHAVIOR(data);
    for (int i = 0; i < local->GetDataSize(); ++i)
    {
        if (data[i] != bytes[i])
        {
            fprintf(stderr, "Skyaround differs at byte %d\n", i);
            return false;
        }
    }
    return true;
}

static bool CheckSky(CKContext *context, CKBehaviorPrototype *prototype)
{
    CKLevel *level = CKLevel::Cast(context->CreateObject(CKCID_LEVEL));
    CHECK_BEHAVIOR(level);
    context->SetCurrentLevel(level);
    CKRenderContext *dev = (CKRenderContext *)context->CreateObject(CKCID_RENDERCONTEXT);
    CHECK_BEHAVIOR(dev && dev->GetViewpoint());
    CK3dEntity *orientation = (CK3dEntity *)context->CreateObject(CKCID_3DENTITY, "Orientation");
    CKBehavior *beh = CKBehavior::Cast(context->CreateObject(CKCID_BEHAVIOR));
    CHECK_BEHAVIOR(orientation && beh && beh->InitFromPrototype(prototype) == CK_OK);
    CHECK_BEHAVIOR(beh->SetOwner(level) == CK_OK);
    for (int i = 0; i < prototype->GetInParameterCount(); ++i)
    {
        CKPARAMETER_DESC *desc = prototype->GetInParameterList()[i];
        CKParameterLocal *source = context->CreateCKParameterLocal(desc->Name, desc->Guid);
        CHECK_BEHAVIOR(source && beh->GetInputParameter(i)->SetDirectSource(source) == CK_OK);
        if (desc->DefaultValueString)
            source->SetStringValue(desc->DefaultValueString);
    }
    float distortion = 0.5f;
    CK_ID id = orientation->GetID();
    CHECK_BEHAVIOR(beh->GetInputParameter(0)->GetRealSource()->SetValue(&distortion) == CK_OK);
    CHECK_BEHAVIOR(beh->GetInputParameter(2)->GetRealSource()->SetValue(&id) == CK_OK);

    CKBehaviorContext call;
    call.Context = context;
    call.CurrentLevel = level;
    call.CurrentRenderContext = dev;
    call.Behavior = beh;
    beh->ActivateInput(0, TRUE);
    CHECK_BEHAVIOR(beh->GetFunction() && beh->GetFunction()(call) == CKBR_ACTIVATENEXTFRAME);
    CK3dEntity *sky = (CK3dEntity *)context->GetObjectByNameAndClass("TT_Sky_Entity", CKCID_3DENTITY);
    CHECK_BEHAVIOR(sky && sky->GetCurrentMesh());

    SkyLocal expected;
    memset(&expected, 0, sizeof(expected));
    expected.effect = distortion;
    expected.entity = sky;
    expected.orientation = orientation;
    expected.on = TRUE;
    CKParameterLocal *local = beh->GetLocalParameter(3);
    CHECK_BEHAVIOR(CheckSkyLocal(local, expected));

    // Observe the projection between the registered pre- and post-render callbacks.
    VxRect rect(0, 0, 800, 600);
    dev->SetViewRect(rect);
    VxMatrix projection, drawn;
    projection.Perspective(PI / 2, 1.0f, 1.0f, 100.0f);
    dev->SetProjectionTransformationMatrix(projection);
    CHECK_BEHAVIOR(sky->SetRenderCallBack(RecordProjection, &drawn));
    sky->SetMoveableFlags(sky->GetMoveableFlags() | VX_MOVEABLE_EXTENTSUPTODATE);
    CHECK_BEHAVIOR(sky->Render(dev, CK_RENDER_CLEARVIEWPORT));
    CHECK_BEHAVIOR(sky->RemoveRenderCallBack());
    // Half distortion widens a 90 degree field of view to 135 degrees.
    CHECK_BEHAVIOR(fabsf(drawn[0][0] - (sqrtf(2.0f) - 1.0f)) < 1.0e-6f);
    CHECK_BEHAVIOR(fabsf(drawn[1][1] - drawn[0][0] * 4.0f / 3.0f) < 1.0e-6f);
    CHECK_BEHAVIOR(memcmp(&dev->GetProjectionTransformationMatrix(), &projection, sizeof(projection)) == 0);
    memcpy(expected.projection, &projection, sizeof(expected.projection));
    CHECK_BEHAVIOR(CheckSkyLocal(local, expected));

    CHECK_BEHAVIOR(beh->CallCallbackFunction(CKM_BEHAVIORRESET) == CK_OK);
    memset(&expected, 0, sizeof(expected));
    return CheckSkyLocal(local, expected);
}

int main()
{
    if (CKStartUp() != CK_OK)
        return 2;
    CKPluginInfo *info = CKGet_CK2_3D_PluginInfo(0);
    CKContext *context = NULL;
    CKBehaviorPrototype *prototype = NULL;
    int result = 2;
    if (info && CKCreateContext(&context, NULL, 0, 0) == CK_OK && context &&
        info->m_InitInstanceFct(context) == CK_OK && CreateSkyProto(&prototype) == CK_OK)
        result = CheckSky(context, prototype) ? 0 : 1;
    if (context)
        CKCloseContext(context);
    delete prototype;
    CKShutdown();
    return result;
}
