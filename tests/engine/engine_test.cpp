#include <concepts>
#include <format>
#include <gtest/gtest.h>
#include <initializer_list>
#include <stdexcept>
#include <utility>

#include "engine/engine.hpp"
#include "engine/grid.hpp"

namespace
{
void for_each_cell(const Engine &engine, std::invocable<int, int> auto f)
{
  for (int row = 0; row < engine.rows(); ++row)
  {
    for (int col = 0; col < engine.cols(); ++col)
    {
      SCOPED_TRACE(std::format("row={}, col={}", row, col));
      f(row, col);
    }
  }
}

// "X" is a mine, anything else is safe
Grid<bool> minefield(const std::initializer_list<std::string_view> layout)
{
  const int rows = static_cast<int>(layout.size());
  const int cols = static_cast<int>(layout.begin()->size());
  Grid<bool> mines(rows, cols);

  int row = 0;
  for (const std::string_view line : layout)
  {
    if (std::cmp_not_equal(cols, line.size()))
    {
      throw std::invalid_argument("minefield rows must all have the same length");
    }

    for (int col = 0; col < cols; ++col)
    {
      mines.at(row, col) = line[col] == 'X';
    }

    ++row;
  }
  return mines;
}

// mines actually on the board, as opposed to the configured count from Engine::mines()
int count_mines(const Engine &engine)
{
  int count = 0;
  for_each_cell(engine, [&](const int row, const int col) { count += engine.cell(row, col).is_mine ? 1 : 0; });
  return count;
}
} // namespace

// Initialization

TEST(EngineInitialization, RejectsNonPositiveDimensions)
{
  EXPECT_THROW(Engine({.rows = 0, .cols = 4, .mines = 1}), std::invalid_argument);
  EXPECT_THROW(Engine({.rows = -1, .cols = 4, .mines = 1}), std::invalid_argument);
  EXPECT_THROW(Engine({.rows = 3, .cols = 0, .mines = 1}), std::invalid_argument);
  EXPECT_THROW(Engine({.rows = 3, .cols = -1, .mines = 1}), std::invalid_argument);
}

TEST(EngineInitialization, RejectsNonPositiveMines)
{
  EXPECT_THROW(Engine({.rows = 3, .cols = 4, .mines = 0}), std::invalid_argument);
  EXPECT_THROW(Engine({.rows = 3, .cols = 4, .mines = -1}), std::invalid_argument);
}

TEST(EngineInitialization, RejectsNonNegativeSafeRadius)
{
  EXPECT_NO_THROW(Engine({.rows = 4, .cols = 4, .mines = 4, .safe_radius = 1}));
  EXPECT_NO_THROW(Engine({.rows = 4, .cols = 4, .mines = 4, .safe_radius = 0}));
  EXPECT_THROW(Engine({.rows = 4, .cols = 4, .mines = 4, .safe_radius = -1}), std::invalid_argument);
}

TEST(EngineInitialization, RejectsBoardTooSmallForMinesAndSafeArea)
{
  // [safe area + mines <= board] board: 5x5=25; safe area: 3x3=9; mines: 16
  EXPECT_NO_THROW(Engine({.rows = 5, .cols = 5, .mines = 16, .safe_radius = 1}));

  // [safe area + mines > board] board: 5x5=25; safe area: 3x3=9; mines: 16 + 1
  EXPECT_THROW(Engine({.rows = 5, .cols = 5, .mines = 17, .safe_radius = 1}), std::invalid_argument);

  // [safe area > board] board: 5x5=25; safe area: 7x7=49; mines: 1
  EXPECT_THROW(Engine({.rows = 5, .cols = 5, .mines = 1, .safe_radius = 3}), std::invalid_argument);

  // [mines > board] board: 5x5=25; safe area: 3x3=9; mines: 49
  EXPECT_THROW(Engine({.rows = 5, .cols = 5, .mines = 49, .safe_radius = 1}), std::invalid_argument);
}

TEST(EngineInitialization, ReportsRowsAndColsItWasConstructedWith)
{
  Engine e({.rows = 3, .cols = 4, .mines = 1});
  EXPECT_EQ(e.rows(), 3);
  EXPECT_EQ(e.cols(), 4);
}

TEST(EngineInitialization, ReportsMineCountContructedWith)
{
  Engine e({.rows = 4, .cols = 4, .mines = 7});
  EXPECT_EQ(e.mines(), 7);
}

TEST(EngineInitialization, ReportsSafeRadiusContructedWith)
{
  Engine e({.rows = 7, .cols = 7, .mines = 3, .safe_radius = 2});
  EXPECT_EQ(e.safe_radius(), 2);
}

TEST(EngineInitialization, NewCellsAreHidden)
{
  Engine e({.rows = 3, .cols = 4, .mines = 1});
  for_each_cell(
      e, [&](const int row, const int col) { EXPECT_EQ(e.cell(row, col).state, Engine::Cell::State::Hidden); }
  );
}

TEST(EngineInitialization, NewCellsAreNotMines)
{
  Engine e({.rows = 3, .cols = 4, .mines = 1});
  for_each_cell(e, [&](const int row, const int col) { EXPECT_FALSE(e.cell(row, col).is_mine); });
}

TEST(EngineInitialization, NewEngineIsNotStarted)
{
  Engine e({.rows = 3, .cols = 4, .mines = 1});
  EXPECT_EQ(e.status(), Engine::Status::NotStarted);
}

TEST(EngineInitialization, InvalidCellAccessThrowsOutOfRange)
{
  Engine e({.rows = 3, .cols = 4, .mines = 1});
  EXPECT_THROW((void)e.cell(-1, 3), std::out_of_range);
  EXPECT_THROW((void)e.cell(2, -1), std::out_of_range);
  EXPECT_THROW((void)e.cell(3, 3), std::out_of_range);
  EXPECT_THROW((void)e.cell(2, 4), std::out_of_range);
}

TEST(EngineInitialization, FactoryMethodPlacesMines)
{
  Grid<bool> mines = minefield({
      "...X",
      "X...",
      "XXX.",
  });
  Engine e = Engine(mines);

  for_each_cell(e, [&](const int row, const int col) { EXPECT_EQ(e.cell(row, col).is_mine, mines.at(row, col)); });
}

// Minefield Generation

TEST(EngineMinefieldGeneration, ReportsCellAdjacencyCounts)
{
  // minefield 1
  Grid<bool> mines1 = minefield({
      "XXX",
      ".X.",
      ".XX",
  });
  Engine e1 = Engine(mines1);

  EXPECT_EQ(e1.cell(0, 0).num_adjacent_mines, 2);
  EXPECT_EQ(e1.cell(0, 1).num_adjacent_mines, 3);
  EXPECT_EQ(e1.cell(0, 2).num_adjacent_mines, 2);
  EXPECT_EQ(e1.cell(1, 0).num_adjacent_mines, 4);
  EXPECT_EQ(e1.cell(1, 1).num_adjacent_mines, 5);
  EXPECT_EQ(e1.cell(1, 2).num_adjacent_mines, 5);
  EXPECT_EQ(e1.cell(2, 0).num_adjacent_mines, 2);
  EXPECT_EQ(e1.cell(2, 1).num_adjacent_mines, 2);
  EXPECT_EQ(e1.cell(2, 2).num_adjacent_mines, 2);

  // minefield 2
  Grid<bool> mines2 = minefield({
      "X...",
      "..X.",
      "....",
  });
  Engine e2 = Engine(mines2);

  EXPECT_EQ(e2.cell(0, 0).num_adjacent_mines, 0);
  EXPECT_EQ(e2.cell(0, 1).num_adjacent_mines, 2);
  EXPECT_EQ(e2.cell(0, 2).num_adjacent_mines, 1);
  EXPECT_EQ(e2.cell(0, 3).num_adjacent_mines, 1);
  EXPECT_EQ(e2.cell(1, 0).num_adjacent_mines, 1);
  EXPECT_EQ(e2.cell(1, 1).num_adjacent_mines, 2);
  EXPECT_EQ(e2.cell(1, 2).num_adjacent_mines, 0);
  EXPECT_EQ(e2.cell(1, 3).num_adjacent_mines, 1);
  EXPECT_EQ(e2.cell(2, 0).num_adjacent_mines, 0);
  EXPECT_EQ(e2.cell(2, 1).num_adjacent_mines, 1);
  EXPECT_EQ(e2.cell(2, 2).num_adjacent_mines, 1);
  EXPECT_EQ(e2.cell(2, 3).num_adjacent_mines, 1);
}

TEST(EngineMinefieldGeneration, PlacesConfiguredNumberOfMines)
{
  Engine e({.rows = 4, .cols = 5, .mines = 7});
  e.reveal(0, 0);

  EXPECT_EQ(count_mines(e), 7);
}

TEST(EngineMinefieldGeneration, FirstRevealHasNoMinesInSafeAreaCentered5x5)
{
  Engine e({.rows = 5, .cols = 5, .mines = 16, .safe_radius = 1});
  const Grid<bool> expected = minefield({
      "XXXXX",
      "X...X",
      "X...X",
      "X...X",
      "XXXXX",
  });

  e.reveal(2, 2);
  for_each_cell(e, [&](const int row, const int col) { EXPECT_EQ(e.cell(row, col).is_mine, expected.at(row, col)); });
}

TEST(EngineMinefieldGeneration, FirstRevealHasNoMinesInSafeAreaCentered7x7)
{
  Engine e({.rows = 7, .cols = 7, .mines = 24, .safe_radius = 2});
  const Grid<bool> expected = minefield({
      "XXXXXXX",
      "X.....X",
      "X.....X",
      "X.....X",
      "X.....X",
      "X.....X",
      "XXXXXXX",
  });

  e.reveal(3, 3);
  for_each_cell(e, [&](const int row, const int col) { EXPECT_EQ(e.cell(row, col).is_mine, expected.at(row, col)); });
}

TEST(EngineMinefieldGeneration, FirstRevealHasNoMinesInSafeAreaCorner)
{

  Engine e({.rows = 5, .cols = 5, .mines = 16});

  const Grid<bool> expected = minefield({
      "...XX",
      "...XX",
      "...XX",
      "XXXXX",
      "XXXXX",
  });

  e.reveal(1, 1);
  for_each_cell(e, [&](const int row, const int col) { EXPECT_EQ(e.cell(row, col).is_mine, expected.at(row, col)); });
}

// Reveal

TEST(EngineReveal, OnHiddenSwitchesToRevealed)
{
  Engine e({.rows = 3, .cols = 4, .mines = 1});
  ASSERT_EQ(e.cell(1, 2).state, Engine::Cell::State::Hidden);

  e.reveal(1, 2);
  EXPECT_EQ(e.cell(1, 2).state, Engine::Cell::State::Revealed);
}

TEST(EngineReveal, OnFlaggedDoesNothing)
{
  Engine e({.rows = 3, .cols = 4, .mines = 1});
  e.flag(1, 2);
  ASSERT_EQ(e.cell(1, 2).state, Engine::Cell::State::Flagged);

  e.reveal(1, 2);
  EXPECT_EQ(e.cell(1, 2).state, Engine::Cell::State::Flagged);
}

TEST(EngineReveal, OnFlaggedDoesNotStartGame)
{
  Engine e({.rows = 3, .cols = 4, .mines = 1});
  ASSERT_EQ(e.status(), Engine::Status::NotStarted);

  e.flag(1, 2);
  ASSERT_EQ(e.cell(1, 2).state, Engine::Cell::State::Flagged);

  e.reveal(1, 2);
  EXPECT_EQ(e.status(), Engine::Status::NotStarted);
}

TEST(EngineReveal, OnRevealedDoesNothing)
{
  Engine e({.rows = 3, .cols = 4, .mines = 1});
  e.reveal(1, 2);
  ASSERT_EQ(e.cell(1, 2).state, Engine::Cell::State::Revealed);

  e.reveal(1, 2);
  ASSERT_EQ(e.cell(1, 2).state, Engine::Cell::State::Revealed);
}

TEST(EngineReveal, OnNotStartedGameStartsGame)
{
  // With 2 rows and 1 mine, the safe cell sharing the mine's column is never reached by the
  // first flood fill, so the first reveal can't win.
  Engine e({.rows = 2, .cols = 5, .mines = 1});
  ASSERT_EQ(e.status(), Engine::Status::NotStarted);

  e.reveal(0, 0);
  EXPECT_EQ(e.status(), Engine::Status::Playing);
}

TEST(EngineReveal, OnMineLosesGame)
{
  Grid<bool> minefield(3, 4);
  minefield.at(0, 0) = true;

  Engine e = Engine(minefield);
  ASSERT_TRUE(e.cell(0, 0).is_mine);
  ASSERT_EQ(e.cell(0, 0).state, Engine::Cell::State::Hidden);

  ASSERT_NE(e.status(), Engine::Status::Lost);
  e.reveal(0, 0);
  EXPECT_EQ(e.status(), Engine::Status::Lost);
  EXPECT_EQ(e.cell(0, 0).state, Engine::Cell::State::Revealed);
}

TEST(EngineReveal, OnFinalSafeCellWinsGame)
{
  Grid<bool> mines = minefield({
      ".X.",
  });
  Engine e = Engine(mines);

  ASSERT_EQ(e.cell(0, 0).state, Engine::Cell::State::Hidden);
  e.reveal(0, 0);
  ASSERT_EQ(e.cell(0, 0).state, Engine::Cell::State::Revealed);
  ASSERT_NE(e.status(), Engine::Status::Won);

  e.reveal(0, 2);
  EXPECT_EQ(e.cell(0, 2).state, Engine::Cell::State::Revealed);
  EXPECT_EQ(e.status(), Engine::Status::Won);
}

TEST(EngineReveal, OnLostGameDoesNothing)
{
  Grid<bool> mines = minefield({
      ".X.",
  });
  Engine e = Engine(mines);

  ASSERT_EQ(e.cell(0, 1).state, Engine::Cell::State::Hidden);
  ASSERT_TRUE(e.cell(0, 1).is_mine);
  e.reveal(0, 1);
  ASSERT_EQ(e.cell(0, 1).state, Engine::Cell::State::Revealed);
  ASSERT_EQ(e.status(), Engine::Status::Lost);

  ASSERT_EQ(e.cell(0, 0).state, Engine::Cell::State::Hidden);
  e.reveal(0, 0);
  EXPECT_EQ(e.cell(0, 0).state, Engine::Cell::State::Hidden);
  EXPECT_EQ(e.status(), Engine::Status::Lost);
}

TEST(EngineReveal, OnWonGameDoesNothing)
{
  Grid<bool> mines = minefield({
      ".X.",
  });
  Engine e = Engine(mines);

  ASSERT_EQ(e.cell(0, 0).state, Engine::Cell::State::Hidden);
  ASSERT_EQ(e.cell(0, 2).state, Engine::Cell::State::Hidden);
  e.reveal(0, 0);
  e.reveal(0, 2);
  ASSERT_EQ(e.cell(0, 0).state, Engine::Cell::State::Revealed);
  ASSERT_EQ(e.cell(0, 2).state, Engine::Cell::State::Revealed);
  ASSERT_EQ(e.status(), Engine::Status::Won);

  ASSERT_NE(e.cell(0, 1).state, Engine::Cell::State::Revealed);
  e.reveal(0, 1);
  EXPECT_NE(e.cell(0, 1).state, Engine::Cell::State::Revealed);
  EXPECT_EQ(e.status(), Engine::Status::Won);
}

TEST(EngineReveal, OnFinishedGameStillThrowsOutOfRange)
{
  Grid<bool> mines = minefield({
      ".X.",
  });

  // lost
  Engine e_lost = Engine(mines);
  e_lost.reveal(0, 1);
  ASSERT_EQ(e_lost.status(), Engine::Status::Lost);

  EXPECT_THROW(e_lost.reveal(-1, -1), std::out_of_range);

  // won
  Engine e_won = Engine(mines);
  e_won.reveal(0, 0);
  e_won.reveal(0, 2);
  ASSERT_EQ(e_won.status(), Engine::Status::Won);

  EXPECT_THROW(e_won.reveal(-1, -1), std::out_of_range);
}

TEST(EngineReveal, FloodFillWinsGame)
{
  Grid<bool> mines = minefield({
      "...X",
  });

  Engine e = Engine(mines);
  e.reveal(0, 0);
  EXPECT_EQ(e.status(), Engine::Status::Won);
}

// Flag

TEST(EngineFlag, UpdatesPlacedFlagsCounter)
{
  Engine e({.rows = 3, .cols = 4, .mines = 1});
  ASSERT_EQ(e.num_flags_placed(), 0);

  e.flag(0, 0);
  EXPECT_EQ(e.num_flags_placed(), 1);

  e.flag(0, 0);
  EXPECT_EQ(e.num_flags_placed(), 0);

  e.flag(1, 1);
  EXPECT_EQ(e.num_flags_placed(), 1);

  e.flag(0, 0);
  EXPECT_EQ(e.num_flags_placed(), 2);
}

TEST(EngineFlag, OnHiddenSwitchesToFlag)
{
  Engine e({.rows = 3, .cols = 4, .mines = 1});
  ASSERT_EQ(e.cell(1, 2).state, Engine::Cell::State::Hidden);

  e.flag(1, 2);
  EXPECT_EQ(e.cell(1, 2).state, Engine::Cell::State::Flagged);
}

TEST(EngineFlag, OnFlaggedSwitchesToHidden)
{
  Engine e({.rows = 3, .cols = 4, .mines = 1});
  e.flag(1, 2);
  ASSERT_EQ(e.cell(1, 2).state, Engine::Cell::State::Flagged);

  e.flag(1, 2);
  EXPECT_EQ(e.cell(1, 2).state, Engine::Cell::State::Hidden);
}

TEST(EngineFlag, OnRevealedDoesNothing)
{
  Engine e({.rows = 3, .cols = 4, .mines = 1});
  e.reveal(1, 2);
  ASSERT_EQ(e.cell(1, 2).state, Engine::Cell::State::Revealed);

  e.flag(1, 2);
  EXPECT_EQ(e.cell(1, 2).state, Engine::Cell::State::Revealed);
}

TEST(EngineFlag, OnLostGameDoesNothing)
{
  Grid<bool> mines = minefield({
      ".X.",
  });
  Engine e = Engine(mines);

  ASSERT_EQ(e.cell(0, 1).state, Engine::Cell::State::Hidden);
  ASSERT_TRUE(e.cell(0, 1).is_mine);
  e.reveal(0, 1);
  ASSERT_EQ(e.cell(0, 1).state, Engine::Cell::State::Revealed);
  ASSERT_EQ(e.status(), Engine::Status::Lost);

  ASSERT_EQ(e.cell(0, 0).state, Engine::Cell::State::Hidden);
  e.flag(0, 0);
  EXPECT_EQ(e.cell(0, 0).state, Engine::Cell::State::Hidden);
  EXPECT_EQ(e.status(), Engine::Status::Lost);
}

TEST(EngineFlag, OnWonGameDoesNothing)
{
  Grid<bool> mines = minefield({
      ".X.",
  });
  Engine e = Engine(mines);

  ASSERT_EQ(e.cell(0, 0).state, Engine::Cell::State::Hidden);
  ASSERT_EQ(e.cell(0, 2).state, Engine::Cell::State::Hidden);
  e.reveal(0, 0);
  e.reveal(0, 2);
  ASSERT_EQ(e.cell(0, 0).state, Engine::Cell::State::Revealed);
  ASSERT_EQ(e.cell(0, 2).state, Engine::Cell::State::Revealed);
  ASSERT_EQ(e.status(), Engine::Status::Won);

  const auto before = e.cell(0, 1).state;
  e.flag(0, 1);
  EXPECT_EQ(e.cell(0, 1).state, before);
  EXPECT_EQ(e.status(), Engine::Status::Won);
}

TEST(EngineFlag, OnFinishedGameStillThrowsOutOfRange)
{
  Grid<bool> mines = minefield({
      ".X.",
  });

  // lost
  Engine e_lost = Engine(mines);
  e_lost.reveal(0, 1);
  ASSERT_EQ(e_lost.status(), Engine::Status::Lost);

  EXPECT_THROW(e_lost.flag(-1, -1), std::out_of_range);

  // won
  Engine e_won = Engine(mines);
  e_won.reveal(0, 0);
  e_won.reveal(0, 2);
  ASSERT_EQ(e_won.status(), Engine::Status::Won);

  EXPECT_THROW(e_won.flag(-1, -1), std::out_of_range);
}

TEST(EngineFloodFill, StopsAtFlags)
{
  Grid<bool> mines = minefield({
      "....X",
  });
  Engine e = Engine(mines);
  e.flag(0, 1);

  e.reveal(0, 0);
  EXPECT_EQ(e.cell(0, 0).state, Engine::Cell::State::Revealed);
  EXPECT_EQ(e.cell(0, 1).state, Engine::Cell::State::Flagged);
  EXPECT_EQ(e.cell(0, 2).state, Engine::Cell::State::Hidden);
  EXPECT_EQ(e.cell(0, 3).state, Engine::Cell::State::Hidden);
}

// Chord

TEST(EngineChord, OutOfRangeThrows)
{
  Grid<bool> mines = minefield({
      ".X.",
  });

  // playing
  Engine e_playing = Engine(mines);
  EXPECT_THROW(e_playing.chord(-1, 0), std::out_of_range);
  EXPECT_THROW(e_playing.chord(0, -1), std::out_of_range);
  EXPECT_THROW(e_playing.chord(1, 0), std::out_of_range);
  EXPECT_THROW(e_playing.chord(0, 3), std::out_of_range);

  // lost
  Engine e_lost = Engine(mines);
  e_lost.reveal(0, 1);
  ASSERT_EQ(e_lost.status(), Engine::Status::Lost);
  EXPECT_THROW(e_lost.chord(-1, -1), std::out_of_range);

  // won
  Engine e_won = Engine(mines);
  e_won.reveal(0, 0);
  e_won.reveal(0, 2);
  ASSERT_EQ(e_won.status(), Engine::Status::Won);
  EXPECT_THROW(e_won.chord(-1, -1), std::out_of_range);
}

TEST(EngineChord, OnHiddenCellDoesNothing)
{
  Engine e({.rows = 3, .cols = 4, .mines = 3});
  e.chord(1, 1);

  for_each_cell(
      e, [&e](const int row, const int col) { EXPECT_EQ(e.cell(row, col).state, Engine::Cell::State::Hidden); }
  );
}

TEST(EngineChord, OnFlaggedCellDoesNothing)
{
  Grid<bool> mines = minefield({
      "X..",
  });
  Engine e = Engine(mines);
  e.flag(0, 1);

  e.chord(0, 1);
  EXPECT_EQ(e.cell(0, 0).state, Engine::Cell::State::Hidden);
  EXPECT_EQ(e.cell(0, 1).state, Engine::Cell::State::Flagged);
  EXPECT_EQ(e.cell(0, 2).state, Engine::Cell::State::Hidden);
}

TEST(EngineChord, RevealsAdjacentCells)
{
  Grid<bool> mines = minefield({
      "X..",
      "...",
      "..X",
  });
  Engine e = Engine(mines);
  e.flag(0, 0);
  e.flag(2, 2);

  e.reveal(1, 1);
  e.chord(1, 1);
  for_each_cell(
      e,
      [&e](const int row, const int col)
      {
        const Engine::Cell::State &state = e.cell(row, col).state;
        if ((row == 0 && col == 0) || (row == 2 && col == 2))
        {
          EXPECT_EQ(state, Engine::Cell::State::Flagged);
        }
        else
        {
          EXPECT_EQ(state, Engine::Cell::State::Revealed);
        }
      }
  );
}

TEST(EngineChord, WithMismatchedFlagCountDoesNothing)
{
  Grid<bool> mines = minefield({
      "X..",
      "...",
      "..X",
  });

  // Under - 1 flag
  Engine e_under = Engine(mines);
  e_under.flag(0, 0);

  e_under.reveal(1, 1);
  e_under.chord(1, 1);
  for_each_cell(
      e_under,
      [&e_under](const int row, const int col)
      {
        const Engine::Cell &cell = e_under.cell(row, col);
        if (row == 0 && col == 0)
        {
          EXPECT_EQ(cell.state, Engine::Cell::State::Flagged);
        }
        else if (row == 1 && col == 1)
        {
          EXPECT_EQ(cell.state, Engine::Cell::State::Revealed);
        }
        else
        {
          EXPECT_EQ(cell.state, Engine::Cell::State::Hidden);
        }
      }
  );

  // Over - 3 flags
  Engine e_over = Engine(mines);
  e_over.flag(0, 0);
  e_over.flag(1, 2);
  e_over.flag(2, 2);

  e_over.reveal(1, 1);
  e_over.chord(1, 1);
  for_each_cell(
      e_over,
      [&e_over](const int row, const int col)
      {
        const Engine::Cell &cell = e_over.cell(row, col);
        if ((row == 0 && col == 0) || (row == 1 && col == 2) || (row == 2 && col == 2))
        {
          EXPECT_EQ(cell.state, Engine::Cell::State::Flagged);
        }
        else if (row == 1 && col == 1)
        {
          EXPECT_EQ(cell.state, Engine::Cell::State::Revealed);
        }
        else
        {
          EXPECT_EQ(cell.state, Engine::Cell::State::Hidden);
        }
      }
  );
}

TEST(EngineChord, ThrowsOnInvalidAccess)
{
  Engine e({.rows = 3, .cols = 4, .mines = 3});
  EXPECT_THROW(e.chord(-1, -1), std::out_of_range);
}

TEST(EngineChord, OnIncorrectFlagsLosesGame)
{
  Grid<bool> mines = minefield({
      "X..",
  });
  Engine e = Engine(mines);

  e.reveal(0, 1);
  e.flag(0, 2);

  ASSERT_EQ(e.status(), Engine::Status::Playing);
  e.chord(0, 1);
  EXPECT_EQ(e.status(), Engine::Status::Lost);
  EXPECT_EQ(e.cell(0, 0).state, Engine::Cell::State::Revealed);
  EXPECT_EQ(e.cell(0, 2).state, Engine::Cell::State::Flagged);
}

TEST(EngineChord, OnFinalSafeCellWinsGame)
{
  Grid<bool> mines = minefield({
      "X..",
  });
  Engine e = Engine(mines);

  e.reveal(0, 1);
  e.flag(0, 0);

  ASSERT_EQ(e.status(), Engine::Status::Playing);
  e.chord(0, 1);
  EXPECT_EQ(e.status(), Engine::Status::Won);
  EXPECT_EQ(e.cell(0, 2).state, Engine::Cell::State::Revealed);
}

TEST(EngineChord, TriggersFloodFill)
{
  Grid<bool> mines = minefield({
      "X....",
  });
  Engine e = Engine(mines);

  e.reveal(0, 1);
  e.flag(0, 0);
  ASSERT_EQ(e.cell(0, 2).state, Engine::Cell::State::Hidden);

  e.chord(0, 1);
  EXPECT_EQ(e.cell(0, 0).state, Engine::Cell::State::Flagged);
  EXPECT_EQ(e.cell(0, 1).state, Engine::Cell::State::Revealed);
  EXPECT_EQ(e.cell(0, 2).state, Engine::Cell::State::Revealed);
  EXPECT_EQ(e.cell(0, 3).state, Engine::Cell::State::Revealed);
  EXPECT_EQ(e.cell(0, 4).state, Engine::Cell::State::Revealed);
}

TEST(EngineChord, LosingGameStillRevealsAllNeighbors)
{
  Grid<bool> mines = minefield({
      "X..",
      "...",
  });
  Engine e = Engine(mines);

  e.flag(0, 1);
  e.reveal(1, 1);
  e.chord(1, 1);
  ASSERT_EQ(e.status(), Engine::Status::Lost);
  EXPECT_EQ(e.cell(0, 0).state, Engine::Cell::State::Revealed);
  EXPECT_EQ(e.cell(0, 2).state, Engine::Cell::State::Revealed);
  EXPECT_EQ(e.cell(1, 0).state, Engine::Cell::State::Revealed);
  EXPECT_EQ(e.cell(1, 1).state, Engine::Cell::State::Revealed);
  EXPECT_EQ(e.cell(1, 2).state, Engine::Cell::State::Revealed);
}

TEST(EngineChord, OnLostGameDoesNothing)
{
  Grid<bool> mines = minefield({
      "X..X",
  });
  Engine e = Engine(mines);

  // chordable: one adjacent mine, one adjacent flag
  e.flag(0, 0);
  e.reveal(0, 1);
  ASSERT_EQ(e.cell(0, 1).state, Engine::Cell::State::Revealed);

  // lose on the other mine
  e.reveal(0, 3);
  ASSERT_EQ(e.status(), Engine::Status::Lost);

  ASSERT_EQ(e.cell(0, 2).state, Engine::Cell::State::Hidden);
  e.chord(0, 1);
  EXPECT_EQ(e.cell(0, 2).state, Engine::Cell::State::Hidden);
  EXPECT_EQ(e.status(), Engine::Status::Lost);
}

TEST(EngineChord, OnWonGameDoesNothing)
{
  Grid<bool> mines = minefield({
      ".X.",
  });
  Engine e = Engine(mines);

  e.flag(0, 1);
  e.reveal(0, 0);
  e.reveal(0, 2);
  ASSERT_EQ(e.status(), Engine::Status::Won);

  e.chord(0, 0);
  EXPECT_EQ(e.cell(0, 1).state, Engine::Cell::State::Flagged);
  EXPECT_EQ(e.status(), Engine::Status::Won);
}

// Flood Fill

TEST(EngineFloodFill, TriggersOnReveal)
{
  Grid<bool> mines = minefield({
      "..X.",
  });
  Engine e = Engine(mines);

  e.reveal(0, 0);

  EXPECT_EQ(e.cell(0, 0).state, Engine::Cell::State::Revealed);
  EXPECT_EQ(e.cell(0, 1).state, Engine::Cell::State::Revealed);
  EXPECT_EQ(e.cell(0, 2).state, Engine::Cell::State::Hidden);
  EXPECT_EQ(e.cell(0, 3).state, Engine::Cell::State::Hidden);
}

TEST(EngineFloodFill, SpreadsInAllDirections)
{
  Grid<bool> mines = minefield({
      "XXXXX",
      "X...X",
      "X...X",
      "X...X",
      "XXXXX",
  });

  Engine e = Engine(mines);
  e.reveal(2, 2);

  for_each_cell(
      e,
      [&](const int row, const int col)
      {
        const Engine::Cell &cell = e.cell(row, col);
        const bool is_revealed = cell.state == Engine::Cell::State::Revealed;
        EXPECT_EQ(is_revealed, !cell.is_mine);
      }
  );
}

TEST(EngineFloodFill, ContinuesThroughCellsWithNoAdjacentMines)
{
  Grid<bool> mines = minefield({
      "...X.",
  });
  Engine e = Engine(mines);

  e.reveal(0, 0);

  EXPECT_EQ(e.cell(0, 0).state, Engine::Cell::State::Revealed);
  EXPECT_EQ(e.cell(0, 1).state, Engine::Cell::State::Revealed);
  EXPECT_EQ(e.cell(0, 2).state, Engine::Cell::State::Revealed);
  EXPECT_EQ(e.cell(0, 3).state, Engine::Cell::State::Hidden);
  EXPECT_EQ(e.cell(0, 4).state, Engine::Cell::State::Hidden);
}

TEST(EngineFloodFill, HandlesLargeBoard)
{
  Grid<bool> mines(500, 500);
  mines.at(0, 0) = true;
  Engine e = Engine(mines);

  e.reveal(499, 499);
  EXPECT_EQ(e.status(), Engine::Status::Won);
}

// Reset

TEST(EngineReset, RestoresInitialState)
{
  Engine e({.rows = 5, .cols = 5, .mines = 16});
  e.reveal(2, 2);
  ASSERT_NE(e.status(), Engine::Status::NotStarted);

  e.reset();

  EXPECT_EQ(e.status(), Engine::Status::NotStarted);
  for_each_cell(
      e,
      [&](const int row, const int col)
      {
        const Engine::Cell cell = e.cell(row, col);
        EXPECT_EQ(cell.state, Engine::Cell::State::Hidden);
        EXPECT_FALSE(cell.is_mine);
        EXPECT_EQ(cell.num_adjacent_mines, 0);
      }
  );
}

TEST(EngineReset, MaintainsDimensionsAndMineCount)
{
  Engine e({.rows = 5, .cols = 6, .mines = 16});
  e.reveal(1, 2);
  ASSERT_EQ(count_mines(e), 16);

  e.reset();
  EXPECT_EQ(count_mines(e), 0);

  e.reveal(4, 3);
  EXPECT_EQ(count_mines(e), 16);
  EXPECT_EQ(e.rows(), 5);
  EXPECT_EQ(e.cols(), 6);
}

// TODO: include this with the EngineFinishedGame suite when the `tdd` branch merges
TEST(EngineFinishedGame, SetsAllMinesToFlaggedOnWin)
{
  Engine e(minefield({"X.X"}));

  e.reveal(0, 1);
  EXPECT_EQ(e.status(), Engine::Status::Won);
  EXPECT_EQ(e.cell(0, 0).state, Engine::Cell::State::Flagged);
  EXPECT_EQ(e.cell(0, 2).state, Engine::Cell::State::Flagged);
}
