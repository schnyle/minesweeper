#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_surface.h>
#include <array>
#include <numbers>

#include "gui/art/colors.hpp"
#include "gui/art/draw/draw.hpp"
#include "gui/art/rect.hpp"

namespace
{
void draw_spikes(SDL_Surface *surface, const SDL_Rect rect)
{
  const auto center_x = static_cast<float>(rect.x + (rect.w / 2.0));
  const auto center_y = static_cast<float>(rect.y + (rect.h / 2.0));
  const SDL_FPoint center{.x = center_x, .y = center_y};

  const auto top = static_cast<float>(rect.y);
  const auto bottom = static_cast<float>(rect.y + rect.h);
  const auto left = static_cast<float>(rect.x);
  const auto right = static_cast<float>(rect.x + rect.w);

  // diagonal tips at the same distance from the center as the straight ones
  const float diagonal_offset = (static_cast<float>(rect.w) / 2.0F) / std::numbers::sqrt2_v<float>;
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
}

void draw_glint(SDL_Surface *surface, const SDL_Rect rect)
{
  const int glint_size = rect.w / 4;

  const int glint_offset = rect.w / 5;
  const int glint_center_x = rect.x + (rect.w / 2) - glint_offset;
  const int glint_center_y = rect.y + (rect.h / 2) - glint_offset;

  const SDL_Rect mine_glint_rect{
      .x = glint_center_x - (glint_size / 2),
      .y = glint_center_y - (glint_size / 2),
      .w = glint_size,
      .h = glint_size,
  };

  draw_circle(surface, mine_glint_rect, colors::WHITE);
}
} // namespace

void draw_mine(SDL_Surface *surface, const SDL_Rect rect)
{
  // mine base circle
  const SDL_Rect mine_base_rect = scaled_rect(rect, 0.85);
  draw_circle(surface, mine_base_rect, colors::BLACK);

  draw_spikes(surface, rect);
  draw_glint(surface, mine_base_rect);
}
