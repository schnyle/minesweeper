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
  struct Config
  {
    WindowSizePixels window_size{
        .width = 1280,
        .height = 960,
    };
    LayoutStyle layout_style{
        .divider_width = 20,
        .header_height_pct = 10.0,
    };
  };

  Gui(const Config &config, const Engine &engine);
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
