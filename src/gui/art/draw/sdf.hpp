#pragma once

#include "gui/art/draw/draw.hpp"
#include "gui/sdl_raii.hpp"
#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_surface.h>
#include <algorithm>
#include <concepts>
#include <type_traits>

// Signed Distance Function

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
    SignedDistanceFunction auto signed_distance
)
{
  const SurfacePtr shape_surface = make_surface(rect.w, rect.h);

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

      SDL_WriteSurfacePixel(shape_surface.get(), col, row, color.r, color.g, color.b, alpha);
    }
  }

  SDL_BlitSurface(shape_surface.get(), nullptr, surface, &rect);
}
