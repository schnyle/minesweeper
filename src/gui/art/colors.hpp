#pragma once

#include <SDL3/SDL_pixels.h>

namespace colors
{
inline constexpr SDL_Color BLACK{.r = 0, .g = 0, .b = 0, .a = 255};
inline constexpr SDL_Color BLUE{.r = 0, .g = 0, .b = 255, .a = 255};
inline constexpr SDL_Color DARK_BLUE{.r = 1, .g = 0, .b = 122, .a = 255};
inline constexpr SDL_Color DARK_GREY{.r = 122, .g = 122, .b = 123, .a = 255};
inline constexpr SDL_Color DARK_RED{.r = 132, .g = 1, .b = 1, .a = 255};
inline constexpr SDL_Color GREEN{.r = 1, .g = 122, .b = 0, .a = 255};
inline constexpr SDL_Color GREY{.r = 189, .g = 189, .b = 189, .a = 255};
inline constexpr SDL_Color LIGHT_BLUE{.r = 137, .g = 207, .b = 240, .a = 255};
inline constexpr SDL_Color LIGHT_GREY{.r = 254, .g = 255, .b = 254, .a = 255};
inline constexpr SDL_Color PURPLE{.r = 133, .g = 0, .b = 133, .a = 255};
inline constexpr SDL_Color RED{.r = 255, .g = 0, .b = 0, .a = 255};
inline constexpr SDL_Color TRANSPARENT{.r = 0, .g = 0, .b = 0, .a = 0};
inline constexpr SDL_Color TURQUOISE{.r = 1, .g = 131, .b = 132, .a = 255};
inline constexpr SDL_Color WHITE{.r = 255, .g = 255, .b = 255, .a = 255};
inline constexpr SDL_Color YELLOW{.r = 255, .g = 255, .b = 0, .a = 255};
} // namespace colors
