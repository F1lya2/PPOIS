#pragma once

#include "../Character/Character.hpp"

#include <iosfwd>
#include <string_view>

// A lightweight view; streaming it to an interactive console reveals each row.
struct HeroPortraitView {
    std::string_view text;
    constexpr HeroPortraitView(std::string_view value = {}) noexcept : text(value) {}
    constexpr bool empty() const noexcept { return text.empty(); }
    constexpr operator std::string_view() const noexcept { return text; }
};

HeroPortraitView heroPortrait(HeroId id);
std::ostream& operator<<(std::ostream& out, const HeroPortraitView& portrait);
