#pragma once

#include "engine/engine.hpp"
#include "gui/gui.hpp"

struct Config
{
  Gui::Config gui;
  Engine::Config engine{.safe_radius = 2};
};
