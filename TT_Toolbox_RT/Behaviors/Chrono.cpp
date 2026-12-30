/////////////////////////////
/////////////////////////////
//
//        TT_Chrono
//
/////////////////////////////
/////////////////////////////
#include "CKAll.h"
#include "ToolboxClock.h"
#include "ToolboxGuids.h"

CKObjectDeclaration *FillBehaviorTTChronoDecl();
CKERROR CreateTTChronoProto(CKBehaviorPrototype **pproto);
int TTChrono(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorTTChronoDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("TT_Chrono");
    od->SetDescription("Chronometer (ON=Start, OFF=Stop).");
    od->SetCategory("TT Toolbox/Logic");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x325d722d, 0x3d9e16e9));
    od->SetAuthorGuid(TERRATOOLS_GUID);
    od->SetAuthorName("Virtools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateTTChronoProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    return od;
}

CKERROR CreateTTChronoProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("TT_Chrono");
    if (!proto) return CKERR_OUTOFMEMORY;

    proto->DeclareInput("On");
    proto->DeclareInput("Stop");
    proto->DeclareInput("Off");

    proto->DeclareOutput("Exit On");
    proto->DeclareOutput("Exit Stop");
    proto->DeclareOutput("Exit Off");

    proto->DeclareOutParameter("Elapsed Time", CKPGUID_TIME, "0m 0s 0ms");

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(TTChrono);

    *pproto = proto;
    return CK_OK;
}



int TTChrono(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    float elapsed = 0.0f;

    if (beh->IsInputActive(0))
    {
        auto* settings = ToolboxClock::Get(beh->GetCKContext());
        if (!settings) return CKBR_OWNERERROR;
        beh->ActivateInput(0, FALSE);
        beh->ActivateOutput(0, TRUE);
        if (settings->chronoOn)
        {
            settings->chronoOn = FALSE;
            return CKBR_ACTIVATENEXTFRAME;
        }
        beh->SetOutputParameterValue(0, &elapsed);
    }

    if (beh->IsInputActive(2))
    {
        beh->ActivateInput(2, FALSE);
        beh->ActivateOutput(2, TRUE);
        return CKBR_OK;
    }

    if (beh->IsInputActive(1))
    {
        auto* settings = ToolboxClock::Get(beh->GetCKContext());
        if (!settings) return CKBR_OWNERERROR;
        beh->ActivateInput(1, FALSE);
        beh->ActivateOutput(1, TRUE);
        settings->chronoOn = TRUE;
        return CKBR_OK;
    }

    if (!behcontext.TimeManager)
        return CKBR_OWNERERROR;

    beh->GetOutputParameterValue(0, &elapsed);
    // The retail block reads CKTimeManager's unscaled, unclamped frame delta.
    elapsed += behcontext.TimeManager->GetLastDeltaTimeFree();
    beh->SetOutputParameterValue(0, &elapsed);

    return CKBR_ACTIVATENEXTFRAME;
}
