#pragma once

#include "gui/layout.hpp"
#include "gui/sdl_raii.hpp"
#include <SDL3/SDL_render.h>
#include <array>

struct Textures
{
  using CellDigitTextures = std::array<TexturePtr, 8>;
  using CounterDigitTextures = std::array<TexturePtr, 11>;
  struct Faces
  {
    TexturePtr smile_raised;
    TexturePtr smile_pressed;
    TexturePtr cool_raised;
    TexturePtr cool_pressed;
    TexturePtr dead_raised;
    TexturePtr dead_pressed;
  };

  TexturePtr flagged;
  TexturePtr hidden;
  TexturePtr revealed;
  TexturePtr frame;
  TexturePtr mine;
  TexturePtr crossed_mine;
  TexturePtr exploded_mine;
  CellDigitTextures cell_digits;       // TODO: protected access?
  CounterDigitTextures counter_digits; // TODO: protected access?
  Faces faces;

  Textures(SDL_Renderer *renderer, const Layout &layout);
};
