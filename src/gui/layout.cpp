#include <SDL3/SDL_rect.h>
#include <algorithm>
#include <format>
#include <optional>
#include <source_location>
#include <stdexcept>

#include "gui/layout.hpp"

namespace
{
SDL_Rect centered_in(const SDL_Rect &outer, int w, int h)
{
  return {.x = outer.x + ((outer.w - w) / 2), .y = outer.y + ((outer.h - h) / 2), .w = w, .h = h};
}

void validate_grid_size(GridSize grid_size)
{
  if (grid_size.rows <= 0 || grid_size.cols <= 0)
  {
    throw std::invalid_argument(
        std::format(
            "{}: grid rows & cols must be positive (got rows={}, cols={})",
            std::source_location::current().function_name(),
            grid_size.rows,
            grid_size.cols
        )
    );
  }
}

void validate_window_size(WindowSizePixels window_size)
{
  if (window_size.width <= 0 || window_size.height <= 0)
  {
    throw std::invalid_argument(
        std::format(
            "{}: window size must be positive (got width={}, height={})",
            std::source_location::current().function_name(),
            window_size.width,
            window_size.height
        )
    );
  }
}

SDL_Rect make_window_rect(WindowSizePixels window_size)
{
  return SDL_Rect{
      .x = 0,
      .y = 0,
      .w = window_size.width,
      .h = window_size.height,
  };
}

HeaderRects make_header_rects(WindowSizePixels window_size, LayoutStyle style)
{

  const SDL_Rect header_rect = SDL_Rect{
      .x = style.divider_width,
      .y = style.divider_width,
      .w = window_size.width - (2 * style.divider_width),
      .h = static_cast<int>(window_size.height * style.header_height_pct / 100.0),
  };

  static constexpr double HEADER_ELEMENTS_HEIGHT_RATIO = 0.7;
  const int component_height = static_cast<int>(header_rect.h * HEADER_ELEMENTS_HEIGHT_RATIO);

  // sized from a whole-pixel digit width, so the digits fill the counter exactly
  const int digit_width = component_height * 2 / COUNTER_DIGIT_COUNT;
  const int counter_component_width = digit_width * COUNTER_DIGIT_COUNT;

  const int margin = (header_rect.h - component_height) / 2;

  const SDL_Rect mine_counter_rect = SDL_Rect{
      .x = header_rect.x + margin,
      .y = header_rect.y + margin,
      .w = counter_component_width,
      .h = component_height,
  };

  const SDL_Rect reset_button_rect = centered_in(header_rect, component_height, component_height);

  const SDL_Rect timer_rect = SDL_Rect{
      .x = header_rect.x + header_rect.w - margin - counter_component_width,
      .y = header_rect.y + margin,
      .w = counter_component_width,
      .h = component_height,
  };

  return HeaderRects{
      .header = header_rect,
      .mine_counter = mine_counter_rect,
      .reset_button = reset_button_rect,
      .timer = timer_rect,
  };
}

DividerRects make_divider_rects(WindowSizePixels window_size, int header_bottom, LayoutStyle style)
{
  const int d = style.divider_width;
  return DividerRects{
      .top = {.x = 0, .y = 0, .w = window_size.width, .h = d},
      .middle = {.x = 0, .y = header_bottom, .w = window_size.width, .h = d},
      .bottom = {.x = 0, .y = window_size.height - d, .w = window_size.width, .h = d},
      .left = {.x = 0, .y = 0, .w = d, .h = window_size.height},
      .right = {.x = window_size.width - d, .y = 0, .w = d, .h = window_size.height},
  };
}

SDL_Rect make_body_rect(SDL_Rect window_rect, SDL_Rect header_rect, LayoutStyle style)
{
  return SDL_Rect{
      .x = style.divider_width,
      .y = header_rect.y + header_rect.h + style.divider_width,
      .w = header_rect.w,
      .h = window_rect.h - header_rect.h - (3 * style.divider_width),
  };
}
} // namespace

Layout::Layout(WindowSizePixels window_size, GridSize grid_size, LayoutStyle style)
{
  validate_grid_size(grid_size);
  validate_window_size(window_size);

  const auto [rows, cols] = grid_size;

  window_rect = make_window_rect(window_size);
  header_rects = make_header_rects(window_size, style);
  const int header_bottom = header_rects.header.y + header_rects.header.h;

  divider_rects = make_divider_rects(window_size, header_bottom, style);
  body_rect = make_body_rect(window_rect, header_rects.header, style);
  cell_width = std::min(body_rect.w / cols, body_rect.h / rows);
  grid_rect = centered_in(body_rect, cols * cell_width, rows * cell_width);
}

std::optional<CellPosition> Layout::cell_at(const SDL_Point &point) const
{
  if (!SDL_PointInRect(&point, &grid_rect))
  {
    return std::nullopt;
  }

  return CellPosition{
      .row = (point.y - grid_rect.y) / cell_width,
      .col = (point.x - grid_rect.x) / cell_width,
  };
}

SDL_Rect Layout::cell_rect(const CellPosition position) const
{
  const auto &[row, col] = position;
  // TODO: store grid_dim / cell_width as row/cols statically
  if (row < 0 || row >= grid_rect.h / cell_width || col < 0 || col >= grid_rect.w / cell_width)
  {
    // TODO: use std::source_location
    throw std::out_of_range(std::format("(row={}, col={}) out of valid range", position.row, position.col));
  }

  return SDL_Rect{
      .x = grid_rect.x + (col * cell_width),
      .y = grid_rect.y + (row * cell_width),
      .w = cell_width,
      .h = cell_width,
  };
}

std::optional<HitTarget> Layout::hit_test(const SDL_Point &point) const
{
  if (SDL_PointInRect(&point, &header_rects.reset_button))
  {
    return ResetButton{};
  }

  if (auto cell = cell_at(point))
  {
    return *cell;
  }

  return std::nullopt;
}
