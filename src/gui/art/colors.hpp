#pragma once

#include <SDL3/SDL_pixels.h>

namespace colors
{
inline constexpr SDL_Color TRANSPARENT{.r = 0, .g = 0, .b = 0, .a = 0};
inline constexpr SDL_Color BLACK{.r = 0, .g = 0, .b = 0, .a = 255};
inline constexpr SDL_Color WHITE{.r = 255, .g = 255, .b = 255, .a = 255};
inline constexpr SDL_Color RED{.r = 255, .g = 0, .b = 0, .a = 255};
inline constexpr SDL_Color YELLOW{.r = 255, .g = 255, .b = 0, .a = 255};
inline constexpr SDL_Color LIGHT_GREY{.r = 254, .g = 255, .b = 254, .a = 255};
inline constexpr SDL_Color GREY{.r = 189, .g = 189, .b = 189, .a = 255};
inline constexpr SDL_Color DARK_GREY{.r = 122, .g = 122, .b = 123, .a = 255};
} // namespace colors
