#include "app/app.hpp"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_keycode.h>
#include <exception>
#include <iostream>

static constexpr WindowSizePixels WINDOW_SIZE{.width = 1280, .height = 960};
static constexpr GridSize GRID_SIZE{.rows = 19, .cols = 24};
static constexpr LayoutStyle LAYOUT_STYLE{
    .divider_width = 20,
    .header_height_pct = 10.0,
};

int main()
{
  try
  {
    App app(WINDOW_SIZE, GRID_SIZE, LAYOUT_STYLE);
    app.run();
  }
  catch (const std::exception &e)
  {
    std::cerr << e.what() << "\n";
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
