# TODO

## V2 DONE

- on win, flag all remaining unflagged mines?
- pressing on cell after loss (win?) still updates rendered texture
- not a fan of the namespace for `Renderer::render_game_cell`. make the helpers private methods similar to `Renderer::render_header()`
- Currently using system SDL3 (`find_package`, dynamically linked). For releases, consider an option (e.g. STATIC_SDL) that fetches SDL3 via FetchContent and links it statically to ship a single binary.
- global `Config` object
- Move all "tuning" draw variables somewhere consolidated (part of config)
- Final `README.md`

## Post V2

## Build

- cmake
- ? install with CMake or simple `install.sh` script

## Testing

- test coverage?
- Revisit input. Test suite has too much going on.

## Features

- Engine algorithm for determining guesses
- configurable actions inputs (i.e. set 'hold X' for chord)

## Cleanup

- better window sizing
- global setup for `std::source_location` in throws

## Learning

- Thorough understanding concept in `draw.cpp`
  - `sdl_raii.hpp`
  - `grid.hpp`
  - `sdf.hpp`
