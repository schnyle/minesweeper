#include "gui/renderer.hpp"
#include "engine/engine.hpp"
#include "gui/art/counter_glyph.hpp"
#include "gui/input.hpp"
#include "gui/layout.hpp"
#include "gui/sdl_raii.hpp"

#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <algorithm>
#include <cstdlib>
#include <optional>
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
  // mine counter
  render_counter(layout_.header_rects.mine_counter, engine.mines() - engine.num_flags_placed());

  // reset button
  SDL_FRect reset_button_frect;
  SDL_RectToFRect(&layout_.header_rects.reset_button, &reset_button_frect);
  SDL_Texture *face_texture = textures_.face_smile.get();
  if (pressed.has_value() && std::holds_alternative<ResetButton>(pressed->target))
  {
    face_texture = textures_.pressed_face.get();
  }
  if (engine.status() == Engine::Status::Won)
  {
    face_texture = textures_.face_cool.get();
  }
  if (engine.status() == Engine::Status::Lost)
  {
    face_texture = textures_.face_dead.get();
  }
  SDL_RenderTexture(renderer_.get(), face_texture, nullptr, &reset_button_frect);

  // timer
  render_counter(layout_.header_rects.timer, elapsed_seconds.value_or(0));
}

void Renderer::render_game_cell(const Engine &engine, const int r, const int c, std::optional<input::Press> pressed) const
{
  const SDL_Rect cell_rect = layout_.cell_rect({.row = r, .col = c});
  SDL_FRect dest{};
  SDL_RectToFRect(&cell_rect, &dest);

  using enum Engine::Cell::State;
  const Engine::Cell cell = engine.cell(r, c);
  switch (cell.state)
  {
  case Flagged:
  {
    if (engine.status() == Engine::Status::Lost && !engine.cell(r, c).is_mine)
    {
      SDL_RenderTexture(renderer_.get(), textures_.crossed_mine.get(), nullptr, &dest);
    }
    else
    {
      SDL_RenderTexture(renderer_.get(), textures_.flagged.get(), nullptr, &dest);
    }
    break;
  }
  case Hidden:
  {
    if (cell.is_mine && (engine.status() == Engine::Status::Lost || engine.status() == Engine::Status::Won))
    {

      SDL_RenderTexture(renderer_.get(), textures_.mine.get(), nullptr, &dest);
    }
    else
    {
      const auto *pressed_cell = pressed ? std::get_if<CellPosition>(&pressed->target) : nullptr;
      const bool is_pressed = (pressed_cell != nullptr) && *pressed_cell == CellPosition{.row = r, .col = c};
      SDL_RenderTexture(
          renderer_.get(), is_pressed ? textures_.revealed.get() : textures_.hidden.get(), nullptr, &dest
      );
    }
    break;
  }
  case Revealed:
  {
    if (cell.is_mine)
    {
      if (engine.status() == Engine::Status::Lost)
      {
        SDL_RenderTexture(renderer_.get(), textures_.exploded_mine.get(), nullptr, &dest);
      }
      else
      {

        SDL_RenderTexture(renderer_.get(), textures_.mine.get(), nullptr, &dest);
      }
    }
    else
    {
      const int num_adjacent_mines = cell.num_adjacent_mines;
      if (num_adjacent_mines == 0)
      {
        SDL_RenderTexture(renderer_.get(), textures_.revealed.get(), nullptr, &dest);
      }
      else
      {
        SDL_RenderTexture(renderer_.get(), textures_.cell_digits[num_adjacent_mines - 1].get(), nullptr, &dest);
      }
    }
    break;
  }
  }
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
