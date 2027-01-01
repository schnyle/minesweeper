#include "gui/layout.hpp"

#include <SDL3/SDL_rect.h>
#include <array>
#include <concepts>
#include <format>
#include <gtest/gtest.h>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>

namespace
{
constexpr Layout::Config LAYOUT_CONFIG{
    .divider_width = 20,
    .header_height_ratio = 0.1,
};

struct NamedRect
{
  std::string_view name;
  SDL_Rect rect;
};

std::string to_string(const SDL_Rect &r) { return std::format("{{x={}, y={}, w={}, h={}}}", r.x, r.y, r.w, r.h); }

std::string to_string(const NamedRect &r) { return std::format("{} {}", r.name, to_string(r.rect)); }

void for_each_layout(const std::invocable<const Layout &> auto &check)
{
  for (int w = 400; w <= 1200; w += 101)
  {
    for (int h = 400; h <= 1000; h += 67)
    {
      for (int rows : {1, 2, 9, 10, 16, 30})
      {
        for (int cols : {1, 2, 9, 10, 16, 30})
        {
          SCOPED_TRACE(std::format("w{} h{} r{} c{}", w, h, rows, cols));
          check(Layout{{.width = w, .height = h}, {.rows = rows, .cols = cols}, LAYOUT_CONFIG});
          if (testing::Test::HasFailure())
          {
            return; // one failing size is enough; avoids hundreds of duplicate failures
          }
        }
      }
    }
  }
}
} // namespace

// input validation

TEST(LayoutTest, NonPositiveGridSizeThrows)
{
  EXPECT_THROW((Layout{{.width = 500, .height = 500}, {.rows = 0, .cols = 10}, LAYOUT_CONFIG}), std::invalid_argument);
  EXPECT_THROW((Layout{{.width = 500, .height = 500}, {.rows = -1, .cols = 10}, LAYOUT_CONFIG}), std::invalid_argument);
  EXPECT_THROW((Layout{{.width = 500, .height = 500}, {.rows = 10, .cols = 0}, LAYOUT_CONFIG}), std::invalid_argument);
  EXPECT_THROW((Layout{{.width = 500, .height = 500}, {.rows = 10, .cols = -1}, LAYOUT_CONFIG}), std::invalid_argument);
}

TEST(LayoutTest, RectsTooSmallThrows)
{
  EXPECT_THROW((Layout{{.width = 0, .height = 500}, {.rows = 10, .cols = 10}, LAYOUT_CONFIG}), std::invalid_argument);
  EXPECT_THROW((Layout{{.width = 500, .height = 0}, {.rows = 10, .cols = 10}, LAYOUT_CONFIG}), std::invalid_argument);
}

// rect sizing and position

TEST(LayoutTest, HeaderIsCenteredHorizontally)
{
  for_each_layout(
      [](const Layout &layout)
      {
        const int left = layout.header_rects.header.x - layout.window_rect.x;
        const int right = (layout.window_rect.x + layout.window_rect.w) -
            (layout.header_rects.header.x + layout.header_rects.header.w);

        EXPECT_EQ(left, right);
        EXPECT_EQ(left, LAYOUT_CONFIG.divider_width);
        EXPECT_EQ(right, LAYOUT_CONFIG.divider_width);
        EXPECT_EQ(left + layout.header_rects.header.w + right, layout.window_rect.w);
      }
  );
}

TEST(LayoutTest, BodyIsCenteredHorizontally)
{
  for_each_layout(
      [](const Layout &layout)
      {
        const int left = layout.body_rect.x - layout.window_rect.x;
        const int right = (layout.window_rect.x + layout.window_rect.w) - (layout.body_rect.x + layout.body_rect.w);

        EXPECT_EQ(left, right);
        EXPECT_EQ(left, LAYOUT_CONFIG.divider_width);
        EXPECT_EQ(right, LAYOUT_CONFIG.divider_width);
        EXPECT_EQ(left + layout.body_rect.w + right, layout.window_rect.w);
      }
  );
}

TEST(LayoutTest, GridIsCenteredInGameRect)
{
  for_each_layout(
      [](const Layout &layout)
      {
        const int left = layout.grid_rect.x - layout.body_rect.x;
        const int right = (layout.body_rect.x + layout.body_rect.w) - (layout.grid_rect.x + layout.grid_rect.w);

        ASSERT_LE(left, right);
        EXPECT_LE(right - left, 1);
      }
  );
}

TEST(LayoutTest, RectsAreDisjoint)
{
  for_each_layout(
      [](const Layout &layout)
      {
        const NamedRect header{.name = "header rect", .rect = layout.header_rects.header};
        const NamedRect body{.name = "body rect", .rect = layout.body_rect};
        const std::array regions{header, body};
        const std::array dividers{
            NamedRect{.name = "top divider", .rect = layout.divider_rects.top},
            NamedRect{.name = "middle divider", .rect = layout.divider_rects.middle},
            NamedRect{.name = "bottom divider", .rect = layout.divider_rects.bottom},
            NamedRect{.name = "left divider", .rect = layout.divider_rects.left},
            NamedRect{.name = "right divider", .rect = layout.divider_rects.right},
        };

        // dividers do not intersect with other rects
        for (const auto &[a, b] : std::views::cartesian_product(regions, dividers))
        {
          EXPECT_FALSE(SDL_HasRectIntersection(&a.rect, &b.rect)) << to_string(a) << " overlaps " << to_string(b);
        }

        // header and game rect do not overlap
        EXPECT_FALSE(SDL_HasRectIntersection(&header.rect, &body.rect))
            << to_string(header) << " overlaps " << to_string(body);
      }
  );
}

// header elements

TEST(LayoutTest, HeaderElementsAreInsideHeader)
{
  for_each_layout(
      [](const Layout &layout)
      {
        const NamedRect header{.name = "header rect", .rect = layout.header_rects.header};
        const std::array elements{
            NamedRect{.name = "mine counter", .rect = layout.header_rects.mine_counter},
            NamedRect{.name = "reset button", .rect = layout.header_rects.reset_button},
            NamedRect{.name = "timer", .rect = layout.header_rects.timer},
        };

        for (const auto &element : elements)
        {
          SDL_Rect overlap{};
          EXPECT_TRUE(SDL_GetRectIntersection(&header.rect, &element.rect, &overlap));
          EXPECT_TRUE(SDL_RectsEqual(&overlap, &element.rect))
              << to_string(element) << " extends outside " << to_string(header);
        }
      }
  );
}

TEST(LayoutTest, HeaderElementsAreVerticallyAligned)
{
  for_each_layout(
      [](const Layout &layout)
      {
        const auto &[header, mine_counter, reset_button, timer] = layout.header_rects;

        EXPECT_EQ(mine_counter.y, reset_button.y);
        EXPECT_EQ(timer.y, reset_button.y);
        EXPECT_EQ(mine_counter.h, reset_button.h);
        EXPECT_EQ(timer.h, reset_button.h);
      }
  );
}

TEST(LayoutTest, MineCounterAndTimerAreMirrored)
{
  for_each_layout(
      [](const Layout &layout)
      {
        const auto &[header, mine_counter, reset_button, timer] = layout.header_rects;
        const int left = mine_counter.x - header.x;
        const int right = (header.x + header.w) - (timer.x + timer.w);

        EXPECT_EQ(left, right);
        EXPECT_EQ(mine_counter.w, timer.w);
      }
  );
}

TEST(LayoutTest, CounterWidthsFitThreeEqualDigits)
{
  for_each_layout(
      [](const Layout &layout)
      {
        EXPECT_EQ(layout.header_rects.mine_counter.w % 3, 0);
        EXPECT_EQ(layout.header_rects.timer.w % 3, 0);
      }
  );
}

TEST(LayoutTest, HeaderElementsAreDisjoint)
{
  for_each_layout(
      [](const Layout &layout)
      {
        // elements scale with window height, so they can overlap in tall, narrow windows
        if (layout.window_rect.w < layout.window_rect.h)
        {
          return;
        }

        const NamedRect mine_counter{.name = "mine counter", .rect = layout.header_rects.mine_counter};
        const NamedRect reset_button{.name = "reset button", .rect = layout.header_rects.reset_button};
        const NamedRect timer{.name = "timer", .rect = layout.header_rects.timer};

        EXPECT_FALSE(SDL_HasRectIntersection(&mine_counter.rect, &reset_button.rect))
            << to_string(mine_counter) << " overlaps " << to_string(reset_button);
        EXPECT_FALSE(SDL_HasRectIntersection(&reset_button.rect, &timer.rect))
            << to_string(reset_button) << " overlaps " << to_string(timer);
        EXPECT_FALSE(SDL_HasRectIntersection(&mine_counter.rect, &timer.rect))
            << to_string(mine_counter) << " overlaps " << to_string(timer);
      }
  );
}

// cell location

TEST(LayoutTest, LocateCellsAtGridCorners)
{
  const int rows = 8;
  const int cols = 10;
  const Layout layout{{.width = 500, .height = 500}, {.rows = rows, .cols = cols}, LAYOUT_CONFIG};

  const SDL_Rect &g = layout.grid_rect;
  const int left = g.x;
  const int top = g.y;
  const int right = g.x + g.w - 1;
  const int bottom = g.y + g.h - 1;

  // top left
  EXPECT_EQ(layout.cell_at({.x = left, .y = top}), (CellPosition{.row = 0, .col = 0}));
  EXPECT_EQ(layout.cell_at({.x = left - 1, .y = top}), std::nullopt);
  EXPECT_EQ(layout.cell_at({.x = left, .y = top - 1}), std::nullopt);
  EXPECT_EQ(layout.cell_at({.x = left - 1, .y = top - 1}), std::nullopt);

  // top right
  EXPECT_EQ(layout.cell_at({.x = right, .y = top}), (CellPosition{.row = 0, .col = cols - 1}));
  EXPECT_EQ(layout.cell_at({.x = right + 1, .y = top}), std::nullopt);
  EXPECT_EQ(layout.cell_at({.x = right, .y = top - 1}), std::nullopt);
  EXPECT_EQ(layout.cell_at({.x = right + 1, .y = top - 1}), std::nullopt);

  // bottom left
  EXPECT_EQ(layout.cell_at({.x = left, .y = bottom}), (CellPosition{.row = rows - 1, .col = 0}));
  EXPECT_EQ(layout.cell_at({.x = left - 1, .y = bottom}), std::nullopt);
  EXPECT_EQ(layout.cell_at({.x = left, .y = bottom + 1}), std::nullopt);
  EXPECT_EQ(layout.cell_at({.x = left - 1, .y = bottom + 1}), std::nullopt);

  // bottom right
  EXPECT_EQ(layout.cell_at({.x = right, .y = bottom}), (CellPosition{.row = rows - 1, .col = cols - 1}));
  EXPECT_EQ(layout.cell_at({.x = right + 1, .y = bottom}), std::nullopt);
  EXPECT_EQ(layout.cell_at({.x = right, .y = bottom + 1}), std::nullopt);
  EXPECT_EQ(layout.cell_at({.x = right + 1, .y = bottom + 1}), std::nullopt);
}

// round trip: every pixel of cell_rect(p) locates back to p
TEST(LayoutTest, LocateCellForEveryPixel)
{
  const int rows = 8;
  const int cols = 10;
  const Layout layout{{.width = 500, .height = 500}, {.rows = rows, .cols = cols}, LAYOUT_CONFIG};

  for (const auto [r, c] : std::views::cartesian_product(std::views::iota(0, rows), std::views::iota(0, cols)))
  {
    SCOPED_TRACE(std::format("cell r{} c{}", r, c));
    const CellPosition expected{.row = r, .col = c};
    const SDL_Rect cell = layout.cell_rect(expected);

    for (const auto [x, y] : std::views::cartesian_product(
             std::views::iota(cell.x, cell.x + cell.w), std::views::iota(cell.y, cell.y + cell.h)
         ))
    {
      EXPECT_EQ(layout.cell_at({.x = x, .y = y}), expected);
    }
  }
}

// cell rects

TEST(LayoutTest, CellRectAtGridCorners)
{
  const int rows = 8;
  const int cols = 10;
  const Layout layout{{.width = 500, .height = 500}, {.rows = rows, .cols = cols}, LAYOUT_CONFIG};

  // right/bottom are one past the last pixel (rect edges), unlike LocateCellsAtGridCorners
  const SDL_Rect &g = layout.grid_rect;
  const int left = g.x;
  const int top = g.y;
  const int right = g.x + g.w;
  const int bottom = g.y + g.h;

  // top left
  const SDL_Rect top_left = layout.cell_rect({.row = 0, .col = 0});
  EXPECT_EQ(top_left.x, left);
  EXPECT_EQ(top_left.y, top);
  EXPECT_THROW((void)layout.cell_rect({.row = -1, .col = 0}), std::out_of_range);
  EXPECT_THROW((void)layout.cell_rect({.row = 0, .col = -1}), std::out_of_range);
  EXPECT_THROW((void)layout.cell_rect({.row = -1, .col = -1}), std::out_of_range);

  // top right
  const SDL_Rect top_right = layout.cell_rect({.row = 0, .col = cols - 1});
  EXPECT_EQ(top_right.x + top_right.w, right);
  EXPECT_EQ(top_right.y, top);
  EXPECT_THROW((void)layout.cell_rect({.row = -1, .col = cols - 1}), std::out_of_range);
  EXPECT_THROW((void)layout.cell_rect({.row = 0, .col = cols}), std::out_of_range);
  EXPECT_THROW((void)layout.cell_rect({.row = -1, .col = cols}), std::out_of_range);

  // bottom left
  const SDL_Rect bottom_left = layout.cell_rect({.row = rows - 1, .col = 0});
  EXPECT_EQ(bottom_left.x, left);
  EXPECT_EQ(bottom_left.y + bottom_left.h, bottom);
  EXPECT_THROW((void)layout.cell_rect({.row = rows, .col = 0}), std::out_of_range);
  EXPECT_THROW((void)layout.cell_rect({.row = rows - 1, .col = -1}), std::out_of_range);
  EXPECT_THROW((void)layout.cell_rect({.row = rows, .col = -1}), std::out_of_range);

  // bottom right
  const SDL_Rect bottom_right = layout.cell_rect({.row = rows - 1, .col = cols - 1});
  EXPECT_EQ(bottom_right.x + bottom_right.w, right);
  EXPECT_EQ(bottom_right.y + bottom_right.h, bottom);
  EXPECT_THROW((void)layout.cell_rect({.row = rows, .col = cols - 1}), std::out_of_range);
  EXPECT_THROW((void)layout.cell_rect({.row = rows - 1, .col = cols}), std::out_of_range);
  EXPECT_THROW((void)layout.cell_rect({.row = rows, .col = cols}), std::out_of_range);
}

// UI element location

class HitTestTest : public testing::Test
{
protected:
  Layout layout{{.width = 500, .height = 600}, {.rows = 8, .cols = 10}, LAYOUT_CONFIG};
};

TEST_F(HitTestTest, ResetButtonHit)
{
  const SDL_Rect &b = layout.header_rects.reset_button;
  const int left = b.x;
  const int top = b.y;
  const int right = b.x + b.w;
  const int bottom = b.y + b.h;
  for (const auto [x, y] : std::views::cartesian_product(std::views::iota(left, right), std::views::iota(top, bottom)))
  {
    EXPECT_EQ(layout.hit_test({.x = x, .y = y}), HitTarget{ResetButton{}});
  }
}

TEST_F(HitTestTest, JustOutsideResetButtonMisses)
{
  const SDL_Rect &b = layout.header_rects.reset_button;
  const int left = b.x;
  const int top = b.y;
  const int right = b.x + b.w - 1;
  const int bottom = b.y + b.h - 1;

  // top left
  EXPECT_EQ(layout.hit_test({.x = left - 1, .y = top}), std::nullopt);
  EXPECT_EQ(layout.hit_test({.x = left, .y = top - 1}), std::nullopt);

  // top right
  EXPECT_EQ(layout.hit_test({.x = right + 1, .y = top}), std::nullopt);
  EXPECT_EQ(layout.hit_test({.x = right, .y = top - 1}), std::nullopt);

  // bottom left
  EXPECT_EQ(layout.hit_test({.x = left - 1, .y = bottom}), std::nullopt);
  EXPECT_EQ(layout.hit_test({.x = left, .y = bottom + 1}), std::nullopt);

  // bottom right
  EXPECT_EQ(layout.hit_test({.x = right + 1, .y = bottom}), std::nullopt);
  EXPECT_EQ(layout.hit_test({.x = right, .y = bottom + 1}), std::nullopt);
}

TEST_F(HitTestTest, MineCounterAndTimerAreNotTargets)
{
  for (const SDL_Rect &rect : {layout.header_rects.mine_counter, layout.header_rects.timer})
  {
    EXPECT_EQ(layout.hit_test({.x = rect.x + (rect.w / 2), .y = rect.y + (rect.h / 2)}), std::nullopt);
  }
}
