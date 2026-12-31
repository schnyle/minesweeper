#pragma once

#include "gui/art/counter_glyph.hpp"
#include "gui/art/draw/face.hpp"
#include "gui/layout.hpp"
#include "gui/sdl_raii.hpp"

SurfacePtr make_flagged(int size);
SurfacePtr make_hidden(int size);
SurfacePtr make_revealed(int size);
SurfacePtr make_frame(const Layout &layout);
SurfacePtr make_mine(int size);
SurfacePtr make_crossed_mine(int size);
SurfacePtr make_exploded_mine(int size);
SurfacePtr make_cell_digit(int size, int count); // count: 1 to 8
SurfacePtr make_counter_digit(int width, int height, CounterGlyph glyph);
SurfacePtr make_face(int size, FaceExpression expression, bool is_pressed);
