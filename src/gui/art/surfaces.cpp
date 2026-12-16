#include "gui/art/surfaces.hpp"
#include "gui/art/colors.hpp"
#include "gui/art/draw.hpp"

#include <SDL3/SDL_surface.h>

namespace
{
SDL_Surface *make_surface(const int size) { return SDL_CreateSurface(size, size, SDL_PIXELFORMAT_RGBA32); }

SDL_Rect full_rect(const int size) { return {.x = 0, .y = 0, .w = size, .h = size}; }
} // namespace

SDL_Surface *make_hidden(const int size)
{
  SDL_Surface *surface = make_surface(size);
  const SDL_Rect rect = full_rect(size);
  draw_rect(surface, rect, colors::GREY);
  draw_raised_border(surface, rect, border_width_3d(size));
  return surface;
}

SDL_Surface *make_revealed(const int size)
{
  SDL_Surface *surface = make_surface(size);
  const SDL_Rect rect = full_rect(size);
  draw_rect(surface, rect, colors::GREY);
  draw_flat_border(surface, rect, BORDER_WIDTH_2D);
  return surface;
}

SDL_Surface *make_flagged(const int size)
{
  SDL_Surface *surface = make_surface(size);
  const SDL_Rect rect = full_rect(size);
  draw_rect(surface, rect, colors::GREY);
  draw_raised_border(surface, rect, border_width_3d(size));
  draw_flag(surface, content_rect(rect));
  return surface;
}

SDL_Surface *make_face(const int size)
{
  SDL_Surface *surface = make_surface(size);
  const SDL_Rect rect = full_rect(size);
  draw_rect(surface, rect, colors::GREY);
  draw_raised_border(surface, rect, border_width_3d(size));
  draw_face(surface, content_rect(rect));
  return surface;
}

SDL_Surface *make_pressed_face(const int size)
{
  SDL_Surface *surface = make_surface(size);
  const SDL_Rect rect = full_rect(size);
  draw_rect(surface, rect, colors::GREY);
  draw_flat_border(surface, rect, BORDER_WIDTH_2D);
  draw_face(surface, content_rect(rect));
  return surface;
}

SDL_Surface *make_frame(const Layout &layout)
{
  SDL_Surface *surface = SDL_CreateSurface(layout.window_rect.w, layout.window_rect.h, SDL_PIXELFORMAT_RGBA32);

  // const std::array<SDL_Rect, 5> divider_rects{
  //     layout.divider_rects.top,
  //     layout.divider_rects.middle,
  //     layout.divider_rects.bottom,
  //     layout.divider_rects.left,
  //     layout.divider_rects.right,
  // };
  // for (const SDL_Rect rect : divider_rects)
  // {
  //   draw_rect(surface, rect, colors::GREY);
  // }
  draw_rect(surface, layout.window_rect, colors::GREY);

  const int border_width = 5;

  draw_raised_border(surface, layout.window_rect, border_width);

  const SDL_Rect header_border_rect = inset_rect(layout.header_rect, -border_width);
  draw_sunken_border(surface, header_border_rect, border_width);

  const SDL_Rect body_border_rect = inset_rect(layout.body_rect, -border_width);
  draw_sunken_border(surface, body_border_rect, border_width);

  return surface;
}

SDL_Surface *make_mine(int size)
{
  SDL_Surface *surface = make_surface(size);
  const SDL_Rect rect = full_rect(size);
  draw_rect(surface, rect, colors::GREY);
  draw_flat_border(surface, rect, BORDER_WIDTH_2D);

  const SDL_Rect content_rect = scaled_rect(rect, 0.6);

  // mine base circle
  const SDL_Rect mine_base_rect = scaled_rect(content_rect, 0.85);
  draw_circle(surface, mine_base_rect, colors::BLACK);

  // spikes
  const auto center_x = static_cast<float>(rect.x + (rect.w / 2.0));
  const auto center_y = static_cast<float>(rect.y + (rect.h / 2.0));
  SDL_FPoint center{.x = center_x, .y = center_y};

  const auto top = static_cast<float>(content_rect.y);
  const auto bottom = static_cast<float>(content_rect.y + content_rect.h);
  const auto left = static_cast<float>(content_rect.x);
  const auto right = static_cast<float>(content_rect.x + content_rect.w);

  // diagonal tips at the same distance from the center as the straight ones
  const float diagonal_offset = (static_cast<float>(content_rect.w) / 2.0F) / std::numbers::sqrt2_v<float>;
  const float diagonal_top = center_y - diagonal_offset;
  const float diagonal_bottom = center_y + diagonal_offset;
  const float diagonal_left = center_x - diagonal_offset;
  const float diagonal_right = center_x + diagonal_offset;

  const std::array<SDL_FPoint, 8> spike_points = {
      SDL_FPoint{.x = center_x, .y = top},                   // top
      SDL_FPoint{.x = center_x, .y = bottom},                // bottom
      SDL_FPoint{.x = left, .y = center_y},                  // left
      SDL_FPoint{.x = right, .y = center_y},                 // right
      SDL_FPoint{.x = diagonal_left, .y = diagonal_top},     // top-left
      SDL_FPoint{.x = diagonal_right, .y = diagonal_top},    // top-right
      SDL_FPoint{.x = diagonal_left, .y = diagonal_bottom},  // bottom-left
      SDL_FPoint{.x = diagonal_right, .y = diagonal_bottom}, // bottom-right
  };

  for (const SDL_FPoint &point : spike_points)
  {
    draw_capsule(surface, center, point, 3, colors::BLACK);
  }

  // glint
  const int glint_size = mine_base_rect.w / 4;

  const int glint_offset = mine_base_rect.w / 5;
  const int glint_center_x = mine_base_rect.x + (mine_base_rect.w / 2) - glint_offset;
  const int glint_center_y = mine_base_rect.y + (mine_base_rect.h / 2) - glint_offset;

  const SDL_Rect mine_glint_rect{
      .x = glint_center_x - (glint_size / 2),
      .y = glint_center_y - (glint_size / 2),
      .w = glint_size,
      .h = glint_size,
  };

  draw_circle(surface, mine_glint_rect, colors::WHITE);

  return surface;
};
