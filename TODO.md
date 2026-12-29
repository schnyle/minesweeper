# TODO

- Currently using system SDL3 (`find_package`, dynamically linked). For releases, consider an option (e.g. STATIC_SDL) that fetches SDL3 via FetchContent and links it statically to ship a single binary.
- Improve sprite quality (e.g. smiley face has jagged curves).
- iwyu
- cmake
- minimum sizing for Layout (convert it to a class too; revisit tests)
- test coverage?
- global setup for `std::source_location` in throws
- Revisit input. Test suite has too much going on.
- RAII wrapper for SDL
- clang-tidy: readability-inconsistent-declaration-parameter-name
- When i add a new surface, i need to update `art/`, `gui.hpp`, and `gui.cpp`.
- Learn concept in `draw.cpp`
- Organize `draw.hpp`
- Move all "tuning" draw variables somewhere consolidated (part of config)
- Remove leading underscores
- clang-tidy remove trailing `;`?
- A losing chord stops partway (src/engine/engine.cpp:112)
  - reveal does nothing once the game is lost, so neighbors after the first mine stay hidden.
  - I confirmed this with two mines and two wrong flags: only the first mine was revealed.
  - This contradicts the header comment, "Reveals all unflagged neighbors", and makes the result depend on iteration order.
  - Either reveal every neighbor and then evaluate the status, or document the early stop.

- maybe: on win, flag all remaining unflagged mines?
