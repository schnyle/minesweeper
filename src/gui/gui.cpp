#include <SDL3/SDL_init.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_render.h>
#include <optional>
#include <stdexcept>

#include "engine/engine.hpp"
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
  SDL_SetRenderDrawColor(renderer_, 0, 0, 255, 255);
  fill_rect(renderer_, layout_.divider_rects.top);
  fill_rect(renderer_, layout_.divider_rects.middle);
  fill_rect(renderer_, layout_.divider_rects.bottom);
  fill_rect(renderer_, layout_.divider_rects.left);
  fill_rect(renderer_, layout_.divider_rects.right);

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
  SDL_SetRenderDrawColor(renderer_, 120, 43, 218, 255);
  fill_rect(renderer_, layout_.reset_button_rect);

  // board
  SDL_SetRenderDrawColor(renderer_, 255, 0, 0, 255);
  fill_rect(renderer_, layout_.grid_rect);

  // cells
  for (int r = 0; r < engine.row_count(); ++r)
  {
    for (int c = 0; c < engine.col_count(); ++c)
    {
      static constexpr int CELL_BORDER = 2;
      const SDL_Rect cell_rect = layout_.cell_rect({.row = r, .col = c});
      // temporary inset rect in lieu of Renderer
      const SDL_Rect inset_cell_rect = SDL_Rect{
          .x = cell_rect.x + CELL_BORDER,
          .y = cell_rect.y + CELL_BORDER,
          .w = cell_rect.w - (2 * CELL_BORDER),
          .h = cell_rect.h - (2 * CELL_BORDER),
      };

      SDL_SetRenderDrawColor(renderer_, 160, 160, 160, 255);
      fill_rect(renderer_, inset_cell_rect);
      const auto text_x = static_cast<float>(inset_cell_rect.x);
      const auto text_y = static_cast<float>(inset_cell_rect.y);

      SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
      switch (engine.game_cell({.row = r, .col = c}).state)
      {
      case Engine::GameCellState::Flagged:
        SDL_RenderDebugText(renderer_, text_x, text_y, "F");
        break;
      case Engine::GameCellState::Hidden:
        SDL_RenderDebugText(renderer_, text_x, text_y, "H");
        break;
      case Engine::GameCellState::Revealed:
        SDL_RenderDebugText(renderer_, text_x, text_y, "R");
        break;
      }
    }
  }

  SDL_RenderPresent(renderer_);
}

std::optional<input::Action> Gui::handle_event(const SDL_Event &event)
{
  return input::to_action(event, layout_, pressed_);
};
