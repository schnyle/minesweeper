#pragma once

#include <SDL3/SDL_rect.h>
#include <optional>
#include <variant>

// digits shown by each of the mine counter and timer
inline constexpr int COUNTER_DIGIT_COUNT = 3;

struct ResetButton
{
  bool operator==(const ResetButton &) const = default;
};

struct CellPosition
{
  int row, col;

  bool operator==(const CellPosition &) const = default;
};

using HitTarget = std::variant<CellPosition, ResetButton>;

struct WindowSizePixels
{
  int width;
  int height;
};

struct GridSize
{
  int rows;
  int cols;
};

struct LayoutStyle
{
  int divider_width;
  double header_height_pct;
};

struct HeaderRects
{
  SDL_Rect header;
  SDL_Rect mine_counter;
  SDL_Rect reset_button;
  SDL_Rect timer;
};

struct DividerRects
{
  SDL_Rect top;
  SDL_Rect middle; // between header and body
  SDL_Rect bottom;
  SDL_Rect left;
  SDL_Rect right;
};

struct Layout
{
  Layout(WindowSizePixels window_size, GridSize grid_size, LayoutStyle style);

  int cell_width;
  SDL_Rect window_rect;
  SDL_Rect body_rect;
  SDL_Rect grid_rect;
  HeaderRects header_rects;
  DividerRects divider_rects;

  // TODO: make point by value?
  [[nodiscard]] std::optional<CellPosition> cell_at(const SDL_Point &point) const;
  [[nodiscard]] SDL_Rect cell_rect(CellPosition position) const;
  [[nodiscard]] std::optional<HitTarget> hit_test(const SDL_Point &point) const;
};
