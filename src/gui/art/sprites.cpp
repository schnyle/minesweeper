#include "gui/art/sprites.hpp"
#include "gui/art/colors.hpp"
#include "gui/art/counter_glyph.hpp"
#include "gui/art/draw/draw.hpp"
#include "gui/art/rect.hpp"
#include "gui/layout.hpp"
#include "gui/sdl_raii.hpp"

#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_surface.h>
#include <algorithm>

namespace
{
constexpr int FLAT_BORDER_WIDTH = 2;

constexpr double MINE_SCALE = 0.6;
constexpr double FLAG_SCALE = 0.6;
constexpr double FACE_SCALE = 0.65;

void draw_flat_background(SDL_Surface *surface, const SDL_Color color = colors::GREY)
{
  draw_rect(surface, surface_rect(*surface), color);

  const int border_width = FLAT_BORDER_WIDTH;
  draw_flat_border(surface, surface_rect(*surface), border_width);
}

void draw_raised_background(SDL_Surface *surface)
{
  draw_rect(surface, surface_rect(*surface), colors::GREY);

  const int border_width = std::max(1, surface_rect(*surface).w / 10);
  draw_raised_border(surface, surface_rect(*surface), border_width);
}

} // namespace

SurfacePtr make_hidden(const int size)
{
  SurfacePtr surface = make_surface(size, size);
  draw_raised_background(surface.get());
  return surface;
}

SurfacePtr make_revealed(const int size)
{
  SurfacePtr surface = make_surface(size, size);
  draw_flat_background(surface.get());
  return surface;
}

SurfacePtr make_flagged(const int size)
{
  SurfacePtr surface = make_surface(size, size);
  draw_raised_background(surface.get());
  draw_flag(surface.get(), scaled_rect(surface_rect(*surface), FLAG_SCALE));
  return surface;
}

SurfacePtr make_face_smile(const int size)
{
  SurfacePtr surface = make_surface(size, size);
  draw_raised_background(surface.get());

  const SDL_Rect face_rect = scaled_rect(surface_rect(*surface), FACE_SCALE);
  draw_face_smile(surface.get(), face_rect);
  return surface;
}

SurfacePtr make_face_cool(int size)
{
  SurfacePtr surface = make_surface(size, size);
  draw_raised_background(surface.get());

  const SDL_Rect face_rect = scaled_rect(surface_rect(*surface), FACE_SCALE);
  draw_face_cool(surface.get(), face_rect);
  return surface;
}

SurfacePtr make_face_dead(int size)
{
  SurfacePtr surface = make_surface(size, size);
  draw_raised_background(surface.get());

  const SDL_Rect face_rect = scaled_rect(surface_rect(*surface), FACE_SCALE);
  draw_face_dead(surface.get(), face_rect);
  return surface;
}

SurfacePtr make_face_smile_pressed(const int size)
{
  SurfacePtr surface = make_surface(size, size);
  draw_flat_background(surface.get());
  SDL_Rect face_rect = scaled_rect(surface_rect(*surface), FACE_SCALE);
  face_rect.x += 2;
  face_rect.y += 2;
  draw_face_smile(surface.get(), face_rect);
  return surface;
}

SurfacePtr make_frame(const Layout &layout)
{
  SurfacePtr surface = make_surface(layout.window_rect.w, layout.window_rect.h);

  draw_rect(surface.get(), layout.window_rect, colors::GREY);

  const int border_width = 5;

  draw_raised_border(surface.get(), layout.window_rect, border_width);

  const SDL_Rect header_border_rect = inset_rect(layout.header_rects.header, -border_width);
  draw_sunken_border(surface.get(), header_border_rect, border_width);

  const SDL_Rect body_border_rect = inset_rect(layout.body_rect, -border_width);
  draw_sunken_border(surface.get(), body_border_rect, border_width);

  return surface;
}

SurfacePtr make_mine(int size)
{
  SurfacePtr surface = make_surface(size, size);
  draw_flat_background(surface.get());
  draw_mine(surface.get(), scaled_rect(surface_rect(*surface), MINE_SCALE));
  return surface;
}

SurfacePtr make_crossed_mine(int size)
{
  SurfacePtr surface = make_surface(size, size);
  draw_flat_background(surface.get());
  const SDL_Rect mine_rect = scaled_rect(surface_rect(*surface), MINE_SCALE);
  draw_mine(surface.get(), mine_rect);
  draw_cross(surface.get(), mine_rect, colors::RED);
  return surface;
}

SurfacePtr make_exploded_mine(int size)
{
  SurfacePtr surface = make_surface(size, size);
  draw_flat_background(surface.get(), colors::RED);
  draw_mine(surface.get(), scaled_rect(surface_rect(*surface), MINE_SCALE));
  return surface;
}

SurfacePtr make_cell_digit(const int size, const int count)
{
  SurfacePtr surface = make_surface(size, size);
  draw_flat_background(surface.get());
  const SDL_Rect digit_rect = scaled_rect(surface_rect(*surface), 0.4, 0.6);
  draw_cell_digit(surface.get(), digit_rect, count);
  return surface;
}

SurfacePtr make_counter_digit(const int width, const int height, const CounterGlyph glyph)
{
  SurfacePtr surface = make_surface(width, height);
  draw_rect(surface.get(), surface_rect(*surface), colors::BLACK);
  const SDL_Rect digit_rect = scaled_rect(surface_rect(*surface), 0.85, 0.75);
  draw_counter_digit(surface.get(), digit_rect, glyph);
  return surface;
}
