#include <SDL3/SDL_render.h>
#include <cstddef>

#include "gui/art/counter_glyph.hpp"
#include "gui/art/sprites.hpp"
#include "gui/layout.hpp"
#include "gui/sdl_raii.hpp"
#include "gui/textures.hpp"

namespace
{
TexturePtr make_texture(SDL_Renderer *renderer, const SurfacePtr &surface)
{
  return sdl_init<TexturePtr>(SDL_CreateTextureFromSurface(renderer, surface.get()));
}

Textures::CellDigitTextures cell_digit_textures(SDL_Renderer *renderer, const int width)
{
  Textures::CellDigitTextures cell_digit_textures;
  for (size_t i = 0; i < cell_digit_textures.size(); ++i)
  {
    cell_digit_textures[i] = make_texture(renderer, make_cell_digit(width, static_cast<int>(i) + 1));
  }
  return cell_digit_textures;
}

Textures::CounterDigitTextures counter_digit_textures(SDL_Renderer *renderer, const int width, const int height)
{
  Textures::CounterDigitTextures counter_digit_textures;
  for (size_t i = 0; i < counter_digit_textures.size(); ++i)
  {
    counter_digit_textures[i] = make_texture(renderer, make_counter_digit(width, height, static_cast<CounterGlyph>(i)));
  }
  return counter_digit_textures;
}
} // namespace

Textures::Textures(SDL_Renderer *renderer, const Layout &layout)
{
  const int cell_width = layout.cell_width;
  const int counter_width = layout.header_rects.mine_counter.w / COUNTER_DIGIT_COUNT;
  const int counter_height = layout.header_rects.mine_counter.h;

  flagged = make_texture(renderer, make_flagged(cell_width));
  hidden = make_texture(renderer, make_hidden(cell_width));
  revealed = make_texture(renderer, make_revealed(cell_width));
  face_smile = make_texture(renderer, make_face_smile(layout.header_rects.reset_button.w));
  face_cool = make_texture(renderer, make_face_cool(layout.header_rects.reset_button.w));
  face_dead = make_texture(renderer, make_face_dead(layout.header_rects.reset_button.w));
  pressed_face = make_texture(renderer, make_face_smile_pressed(layout.header_rects.reset_button.w));
  frame = make_texture(renderer, make_frame(layout));
  mine = make_texture(renderer, make_mine(cell_width));
  crossed_mine = make_texture(renderer, make_crossed_mine(cell_width));
  exploded_mine = make_texture(renderer, make_exploded_mine(cell_width));
  cell_digits = cell_digit_textures(renderer, cell_width);
  counter_digits = counter_digit_textures(renderer, counter_width, counter_height);
}
