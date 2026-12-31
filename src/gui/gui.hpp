#pragma once

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_video.h>
#include <optional>

#include "engine/engine.hpp"
#include "gui/input.hpp"
#include "gui/layout.hpp"
#include "gui/renderer.hpp"
#include "gui/sdl_raii.hpp"

class Gui
{
public:
  Gui(WindowSizePixels window_size, LayoutStyle layout_style, const Engine &engine);
  ~Gui() = default;

  Gui(const Gui &) = delete;
  Gui &operator=(const Gui &) = delete;
  Gui(Gui &&) = delete;
  Gui &operator=(Gui &&) = delete;

  [[nodiscard]] const Layout &layout() const { return layout_; }

  void render(const Engine &engine, std::optional<int> elapsed);
  std::optional<input::Action> handle_event(const SDL_Event &event);

private:
  SdlSubSystem sdl_sub_system_{SDL_INIT_VIDEO};
  WindowPtr window_;
  std::optional<input::Press> pressed_ = std::nullopt;
  Layout layout_;
  Renderer renderer_;
};
