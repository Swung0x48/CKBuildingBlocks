//////////////////////////////////
//////////////////////////////////
//
//        TT_SplitString
//
//////////////////////////////////
//////////////////////////////////
#include "CKAll.h"
#include "ToolboxGuids.h"

#include <string.h>
#include "../../CKLent.h"

CKObjectDeclaration *FillBehaviorTTSplitStringDecl();
CKERROR CreateTTSplitStringProto(CKBehaviorPrototype **pproto);
int TTSplitString(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorTTSplitStringDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("TT_SplitString");
    od->SetDescription("Split a string into Sub-Elements.");
    od->SetCategory("TT Toolbox/Logic");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x5ae74e2f, 0x799c49b5));
    od->SetAuthorGuid(TERRATOOLS_GUID);
    od->SetAuthorName("Terratools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateTTSplitStringProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);
    return od;
}

CKERROR CreateTTSplitStringProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("TT_SplitString");
    if (!proto) return CKERR_OUTOFMEMORY;

    proto->DeclareInput("In");

    proto->DeclareOutput("Out");

    proto->DeclareInParameter("Text", CKPGUID_STRING);
    proto->DeclareInParameter("Delimiter", CKPGUID_STRING);

    proto->DeclareOutParameter("Elements Found", CKPGUID_INT);

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(TTSplitString);

    proto->SetBehaviorFlags(CKBEHAVIOR_VARIABLEPARAMETEROUTPUTS);

    *pproto = proto;
    return CK_OK;
}

int TTSplitString(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;

    beh->ActivateInput(0, FALSE);
    beh->ActivateOutput(0, TRUE);

    auto text = CKReadInput<char>(beh, 0);  // by hand
    if (!text)
        return CKBR_OK;

    const char *str = text.CStr();
    auto given = CKReadInput<char>(beh, 1);  // by hand
    const char *delim = given && *given != '\0' ? given.CStr() : " ";

    size_t delimLen = strlen(delim);
    int elements = 0;

    for (const char *p = strstr(str, delim); p != NULL; p = strstr(&p[delimLen], delim))
    {
        if (p != str)
        {
            CKParameterOut *pout = beh->GetOutputParameter(++elements);
            if (!pout)
                break;
            size_t sz = p - str;
            if (sz != 0)
            {
                char *token = new char[sz + 1];
                if (!token)
                    break;
                memcpy(token, str, sz);
                token[sz] = '\0';
                pout->SetStringValue(token);
                delete[] token;
            }
        }
        str = &p[delimLen];
    }

    size_t remains = strlen(str);
    if (remains != 0)
    {
        CKParameterOut *pout = beh->GetOutputParameter(++elements);
        if (pout)
        {
            char *token = new char[remains + 1];
            if (token)
            {
                memcpy(token, str, remains);
                token[remains] = '\0';
                pout->SetStringValue(token);
                delete[] token;
            }
        }
    }

    beh->SetOutputParameterValue(0, &elements);
    return CKBR_OK;
}
