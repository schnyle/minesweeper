#include "gui/art/colors.hpp"
#include "gui/art/counter_glyph.hpp"
#include "gui/art/draw/draw.hpp"

#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_surface.h>
#include <algorithm>
#include <array>
#include <format>
#include <stdexcept>
#include <utility>

namespace
{
struct Segments
{
  bool top;
  bool upper_left;
  bool upper_right;
  bool middle;
  bool lower_left;
  bool lower_right;
  bool bottom;
};

constexpr Segments segments_of(const CounterGlyph glyph)
{
  switch (glyph)
  {
    using enum CounterGlyph;
  case ZERO:
    return {
        .top = true,
        .upper_left = true,
        .upper_right = true,
        .middle = false,
        .lower_left = true,
        .lower_right = true,
        .bottom = true,
    };
  case ONE:
    return {
        .top = false,
        .upper_left = false,
        .upper_right = true,
        .middle = false,
        .lower_left = false,
        .lower_right = true,
        .bottom = false,
    };
  case TWO:
    return {
        .top = true,
        .upper_left = false,
        .upper_right = true,
        .middle = true,
        .lower_left = true,
        .lower_right = false,
        .bottom = true,
    };
  case THREE:
    return {
        .top = true,
        .upper_left = false,
        .upper_right = true,
        .middle = true,
        .lower_left = false,
        .lower_right = true,
        .bottom = true,
    };
  case FOUR:
    return {
        .top = false,
        .upper_left = true,
        .upper_right = true,
        .middle = true,
        .lower_left = false,
        .lower_right = true,
        .bottom = false,
    };
  case FIVE:
    return {
        .top = true,
        .upper_left = true,
        .upper_right = false,
        .middle = true,
        .lower_left = false,
        .lower_right = true,
        .bottom = true,
    };
  case SIX:
    return {
        .top = true,
        .upper_left = true,
        .upper_right = false,
        .middle = true,
        .lower_left = true,
        .lower_right = true,
        .bottom = true,
    };
  case SEVEN:
    return {
        .top = true,
        .upper_left = false,
        .upper_right = true,
        .middle = false,
        .lower_left = false,
        .lower_right = true,
        .bottom = false,
    };
  case EIGHT:
    return {
        .top = true,
        .upper_left = true,
        .upper_right = true,
        .middle = true,
        .lower_left = true,
        .lower_right = true,
        .bottom = true,
    };
  case NINE:
    return {
        .top = true,
        .upper_left = true,
        .upper_right = true,
        .middle = true,
        .lower_left = false,
        .lower_right = true,
        .bottom = true,
    };
  case MINUS:
    return {
        .top = false,
        .upper_left = false,
        .upper_right = false,
        .middle = true,
        .lower_left = false,
        .lower_right = false,
        .bottom = false,
    };
  }
  throw std::invalid_argument("invalid seven-segment glyph");
}

SDL_Color cell_digit_color(const int count)
{
  switch (count)
  {
  case 1:
    return colors::BLUE;
  case 2:
    return colors::GREEN;
  case 3:
    return colors::RED;
  case 4:
    return colors::DARK_BLUE;
  case 5:
    return colors::DARK_RED;
  case 6:
    return colors::TURQUOISE;
  case 7:
    return colors::PURPLE;
  case 8:
    return colors::DARK_GREY;
  default:
    break;
  }
  throw std::invalid_argument(std::format("cell digit count must be from 1 to 8 (got {})", count));
}

void draw_seven_segment(
    SDL_Surface *surface,
    const SDL_Rect rect,
    const CounterGlyph glyph,
    const SDL_Color color,
    const int thickness
)
{
  const int left = rect.x;
  const int right = rect.x + rect.w - thickness;
  const int top = rect.y;
  const int bottom = rect.y + rect.h - thickness;
  const int middle = rect.y + ((rect.h - thickness) / 2);

  const int upper_height = (rect.h + thickness) / 2;
  const int lower_height = rect.y + rect.h - middle;

  const Segments lit = segments_of(glyph);
  const std::array<std::pair<bool, SDL_Rect>, 7> segments{
      {
          {lit.top, {.x = left, .y = top, .w = rect.w, .h = thickness}},
          {lit.upper_left, {.x = left, .y = top, .w = thickness, .h = upper_height}},
          {lit.upper_right, {.x = right, .y = top, .w = thickness, .h = upper_height}},
          {lit.middle, {.x = left, .y = middle, .w = rect.w, .h = thickness}},
          {lit.lower_left, {.x = left, .y = middle, .w = thickness, .h = lower_height}},
          {lit.lower_right, {.x = right, .y = middle, .w = thickness, .h = lower_height}},
          {lit.bottom, {.x = left, .y = bottom, .w = rect.w, .h = thickness}},
      },
  };

  for (const auto &[is_lit, rect] : segments)
  {
    if (is_lit)
    {
      draw_rect(surface, rect, color);
    }
  }
}

void draw_one_cell(SDL_Surface *surface, const SDL_Rect rect, SDL_Color color, const int thickness)
{
  const int stem_x = rect.x + ((rect.w - thickness) / 2);
  const int base_y = rect.y + rect.h - thickness;

  const SDL_Rect stem{.x = stem_x, .y = rect.y, .w = thickness, .h = rect.h};
  const SDL_Rect base{.x = rect.x, .y = base_y, .w = rect.w, .h = thickness};
  const SDL_Rect flag{.x = rect.x, .y = rect.y + thickness, .w = stem_x - rect.x, .h = thickness};

  draw_rect(surface, stem, color);
  draw_rect(surface, base, color);
  draw_rect(surface, flag, color);
}
} // namespace

void draw_cell_digit(SDL_Surface *surface, SDL_Rect rect, const int count)
{
  const int thickness = static_cast<int>(std::max(1.0, std::min(rect.w, rect.h) * 0.3));
  const SDL_Color color = cell_digit_color(count); // throws unless 1 to 8, so the glyph below is a valid digit
  const auto glyph = static_cast<CounterGlyph>(count);
  if (glyph == CounterGlyph::ONE)
  {
    draw_one_cell(surface, rect, color, thickness);
  }
  else
  {
    draw_seven_segment(surface, rect, glyph, color, thickness);
  }
}

void draw_counter_digit(SDL_Surface *surface, SDL_Rect rect, CounterGlyph glyph)
{
  const int thickness = static_cast<int>(std::max(1.0, std::min(rect.w, rect.h) * 0.15));
  draw_seven_segment(surface, rect, glyph, colors::RED, thickness);
}
