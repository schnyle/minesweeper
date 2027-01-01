#include "gui/input.hpp"
#include "gui/layout.hpp"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_stdinc.h>
#include <array>
#include <gtest/gtest.h>
#include <optional>
#include <utility>

namespace
{

constexpr Layout::Config LAYOUT_CONFIG{
    .divider_width = 20,
    .header_height_ratio = 0.1,
};

SDL_FPoint center(const SDL_Rect rect)
{
  return {
      .x = static_cast<float>(rect.x) + (static_cast<float>(rect.w) / 2.0F),
      .y = static_cast<float>(rect.y) + (static_cast<float>(rect.h) / 2.0F),
  };
}

SDL_Event mouse_down_event(const SDL_FPoint point, const Uint8 sdl_button_flag)
{
  // event.button.type and event.type refer to the same bytes
  SDL_Event event{};
  event.button.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
  event.button.button = sdl_button_flag;
  event.button.down = true;
  event.button.x = point.x;
  event.button.y = point.y;

  return event;
}

SDL_Event mouse_up_event(const SDL_FPoint point, const Uint8 sdl_button_flag)
{
  // event.button.type and event.type refer to the same bytes
  SDL_Event event{};
  event.button.type = SDL_EVENT_MOUSE_BUTTON_UP;
  event.button.button = sdl_button_flag;
  event.button.down = false;
  event.button.x = point.x;
  event.button.y = point.y;

  return event;
}

struct Target
{
  const char *name;
  SDL_Rect rect;
  HitTarget target;
};

using NamedButton = std::pair<const char *, Uint8>;

class InputTest : public testing::Test
{
protected:
  const Layout layout{{.width = 500, .height = 500}, {.rows = 10, .cols = 15}, LAYOUT_CONFIG};
  std::optional<input::Press> pressed = std::nullopt;

  const CellPosition cell_pos{.row = 2, .col = 3};

  // targets and buttons that start a press on down and complete a gesture on up
  const std::array<Target, 2> press_targets = {
      Target{.name = "cell", .rect = layout.cell_rect(cell_pos), .target = cell_pos},
      Target{.name = "reset", .rect = layout.header_rects.reset_button, .target = ResetButton{}},
  };
  const std::array<NamedButton, 2> press_buttons = {
      NamedButton{"left", SDL_BUTTON_LEFT},
      NamedButton{"middle", SDL_BUTTON_MIDDLE},
  };
};
} // namespace

TEST_F(InputTest, QuitEventsReturnQuit)
{
  SDL_Event quit_event{};
  quit_event.type = SDL_EVENT_QUIT;

  SDL_Event q_event{};
  q_event.type = SDL_EVENT_KEY_DOWN;
  q_event.key.key = SDLK_Q;

  SDL_Event esc_event{};
  esc_event.type = SDL_EVENT_KEY_DOWN;
  esc_event.key.key = SDLK_ESCAPE;

  const std::array<std::pair<const char *, SDL_Event>, 3> events = {
      std::pair{"quit", quit_event},
      std::pair{"Q", q_event},
      std::pair{"ESC", esc_event},
  };

  for (const auto &[name, event] : events)
  {
    SCOPED_TRACE(name);
    pressed.reset();
    EXPECT_EQ(input::to_action(event, layout, pressed), input::Action{input::action::Quit{}});
    EXPECT_FALSE(pressed);
  }
}

// mouse down

TEST_F(InputTest, MouseDownNoTargetClearsPress)
{
  const SDL_FPoint p = center(layout.divider_rects.top);

  const std::array<std::pair<const char *, Uint8>, 3> buttons = {
      std::pair{"left", SDL_BUTTON_LEFT},
      std::pair{"right", SDL_BUTTON_RIGHT},
      std::pair{"middle", SDL_BUTTON_MIDDLE},
  };

  for (const auto &[name, button] : buttons)
  {
    SCOPED_TRACE(name);
    const SDL_Event event = mouse_down_event(p, button);

    pressed = input::Press{ResetButton{}, SDL_BUTTON_LEFT};
    EXPECT_FALSE(input::to_action(event, layout, pressed));
    EXPECT_FALSE(pressed);
  }
}

TEST_F(InputTest, MouseDownRightOnCellFlags)
{
  const CellPosition pos{.row = 2, .col = 3};
  const SDL_FPoint p = center(layout.cell_rect(pos));
  const SDL_Event event = mouse_down_event(p, SDL_BUTTON_RIGHT);

  pressed = input::Press{ResetButton{}, SDL_BUTTON_LEFT};
  EXPECT_EQ(input::to_action(event, layout, pressed), input::Action{input::action::Flag{pos}});
  EXPECT_FALSE(pressed);
}

TEST_F(InputTest, MouseDownRightOnResetButtonDoesNothing)
{
  const SDL_FPoint p = center(layout.header_rects.reset_button);
  const SDL_Event event = mouse_down_event(p, SDL_BUTTON_RIGHT);

  pressed = input::Press{ResetButton{}, SDL_BUTTON_LEFT};
  EXPECT_FALSE(input::to_action(event, layout, pressed));
  EXPECT_FALSE(pressed);
}

TEST_F(InputTest, MouseDownLeftOrMiddleOnTargetStartsPress)
{
  for (const auto &[target_name, rect, target] : press_targets)
  {
    SCOPED_TRACE(target_name);
    for (const auto &[button_name, button] : press_buttons)
    {
      SCOPED_TRACE(button_name);
      const SDL_Event event = mouse_down_event(center(rect), button);

      // differs from every expected press, so replacement is visible
      pressed = input::Press{CellPosition{.row = 0, .col = 0}, SDL_BUTTON_MIDDLE};
      EXPECT_FALSE(input::to_action(event, layout, pressed));
      EXPECT_EQ(pressed, (input::Press{target, button}));
    }
  }
}

// mouse up

TEST_F(InputTest, MouseUpOffTargetCancelsPress)
{
  for (const auto &[target_name, rect, target] : press_targets)
  {
    SCOPED_TRACE(target_name);
    for (const auto &[button_name, button] : press_buttons)
    {
      SCOPED_TRACE(button_name);
      const SDL_Event event = mouse_up_event(center(layout.divider_rects.top), button);

      pressed = input::Press{target, button};
      EXPECT_FALSE(input::to_action(event, layout, pressed));
      EXPECT_FALSE(pressed);
    }
  }
}

TEST_F(InputTest, MouseUpWithoutPressDoesNothing)
{
  for (const auto &[target_name, rect, target] : press_targets)
  {
    SCOPED_TRACE(target_name);
    for (const auto &[button_name, button] : press_buttons)
    {
      SCOPED_TRACE(button_name);
      const SDL_Event event = mouse_up_event(center(rect), button);

      pressed = std::nullopt;
      EXPECT_FALSE(input::to_action(event, layout, pressed));
      EXPECT_FALSE(pressed);
    }
  }
}

TEST_F(InputTest, MouseUpWithDifferentButtonDoesNothing)
{
  for (const auto &[target_name, rect, target] : press_targets)
  {
    SCOPED_TRACE(target_name);
    for (const auto &[button_name, button] : press_buttons)
    {
      SCOPED_TRACE(button_name);
      const SDL_Event event = mouse_up_event(center(rect), button);

      // set pressed to same target but different button type
      const Uint8 other = (button == SDL_BUTTON_LEFT) ? SDL_BUTTON_MIDDLE : SDL_BUTTON_LEFT;
      pressed = input::Press{target, other};
      EXPECT_FALSE(input::to_action(event, layout, pressed));
      EXPECT_FALSE(pressed);
    }
  }
}

TEST_F(InputTest, MouseUpOnDifferentTargetDoesNothing)
{
  for (const auto &[target_name, rect, target] : press_targets)
  {
    SCOPED_TRACE(target_name);
    for (const auto &[button_name, button] : press_buttons)
    {
      SCOPED_TRACE(button_name);
      const SDL_Event event = mouse_up_event(center(rect), button);

      // differs from every expected press, so replacement is visible
      pressed = input::Press{CellPosition{.row = 0, .col = 0}, button};
      EXPECT_FALSE(input::to_action(event, layout, pressed));
      EXPECT_FALSE(pressed);
    }
  }
}

TEST_F(InputTest, MouseUpOnPressedTargetCompletesAction)
{
  struct Case
  {
    const char *name;
    SDL_Rect rect;
    HitTarget target;
    Uint8 button;
    std::optional<input::Action> expected;
  };

  const std::array<Case, 4> cases = {
      Case{
          .name = "left on cell",
          .rect = layout.cell_rect(cell_pos),
          .target = cell_pos,
          .button = SDL_BUTTON_LEFT,
          .expected = input::action::Reveal{cell_pos},
      },
      Case{
          .name = "middle on cell",
          .rect = layout.cell_rect(cell_pos),
          .target = cell_pos,
          .button = SDL_BUTTON_MIDDLE,
          .expected = input::action::Chord{cell_pos},
      },
      Case{
          .name = "left on reset",
          .rect = layout.header_rects.reset_button,
          .target = ResetButton{},
          .button = SDL_BUTTON_LEFT,
          .expected = input::action::Reset{},
      },
      Case{
          .name = "middle on reset",
          .rect = layout.header_rects.reset_button,
          .target = ResetButton{},
          .button = SDL_BUTTON_MIDDLE,
          .expected = std::nullopt,
      },
  };

  for (const auto &[name, rect, target, button, expected] : cases)
  {
    SCOPED_TRACE(name);
    const SDL_Event event = mouse_up_event(center(rect), button);

    pressed = input::Press{target, button};
    EXPECT_EQ(input::to_action(event, layout, pressed), expected);
    EXPECT_FALSE(pressed);
  }
}
