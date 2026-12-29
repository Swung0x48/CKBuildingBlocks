#ifndef POSITIONBEHAVIORTEST_H
#define POSITIONBEHAVIORTEST_H

#include "BehaviorTest.h"
#include "RCKRenderObject.h"
#include "RCK3dEntity.h"
#include "RCK3dObject.h"
#include "VxFPUControlWord.h"

void SetProcessorSpecific_FunctionsPtr();

static bool BindPositionBehavior(CKBehaviorContext &call, CKBehaviorPrototype *prototype,
                                 CK3dEntity *target, CK3dEntity *object)
{
    CKContext *context = call.Context;
    CKBehavior *behavior = CKBehavior::Cast(context->CreateObject(CKCID_BEHAVIOR));
    CHECK_BEHAVIOR(behavior && behavior->InitFromPrototype(prototype) == CK_OK);
    CHECK_BEHAVIOR(behavior->SetOwner(target, FALSE) == CK_OK);
    for (int i = 0; i < prototype->GetInParameterCount(); ++i)
    {
        CKPARAMETER_DESC *desc = prototype->GetInParameterList()[i];
        CKParameterLocal *source = context->CreateCKParameterLocal(desc->Name, desc->Guid);
        CHECK_BEHAVIOR(source && behavior->GetInputParameter(i)->SetDirectSource(source) == CK_OK);
        if (desc->DefaultValueString)
            source->SetStringValue(desc->DefaultValueString);
    }
    CK_ID id = object->GetID();
    CHECK_BEHAVIOR(behavior->GetInputParameter(0)->GetRealSource()->SetValue(&id) == CK_OK);
    call.Behavior = behavior;
    behavior->ActivateInput(0, TRUE);
    return true;
}

static int RunPositionBehaviorTest(CKERROR (*create)(CKBehaviorPrototype **),
                                   bool (*test)(CKBehaviorContext &, CK3dEntity *, CK3dEntity *))
{
    SetProcessorSpecific_FunctionsPtr();
    if (CKStartUp() != CK_OK)
        return 2;
    CKCLASSREGISTERCID(RCKRenderObject, CKCID_BEOBJECT);
    CKCLASSREGISTERCID(RCK3dEntity, CKCID_RENDEROBJECT);
    CKCLASSREGISTERCID(RCK3dObject, CKCID_3DENTITY);
    CKBuildClassHierarchyTable();

    CKContext *context = NULL;
    CKBehaviorPrototype *prototype = NULL;
    int result = 2;
    if (CKCreateContext(&context, NULL, 0, 0) == CK_OK && context && create(&prototype) == CK_OK)
    {
        CKBehaviorContext call;
        call.Context = context;
        CK3dEntity *target = CK3dEntity::Cast(context->CreateObject(CKCID_3DOBJECT, "Target"));
        CK3dEntity *object = CK3dEntity::Cast(context->CreateObject(CKCID_3DOBJECT, "Object"));
        const XWORD saved = VxGetFPUControlWord();
        VxSetFPUControlWord(0x037f);
        if (target && object && BindPositionBehavior(call, prototype, target, object))
            result = test(call, target, object) ? 0 : 1;
        VxSetFPUControlWord(saved);
    }
    if (context)
        CKCloseContext(context);
    delete prototype;
    CKShutdown();
    return result;
}

#endif // POSITIONBEHAVIORTEST_H
