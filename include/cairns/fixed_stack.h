#pragma once
#include <cstdio>
#include <string>
#include <string_view>
#include <sstream>
#include <array>
#include <stdexcept>
#include <meta>
#include <format>
#include <iostream>
#include <contracts>

namespace cairns{

    // A zero-allocation, compile-time stack container
    template<typename T, size_t Capacity>
    struct fixed_stack : std::array<T, Capacity> {
        size_t current_size = 0;

        constexpr fixed_stack() noexcept : std::array<T, Capacity>{}, current_size(0) {};
        constexpr fixed_stack(const fixed_stack& other) noexcept : current_size(other.current_size) {
            for (size_t i = 0; i < current_size; ++i) {
                (*this)[i] = other[i];
            }
        };
        constexpr fixed_stack(fixed_stack&& other) noexcept : current_size(other.current_size) {
            for (size_t i = 0; i < current_size; ++i) {
                (*this)[i] = std::move(other[i]);
            }
        };
        constexpr fixed_stack& operator=(const fixed_stack& other) noexcept {
            if (this != &other) {
                current_size = other.current_size;
                for (size_t i = 0; i < current_size; ++i) {
                    (*this)[i] = other[i];
                }
            }
            return *this;
        };
        constexpr fixed_stack& operator=(fixed_stack&& other) noexcept {
            if (this != &other) {
                current_size = other.current_size;
                for (size_t i = 0; i < current_size; ++i) {
                    (*this)[i] = std::move(other[i]);
                }
            }
            return *this;
        };
        
        constexpr void push(T val) pre(current_size < Capacity) {
            if (current_size < Capacity) {
                (*this)[current_size] = val;
                current_size++;
            }
        }

        constexpr void emplace() pre(current_size < Capacity) {
            (*this)[current_size] = T{};
            ++current_size;
        }

        template<typename... Args>
        requires (sizeof...(Args) > 0)
        constexpr void emplace(Args&&... args) pre(current_size < Capacity) {
            // Construct the element perfectly in place
            (*this)[current_size] = T(std::forward<Args>(args)...);
            current_size++;
        }
        
        constexpr void pop() {
            if (current_size > 0) {
                current_size--;
            }
        }

        constexpr T& back() { 
            return (*this)[current_size - 1]; 
        }

        constexpr T back() const {
            return (current_size > 0) ? (*this)[current_size - 1] : T{};
        }

        constexpr size_t capacity() const { return Capacity; }
        constexpr size_t size() const { return current_size; }
        constexpr bool empty() const { return current_size == 0; }
        constexpr void clear() { current_size = 0; }

        constexpr bool anyOf(const T& val) const {
            for (size_t i = 0; i < current_size; ++i) {
                if ((*this)[i] == val) {
                    return true;
                }
            }
            return false;
        }

        template <typename Pred>
        requires std::predicate<Pred&, const T&>
        constexpr bool anyOf(Pred&& pred) const noexcept(std::is_nothrow_invocable_v<Pred&, const T&>) {
            for (std::size_t i = 0; i < current_size; ++i) {
                if (std::invoke(pred, (*this)[i])) {
                    return true;
                }
            }
            return false;
        }

    };

}