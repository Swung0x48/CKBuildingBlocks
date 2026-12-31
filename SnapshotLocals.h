#pragma once
#include "SnapshotSupport.h"

#if CKBB_SNAPSHOTS
namespace ckbb {

// One section for behavior locals in modules without a CK manager.
class Locals : public Support {
public:
    explicit Locals(CKContext* context) : context_(context) {}
    CKBOOL Owns(CKParameter* p) const override {
        return LogicOwns(p) || GravityOwns(p);
    }

private:
    CKContext* context_;
    BlockList logic_, gravity_;
    static bool LogicOwns(CKParameter*);
    static bool GravityOwns(CKParameter*);
    CKSTRING Logic(Archive&);
    CKSTRING Gravity(Archive&);

    CKSTRING Transfer(Archive io) override {
        if (auto error = Logic(io)) return error;
        return Gravity(io);
    }
};

} // namespace ckbb
#endif
