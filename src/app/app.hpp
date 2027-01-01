#pragma once

#include "app/timer.hpp"
#include "config/config.hpp"
#include "engine/engine.hpp"
#include "gui/gui.hpp"
#include "gui/input.hpp"
#include <SDL3/SDL_stdinc.h>
#include <chrono>

class App
{
public:
  explicit App(Config config);

  void run();

private:
  static constexpr std::chrono::milliseconds IDLE_WAKE{1000};
  Engine engine_;

  Gui gui_;
  Timer timer_;

  bool is_running_ = true;

  void handle_action(const input::Action &action);

  void sync_timer();

  [[nodiscard]] Sint32 until_next_timer_tick() const;
};
