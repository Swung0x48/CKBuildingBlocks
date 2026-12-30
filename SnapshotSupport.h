#pragma once

// Optional CK service. A module without the SDK extension has no link
// dependency on a runtime provider.
#if __has_include(<reck2/CKSnapshotManager.h>)
#include <reck2/CKSnapshotManager.h>
#include <cstring>
#include <type_traits>
#include <vector>
#define CKBB_SNAPSHOTS 1

namespace ckbb {

inline CKBehavior* Owner(CKParameter* p) {
    auto* o = p->GetOwner();
    return o && o->GetClassID() == CKCID_BEHAVIOR ? static_cast<CKBehavior*>(o) : nullptr;
}

struct Archive {
    CKSnapshotWriter* out;
    CKSnapshotReader* in;
    bool loading;
    bool good = true;

    bool Bytes(void* at, CKDWORD n) {
        if (!good) return false;
        good = out ? out->Write(at, n) != FALSE : in->Read(at, n) != FALSE;
        return good;
    }

    // Transfer only into temporaries. Check never writes a live object.
    template<class T> bool Read(T& value) {
        static_assert(!std::is_pointer<T>::value, "record a CK ID instead");
        return Bytes(&value, sizeof(value));
    }

    template<class T> bool Match(T live) {
        T saved = live;
        return Read(saved) && saved == live;
    }

    template<class T> void Field(T& live) {
        if (out || loading) Read(live);
        else {
            T scratch;
            Read(scratch);
        }
    }

    template<class T, class... Rest> void Field(T& first, Rest&... rest) {
        Field(first);
        Field(rest...);
    }
};

// Only declared local slots are owned. The script layout stays fixed while
// a snapshot is valid, so the load side can go straight to the recorded IDs.
inline bool Is(CKBehavior* b, const char* name) {
    if (!b || !b->IsUsingFunction()) return false;
    const auto* n = b->GetPrototypeName();
    return n && !std::strcmp(n, name);
}

template<class Select, class Visit>
CKSTRING Blocks(CKContext* ck, Archive& io, Select select, Visit visit) {
    if (io.out) {
        const int n = ck->GetObjectsCountByClassID(CKCID_BEHAVIOR);
        const CK_ID* ids = ck->GetObjectsListByClassID(CKCID_BEHAVIOR);
        for (int i = 0; i < n; ++i) {
            auto* b = static_cast<CKBehavior*>(ck->GetObject(ids[i]));
            if (!select(b)) continue;
            CK_ID id = ids[i];
            if (!io.Read(id) || !visit(b)) return "cannot save behavior state";
        }
        CK_ID end = 0;
        io.Read(end);
    } else {
        for (;;) {
            CK_ID id;
            if (!io.Read(id)) return "short behavior state";
            if (!id) break;
            auto* b = CKBehavior::Cast(ck->GetObject(id));
            if (!b || !select(b) || !visit(b)) return "incompatible behavior state";
        }
    }
    return io.good ? nullptr : "behavior state exceeds section";
}

inline bool PlainBuffer(Archive& io, CKParameter* p) {
    if (!p || !io.Match(p->GetDataSize())) return false;
    const int n = p->GetDataSize();
    if (io.out || io.loading) return io.Bytes(p->GetReadDataPtr(FALSE), n);
    std::vector<unsigned char> scratch(n);
    return io.Bytes(scratch.data(), n);
}

class Support : public CKSnapshotSupport {
public:
    CKSTRING Save(CKSnapshotWriter& out) const override {
        return const_cast<Support*>(this)->Transfer({&out, nullptr, false});
    }
    CKSTRING Check(CKSnapshotReader& in) const override {
        return const_cast<Support*>(this)->Transfer({nullptr, &in, false});
    }
    CKSTRING Load(CKSnapshotReader& in) override { return Transfer({nullptr, &in, true}); }

private:
    virtual CKSTRING Transfer(Archive io) = 0;
};

} // namespace ckbb
#else
#define CKBB_SNAPSHOTS 0
#endif
