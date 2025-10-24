#pragma once
#include <atomic>
#include <cstddef>
#include <iostream>
#include <string>
#include <typeinfo>
#include <mutex>
#include <chrono>
#include <iomanip>

struct TimePrinter {
    static std::string now();
};

inline std::string TimePrinter::now() {
    using namespace std::chrono;
    auto tp = system_clock::now();
    auto secs = time_point_cast<seconds>(tp);
    auto ms = duration_cast<milliseconds>(tp - secs).count();
    std::time_t tt = system_clock::to_time_t(tp);
    std::tm local{};
#if defined(_WIN32)
    localtime_s(&local, &tt);
#else
    localtime_r(&tt, &local);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &local);
    char out[48];
    std::snprintf(out, sizeof(out), "%s.%03lld", buf, static_cast<long long>(ms));
    return std::string(out);
}

// Reasoning: templated mixin keeps coupling low—no need to pass names or sizes manually.
template <class T>
class ObjectProfiler {
public:
    ObjectProfiler();
    ~ObjectProfiler();

    static std::string typeName() { return typeid(T).name(); }
    bool isHeap() const { return isHeap_; }

    // Reasoning: per‑type atomic counters provide cheap visibility into lifetime behavior.
    static std::size_t liveCount() { return liveCount_.load(); }
    static std::size_t totalConstructed() { return totalConstructed_.load(); }
    static std::size_t objectSize() { return sizeof(T); }

    static std::mutex& ioMutex() { static std::mutex m; return m; }

    // Reasoning: set a thread‑local flag in operator new; constructor reads it to detect heap allocation.
    static void* operator new(std::size_t sz);
    static void  operator delete(void* p) noexcept;
    static void* operator new(std::size_t sz, const std::nothrow_t&) noexcept;
    static void  operator delete(void* p, const std::nothrow_t&) noexcept;

private:
    static std::atomic<std::size_t> liveCount_;
    static std::atomic<std::size_t> totalConstructed_;
    static thread_local bool tl_newCalled_;
    bool isHeap_ = false; // set in ctor from thread‑local
};

template <class T>
std::atomic<std::size_t> ObjectProfiler<T>::liveCount_{0};

template <class T>
std::atomic<std::size_t> ObjectProfiler<T>::totalConstructed_{0};

template <class T>
thread_local bool ObjectProfiler<T>::tl_newCalled_ = false;

template <class T>
void* ObjectProfiler<T>::operator new(std::size_t sz) {
    tl_newCalled_ = true;               // mark heap path
    return ::operator new(sz);
}

template <class T>
void ObjectProfiler<T>::operator delete(void* p) noexcept {
    ::operator delete(p);
}

template <class T>
void* ObjectProfiler<T>::operator new(std::size_t sz, const std::nothrow_t& nt) noexcept {
    tl_newCalled_ = true;
    return ::operator new(sz, nt);
}

template <class T>
void ObjectProfiler<T>::operator delete(void* p, const std::nothrow_t& nt) noexcept {
    ::operator delete(p, nt);
}

template <class T>
ObjectProfiler<T>::ObjectProfiler() {
    // Reasoning: read and reset the flag so next construction starts clean.
    isHeap_ = tl_newCalled_;
    tl_newCalled_ = false;
    ++totalConstructed_;
    ++liveCount_;
    std::lock_guard lk(ioMutex());
    std::cout << "Object " << typeName()
              << " constructed (live=" << liveCount()
              << ", size=" << objectSize()
              << ", " << (isHeap_ ? "heap" : "stack") << ") "
              << TimePrinter::now() << "\n";
}

template <class T>
ObjectProfiler<T>::~ObjectProfiler() {
    std::lock_guard lk(ioMutex());
    std::cout << "Object " << typeName()
              << " destroyed (live=" << (liveCount_ - 1) << ") "
              << TimePrinter::now() << "\n";
    --liveCount_;
}
