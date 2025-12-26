#pragma once

#include "sw_fwd.h"  // Forward declaration

// https://en.cppreference.com/w/cpp/memory/weak_ptr
template <typename T>
class WeakPtr {
    template <typename U>
    friend class SharedPtr;

    template <typename U>
    friend class WeakPtr;

    T* ptr_ = nullptr;
    ControlBlockBase* ctrl_ = nullptr;

public:
    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Constructors

    WeakPtr() = default;

    WeakPtr(const WeakPtr& other) noexcept : ptr_(other.ptr_), ctrl_(other.ctrl_) {
        if (ctrl_) {
            ++(ctrl_->weak);
        }
    }

    WeakPtr(WeakPtr&& other) noexcept : ptr_(other.ptr_), ctrl_(other.ctrl_) {
        other.ptr_ = nullptr;
        other.ctrl_ = nullptr;
    }

    // Demote `SharedPtr`
    // #2 from https://en.cppreference.com/w/cpp/memory/weak_ptr/weak_ptr
    WeakPtr(const SharedPtr<T>& other) : ptr_(other.ptr_), ctrl_(other.ctrl_) {
        if (ctrl_) {
            ++(ctrl_->weak);
        }
    }

    template <typename U, typename = std::enable_if_t<std::is_convertible_v<U*, T*>>>
    WeakPtr(const WeakPtr<U>& other) noexcept : ptr_(other.ptr_), ctrl_(other.ctrl_) {
        if (ctrl_) {
            ++(ctrl_->weak);
        }
    }

    template <typename U, typename = std::enable_if_t<std::is_convertible_v<U*, T*>>>
    WeakPtr(const SharedPtr<U>& other) noexcept : ptr_(other.ptr_), ctrl_(other.ctrl_) {
        if (ctrl_) {
            ++(ctrl_->weak);
        }
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // `operator=`-s

    WeakPtr& operator=(const WeakPtr& other) {
        if (&other == this) {
            return *this;
        }

        if (ctrl_) {
            --(ctrl_->weak);
            if (ctrl_->weak == 0 && ctrl_->strong == 0) {
                delete ctrl_;
            }
        }

        ptr_ = other.ptr_;
        ctrl_ = other.ctrl_;

        if (ctrl_) {
            ++(ctrl_->weak);
        }

        return *this;
    }

    WeakPtr& operator=(WeakPtr&& other) {
        if (&other == this) {
            return *this;
        }

        if (ctrl_) {
            --(ctrl_->weak);
            if (ctrl_->weak == 0 && ctrl_->strong == 0) {
                delete ctrl_;
            }
        }

        ptr_ = other.ptr_;
        ctrl_ = other.ctrl_;
        other.ptr_ = nullptr;
        other.ctrl_ = nullptr;

        return *this;
    }

    template <typename U>
    WeakPtr& operator=(const SharedPtr<U>& other) {
        if (ctrl_) {
            --(ctrl_->weak);
            if (ctrl_->weak == 0 && ctrl_->strong == 0) {
                delete ctrl_;
            }
        }

        ptr_ = other.ptr_;
        ctrl_ = other.ctrl_;

        if (ctrl_) {
            ++(ctrl_->weak);
        }

        return *this;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Destructor

    ~WeakPtr() {
        if (!ctrl_) {
            return;
        }

        --(ctrl_->weak);
        if (ctrl_->weak == 0 && ctrl_->strong == 0 && !ctrl_->being_deleted) {
            ctrl_->being_deleted = true;
            delete ctrl_;
        }
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Modifiers

    void Reset() {
        if (!ctrl_) {
            return;
        }
        --(ctrl_->weak);
        if (ctrl_->weak == 0 && ctrl_->strong == 0 && !ctrl_->being_deleted) {
            ctrl_->being_deleted = true;
            delete ctrl_;
        }
        ptr_ = nullptr;
        ctrl_ = nullptr;
    }

    void Swap(WeakPtr& other) {
        std::swap(ptr_, other.ptr_);
        std::swap(ctrl_, other.ctrl_);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Observers

    size_t UseCount() const {
        return ctrl_ ? ctrl_->strong : 0;
    }

    bool Expired() const {
        return !ctrl_ || ctrl_->strong == 0;
    }

    SharedPtr<T> Lock() const {
        if (!ctrl_) {
            return SharedPtr<T>();
        }
        if (ctrl_->strong > 0) {
            return SharedPtr<T>(*this);
        }
        return SharedPtr<T>();
    }
};
