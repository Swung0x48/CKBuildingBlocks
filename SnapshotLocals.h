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
    BlockList calculators_, operations_, gravity_;
    // Of an Op: whether it has a function. Never the function itself, which Op binds at load or edit.
    struct Binding {
        CK_ID id;
        CKBOOL bound, swap;
        bool operator==(const Binding& o) const { return id == o.id && bound == o.bound && swap == o.swap; }
    };
    std::vector<CKParameter*> functions_;   // the local of each of operations_ that has it
    std::vector<Binding> bindings_, saved_;
    // The local each module owns in a block of this prototype. -1: none.
    static int LogicSlot(const CKGUID& prototype);
    static int GravitySlot(const CKGUID& prototype);
    CKSTRING Operations(Archive&);
    CKSTRING Logic(Archive&);
    CKSTRING Gravity(Archive&);

    CKSTRING Transfer(Archive io) override {
        if (auto error = Logic(io)) return error;
        return Gravity(io);
    }
};

} // namespace ckbb
#endif
