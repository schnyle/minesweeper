#pragma once

#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_surface.h>

#include <cmath>

inline SDL_Rect inset_rect(const SDL_Rect &rect, const int x_amount, const int y_amount)
{
  return {
      .x = rect.x + x_amount,
      .y = rect.y + y_amount,
      .w = rect.w - (2 * x_amount),
      .h = rect.h - (2 * y_amount),
  };
}

inline SDL_Rect inset_rect(const SDL_Rect &rect, const int amount) { return inset_rect(rect, amount, amount); }

inline SDL_Rect scaled_rect(const SDL_Rect &rect, const double x_scale, const double y_scale)
{
  // round the inset, not the size, so the result stays centered
  const int x_amount = static_cast<int>(std::lround(rect.w * (1.0 - x_scale) / 2.0));
  const int y_amount = static_cast<int>(std::lround(rect.h * (1.0 - y_scale) / 2.0));
  return inset_rect(rect, x_amount, y_amount);
}

inline SDL_Rect scaled_rect(const SDL_Rect &rect, const double scale) { return scaled_rect(rect, scale, scale); }

inline SDL_Rect surface_rect(const SDL_Surface &surface)
{
  return SDL_Rect{.x = 0, .y = 0, .w = surface.w, .h = surface.h};
}
