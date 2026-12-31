#include "gui/renderer.hpp"
#include "engine/engine.hpp"
#include "gui/art/counter_glyph.hpp"
#include "gui/input.hpp"
#include "gui/layout.hpp"
#include "gui/sdl_raii.hpp"
#include "gui/textures.hpp"

#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_video.h>
#include <algorithm>
#include <cstdlib>
#include <optional>
#include <stdexcept>
#include <utility>
#include <variant>

namespace
{
struct CounterGlyphs
{
  CounterGlyph hundreds; // may be MINUS to represent negative number
  CounterGlyph tens;
  CounterGlyph ones;
};

CounterGlyphs int_to_counter_glyphs(int value)
{
  value = std::clamp(value, -99, 999);
  const int magnitude = std::abs(value);
  const auto digit = [](const int d) { return static_cast<CounterGlyph>(d); };

  return {
      .hundreds = value < 0 ? CounterGlyph::MINUS : digit(magnitude / 100),
      .tens = digit(magnitude / 10 % 10),
      .ones = digit(magnitude % 10),
  };
}
} // namespace

Renderer::Renderer(SDL_Window *window, const Layout &layout)
    : renderer_(sdl_init<RendererPtr>(SDL_CreateRenderer(window, nullptr))), layout_(layout),
      textures_{renderer_.get(), layout}
{
}

void Renderer::render(const Engine &engine, std::optional<input::Press> pressed, std::optional<int> elapsed_seconds) const
{
  render_frame();
  render_header(engine, pressed, elapsed_seconds);

  for (int r = 0; r < engine.rows(); ++r)
  {
    for (int c = 0; c < engine.cols(); ++c)
    {
      render_game_cell(engine, r, c, pressed);
    }
  };
  SDL_RenderPresent(renderer_.get());
}

void Renderer::render_frame() const
{
  SDL_FRect window_frect;
  SDL_RectToFRect(&layout_.window_rect, &window_frect);
  SDL_RenderTexture(renderer_.get(), textures_.frame.get(), nullptr, &window_frect);
}

void Renderer::render_header(
    const Engine &engine,
    std::optional<input::Press> pressed,
    std::optional<int> elapsed_seconds
) const
{
  render_counter(layout_.header_rects.mine_counter, engine.mines() - engine.num_flags_placed());
  render_reset_button(pressed, engine.status());
  render_counter(layout_.header_rects.timer, elapsed_seconds.value_or(0));
}

void Renderer::render_counter(const SDL_Rect &rect, const int value) const
{
  SDL_FRect dest{};
  SDL_RectToFRect(&rect, &dest);
  dest.w /= COUNTER_DIGIT_COUNT;

  const auto [hundreds, tens, ones] = int_to_counter_glyphs(value);
  for (const auto glyph : {hundreds, tens, ones})
  {
    SDL_RenderTexture(renderer_.get(), textures_.counter_digits[std::to_underlying(glyph)].get(), nullptr, &dest);
    dest.x += dest.w;
  }
}

void Renderer::render_reset_button(std::optional<input::Press> pressed, const Engine::Status engine_status) const
{
  SDL_FRect reset_button_frect;
  SDL_RectToFRect(&layout_.header_rects.reset_button, &reset_button_frect);

  const bool is_pressed = pressed.has_value() && std::holds_alternative<ResetButton>(pressed->target);
  SDL_Texture *face_texture = nullptr;
  if (engine_status == Engine::Status::Won)
  {
    face_texture = is_pressed ? textures_.faces.cool_pressed.get() : textures_.faces.cool_raised.get();
  }
  else if (engine_status == Engine::Status::Lost)
  {
    face_texture = is_pressed ? textures_.faces.dead_pressed.get() : textures_.faces.dead_raised.get();
  }
  else
  {
    face_texture = is_pressed ? textures_.faces.smile_pressed.get() : textures_.faces.smile_raised.get();
  }
  SDL_RenderTexture(renderer_.get(), face_texture, nullptr, &reset_button_frect);
}

namespace
{
SDL_Texture *flagged_cell_texture(const bool is_lost, const Engine::Cell &cell, const Textures &textures)
{
  if (is_lost && !cell.is_mine)
  {
    return textures.crossed_mine.get();
  }

  return textures.flagged.get();
}

SDL_Texture *hidden_cell_texture(
    const bool is_lost,
    const bool is_won,
    const bool is_pressed,
    const Engine::Cell &cell,
    const Textures &textures
)
{
  if (cell.is_mine && (is_lost || is_won))
  {
    return textures.mine.get();
  }

  return is_pressed ? textures.revealed.get() : textures.hidden.get();
}

SDL_Texture *revealed_cell_texture(const bool is_lost, const Engine::Cell &cell, const Textures &textures)
{
  if (cell.is_mine)
  {
    return is_lost ? textures.exploded_mine.get() : textures.mine.get();
  }

  return cell.num_adjacent_mines == 0
      ? textures.revealed.get()
      : textures.cell_digits[cell.num_adjacent_mines - 1].get();
}
} // namespace

void Renderer::render_game_cell(const Engine &engine, const int r, const int c, std::optional<input::Press> pressed) const
{
  const SDL_Rect cell_rect = layout_.cell_rect({.row = r, .col = c});
  SDL_FRect dest{};
  SDL_RectToFRect(&cell_rect, &dest);

  const Engine::Cell cell = engine.cell(r, c);
  const bool is_lost = engine.status() == Engine::Status::Lost;
  const bool is_won = engine.status() == Engine::Status::Won;

  using enum Engine::Cell::State;
  SDL_Texture *texture = nullptr;
  switch (cell.state)
  {
  case Flagged:
  {
    texture = flagged_cell_texture(is_lost, cell, textures_);
    break;
  }
  case Hidden:
  {
    const auto *pressed_cell = pressed ? std::get_if<CellPosition>(&pressed->target) : nullptr;
    const bool is_pressed = (pressed_cell != nullptr) && *pressed_cell == CellPosition{.row = r, .col = c};
    texture = hidden_cell_texture(is_lost, is_won, is_pressed, cell, textures_);
    break;
  }
  case Revealed:
  {
    texture = revealed_cell_texture(is_lost, cell, textures_);
    break;
  }
  }

  if (texture == nullptr)
  {
    throw std::logic_error("render_game_cell: no texture selected for cell");
  }

  SDL_RenderTexture(renderer_.get(), texture, nullptr, &dest);
}
