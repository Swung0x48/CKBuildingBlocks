#pragma once
#include "SnapshotSupport.h"

#if CKBB_SNAPSHOTS
namespace ckbb {

// One section for behavior locals in modules without a CK manager.
class Locals : public Support {
public:
    explicit Locals(CKContext* context) : context_(context) {}
    CKBOOL Owns(CKParameter* p) const override {
        auto* b = Owner(p);
        const CKGUID prototype = Prototype(b);
        const int logic = LogicSlot(prototype), slot = logic >= 0 ? logic : GravitySlot(prototype);
        return slot >= 0 && b->GetLocalParameter(slot) == p;
    }

private:
    CKContext* context_;
    BlockList logic_, gravity_;
    // The local each module owns in a block of this prototype. -1: none.
    static int LogicSlot(const CKGUID& prototype);
    static int GravitySlot(const CKGUID& prototype);
    CKSTRING Logic(Archive&);
    CKSTRING Gravity(Archive&);

    CKSTRING Transfer(Archive io) override {
        if (auto error = Logic(io)) return error;
        return Gravity(io);
    }
};

} // namespace ckbb
#endif
