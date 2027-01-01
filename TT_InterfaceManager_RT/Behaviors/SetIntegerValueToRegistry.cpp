/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//		   TT Set Integer Value To Registry
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"
#include "InterfaceManager.h"
#include "RegistryUtils.h"
#include "../../CKLent.h"

CKObjectDeclaration *FillBehaviorSetIntegerValueToRegistryDecl();
CKERROR CreateSetIntegerValueToRegistryProto(CKBehaviorPrototype **pproto);
int SetIntegerValueToRegistry(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorSetIntegerValueToRegistryDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("TT Set Integer Value To Registry");
    od->SetDescription("Writes an integer value to the registry");
    od->SetCategory("TT InterfaceManager/Registry");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x175c07d1, 0x1d235544));
    od->SetAuthorGuid(TERRATOOLS_GUID);
    od->SetAuthorName("Terratools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateSetIntegerValueToRegistryProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    return od;
}

CKERROR CreateSetIntegerValueToRegistryProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("TT Set Integer Value To Registry");
    if (!proto) return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("OK");
    proto->DeclareOutput("FAILED");

    proto->DeclareInParameter("Integer Value ", CKPGUID_INT);
    proto->DeclareInParameter("RegKey  ...\\..\\", CKPGUID_STRING);
    proto->DeclareInParameter("Value Name", CKPGUID_STRING);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(SetIntegerValueToRegistry);

    *pproto = proto;
    return CK_OK;
}

int SetIntegerValueToRegistry(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    CKContext *context = behcontext.Context;

    int value;
    beh->GetInputParameterValue(0, &value);
    auto regKey = CKReadInput<char>(beh, 1);
    auto valueName = CKReadInput<char>(beh, 2);

    InterfaceManager *man = InterfaceManager::GetManager(context);
    if (!man)
    {
        context->OutputToConsoleExBeep("TT_SetIntegerValueToRegistry: im==NULL.");
        beh->ActivateOutput(1);
        return CKBR_OK;
    }

    CGameInfo *gameInfo = man->GetGameInfo();
    if (!gameInfo)
    {
        context->OutputToConsoleExBeep("TT_SetIntegerValueToRegistry: System was not sent by the TT player");
        beh->ActivateOutput(1);
        return CKBR_OK;
    }

    char buffer[512];
    if (strlen(gameInfo->regSubkey) + strlen(regKey.CStr()) >= sizeof(buffer))
    {
        context->OutputToConsoleExBeep("TT_SetIntegerValueToRegistry: registry path too long");
        beh->ActivateOutput(1);
        return CKBR_OK;
    }
    strcpy(buffer, gameInfo->regSubkey);
    strcat(buffer, regKey.CStr());

    if (!TTWriteRegistryInteger(gameInfo->registryRoot, buffer, valueName.CStr(), value, TTRegistryFile(context)))
    {
        context->OutputToConsoleExBeep("TT_SetIntegerValueToRegistry: Failed to set %s %d", valueName.CStr(), value);
        beh->ActivateOutput(1);
        return CKBR_OK;
    }

    beh->ActivateOutput(0);
    return CKBR_OK;
}
