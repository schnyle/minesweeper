#include <SDL3/SDL_init.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_surface.h>
#include <array>
#include <optional>
#include <stdexcept>
#include <variant>

#include "engine/engine.hpp"
#include "gui/art/surfaces.hpp"
#include "gui/gui.hpp"
#include "gui/layout.hpp"

namespace
{
// layout is in whole pixels; SDL3 rendering takes floats
void fill_rect(SDL_Renderer *renderer, const SDL_Rect &rect)
{
  SDL_FRect frect{};
  SDL_RectToFRect(&rect, &frect);
  SDL_RenderFillRect(renderer, &frect);
}

SDL_Texture *make_texture(SDL_Renderer *renderer, SDL_Surface *surface)
{
  SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
  SDL_DestroySurface(surface); // TODO: RAII
  return texture;
};
} // namespace

Gui::Gui(WindowSizePixels window_size, LayoutStyle layout_style, const Engine &engine)
    : layout_{window_size, {.rows = engine.row_count(), .cols = engine.col_count()}, layout_style}
{
  if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
  {
    SDL_Log("SDL_InitSubSystem failed: %s", SDL_GetError());
    throw std::runtime_error("failed to initialize SDL3");
  }

  if (!SDL_CreateWindowAndRenderer("minesweeper", window_size.width, window_size.height, 0, &window_, &renderer_))
  {
    SDL_Log("window/renderer creation failed: %s", SDL_GetError());
    SDL_Quit();
    throw std::runtime_error("failed to create SDL3 window/renderer");
  }

  textures_ = {
      .flagged = make_texture(renderer_, make_flagged(layout_.cell_width)),
      .hidden = make_texture(renderer_, make_hidden(layout_.cell_width)),
      .revealed = make_texture(renderer_, make_revealed(layout_.cell_width)),
      .face = make_texture(renderer_, make_face(layout_.reset_button_rect.w)),
      .pressed_face = make_texture(renderer_, make_pressed_face(layout_.reset_button_rect.w)),
      .frame = make_texture(renderer_, make_frame(layout_)),
      .mine = make_texture(renderer_, make_mine(layout_.cell_width)),
  };
}

Gui::~Gui()
{
  SDL_DestroyRenderer(renderer_);
  SDL_DestroyWindow(window_);
  SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

void Gui::render(const Engine &engine, std::optional<int> elapsed_seconds)
{
  // background
  SDL_SetRenderDrawColor(renderer_, 40, 40, 40, 255);
  fill_rect(renderer_, layout_.window_rect);

  // dividers
  SDL_FRect window_frect;
  SDL_RectToFRect(&layout_.window_rect, &window_frect);
  SDL_RenderTexture(renderer_, textures_.frame, nullptr, &window_frect);

  // header
  SDL_SetRenderDrawColor(renderer_, 0, 255, 0, 255);
  fill_rect(renderer_, layout_.header_rect);

  // header - timer
  SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
  if (elapsed_seconds.has_value())
  {
    SDL_RenderDebugText(renderer_, 0, 0, std::format("{}", *elapsed_seconds).c_str());
  }

  // header - reset button
  SDL_FRect reset_button_frect;
  SDL_RectToFRect(&layout_.reset_button_rect, &reset_button_frect);

  SDL_Texture *face_texture = textures_.face;
  if (pressed_.has_value() && std::holds_alternative<ResetButton>(pressed_->target))
  {
    face_texture = textures_.pressed_face;
  }
  SDL_RenderTexture(renderer_, face_texture, nullptr, &reset_button_frect);

  // board
  SDL_SetRenderDrawColor(renderer_, 255, 0, 0, 255);
  fill_rect(renderer_, layout_.grid_rect);

  // cells
  for (int r = 0; r < engine.row_count(); ++r)
  {
    for (int c = 0; c < engine.col_count(); ++c)
    {
      const SDL_Rect cell_rect = layout_.cell_rect({.row = r, .col = c});
      SDL_FRect dest{};
      SDL_RectToFRect(&cell_rect, &dest);

      using enum Engine::GameCellState;
      switch (engine.game_cell({.row = r, .col = c}).state)
      {
      case Flagged:
      {
        SDL_RenderTexture(renderer_, textures_.flagged, nullptr, &dest);
        break;
      }
      case Hidden:
      {
        const auto *pressed_cell = pressed_ ? std::get_if<CellPosition>(&pressed_->target) : nullptr;
        const bool is_pressed = (pressed_cell != nullptr) && *pressed_cell == CellPosition{.row = r, .col = c};
        SDL_RenderTexture(renderer_, is_pressed ? textures_.revealed : textures_.hidden, nullptr, &dest);
        break;
      }
      case Revealed:
      {
        SDL_RenderTexture(renderer_, textures_.revealed, nullptr, &dest);
        break;
      }
      }
    }
  }

  // temp for test: draw each cell sprite in turn over the first cells, row by row
  const std::array<SDL_Texture *, 4> cell_textures{
      textures_.hidden,
      textures_.revealed,
      textures_.flagged,
      textures_.mine,
  };
  for (size_t i = 0; i < cell_textures.size(); ++i)
  {
    const int index = static_cast<int>(i);
    const SDL_Rect cell_rect = layout_.cell_rect(
        {.row = index / engine.col_count(), .col = index % engine.col_count()});
    SDL_FRect dest{};
    SDL_RectToFRect(&cell_rect, &dest);
    SDL_RenderTexture(renderer_, cell_textures.at(i), nullptr, &dest);
  }
  // end temp

  SDL_RenderPresent(renderer_);
}

std::optional<input::Action> Gui::handle_event(const SDL_Event &event)
{
  return input::to_action(event, layout_, pressed_);
};
