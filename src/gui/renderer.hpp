#pragma once

#include "engine/engine.hpp"
#include "gui/input.hpp"
#include "gui/layout.hpp"
#include "gui/sdl_raii.hpp"
#include "gui/textures.hpp"
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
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
  [[nodiscard]] SDL_Texture *flagged_cell_texture(bool is_lost, const Engine::Cell &cell) const;
  [[nodiscard]] SDL_Texture *hidden_cell_texture(bool is_lost, bool is_pressed, const Engine::Cell &cell) const;
  [[nodiscard]] SDL_Texture *revealed_cell_texture(bool is_lost, const Engine::Cell &cell) const;

  RendererPtr renderer_;
  const Layout &layout_;
  Textures textures_;
};
