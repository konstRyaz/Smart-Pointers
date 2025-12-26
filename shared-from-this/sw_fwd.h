#pragma once

#include <exception>

class BadWeakPtr : public std::exception {};

template <typename T>
class SharedPtr;

template <typename T>
class WeakPtr;

template <typename T>
class EnableSharedFromThis;

struct ControlBlockBase {
    size_t strong = 1;
    size_t weak = 0;
    bool being_deleted = false;
    virtual void DeleteObject() noexcept = 0;
    virtual ~ControlBlockBase() = default;
};

template <typename U>
struct ControlBlockPtr : ControlBlockBase {
    U* p;
    explicit ControlBlockPtr(U* q) : p(q) {
    }
    void DeleteObject() noexcept override {
        delete p;
    }
};

template <typename U>
struct ControlBlockInplace : ControlBlockBase {
    alignas(U) unsigned char storage[sizeof(U)];
    U* Get() noexcept {
        return reinterpret_cast<U*>(storage);
    }
    template <typename... Args>
    explicit ControlBlockInplace(Args&&... args) {
        ::new (static_cast<void*>(storage)) U(std::forward<Args>(args)...);
    }
    void DeleteObject() noexcept override {
        Get()->~U();
    }
};