#pragma once

#include <cstdint>
#include <iosfwd>
#include <random>

#include "grid.hpp"

class Engine
{
public:
  struct Config
  {
    int rows = 19;
    int cols = 24;
    int safe_radius = 1;
    double mine_frequency = 0.21;
  };

  enum class Status : uint8_t
  {
    NotStarted,
    Playing,
    Won,
    Lost,
  };

  struct Cell
  {
    enum class State : uint8_t
    {
      Hidden,
      Flagged,
      Revealed,
    };

    bool is_mine = false;
    int num_adjacent_mines = 0;
    State state = State::Hidden;
  };

  // throws std::invalid_argument on a bad config
  explicit Engine(const Config &config);

  // Use a given minefield instead of generating a random one. The game starts
  // in a playing status, since the mines are already placed. Mainly for testing.
  explicit Engine(const Grid<bool> &mines);

  [[nodiscard]] Status status() const { return status_; }
  [[nodiscard]] int rows() const { return cell_grid_.rows(); }
  [[nodiscard]] int cols() const { return cell_grid_.cols(); }
  [[nodiscard]] Cell cell(const int row, const int col) const { return cell_grid_.at(row, col); }
  [[nodiscard]] int mines() const { return mines_; }
  [[nodiscard]] int safe_radius() const { return safe_radius_; }
  [[nodiscard]] int num_flags_placed() const;

  // Toggles a cell between hidden and flagged. Does nothing to revealed cells.
  void flag(int row, int col);

  // Reveals a hidden cell, flood filling if it has no adjacent mines. Revealing
  // a mine loses the game; revealing the last safe cell wins it and flags all
  // mine cells. Does nothing to flagged or revealed cells. The first reveal
  // starts the game and places the mines, keeping cells within safe_radius of
  // this one clear.
  void reveal(int row, int col);

  // Reveals all unflagged neighbors of a revealed cell, flood filling where
  // applicable, if its adjacent flag count equals its adjacent mine count.
  // Otherwise does nothing. Flags are not checked for correctness, so a
  // misplaced flag can reveal a mine and lose the game.
  void chord(int row, int col);

  // Starts over with all cells hidden and no mines placed. Keeps the board size,
  // mine count and safe radius.
  void reset();

private:
  Status status_ = Status::NotStarted;
  Grid<Cell> cell_grid_;
  int mines_;
  int safe_radius_;
  std::mt19937 rng_{std::random_device{}()};

  [[nodiscard]] static int mine_count(const Config &config);
  [[nodiscard]] bool game_is_finished() const;
  [[nodiscard]] Grid<bool> generate_minefield(int row_start, int col_start, std::mt19937 &rng) const;
  [[nodiscard]] int count_adjacent_flags(int row, int col) const;
  [[nodiscard]] int count_adjacent_mines(int row, int col) const;
  void place_mines(const Grid<bool> &mines);
  void flood_fill_reveal(int row, int col);
  void update_status();
};

std::ostream &operator<<(std::ostream &os, Engine::Status status);

std::ostream &operator<<(std::ostream &os, Engine::Cell::State state);
