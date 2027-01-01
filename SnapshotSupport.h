#pragma once

// Optional CK service. A module without the SDK extension has no link
// dependency on a runtime provider.
#if __has_include(<reck2/CKSnapshotManager.h>)
#include <reck2/CKSnapshotManager.h>
#include "CKLent.h"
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

    CKQWORD Version() const { return out ? out->GetBehaviorVersion() : in->GetBehaviorVersion(); }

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

    // One transfer for all of them.
    template<class T, class U, class... Rest> void Field(T& first, U& second, Rest&... rest) {
        unsigned char bytes[Size<T, U, Rest...>()];
        if (out) Copy(bytes, true, first, second, rest...);
        if (Bytes(bytes, sizeof(bytes)) && loading) Copy(bytes, false, first, second, rest...);
    }

private:
    template<class T> static constexpr CKDWORD Size() { return sizeof(T); }
    template<class T, class U, class... Rest> static constexpr CKDWORD Size() { return sizeof(T) + Size<U, Rest...>(); }
    static void Copy(unsigned char*, bool) {}
    template<class T, class... Rest> static void Copy(unsigned char* bytes, bool save, T& live, Rest&... rest) {
        static_assert(!std::is_pointer<T>::value, "record a CK ID instead");
        std::memcpy(save ? static_cast<void*>(bytes) : &live, save ? static_cast<const void*>(&live) : bytes, sizeof(T));
        Copy(bytes + sizeof(T), save, rest...);
    }
};

// Prototypes, each declared by the module whose support asks for it.
const CKGUID TextDisplay(0xf22d010a, 0xf2cd010a);
const CKGUID Calculator(0x4bc209b8, 0x5b3679b0);
const CKGUID Op(0x2d5d6d01, 0x6a353eb0);
const CKGUID Sky(0x36691920, 0x3b261630);
const CKGUID TextureSine(0x9c1208, 0x3a8d779e);

// Only declared local slots are owned. The script layout stays fixed while
// a snapshot is valid, so the load side can go straight to the recorded IDs.
inline CKGUID Prototype(CKBehavior* b) {
    return b && b->IsUsingFunction() ? b->GetPrototypeGuid() : CKGUID();
}
inline bool Is(CKBehavior* b, const CKGUID& prototype) { return Prototype(b) == prototype; }

// The blocks of a support in class-list order, searched for again only after
// an edit of the behaviors.
struct BlockList {
    struct Entry { CK_ID id; CKBehavior* block; };
    CKQWORD version = 0;  // GetBehaviorVersion of the search, which is never zero
    std::vector<Entry> blocks;

    // `mine` may ask only what an edit of the behaviors changes. Whether it searched.
    template<class Mine>
    bool Find(CKContext* ck, CKQWORD now, Mine mine) {
        if (now && version == now) return false;
        blocks.clear();
        const int n = ck->GetObjectsCountByClassID(CKCID_BEHAVIOR);
        const CK_ID* ids = ck->GetObjectsListByClassID(CKCID_BEHAVIOR);
        for (int i = 0; i < n; ++i)
            if (auto* b = static_cast<CKBehavior*>(ck->GetObject(ids[i])); mine(b)) blocks.push_back({ids[i], b});
        version = now;
        return true;
    }
};

// `select` can add conditions on values: it is asked every time.
template<class Mine, class Select, class Visit>
CKSTRING Blocks(CKContext* ck, Archive& io, BlockList& list, Mine mine, Select select, Visit visit) {
    list.Find(ck, io.Version(), mine);
    if (io.out) {
        for (auto [id, b] : list.blocks) {
            if (!select(b)) continue;
            if (!io.Read(id) || !visit(b)) return "cannot save behavior state";
        }
        CK_ID end = 0;
        io.Read(end);
    } else {
        auto at = list.blocks.begin();
        for (;;) {
            CK_ID id;
            if (!io.Read(id)) return "short behavior state";
            if (!id) break;
            while (at != list.blocks.end() && at->id != id) ++at;
            if (at == list.blocks.end() || !select(at->block) || !visit(at->block)) return "incompatible behavior state";
            ++at;
        }
    }
    return io.good ? nullptr : "behavior state exceeds section";
}

template<class Mine, class Visit>
CKSTRING Blocks(CKContext* ck, Archive& io, BlockList& list, Mine mine, Visit visit) {
    return Blocks(ck, io, list, mine, [](CKBehavior*) { return true; }, visit);
}

inline bool PlainBuffer(Archive& io, CKParameter* p) {
    if (!p || !io.Match(p->GetDataSize())) return false;
    const int n = p->GetDataSize();
    if (io.out) return io.good && (io.good = io.out->Write(CKRead<char>(p, FALSE).CStr(), n) != FALSE);  // by hand
    if (io.loading) return io.Bytes(&CKEdit<char>(p, FALSE)[0], n);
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
    CKSTRING Load(CKSnapshotReader& in) override {
        in.OwnStateOnly();
        return Transfer({nullptr, &in, true});
    }

private:
    // Writes only the module's own state and the parameters it owns.
    virtual CKSTRING Transfer(Archive io) = 0;
};

} // namespace ckbb
#else
#define CKBB_SNAPSHOTS 0
#endif
