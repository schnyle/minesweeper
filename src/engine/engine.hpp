#pragma once

#include <cstdint>
#include <iosfwd>
#include <random>
#include <stdexcept>

#include "grid.hpp"

class Engine
{
public:
  struct Config
  {
    int rows;
    int cols;
    int mines;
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

  // throws std::invalid_argument unless rows and cols are positive and 1 <= mines <= rows * cols - 9
  // (the first reveal and its neighbors are always safe)
  Engine(Config config) : cell_grid_{config.rows, config.cols}, mines_(config.mines)
  {
    if (config.mines <= 0)
    {
      throw std::invalid_argument(
          std::format("Engine initalization requires positive mine count (got {}).", config.mines)
      );
    }

    const int max_num_mines = (config.rows * config.cols) - (3 * 3);
    if (config.mines > max_num_mines)
    {
      throw std::invalid_argument(
          std::format(
              "Engine with grid {}x{} can have most {} mines, but got {}.",
              config.rows,
              config.cols,
              max_num_mines,
              config.mines
          )
      );
    }
  }

  // factory method for testing
  [[nodiscard]] static Engine from_minefield(const Grid<bool> &mines);

  [[nodiscard]] Status status() const { return status_; }
  [[nodiscard]] int rows() const { return cell_grid_.rows(); }
  [[nodiscard]] int cols() const { return cell_grid_.cols(); }
  [[nodiscard]] Cell cell(const int row, const int col) const { return cell_grid_.at(row, col); }
  [[nodiscard]] int mines() const { return mines_; }

  [[nodiscard]] int num_flags_placed() const;

  void flag(int row, int col);

  void reveal(int row, int col);

  // Reveals all unflagged neighbors of a revealed cell, flood filling where applicable, if its adjacent
  // flag count equals its adjacent mine count. Otherwise does nothing. Flags are not checked for
  // correctness, so a misplaced flag can reveal a mine and lose the game.
  void chord(int row, int col);

  void reset();

private:
  Status status_ = Status::NotStarted;
  Grid<Cell> cell_grid_;
  int mines_;
  std::mt19937 rng_{std::random_device{}()};

  Engine(const Grid<bool> &mines);

  [[nodiscard]] bool game_is_finished() const;
  [[nodiscard]] bool all_safe_cells_revealed() const;
  [[nodiscard]] static Grid<bool> generate_minefield(Config config, int row_start, int col_start, std::mt19937 &rng);
  [[nodiscard]] int count_adjacent_flags(int row, int col) const;
  void place_mines(const Grid<bool> &mines);
  void flood_fill_reveal(int row, int col);
};

std::ostream &operator<<(std::ostream &os, Engine::Status status);

std::ostream &operator<<(std::ostream &os, Engine::Cell::State state);
