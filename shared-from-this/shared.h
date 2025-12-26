#pragma once

#include "sw_fwd.h"  // Forward declaration

#include <cstddef>  // std::nullptr_t

#include <utility>
#include <new>
#include <type_traits>
#include "weak.h"

template <typename T>
struct HasSharedFromThis {
private:
    template <typename U>
    static auto Test(int) -> decltype(std::declval<U>().SharedFromThis(), std::true_type{});

    template <typename>
    static std::false_type Test(...);

public:
    static constexpr bool kValue = decltype(Test<T>(0))::value;
};

// Look for usage examples in tests
template <typename T>
class EnableSharedFromThis {
    template <typename U>
    friend class SharedPtr;

    template <typename U, typename... Args>
    friend SharedPtr<U> MakeShared(Args&&... args);

    mutable WeakPtr<T> weak_this_;

    template <typename U>
    void SetWeakThis(const SharedPtr<U>& sp) {
        if (weak_this_.Expired()) {
            weak_this_ = sp;
        }
    }

public:
    SharedPtr<T> SharedFromThis() {
        if (weak_this_.Expired()) {
            throw BadWeakPtr();
        }
        return SharedPtr<T>(weak_this_);
    }

    SharedPtr<const T> SharedFromThis() const {
        if (weak_this_.Expired()) {
            throw BadWeakPtr();
        }
        return SharedPtr<const T>(weak_this_);
    }

    WeakPtr<T> WeakFromThis() noexcept {
        return weak_this_;
    }

    WeakPtr<const T> WeakFromThis() const noexcept {
        return weak_this_;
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
        if (ptr) {
            if constexpr (HasSharedFromThis<Y>::kValue) {
                ptr->SetWeakThis(*this);
            }
        }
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
                ctrl_->being_deleted = true;
                ctrl_->DeleteObject();
                if (ctrl_->weak == 0) {
                    delete ctrl_;
                } else {
                    ctrl_->being_deleted = false;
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
                ctrl_->being_deleted = true;
                ctrl_->DeleteObject();
                if (ctrl_->weak == 0) {
                    delete ctrl_;
                } else {
                    ctrl_->being_deleted = false;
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
                ctrl_->being_deleted = true;
                ctrl_->DeleteObject();
                if (ctrl_->weak == 0) {
                    delete ctrl_;
                } else {
                    ctrl_->being_deleted = false;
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
            ctrl_->being_deleted = true;
            ctrl_->DeleteObject();
            if (ctrl_->weak == 0) {
                delete ctrl_;
            } else {
                ctrl_->being_deleted = false;
            }
        }
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Modifiers

    void Reset() {
        if (!ctrl_) {
            return;
        }
        if (--(ctrl_->strong) == 0) {
            ctrl_->being_deleted = true;
            ctrl_->DeleteObject();
            if (ctrl_->weak == 0) {
                delete ctrl_;
            } else {
                ctrl_->being_deleted = false;
            }
        }
        ptr_ = nullptr;
        ctrl_ = nullptr;
    }

    template <class Y, class = std::enable_if_t<std::is_convertible_v<Y*, T*>>>
    void Reset(Y* ptr) noexcept {
        if (ctrl_) {
            if (--(ctrl_->strong) == 0) {
                ctrl_->being_deleted = true;
                ctrl_->DeleteObject();
                if (ctrl_->weak == 0) {
                    delete ctrl_;
                } else {
                    ctrl_->being_deleted = false;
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

    if (sp.ptr_) {
        if constexpr (HasSharedFromThis<T>::kValue) {
            sp.ptr_->SetWeakThis(sp);
        }
    }

    return sp;
}