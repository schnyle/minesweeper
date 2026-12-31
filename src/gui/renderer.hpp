#pragma once

#include "engine/engine.hpp"
#include "gui/input.hpp"
#include "gui/layout.hpp"
#include "gui/sdl_raii.hpp"
#include "gui/textures.hpp"
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_video.h>
#include <optional>

class Renderer
{
public:
  Renderer(SDL_Window *window, const Layout &layout);

  void render(const Engine &engine, std::optional<input::Press> pressed, std::optional<int> elapsed_seconds) const;

private:
  void render_frame() const;

  void render_header(const Engine &engine, std::optional<input::Press> pressed, std::optional<int> elapsed_seconds) const;
  void render_counter(const SDL_Rect &rect, int value) const;
  void render_reset_button(std::optional<input::Press> pressed, Engine::Status engine_status) const;

  void render_game_cell(const Engine &engine, int row, int col, std::optional<input::Press> pressed) const;
  // TODO: move render_game_cell helpers to private members here

  RendererPtr renderer_;
  const Layout &layout_;
  Textures textures_;
};
