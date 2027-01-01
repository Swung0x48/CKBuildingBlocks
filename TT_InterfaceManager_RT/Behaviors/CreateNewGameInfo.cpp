/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//		        TT Create new GameInfo
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"
#include "InterfaceManager.h"
#include "../../CKLent.h"

CKObjectDeclaration *FillBehaviorCreateNewGameInfoDecl();
CKERROR CreateCreateNewGameInfoProto(CKBehaviorPrototype **pproto);
int CreateNewGameInfo(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorCreateNewGameInfoDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("TT Create new GameInfo");
    od->SetDescription("Creates new GameInfo");
    od->SetCategory("TT InterfaceManager/General");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0xa8b6c27, 0x402b43b4));
    od->SetAuthorGuid(TERRATOOLS_GUID);
    od->SetAuthorName("Terratools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateCreateNewGameInfoProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    return od;
}

CKERROR CreateCreateNewGameInfoProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("TT Create new GameInfo");
    if (!proto)
        return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("Out");

    proto->DeclareInParameter("Registry Path", CKPGUID_STRING);

    proto->DeclareOutParameter("Address of GameInfo (hex)", CKPGUID_INT);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(CreateNewGameInfo);

    *pproto = proto;
    return CK_OK;
}

int CreateNewGameInfo(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    CKContext *context = behcontext.Context;

    auto path = CKReadInput<char>(beh, 0);

    InterfaceManager *man = InterfaceManager::GetManager(context);
    if (!man)
    {
        context->OutputToConsoleExBeep("CreateNewGameInfo: im == NULL");
        CGameInfo *gameInfo = NULL;
        beh->SetOutputParameterValue(0, &gameInfo, sizeof(CGameInfo *));
        beh->ActivateOutput(0);
        return CKBR_OK;
    }

    CGameInfo *gameInfo = man->GetGameInfo();
    if (gameInfo)
    {
        // Retail TT_CreateNewGameInfo (0x10003F40) leaves the address output untouched
        // when a game info already exists.
        beh->ActivateOutput(0);
        return CKBR_OK;
    }

    gameInfo = new CGameInfo(path ? path.CStr() : man->GetDefaultRegistryPath());
    man->SetGameInfo(gameInfo);

    beh->SetOutputParameterValue(0, &gameInfo, sizeof(CGameInfo *));
    beh->ActivateOutput(0);
    return CKBR_OK;
}
