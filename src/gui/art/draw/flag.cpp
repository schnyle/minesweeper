#include "gui/art/colors.hpp"
#include "gui/art/draw/draw.hpp"
#include "gui/art/draw/sdf.hpp"

#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_surface.h>
#include <algorithm>
#include <cmath>

namespace
{

void draw_pennant(SDL_Surface *surface, const SDL_Rect rect, const SDL_Color color)
{
  const double width = rect.w;
  const double middle = rect.h / 2.0;
  const double edge_length = std::hypot(width, middle);

  const auto signed_distance_fn = [width, middle, edge_length](const double x, const double y)
  {
    // the triangle is symmetric about the middle, so fold the bottom half onto the top
    // and measure against the top slanted edge only
    const double from_middle = std::abs(y - middle);
    const double slanted_edge = ((width * from_middle) - (middle * x)) / edge_length;
    const double right_edge = x - width;

    // inside the triangle means inside every edge
    return std::max(slanted_edge, right_edge);
  };

  draw_antialiased_sdf(surface, rect, color, signed_distance_fn);
}
} // namespace

void draw_flag(SDL_Surface *surface, const SDL_Rect rect)
{
  // proportions, as fractions of the drawing area
  constexpr double lower_base_width_ratio = 0.8;
  constexpr double lower_base_height_ratio = 0.175;
  constexpr double upper_base_width_ratio = 0.45;
  constexpr double upper_base_height_ratio = 0.15;
  constexpr double pole_width_ratio = 0.1;
  constexpr double flag_width_ratio = 0.45;
  constexpr double flag_height_ratio = 0.475;

  // base is composed of two rects, a lower and an upper, where the lower is wider and taller than the upper
  const int lower_base_width = static_cast<int>(rect.w * lower_base_width_ratio);
  const int lower_base_height = static_cast<int>(rect.h * lower_base_height_ratio);
  const SDL_Rect lower_base_rect{
      .x = rect.x + ((rect.w - lower_base_width) / 2),
      .y = rect.y + rect.h - lower_base_height,
      .w = lower_base_width,
      .h = lower_base_height,
  };
  draw_rect(surface, lower_base_rect, colors::BLACK);

  const int upper_base_width = static_cast<int>(rect.w * upper_base_width_ratio);
  const int upper_base_height = static_cast<int>(rect.h * upper_base_height_ratio);
  const SDL_Rect upper_base_rect{
      .x = rect.x + ((rect.w - upper_base_width) / 2),
      .y = lower_base_rect.y - upper_base_height,
      .w = upper_base_width,
      .h = upper_base_height,
  };
  draw_rect(surface, upper_base_rect, colors::BLACK);

  // pole runs from halfway down the flag to the top of the base; the top half is hidden behind the flag
  const int flag_width = static_cast<int>(rect.w * flag_width_ratio);
  const int flag_height = static_cast<int>(rect.h * flag_height_ratio);

  const int pole_width = static_cast<int>(rect.w * pole_width_ratio);
  const int pole_top = rect.y + (flag_height / 2);
  const SDL_Rect pole_rect{
      .x = rect.x + ((rect.w - pole_width) / 2),
      .y = pole_top,
      .w = pole_width,
      .h = upper_base_rect.y - pole_top,
  };
  draw_rect(surface, pole_rect, colors::BLACK);

  // flag and pole share a right edge
  const SDL_Rect flag_rect{
      .x = pole_rect.x + pole_rect.w - flag_width,
      .y = rect.y,
      .w = flag_width,
      .h = flag_height,
  };
  draw_pennant(surface, flag_rect, colors::RED); // last, so it covers the top of the pole
}
