#pragma once

#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_surface.h>
#include <algorithm>
#include <cmath>

inline constexpr int BORDER_WIDTH_2D = 2;

inline int border_width_3d(const int size) { return std::max(1, size / 10); }

// Every function here paints into `rect` on an existing surface.

inline SDL_Rect inset_rect(const SDL_Rect &rect, const int amount)
{
  return {
      .x = rect.x + amount,
      .y = rect.y + amount,
      .w = rect.w - (2 * amount),
      .h = rect.h - (2 * amount),
  };
}

inline SDL_Rect scaled_rect(const SDL_Rect &rect, const double scale)
{
  // equal inset on opposite sides, so the result shares the original's center exactly
  const int inset_x = static_cast<int>(std::lround(rect.w * (1.0 - scale) / 2.0));
  const int inset_y = static_cast<int>(std::lround(rect.h * (1.0 - scale) / 2.0));
  return {
      .x = rect.x + inset_x,
      .y = rect.y + inset_y,
      .w = rect.w - (2 * inset_x),
      .h = rect.h - (2 * inset_y),
  };
}

// shapes

void draw_rect(SDL_Surface *surface, SDL_Rect rect, SDL_Color color);
void draw_circle(SDL_Surface *surface, SDL_Rect rect, SDL_Color color);
void draw_pennant(SDL_Surface *surface, SDL_Rect rect, SDL_Color color); // points left, vertical edge on the right

// thick line segment with rounded ends; endpoints in surface coordinates, sized to fit them
void draw_capsule(SDL_Surface *surface, SDL_FPoint start, SDL_FPoint end, double thickness, SDL_Color color);

// borders

void draw_flat_border(SDL_Surface *surface, SDL_Rect rect, int width);
void draw_raised_border(SDL_Surface *surface, SDL_Rect rect, int width);
void draw_sunken_border(SDL_Surface *surface, SDL_Rect rect, int width);

// pieces: Minesweeper artwork, colors built in

// area inside a background's border, with padding, for drawing a piece into
SDL_Rect content_rect(SDL_Rect rect);

void draw_flag(SDL_Surface *surface, SDL_Rect rect);
void draw_face(SDL_Surface *surface, SDL_Rect rect);
