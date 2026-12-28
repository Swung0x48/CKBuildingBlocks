#include "CKAll.h"
#include <cstddef>
#include <cstdio>

CKERROR CreateCalculatorProto(CKBehaviorPrototype **);
CKERROR CreateDoOperaProto(CKBehaviorPrototype **);

static bool CheckLocal(CKContext *context, CKERROR (*create)(CKBehaviorPrototype **),
                       int index, size_t first) {
    CKBehaviorPrototype *prototype = nullptr;
    if (create(&prototype) != CK_OK) return false;
    auto *behavior = static_cast<CKBehavior *>(context->CreateObject(CKCID_BEHAVIOR));
    bool ready = behavior && behavior->InitFromPrototype(prototype) == CK_OK;
    delete prototype;
    if (!ready || behavior->CallCallbackFunction(CKM_BEHAVIORLOAD) != CK_OK) return false;
    CKParameterLocal *local = behavior->GetLocalParameter(index);
    if (!local || local->GetDataSize() <= 0) return false;
    const auto *bytes = static_cast<const unsigned char *>(local->GetReadDataPtr());
    const auto size = static_cast<size_t>(local->GetDataSize());
    if (!bytes || first > size) return false;
    for (size_t i = first; i < size; ++i) {
        if (bytes[i] != 0) {
            std::fprintf(stderr, "Unexpected byte at offset %zu of local %d\n", i, index);
            return false;
        }
    }
    return true;
}

int main() {
    if (CKStartUp() != CK_OK) return 2;
    CKContext *context = nullptr;
    if (CKCreateContext(&context, nullptr, 0, 0) != CK_OK || !context) return 2;
    // Calculator starts with no nodes. Op stores a function pointer and a
    // swap flag. Only the bytes after those two fields must be zero.
    bool calculator = CheckLocal(context, CreateCalculatorProto, 1, 0);
    bool op = CheckLocal(context, CreateDoOperaProto, 0, sizeof(CK_PARAMETEROPERATION) + sizeof(CKBOOL));
    CKCloseContext(context);
    CKShutdown();
    return calculator && op ? 0 : 1;
}
