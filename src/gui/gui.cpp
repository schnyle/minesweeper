#include <SDL3/SDL_events.h>
#include <SDL3/SDL_video.h>
#include <optional>

#include "engine/engine.hpp"
#include "gui/gui.hpp"
#include "gui/input.hpp"
#include "gui/layout.hpp"
#include "gui/renderer.hpp"
#include "gui/sdl_raii.hpp"

Gui::Gui(const Config &config, const Engine &engine)
    : window_(
          sdl_init<WindowPtr>(SDL_CreateWindow("minesweeper", config.window_size.width, config.window_size.height, 0))
      ),
      layout_{config.window_size, {.rows = engine.rows(), .cols = engine.cols()}, config.layout_style},
      renderer_{window_.get(), layout_}
{
}

void Gui::render(const Engine &engine, std::optional<int> elapsed) { renderer_.render(engine, pressed_, elapsed); }

std::optional<input::Action> Gui::handle_event(const SDL_Event &event)
{
  return input::to_action(event, layout_, pressed_);
}
