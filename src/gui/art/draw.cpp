#include "gui/art/draw.hpp"
#include "gui/art/colors.hpp"

#include <algorithm>
#include <cmath>
#include <concepts>
#include <cstdlib>

using namespace colors;

namespace
{
// TODO: learn
//  A function whose input is a pixel center (x, y), in pixels relative to the drawing area's top-left,
//  and whose output is the signed distance in pixels to the shape's edge: negative inside, positive outside.
template <typename F>
concept SignedDistanceFunction =
    (std::invocable<F, double, double> && std::convertible_to<std::invoke_result_t<F, double, double>, double>);

// Antialiased fill of the shape described by the input SDF.
// Blits the antialiased shape onto the background, so this function should be called
// after the background has been drawn.
void draw_antialiased_sdf(
    SDL_Surface *surface,
    const SDL_Rect rect,
    const SDL_Color color,
    SignedDistanceFunction auto signed_distance)
{
  SDL_Surface *shape_surface = SDL_CreateSurface(rect.w, rect.h, SDL_PIXELFORMAT_RGBA32);

  for (int row = 0; row < rect.h; ++row)
  {
    for (int col = 0; col < rect.w; ++col)
    {
      // sample at the pixel's center, hence +0.5
      const double distance = signed_distance(col + 0.5, row + 0.5);

      // fraction of the pixel inside the shape (approximate)
      const double coverage = std::clamp(0.5 - distance, 0.0, 1.0);
      const auto alpha = static_cast<Uint8>(coverage * 255);
      if (alpha == 0)
      {
        continue;
      }

      SDL_WriteSurfacePixel(shape_surface, col, row, color.r, color.g, color.b, alpha);
    }
  }

  SDL_BlitSurface(shape_surface, nullptr, surface, &rect);
  SDL_DestroySurface(shape_surface);
}
} // namespace

// shapes

void draw_rect(SDL_Surface *surface, const SDL_Rect rect, const SDL_Color color)
{
  SDL_FillSurfaceRect(surface, &rect, SDL_MapSurfaceRGBA(surface, color.r, color.g, color.b, color.a));
}

void draw_circle(SDL_Surface *surface, const SDL_Rect rect, const SDL_Color color)
{
  // TODO: validate input rect is a square

  const double radius = rect.w / 2.0;
  const auto signed_distance_fn = [radius](const double x, const double y)
  { return std::hypot(x - radius, y - radius) - radius; };

  draw_antialiased_sdf(surface, rect, color, signed_distance_fn);
}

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

void draw_capsule(
    SDL_Surface *surface,
    const SDL_FPoint start,
    const SDL_FPoint end,
    const double thickness,
    const SDL_Color color)
{
  const double radius = thickness / 2.0;

  // smallest whole-pixel area holding both ends, plus the radius and a pixel for the antialiased edge
  const double margin = radius + 1.0;
  const int left = static_cast<int>(std::floor(std::min(start.x, end.x) - margin));
  const int top = static_cast<int>(std::floor(std::min(start.y, end.y) - margin));
  const int right = static_cast<int>(std::ceil(std::max(start.x, end.x) + margin));
  const int bottom = static_cast<int>(std::ceil(std::max(start.y, end.y) + margin));
  const SDL_Rect rect{.x = left, .y = top, .w = right - left, .h = bottom - top};

  // the distance function works in coordinates local to the drawing area
  const double start_x = static_cast<double>(start.x) - left;
  const double start_y = static_cast<double>(start.y) - top;
  const double segment_x = end.x - start.x;
  const double segment_y = end.y - start.y;
  const double segment_length_squared = (segment_x * segment_x) + (segment_y * segment_y);

  const auto signed_distance_fn = [start_x, start_y, segment_x, segment_y, segment_length_squared, radius](
                                      const double x, const double y)
  {
    const double to_point_x = x - start_x;
    const double to_point_y = y - start_y;

    // how far along the segment the nearest point lies, from 0 at the start to 1 at the end;
    // a zero-length segment has only its start, which makes the shape a circle
    const double along =
        segment_length_squared == 0.0
            ? 0.0
            : std::clamp(((to_point_x * segment_x) + (to_point_y * segment_y)) / segment_length_squared, 0.0, 1.0);

    return std::hypot(to_point_x - (segment_x * along), to_point_y - (segment_y * along)) - radius;
  };

  draw_antialiased_sdf(surface, rect, color, signed_distance_fn);
}

// borders

void draw_flat_border(SDL_Surface *surface, const SDL_Rect rect, const int width)
{
  static constexpr SDL_Color color = DARK_GREY;

  draw_rect(surface, {.x = rect.x, .y = rect.y, .w = rect.w, .h = width}, color);                  // top
  draw_rect(surface, {.x = rect.x, .y = rect.y + rect.h - width, .w = rect.w, .h = width}, color); // bottom
  draw_rect(surface, {.x = rect.x, .y = rect.y, .w = width, .h = rect.h}, color);                  // left
  draw_rect(surface, {.x = rect.x + rect.w - width, .y = rect.y, .w = width, .h = rect.h}, color); // right
}

namespace
{
void draw_bevelled_border(
    SDL_Surface *surface,
    const SDL_Rect rect,
    const int width,
    const SDL_Color top_left_color,
    const SDL_Color bottom_right_color)
{
  // nested 1px outlines, so the two colors meet along a diagonal in the top-right and bottom-left corners
  for (int i = 0; i < width; ++i)
  {
    const int left = rect.x + i;
    const int top = rect.y + i;
    const int right = rect.x + rect.w - 1 - i;
    const int bottom = rect.y + rect.h - 1 - i;
    const int w = right - left + 1;
    const int h = bottom - top + 1;

    draw_rect(surface, {.x = left, .y = top, .w = w, .h = 1}, top_left_color);        // top
    draw_rect(surface, {.x = left, .y = top, .w = 1, .h = h}, top_left_color);        // bottom
    draw_rect(surface, {.x = left, .y = bottom, .w = w, .h = 1}, bottom_right_color); // left
    draw_rect(surface, {.x = right, .y = top, .w = 1, .h = h}, bottom_right_color);   // right

    draw_rect(surface, {.x = right, .y = top, .w = 1, .h = 1}, colors::GREY);   // top-right corner
    draw_rect(surface, {.x = left, .y = bottom, .w = 1, .h = 1}, colors::GREY); // bottom-left corner
  }
}
} // namespace

void draw_raised_border(SDL_Surface *surface, const SDL_Rect rect, const int width)
{
  draw_bevelled_border(surface, rect, width, colors::LIGHT_GREY, colors::DARK_GREY);
}

void draw_sunken_border(SDL_Surface *surface, const SDL_Rect rect, const int width)
{
  draw_bevelled_border(surface, rect, width, colors::DARK_GREY, colors::LIGHT_GREY);
}

// pieces

SDL_Rect content_rect(const SDL_Rect rect) { return inset_rect(rect, border_width_3d(rect.w) + (rect.w / 10)); }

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

void draw_face(SDL_Surface *surface, const SDL_Rect rect)
{
  const int outline = std::max(1, rect.w / 20);

  draw_circle(surface, rect, BLACK);
  draw_circle(surface, inset_rect(rect, outline), YELLOW);
}
