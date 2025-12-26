#pragma once

#include "sw_fwd.h"  // Forward declaration

#include <cstddef>  // std::nullptr_t

#include <utility>
#include <new>
#include <type_traits>

struct ControlBlockBase {
    size_t strong = 1;
    size_t weak = 0;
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

// https://en.cppreference.com/w/cpp/memory/shared_ptr
template <typename T>
class SharedPtr {
    template <typename U>
    friend class WeakPtr;

    template <typename>
    friend class SharedPtr;
    template <typename U, typename... A>
    friend SharedPtr<U> MakeShared(A&&...);

    T* ptr_;
    struct ControlBlockBase* ctrl_ = nullptr;

public:
    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Constructors

    SharedPtr() noexcept : ptr_(nullptr), ctrl_(nullptr) {
    }

    SharedPtr(std::nullptr_t) noexcept : ptr_(nullptr), ctrl_(nullptr) {
    }

    template <class Y, class = std::enable_if_t<std::is_convertible_v<Y*, T*>>>
    explicit SharedPtr(Y* ptr) : ptr_(ptr) {
        ctrl_ = ptr ? static_cast<ControlBlockBase*>(new ControlBlockPtr<Y>(ptr)) : nullptr;
    }

    SharedPtr(const SharedPtr& other) noexcept : ptr_(other.ptr_), ctrl_(other.ctrl_) {
        if (ctrl_) {
            ++(ctrl_->strong);
        }
    }

    SharedPtr(SharedPtr&& other) noexcept : ptr_(other.ptr_), ctrl_(other.ctrl_) {
        other.ptr_ = nullptr;
        other.ctrl_ = nullptr;
    }

    template <class Y, class = std::enable_if_t<std::is_convertible_v<Y*, T*>>>
    SharedPtr(const SharedPtr<Y>& other) noexcept : ptr_(other.ptr_), ctrl_(other.ctrl_) {
        if (ctrl_) {
            ++(ctrl_->strong);
        }
    }

    // Aliasing constructor
    // #8 from https://en.cppreference.com/w/cpp/memory/shared_ptr/shared_ptr
    template <typename Y>
    SharedPtr(const SharedPtr<Y>& other, T* ptr) noexcept
        : ptr_(other.ctrl_ ? ptr : nullptr), ctrl_(other.ctrl_) {
        if (ctrl_) {
            ++(ctrl_->strong);
        }
    }

    template <class Y, class = std::enable_if_t<std::is_convertible_v<Y*, T*>>>
    SharedPtr(SharedPtr<Y>&& other) noexcept : ptr_(other.ptr_), ctrl_(other.ctrl_) {
        other.ptr_ = nullptr;
        other.ctrl_ = nullptr;
    }

    template <class Y, class = std::enable_if_t<std::is_convertible_v<Y*, T*>>>
    SharedPtr& operator=(SharedPtr<Y>&& other) noexcept {
        if (ctrl_) {
            if (--(ctrl_->strong) == 0) {
                ctrl_->DeleteObject();
                if (ctrl_->weak == 0) {
                    delete ctrl_;
                }
            }
        }
        ptr_ = other.ptr_;
        ctrl_ = other.ctrl_;
        other.ptr_ = nullptr;
        other.ctrl_ = nullptr;
        return *this;
    }

    // Promote `WeakPtr`
    // #11 from https://en.cppreference.com/w/cpp/memory/shared_ptr/shared_ptr
    explicit SharedPtr(const WeakPtr<T>& other) {
        if (!other.ctrl_ || other.Expired()) {
            throw BadWeakPtr();
        }
        ptr_ = other.ptr_;
        ctrl_ = other.ctrl_;
        if (ctrl_) {
            ++(ctrl_->strong);
        }
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // `operator=`-s

    SharedPtr& operator=(const SharedPtr& other) noexcept {
        if (&other == this) {
            return *this;
        }

        if (ctrl_) {
            --(ctrl_->strong);
            if (ctrl_->strong == 0) {
                ctrl_->DeleteObject();
                if (ctrl_->weak == 0) {
                    delete ctrl_;
                }
            }
        }

        ptr_ = other.ctrl_ ? other.ptr_ : nullptr;
        ctrl_ = other.ctrl_;

        if (ctrl_) {
            ++(ctrl_->strong);
        }

        return *this;
    }

    SharedPtr& operator=(SharedPtr&& other) noexcept {
        if (&other == this) {
            return *this;
        }

        if (ctrl_) {
            --(ctrl_->strong);
            if (ctrl_->strong == 0) {
                ctrl_->DeleteObject();
                if (ctrl_->weak == 0) {
                    delete ctrl_;
                }
            }
        }

        ptr_ = other.ptr_;
        ctrl_ = other.ctrl_;
        other.ptr_ = nullptr;
        other.ctrl_ = nullptr;

        return *this;
    }

    template <class Y, class = std::enable_if_t<std::is_convertible_v<Y*, T*>>>
    SharedPtr& operator=(const SharedPtr<Y>& other) noexcept {
        if (reinterpret_cast<const void*>(this) == reinterpret_cast<const void*>(&other)) {
            return *this;
        }
        if (ctrl_) {
            if (--(ctrl_->strong) == 0) {
                ctrl_->DeleteObject();
                if (ctrl_->weak == 0) {
                    delete ctrl_;
                }
            }
        }
        ptr_ = other.ptr_;
        ctrl_ = other.ctrl_;
        if (ctrl_) {
            ++(ctrl_->strong);
        }
        return *this;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Destructor

    ~SharedPtr() noexcept {
        if (!ctrl_) {
            return;
        }
        if (--(ctrl_->strong) == 0) {
            ctrl_->DeleteObject();
            if (ctrl_->weak == 0) {
                delete ctrl_;
            }
        }
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Modifiers

    void Reset() {
        if (!ctrl_) {
            return;
        }
        --(ctrl_->strong);
        if (ctrl_->strong == 0) {
            ctrl_->DeleteObject();
            if (ctrl_->weak == 0) {
                delete ctrl_;
            }
        }
        ptr_ = nullptr;
        ctrl_ = nullptr;
    }

    template <class Y, class = std::enable_if_t<std::is_convertible_v<Y*, T*>>>
    void Reset(Y* ptr) noexcept {
        if (ctrl_) {
            if (--(ctrl_->strong) == 0) {
                ctrl_->DeleteObject();
                if (ctrl_->weak == 0) {
                    delete ctrl_;
                }
            }
        }
        if (ptr) {
            ctrl_ = new ControlBlockPtr<Y>(ptr);
            ptr_ = ptr;
        } else {
            ctrl_ = nullptr;
            ptr_ = nullptr;
        }
    }

    void Swap(SharedPtr& other) noexcept {
        std::swap(ptr_, other.ptr_);
        std::swap(ctrl_, other.ctrl_);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Observers

    T* Get() const noexcept {
        return ptr_;
    }

    T& operator*() const noexcept {
        return *ptr_;
    }

    T* operator->() const noexcept {
        return ptr_;
    }

    size_t UseCount() const noexcept {
        return ctrl_ ? ctrl_->strong : 0;
    }

    explicit operator bool() const noexcept {
        return ptr_ != nullptr;
    }
};

template <typename T, typename U>
inline bool operator==(const SharedPtr<T>& left, const SharedPtr<U>& right) {
    return left.Get() == right.Get();
}

// Allocate memory only once
template <typename T, typename... Args>
SharedPtr<T> MakeShared(Args&&... args) {
    auto* block = new ControlBlockInplace<T>(std::forward<Args>(args)...);

    SharedPtr<T> sp;
    sp.ptr_ = block->Get();
    sp.ctrl_ = block;
    return sp;
}

// Look for usage examples in tests
template <typename T>
class EnableSharedFromThis {
public:
    SharedPtr<T> SharedFromThis();
    SharedPtr<const T> SharedFromThis() const;

    WeakPtr<T> WeakFromThis() noexcept;
    WeakPtr<const T> WeakFromThis() const noexcept;
};
