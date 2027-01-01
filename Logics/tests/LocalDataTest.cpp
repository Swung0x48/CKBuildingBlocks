#include "../../tests/BehaviorTest.h"
#include <stddef.h>
#include <string.h>
#include "../../CKLent.h"

// A handle cannot be kept, and what was lent for reading cannot be written.
static_assert(!std::is_copy_constructible_v<CKLent<int>> && !std::is_move_constructible_v<CKLent<int>>);
static_assert(!std::is_copy_assignable_v<CKLent<int>> && !std::is_move_assignable_v<CKLent<int>>);
static_assert(!std::is_convertible_v<CKLent<int>, int *> && !std::is_constructible_v<int *, CKLent<int>>);
static_assert(std::is_assignable_v<decltype(*std::declval<CKLent<int>>()), int>);
static_assert(!std::is_assignable_v<decltype(*std::declval<CKLent<const int>>()), int>);

CKERROR CreateCalculatorProto(CKBehaviorPrototype **);
CKERROR CreateDoOperaProto(CKBehaviorPrototype **);

static void TestOperation(CKContext *, CKParameterOut *, CKParameterIn *, CKParameterIn *)
{
}

struct OperationRecord
{
    CK_PARAMETEROPERATION function;
    CKBOOL swap;
};

static CKBehavior *CreateBehavior(CKContext *context, CKERROR (*create)(CKBehaviorPrototype **))
{
    CKBehaviorPrototype *prototype = NULL;
    if (create(&prototype) != CK_OK)
        return NULL;
    CKBehavior *behavior = static_cast<CKBehavior *>(context->CreateObject(CKCID_BEHAVIOR));
    const bool ready = behavior && behavior->InitFromPrototype(prototype) == CK_OK;
    delete prototype;
    return ready ? behavior : NULL;
}

static bool CheckLocal(CKBehavior *behavior, int index, CKBOOL swap)
{
    CHECK_BEHAVIOR(behavior->CallCallbackFunction(CKM_BEHAVIORLOAD) == CK_OK);
    CKParameterLocal *local = behavior->GetLocalParameter(index);
    CHECK_BEHAVIOR(local && local->GetDataSize() > 0);
    const unsigned char *bytes = static_cast<const unsigned char *>(local->GetReadDataPtr());
    const size_t size = static_cast<size_t>(local->GetDataSize());
    CHECK_BEHAVIOR(bytes);

    size_t first = 0;
    if (index == 0)
    {
        CHECK_BEHAVIOR(size == sizeof(OperationRecord));
        OperationRecord record;
        memcpy(&record, bytes, sizeof(record));
        CHECK_BEHAVIOR(record.function == TestOperation);
        CHECK_BEHAVIOR(record.swap == swap);
        first = offsetof(OperationRecord, swap) + sizeof(record.swap);
    }
    for (size_t i = first; i < size; ++i)
    {
        if (bytes[i] != 0)
        {
            fprintf(stderr, "Unexpected byte at offset %zu of local %d\n", i, index);
            return false;
        }
    }
    return true;
}

static bool TestLocalData(CKContext *&context)
{
    CKBehavior *calculator = CreateBehavior(context, CreateCalculatorProto);
    CHECK_BEHAVIOR(calculator && CheckLocal(calculator, 1, FALSE));

    CKBehavior *op = CreateBehavior(context, CreateDoOperaProto);
    CHECK_BEHAVIOR(op && op->GetInputParameter(0) && op->GetInputParameter(1));
    int high = 0x5cb71a3e;
    int low = 0x10163752;
    CKGUID guid(high, low);
    CKParameterManager *manager = context->GetParameterManager();
    manager->RegisterOperationType(guid, (CKSTRING)"Test vector and float");
    CHECK_BEHAVIOR(manager->RegisterOperationFunction(guid, CKPGUID_FLOAT, CKPGUID_VECTOR, CKPGUID_FLOAT,
                                                      TestOperation) == CK_OK);
    op->SetLocalParameterValue(1, &high);
    op->SetLocalParameterValue(2, &low);
    op->GetInputParameter(0)->SetGUID(CKPGUID_VECTOR);
    CHECK_BEHAVIOR(CheckLocal(op, 0, FALSE));

    // Reload with reversed types. The serialized local still has the old swap flag.
    op->GetInputParameter(0)->SetGUID(CKPGUID_FLOAT);
    op->GetInputParameter(1)->SetGUID(CKPGUID_VECTOR);
    CHECK_BEHAVIOR(CheckLocal(op, 0, TRUE));
    return true;
}

int main()
{
    return RunBehaviorTest(TestLocalData);
}
