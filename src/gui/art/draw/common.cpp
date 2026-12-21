#include "gui/art/colors.hpp"
#include "gui/art/draw/draw.hpp"
#include "gui/art/draw/sdf.hpp"

#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_surface.h>
#include <algorithm>
#include <cmath>

SurfacePtr make_surface(const int width, const int height)
{
  return sdl_init<SurfacePtr>(SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGBA32));
}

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

void draw_cross(SDL_Surface *surface, SDL_Rect rect, SDL_Color color)
{
  const double thickness = std::max(1.0, std::min(rect.w, rect.h) * 0.15);

  // inset by the radius so the rounded ends stay inside the rect
  const auto radius = static_cast<float>(thickness / 2.0);
  const float left = static_cast<float>(rect.x) + radius;
  const float right = static_cast<float>(rect.x + rect.w) - radius;
  const float top = static_cast<float>(rect.y) + radius;
  const float bottom = static_cast<float>(rect.y + rect.h) - radius;

  draw_capsule(surface, {.x = left, .y = top}, {.x = right, .y = bottom}, thickness, color);
  draw_capsule(surface, {.x = right, .y = top}, {.x = left, .y = bottom}, thickness, color);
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
  static constexpr SDL_Color color = colors::DARK_GREY;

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
    const SDL_Color top_left_color, // NOLINT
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
    draw_rect(surface, {.x = left, .y = top, .w = 1, .h = h}, top_left_color);        // left
    draw_rect(surface, {.x = left, .y = bottom, .w = w, .h = 1}, bottom_right_color); // bottom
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
