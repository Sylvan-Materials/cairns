#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <cairns/fixed_stack.h>
#include <cairns/fixed_string.h>

namespace cairns {

struct symbol_span {
    uint32_t start{0};
    uint32_t end{0};
};

namespace detail {

[[nodiscard]] constexpr bool sv_equal(std::string_view a, std::string_view b) noexcept {
    return a == b;
}

[[nodiscard]] constexpr bool sv_equal(std::u8string_view a, std::u8string_view b) noexcept {
    return a == b;
}

[[nodiscard]] constexpr bool sv_equal(std::string_view a, std::u8string_view b) noexcept {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (static_cast<char8_t>(a[i]) != b[i]) return false;
    }
    return true;
}

[[nodiscard]] constexpr bool sv_equal(std::u8string_view a, std::string_view b) noexcept {
    return sv_equal(b, a);
}

} // namespace detail

template <size_t MaxSymbols = 256, typename IdType = uint16_t>
class symbol_table {
private:
    fixed_stack<symbol_span, MaxSymbols> entries_{};

public:
    constexpr symbol_table() noexcept = default;

    // 1-based IDs by default (0 reserved for EOF / invalid / root sentinel)
    [[nodiscard]] static constexpr IdType invalid_id() noexcept {
        return IdType{0};
    }

    [[nodiscard]] constexpr size_t size() const noexcept {
        return entries_.size();
    }

    [[nodiscard]] constexpr bool empty() const noexcept {
        return entries_.empty();
    }

    template <typename CharT>
    constexpr IdType intern(std::basic_string_view<CharT> source, size_t start, size_t end) noexcept {
        std::basic_string_view<CharT> candidate = source.substr(start, end - start);
        for (size_t i = 0; i < entries_.size(); ++i) {
            std::basic_string_view<CharT> existing =
                source.substr(entries_[i].start, entries_[i].end - entries_[i].start);
            if (existing == candidate) {
                return static_cast<IdType>(i + 1);
            }
        }
        entries_.push(symbol_span{
            .start = static_cast<uint32_t>(start),
            .end   = static_cast<uint32_t>(end)
        });
        return static_cast<IdType>(entries_.size());
    }

    template <typename CharT>
    [[nodiscard]] constexpr IdType find(
        std::basic_string_view<CharT> source,
        std::basic_string_view<CharT> name
    ) const noexcept {
        for (size_t i = 0; i < entries_.size(); ++i) {
            std::basic_string_view<CharT> existing =
                source.substr(entries_[i].start, entries_[i].end - entries_[i].start);
            if (existing == name) {
                return static_cast<IdType>(i + 1);
            }
        }
        return invalid_id();
    }

    template <typename CharT>
    [[nodiscard]] constexpr std::basic_string_view<CharT> name_of(
        std::basic_string_view<CharT> source,
        IdType id
    ) const noexcept {
        size_t idx = static_cast<size_t>(id);
        if (idx == 0 || idx > entries_.size()) return {};
        const auto& span = entries_[idx - 1];
        return source.substr(span.start, span.end - span.start);
    }

    // Compile-time checked lookup: fails build if Name is missing from table
    template <fixed_string Name, typename CharT>
    [[nodiscard]] consteval IdType id_of(std::basic_string_view<CharT> source) const {
        std::string_view target = Name.view();
        for (size_t i = 0; i < entries_.size(); ++i) {
            std::basic_string_view<CharT> existing =
                source.substr(entries_[i].start, entries_[i].end - entries_[i].start);
            if (detail::sv_equal(target, existing)) {
                return static_cast<IdType>(i + 1);
            }
        }
        throw "Unknown symbol name in cairns::symbol_table::id_of";
    }
};

} // namespace cairns
