#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_surface.h>
#include <algorithm>
#include <cmath>
#include <cstdint>

#include "gui/art/colors.hpp"
#include "gui/art/draw/draw.hpp"
#include "gui/art/draw/sdf.hpp"
#include "gui/art/rect.hpp"

namespace
{
struct FaceFeatures
{
  SDL_Rect left_eye;
  SDL_Rect right_eye;
  SDL_Rect mouth;
};

enum class Mouth : std::uint8_t
{
  Smile,
  Frown,
};

FaceFeatures face_features(const SDL_Rect rect)
{
  constexpr double EYE_SIZE = 0.17;
  constexpr double EYE_INSET = 0.26;
  constexpr double EYE_TOP = 0.30;
  constexpr double MOUTH_INSET = 0.25;
  constexpr double MOUTH_TOP = 0.60;
  constexpr double MOUTH_HEIGHT = 0.20;

  const auto scaled = [&rect](const double fraction) { return static_cast<int>(std::lround(rect.w * fraction)); };

  const int eye_size = scaled(EYE_SIZE);
  const int eye_inset = scaled(EYE_INSET);
  const int eye_y = rect.y + scaled(EYE_TOP);
  const int mouth_inset = scaled(MOUTH_INSET);

  return {
      .left_eye =
          {
              .x = rect.x + eye_inset,
              .y = eye_y,
              .w = eye_size,
              .h = eye_size,
          },
      .right_eye =
          {
              .x = rect.x + rect.w - eye_inset - eye_size,
              .y = eye_y,
              .w = eye_size,
              .h = eye_size,
          },
      .mouth =
          {
              .x = rect.x + mouth_inset,
              .y = rect.y + scaled(MOUTH_TOP),
              .w = rect.w - (2 * mouth_inset),
              .h = scaled(MOUTH_HEIGHT),
          },
  };
}

int face_outline_width(const SDL_Rect &face_rect) { return std::max(1, face_rect.w / 20); }

void draw_face_base(SDL_Surface *surface, const SDL_Rect rect)
{
  const int outline = face_outline_width(rect);

  draw_circle(surface, rect, colors::BLACK);
  draw_circle(surface, inset_rect(rect, outline), colors::YELLOW);
}

void draw_mouth(SDL_Surface *surface, const SDL_Rect rect, const Mouth mouth, const SDL_Color color)
{
  const double thickness = std::max(1.0, rect.w * 0.12);
  const double half_thickness = thickness / 2.0;

  // the stroke's center line, inset so the stroke stays inside the rect
  const double half_width = (rect.w - thickness) / 2.0;
  const double depth = rect.h - thickness;

  // circle passing through both corners and the lowest point of the smile
  const double radius = ((half_width * half_width) + (depth * depth)) / (2.0 * depth);
  const double center_x = rect.w / 2.0;
  const double center_y = rect.h - half_thickness - radius;
  const double corner_y = radius - depth; // relative to the circle's center

  const auto signed_distance_fn = [=, height = rect.h](const double x, const double y)
  {
    // a frown is a smile flipped vertically; left and right halves are mirror images
    const double from_center_x = std::abs(x - center_x);
    const double from_center_y = (mouth == Mouth::Frown ? height - y : y) - center_y;

    // beyond the corner, measure to the corner itself, which rounds the end
    const bool beyond_corner = from_center_x * corner_y > from_center_y * half_width;
    const double to_center_line = beyond_corner ? std::hypot(from_center_x - half_width, from_center_y - corner_y)
                                                : std::abs(std::hypot(from_center_x, from_center_y) - radius);

    return to_center_line - half_thickness;
  };

  draw_antialiased_sdf(surface, rect, color, signed_distance_fn);
}

void draw_smile(SDL_Surface *surface, const SDL_Rect rect) { draw_mouth(surface, rect, Mouth::Smile, colors::BLACK); }

void draw_frown(SDL_Surface *surface, const SDL_Rect rect) { draw_mouth(surface, rect, Mouth::Frown, colors::BLACK); }

// a half disc with its flat side on top, filling the rect's full width
void draw_lens(SDL_Surface *surface, const SDL_Rect rect, const SDL_Color color)
{
  const double radius = rect.w / 2.0;

  const auto signed_distance_fn = [radius](const double x, const double y)
  {
    const double to_round_edge = std::hypot(x - radius, y) - radius;
    const double to_flat_edge = -y;

    // inside the lens means inside both edges
    return std::max(to_round_edge, to_flat_edge);
  };

  draw_antialiased_sdf(surface, rect, color, signed_distance_fn);
}

// two lenses centered on the eyes, joined by a bar along their flat tops that reaches toward the face's edges
void draw_sunglasses(SDL_Surface *surface, const SDL_Rect face_rect, const FaceFeatures &features)
{
  // fractions of the face size
  constexpr double LENS_WIDTH = 0.38;
  constexpr double BRIDGE_WIDTH = 0.05; // gap between the lenses
  constexpr double BAR_THICKNESS = 0.07;

  const auto scaled = [&face_rect](const double fraction) { return face_rect.w * fraction; };

  const int lens_width = static_cast<int>(std::lround(scaled(LENS_WIDTH)));
  const int lens_height = std::max(1, lens_width / 2);
  const int lens_top = features.left_eye.y;

  // lenses sit either side of a centered bridge, wider than the eyes they cover;
  // the right lens mirrors the left, so the two stay symmetric
  const int bridge_width = std::max(1, static_cast<int>(std::lround(scaled(BRIDGE_WIDTH))));
  const SDL_Rect left_lens{
      .x = face_rect.x + ((face_rect.w - bridge_width) / 2) - lens_width,
      .y = lens_top,
      .w = lens_width,
      .h = lens_height,
  };
  const SDL_Rect right_lens{
      .x = face_rect.x + face_rect.w - (left_lens.x - face_rect.x) - lens_width,
      .y = lens_top,
      .w = lens_width,
      .h = lens_height,
  };
  draw_lens(surface, left_lens, colors::BLACK);
  draw_lens(surface, right_lens, colors::BLACK);

  const double bar_thickness = std::max(1.0, scaled(BAR_THICKNESS));
  const auto bar_y = static_cast<float>(lens_top + (bar_thickness / 2.0));

  // the bar's rounded ends reach into the outline but stop at its outer edge, half a pixel short for the antialiasing,
  // so the arms join the outline at any size without spilling outside the face
  const double face_radius = face_rect.w / 2.0;
  const double end_radius = face_radius - (bar_thickness / 2.0) - 0.5;
  const double face_center_y = face_rect.y + face_radius;
  const double above_center = face_center_y - bar_y;
  const double half_bar_length = std::sqrt((end_radius * end_radius) - (above_center * above_center));
  const double face_center_x = face_rect.x + face_radius;
  const auto bar_left = static_cast<float>(face_center_x - half_bar_length);
  const auto bar_right = static_cast<float>(face_center_x + half_bar_length);
  draw_capsule(surface, {.x = bar_left, .y = bar_y}, {.x = bar_right, .y = bar_y}, bar_thickness, colors::BLACK);
}
} // namespace

void draw_face_smile(SDL_Surface *surface, SDL_Rect rect)
{
  const FaceFeatures face_rects = face_features(rect);
  draw_face_base(surface, rect);
  draw_circle(surface, face_rects.left_eye, colors::BLACK);
  draw_circle(surface, face_rects.right_eye, colors::BLACK);
  draw_smile(surface, face_rects.mouth);
}

void draw_face_cool(SDL_Surface *surface, SDL_Rect rect)
{
  const FaceFeatures face_rects = face_features(rect);
  draw_face_base(surface, rect);
  draw_sunglasses(surface, rect, face_rects);
  draw_smile(surface, face_rects.mouth);
}

void draw_face_dead(SDL_Surface *surface, SDL_Rect rect)
{

  const FaceFeatures face_rects = face_features(rect);
  draw_face_base(surface, rect);
  draw_cross(surface, face_rects.left_eye, colors::BLACK);
  draw_cross(surface, face_rects.right_eye, colors::BLACK);
  draw_frown(surface, face_rects.mouth);
}
