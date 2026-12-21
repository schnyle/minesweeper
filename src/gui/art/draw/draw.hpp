#pragma once

#include "gui/art/counter_glyph.hpp"
#include "gui/sdl_raii.hpp"

#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_surface.h>

// common

[[nodiscard]] SurfacePtr make_surface(int width, int height);

void draw_rect(SDL_Surface *surface, SDL_Rect rect, SDL_Color color);
void draw_circle(SDL_Surface *surface, SDL_Rect rect, SDL_Color color);
void draw_capsule(SDL_Surface *surface, SDL_FPoint start, SDL_FPoint end, double thickness, SDL_Color color);
void draw_cross(SDL_Surface *surface, SDL_Rect rect, SDL_Color color);

void draw_flat_border(SDL_Surface *surface, SDL_Rect rect, int width);
void draw_raised_border(SDL_Surface *surface, SDL_Rect rect, int width);
void draw_sunken_border(SDL_Surface *surface, SDL_Rect rect, int width);

// face

void draw_face_smile(SDL_Surface *surface, SDL_Rect rect);
void draw_face_cool(SDL_Surface *surface, SDL_Rect rect);
void draw_face_dead(SDL_Surface *surface, SDL_Rect rect);

// flag

void draw_flag(SDL_Surface *surface, SDL_Rect rect);

// mine

void draw_mine(SDL_Surface *surface, SDL_Rect rect);

// digits

void draw_cell_digit(SDL_Surface *surface, SDL_Rect rect, int count); // count: 1 to 8
void draw_counter_digit(SDL_Surface *surface, SDL_Rect rect, CounterGlyph glyph);
