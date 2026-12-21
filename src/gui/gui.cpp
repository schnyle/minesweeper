#include <SDL3/SDL_init.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_surface.h>
#include <optional>

#include "engine/engine.hpp"
#include "gui/gui.hpp"
#include "gui/layout.hpp"
#include "gui/renderer.hpp"

Gui::Gui(WindowSizePixels window_size, LayoutStyle layout_style, const Engine &engine)
    : window_(sdl_init<WindowPtr>(SDL_CreateWindow("minesweeper", window_size.width, window_size.height, 0))),
      layout_{window_size, {.rows = engine.row_count(), .cols = engine.col_count()}, layout_style},
      renderer_{window_.get(), layout_}
{
}

void Gui::render(const Engine &engine, std::optional<int> elapsed) { renderer_.render(engine, pressed_, elapsed); };

std::optional<input::Action> Gui::handle_event(const SDL_Event &event)
{
  return input::to_action(event, layout_, pressed_);
};
