#ifndef CKLENT_H
#define CKLENT_H

// Addresses of script state, lent to a block for as long as a handle lives. A handle can be dereferenced (*, ->, []) and
// tested, and nothing else: it is not copied, not moved and not turned into a pointer, so a block cannot keep the address.
//
//   auto state = CKWriteLocal<State>(beh, 0);              State *state = (State *)beh->GetLocalParameterWriteDataPtr(0);
//   auto name = CKReadInput<char>(beh, 1);                 CKSTRING name = (CKSTRING)beh->GetInputParameterReadDataPtr(1);
//   int layer = *CKRead<int>(param);                       int layer = *(int *)param->GetReadDataPtr();
//
// Each form makes exactly the call of CK it stands for. CKRead gives const. CKEdit is the same call, for the few blocks that
// write through what CK gave them for reading. tools/lent-addresses/convert.py of reCK2 rewrites the old forms to these.
//
// With CK2 this is all there is. A runtime that wants to know of the writes declares CKLend itself (CK_LENDS).

#include <cstddef>
#include <cstring>
#include <type_traits>

#if !defined(CK_LENDS)
enum class CKLoan { Read, Edit, Write };

struct CKLend {
    template <class P, class... A>
    static void *Parameter(P *p, CKLoan how, A... update) {
        if constexpr (sizeof...(A) == 0 && std::is_same_v<P, CKParameterIn>) return p->GetReadDataPtr();
        else return how == CKLoan::Write ? p->GetWriteDataPtr() : p->GetReadDataPtr(update...);
    }
    template <class B>
    static void *Input(B *b, CKLoan, int i) { return b->GetInputParameterReadDataPtr(i); }
    template <class B>
    static void *Output(B *b, CKLoan, int i) { return b->GetOutputParameterWriteDataPtr(i); }
    template <class B>
    static void *Local(B *b, CKLoan how, int i) {
        return how == CKLoan::Write ? b->GetLocalParameterWriteDataPtr(i) : b->GetLocalParameterReadDataPtr(i);
    }
};
#endif

template <class T>
class CKLent {
    T *const at_ = nullptr;
#if defined(CK_COUNT_LENDS)
    int *const count_ = nullptr;  // of the handles alive in the world: a snapshot is refused while there is one

    CKLent(T *at, int *count) : at_(at), count_(count) { if (count_) ++*count_; }
    CKLent Other(T *at) const { return CKLent(at, count_); }

public:
    template <class Of>
    CKLent(Of *of, void *at) : CKLent(static_cast<T *>(at), CKLend::Count(of)) {}
    ~CKLent() { if (count_) --*count_; }
#else
    explicit CKLent(T *at) : at_(at) {}
    static CKLent Other(T *at) { return CKLent(at); }

public:
    template <class Of>
    CKLent(Of *, void *at) : at_(static_cast<T *>(at)) {}
#endif
    CKLent() = default;  // no address
    CKLent(const CKLent &) = delete;
    CKLent &operator=(const CKLent &) = delete;
    static void *operator new(std::size_t) = delete;
    static void *operator new[](std::size_t) = delete;

    // The same where there is an address; where there is none, `none`.
    CKLent Or(T *none) && { return Other(at_ ? at_ : none); }
    // The same if the value passes the test; else no address.
    template <class Test>
    CKLent If(Test passes) && { return Other(at_ && passes(*at_) ? at_ : nullptr); }

    explicit operator bool() const { return at_ != nullptr; }
    T &operator*() const { return *at_; }
    T *operator->() const { return at_; }
    T &operator[](std::ptrdiff_t i) const { return at_[i]; }

    void Write(const void *from, std::size_t bytes, std::size_t to = 0) const {
        static_assert(!std::is_const_v<T>, "lent for reading");
        std::memmove(at_ + to, from, bytes);
    }

    // A text, or bytes, for a function that reads them; `none` where there is none. The one way to a pointer, and to a const
    // one: for the call it stands in, not to be stored.
    const char *CStr(const char *none = nullptr) const {
        static_assert(std::is_same_v<std::remove_const_t<T>, char>, "no text");
        return at_ ? at_ : none;
    }
};

template <class T, class P, class... A>
CKLent<const T> CKRead(P *p, A... update) { return {p, CKLend::Parameter(p, CKLoan::Read, update...)}; }
template <class T, class P, class... A>
CKLent<T> CKEdit(P *p, A... update) { return {p, CKLend::Parameter(p, CKLoan::Edit, update...)}; }
template <class T, class P>
CKLent<T> CKWrite(P *p) { return {p, CKLend::Parameter(p, CKLoan::Write)}; }

template <class T, class B>
CKLent<const T> CKReadInput(B *b, int i) { return {b, CKLend::Input(b, CKLoan::Read, i)}; }
template <class T, class B>
CKLent<T> CKEditInput(B *b, int i) { return {b, CKLend::Input(b, CKLoan::Edit, i)}; }
template <class T, class B>
CKLent<T> CKWriteOutput(B *b, int i) { return {b, CKLend::Output(b, CKLoan::Write, i)}; }
template <class T, class B>
CKLent<const T> CKReadLocal(B *b, int i) { return {b, CKLend::Local(b, CKLoan::Read, i)}; }
template <class T, class B>
CKLent<T> CKEditLocal(B *b, int i) { return {b, CKLend::Local(b, CKLoan::Edit, i)}; }
template <class T, class B>
CKLent<T> CKWriteLocal(B *b, int i) { return {b, CKLend::Local(b, CKLoan::Write, i)}; }

#endif
