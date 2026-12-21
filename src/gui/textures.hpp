#pragma once

#include "gui/layout.hpp"
#include "gui/sdl_raii.hpp"
#include <SDL3/SDL_render.h>
#include <array>

struct Textures
{
  using CellDigitTextures = std::array<TexturePtr, 8>;
  using CounterDigitTextures = std::array<TexturePtr, 11>;

  TexturePtr flagged;
  TexturePtr hidden;
  TexturePtr revealed;
  TexturePtr face_smile;
  TexturePtr face_cool;
  TexturePtr face_dead;
  TexturePtr pressed_face;
  TexturePtr frame;
  TexturePtr mine;
  TexturePtr crossed_mine;
  TexturePtr exploded_mine;
  CellDigitTextures cell_digits;       // TODO: protected access?
  CounterDigitTextures counter_digits; // TODO: protected access?

  Textures(SDL_Renderer *renderer, const Layout &layout);
};
