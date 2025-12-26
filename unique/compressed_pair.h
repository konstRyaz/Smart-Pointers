#pragma once

#include <type_traits>
#include <utility>

template <typename T, int serial, bool use_ebo = std::is_empty_v<T> && !std::is_final_v<T>>
class CompressedPairElement {
public:
    CompressedPairElement() = default;

    template <typename U>
    CompressedPairElement(U&& value) : value_(std::forward<U>(value)) {
    }

    T& Get() {
        return value_;
    }
    const T& Get() const {
        return value_;
    }

private:
    T value_;
};

template <typename T, int serial>
class CompressedPairElement<T, serial, true> : private T {
public:
    CompressedPairElement() = default;

    template <typename U>
    CompressedPairElement(U&& value) : T(std::forward<U>(value)) {
    }

    T& Get() {
        return *this;
    }
    const T& Get() const {
        return *this;
    }
};

template <typename F, typename S>
class CompressedPair : private CompressedPairElement<F, 0>, private CompressedPairElement<S, 1> {
public:
    F& GetFirst() {
        return CompressedPairElement<F, 0>::Get();
    }

    const F& GetFirst() const {
        return CompressedPairElement<F, 0>::Get();
    }

    S& GetSecond() {
        return CompressedPairElement<S, 1>::Get();
    }

    const S& GetSecond() const {
        return CompressedPairElement<S, 1>::Get();
    }

    CompressedPair() : CompressedPairElement<F, 0>(), CompressedPairElement<S, 1>() {
    }

    CompressedPair(F& first, S& second)
        : CompressedPairElement<F, 0>(first), CompressedPairElement<S, 1>(second) {
    }

    CompressedPair(const F& first, const S& second)
        : CompressedPairElement<F, 0>(first), CompressedPairElement<S, 1>(second) {
    }

    CompressedPair(F&& first, S&& second)
        : CompressedPairElement<F, 0>(std::move(first)),
          CompressedPairElement<S, 1>(std::move(second)) {
    }

    CompressedPair(F&& first, const S& second)
        : CompressedPairElement<F, 0>(std::move(first)), CompressedPairElement<S, 1>(second) {
    }

    CompressedPair(const F& first, S&& second)
        : CompressedPairElement<F, 0>(first), CompressedPairElement<S, 1>(std::move(second)) {
    }
};
