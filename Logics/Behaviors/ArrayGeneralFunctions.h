/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//		              Array General Functions
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

CKERROR ArrayLineOutputCallBack(const CKBehaviorContext &behcontext);

void ReadInputParameters(CKDataArray *array, int row, CKBehavior *beh, int firstinputindex);

// The value to look for, as CKDataArray takes it. It wants the address of a text or a parameter's value: of a copy, since
// the parameter's own is lent for a moment only.
struct ArrayKey
{
    CKUINTPTR value;
    XArray<char> copy;

    ArrayKey() : value(0) {}
    void Copy(const char *from, int size)
    {
        copy.Resize(size);
        if (size > 0)
            memcpy(copy.Begin(), from, size);
        value = (CKUINTPTR)copy.Begin();
    }
    operator CKUINTPTR() const { return value; }
};

int GetInputValue(CKDataArray *array, CKBehavior *beh, int column, int pindex, ArrayKey &key);

void WriteOutputParameters(CKDataArray *array, const CKDataRow *it, CKBehavior *beh, int firstoutputindex);

void CreateInputParameter(CKDataArray *array, CKBehavior *beh, int c, int pos, const char *pname = NULL);
void CreateOutputParameter(CKDataArray *array, CKBehavior *beh, int c, int pos, const char *pname = NULL);

void CreateInputParameters(CKDataArray *array, CKBehavior *beh, int firstoutputindex);
void CreateOutputParameters(CKDataArray *array, CKBehavior *beh, int firstoutputindex);
