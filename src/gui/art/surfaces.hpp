#pragma once

#include "gui/layout.hpp"

#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_surface.h>

SDL_Surface *make_flagged(int size);
SDL_Surface *make_hidden(int size);
SDL_Surface *make_revealed(int size);
SDL_Surface *make_face(int size);
SDL_Surface *make_pressed_face(int size);
SDL_Surface *make_frame(const Layout &layout);
SDL_Surface *make_mine(int size);
