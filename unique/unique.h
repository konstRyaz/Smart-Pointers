#pragma once

#include "compressed_pair.h"

#include <cstddef>  // std::nullptr_t
#include <cstdlib>  // for free

template <typename T>
struct Slug {
    Slug() = default;

    template <typename U>
    Slug(const Slug<U>&) {
    }

    template <typename U>
    Slug& operator=(const Slug<U>&) {
        return *this;
    }

    void operator()(T* ptr) const {
        delete ptr;
    }
};

template <typename T>
struct Slug<T[]> {
    Slug() = default;

    template <typename U>
    Slug(const Slug<U[]>&) {
    }

    template <typename U>
    Slug& operator=(const Slug<U[]>&) {
        return *this;
    }

    void operator()(T* ptr) const {
        delete[] ptr;
    }
};

template <>
struct Slug<void> {
    Slug() = default;

    template <typename U>
    Slug(const Slug<U>&) {
    }

    template <typename U>
    Slug& operator=(const Slug<U>&) {
        return *this;
    }

    void operator()(void* ptr) const {
        free(ptr);
    }
};

// Primary template
template <typename T, typename Deleter = Slug<T>>
class UniquePtr {
private:
    CompressedPair<T*, Deleter> ptr_;

public:
    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Constructors
    template <typename U, typename D>
    UniquePtr(UniquePtr<U, D>&& other) noexcept
        : ptr_(other.Release(), std::move(other.GetDeleter())) {
    }

    explicit UniquePtr(T* ptr = nullptr) : ptr_(ptr, Deleter{}) {
    }

    UniquePtr(T* ptr, Deleter deleter) : ptr_(ptr, std::move(deleter)) {
    }

    UniquePtr(UniquePtr&& other) noexcept
        : ptr_(std::move(other.ptr_.GetFirst()), std::move(other.ptr_.GetSecond())) {
        other.ptr_.GetFirst() = nullptr;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // `operator=`-s

    UniquePtr& operator=(UniquePtr&& other) noexcept {
        if (this == &other) {
            return *this;
        }

        ptr_.GetSecond()(ptr_.GetFirst());
        ptr_.GetFirst() = other.ptr_.GetFirst();
        ptr_.GetSecond() = std::move(other.ptr_.GetSecond());
        other.ptr_.GetFirst() = nullptr;
        return *this;
    }

    UniquePtr& operator=(std::nullptr_t) {
        ptr_.GetSecond()(ptr_.GetFirst());
        ptr_.GetFirst() = nullptr;
        return *this;
    }

    template <typename U, typename D>
    UniquePtr& operator=(UniquePtr<U, D>&& other) noexcept {
        if (this != static_cast<void*>(&other)) {
            Reset(other.Release());
            GetDeleter() = std::move(other.GetDeleter());
        }
        return *this;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Destructor

    ~UniquePtr() {
        ptr_.GetSecond()(ptr_.GetFirst());
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Modifiers

    T* Release() {
        T* ptr = ptr_.GetFirst();
        ptr_.GetFirst() = nullptr;
        return ptr;
    }

    void Reset(T* ptr = nullptr) {
        T* old_ptr = ptr_.GetFirst();
        ptr_.GetFirst() = ptr;
        if (old_ptr) {
            ptr_.GetSecond()(old_ptr);
        }
    }

    void Swap(UniquePtr& other) {
        std::swap(ptr_.GetFirst(), other.ptr_.GetFirst());
        std::swap(ptr_.GetSecond(), other.ptr_.GetSecond());
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Observers

    T* Get() const {
        return ptr_.GetFirst();
    }

    Deleter& GetDeleter() {
        return ptr_.GetSecond();
    }

    const Deleter& GetDeleter() const {
        return ptr_.GetSecond();
    }

    explicit operator bool() const {
        return ptr_.GetFirst() != nullptr;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Single-object dereference operators

    T& operator*() const {
        return *ptr_.GetFirst();
    }

    T* operator->() const {
        return ptr_.GetFirst();
    }
};

// for void
template <typename Deleter>
class UniquePtr<void, Deleter> {
private:
    CompressedPair<void*, Deleter> ptr_;

public:
    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Constructors

    explicit UniquePtr(void* ptr = nullptr) : ptr_(ptr, Deleter{}) {
    }

    UniquePtr(void* ptr, Deleter deleter) : ptr_(ptr, std::move(deleter)) {
    }

    UniquePtr(UniquePtr&& other) noexcept
        : ptr_(std::move(other.ptr_.GetFirst()), std::move(other.ptr_.GetSecond())) {
        other.ptr_.GetFirst() = nullptr;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // `operator=`-s

    UniquePtr& operator=(UniquePtr&& other) noexcept {
        if (this == &other) {
            return *this;
        }

        ptr_.GetSecond()(ptr_.GetFirst());
        ptr_.GetFirst() = other.ptr_.GetFirst();
        ptr_.GetSecond() = std::move(other.ptr_.GetSecond());
        other.ptr_.GetFirst() = nullptr;
        return *this;
    }

    UniquePtr& operator=(std::nullptr_t) {
        ptr_.GetSecond()(ptr_.GetFirst());
        ptr_.GetFirst() = nullptr;
        return *this;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Destructor

    ~UniquePtr() {
        ptr_.GetSecond()(ptr_.GetFirst());
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Modifiers

    void* Release() {
        void* ptr = ptr_.GetFirst();
        ptr_.GetFirst() = nullptr;
        return ptr;
    }

    void Reset(void* ptr = nullptr) {
        void* old_ptr = ptr_.GetFirst();
        ptr_.GetFirst() = ptr;
        if (old_ptr) {
            ptr_.GetSecond()(old_ptr);
        }
    }

    void Swap(UniquePtr& other) {
        std::swap(ptr_.GetFirst(), other.ptr_.GetFirst());
        std::swap(ptr_.GetSecond(), other.ptr_.GetSecond());
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Observers

    void* Get() const {
        return ptr_.GetFirst();
    }

    Deleter& GetDeleter() {
        return ptr_.GetSecond();
    }

    const Deleter& GetDeleter() const {
        return ptr_.GetSecond();
    }

    explicit operator bool() const {
        return ptr_.GetFirst() != nullptr;
    }
};

// Specialization for arrays
template <typename T, typename Deleter>
class UniquePtr<T[], Deleter> {
private:
    CompressedPair<T*, Deleter> ptr_;

public:
    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Constructors

    explicit UniquePtr(T* ptr = nullptr) : ptr_(ptr, Deleter{}) {
    }

    UniquePtr(T* ptr, Deleter deleter) : ptr_(ptr, std::move(deleter)) {
    }

    UniquePtr(UniquePtr&& other) noexcept
        : ptr_(std::move(other.ptr_.GetFirst()), std::move(other.ptr_.GetSecond())) {
        other.ptr_.GetFirst() = nullptr;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // `operator=`-s

    UniquePtr& operator=(UniquePtr&& other) noexcept {
        if (this == &other) {
            return *this;
        }

        Reset();
        ptr_.GetFirst() = other.ptr_.GetFirst();
        ptr_.GetSecond() = std::move(other.ptr_.GetSecond());
        other.ptr_.GetFirst() = nullptr;
        return *this;
    }

    UniquePtr& operator=(std::nullptr_t) {
        Reset();
        return *this;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Destructor

    ~UniquePtr() {
        Reset();
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Modifiers

    T* Release() {
        T* ptr = ptr_.GetFirst();
        ptr_.GetFirst() = nullptr;
        return ptr;
    }

    void Reset(T* ptr = nullptr) {
        T* old_ptr = ptr_.GetFirst();
        ptr_.GetFirst() = ptr;
        if (old_ptr) {
            ptr_.GetSecond()(old_ptr);
        }
    }

    void Swap(UniquePtr& other) {
        std::swap(ptr_.GetFirst(), other.ptr_.GetFirst());
        std::swap(ptr_.GetSecond(), other.ptr_.GetSecond());
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Observers

    T* Get() const {
        return ptr_.GetFirst();
    }

    Deleter& GetDeleter() {
        return ptr_.GetSecond();
    }

    const Deleter& GetDeleter() const {
        return ptr_.GetSecond();
    }

    explicit operator bool() const {
        return ptr_.GetFirst() != nullptr;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Single-object dereference operators

    T& operator[](size_t i) const {
        return ptr_.GetFirst()[i];
    }
};