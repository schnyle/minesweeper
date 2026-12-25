#include <algorithm>
#include <ostream>
#include <random>
#include <ranges>

#include "engine/engine.hpp"
#include "engine/grid.hpp"

Engine::Engine(const Grid<bool> &mines)
    : status_(Status::Playing), cell_grid_(mines.rows(), mines.cols()),
      mines_(static_cast<int>(std::ranges::count(mines, true)))
{
  place_mines(mines);
}

Engine Engine::from_minefield(const Grid<bool> &mines)
{
  Engine engine(mines);
  return engine;
}

void Engine::flag(const int row, const int col)
{
  Cell &cell = cell_grid_.at(row, col);
  if (game_is_finished())
  {
    return;
  }

  using enum Cell::State;
  switch (cell.state)
  {
  case Hidden:
    cell.state = Flagged;
    break;
  case Flagged:
    cell.state = Hidden;
    break;
  case Revealed:
    break;
  }
}

void Engine::reveal(const int row, const int col)
{
  Cell &cell = cell_grid_.at(row, col);
  const bool is_hidden = cell.state == Cell::State::Hidden;
  if (game_is_finished() || !is_hidden)
  {
    return;
  }

  if (status() == Status::NotStarted)
  {
    place_mines(generate_minefield({.rows = rows(), .cols = cols(), .mines = mines()}, row, col, rng_));
    status_ = Status::Playing;
  }

  flood_fill_reveal(row, col);

  if (cell.is_mine)
  {
    status_ = Status::Lost;
  }
  else if (all_safe_cells_revealed())
  {
    status_ = Status::Won;
  }
}

void Engine::chord(const int row, const int col)
{
  const Cell &cell = cell_grid_.at(row, col);
  const bool is_revealed = cell.state == Cell::State::Revealed;
  const bool flags_matches_mines = count_adjacent_flags(row, col) == cell.num_adjacent_mines;
  if (!is_revealed || !flags_matches_mines)
  {
    return;
  }

  for (const auto [r, c] : cell_grid_.neighbors(row, col))
  {
    reveal(r, c);
  }
}

void Engine::reset()
{
  status_ = Status::NotStarted;
  cell_grid_ = Grid<Cell>(rows(), cols());
}

int Engine::num_flags_placed() const
{
  return static_cast<int>(std::ranges::count(cell_grid_, Cell::State::Flagged, &Cell::state));
}

bool Engine::game_is_finished() const { return status_ == Status::Lost || status_ == Status::Won; }

bool Engine::all_safe_cells_revealed() const
{
  return std::ranges::all_of(
      cell_grid_, [](const Cell &cell) { return cell.is_mine || cell.state == Cell::State::Revealed; }
  );
}

Grid<bool> Engine::generate_minefield(const Config config, const int row_start, const int col_start, std::mt19937 &rng)
{

  using namespace std::views;
  using Position = std::tuple<int, int>; // row, col
  auto candidates = cartesian_product(iota(0, config.rows), iota(0, config.cols)) |
                    filter(
                        [&](const Position &pos)
                        {
                          const auto [row, col] = pos;
                          return std::abs(row - row_start) > 1 || std::abs(col - col_start) > 1;
                        }
                    );

  std::vector<Position> chosen;
  std::ranges::sample(candidates, std::back_inserter(chosen), config.mines, rng);

  Grid<bool> mines(config.rows, config.cols);
  for (const auto &[row, col] : chosen)
  {
    mines.at(row, col) = true;
  }

  return mines;
}

int Engine::count_adjacent_flags(const int row, const int col) const
{
  int adjacent_flags = 0;
  for (const auto [r, c] : cell_grid_.neighbors(row, col))
  {
    const Cell &cell = cell_grid_.at(r, c);
    if (cell.state == Engine::Cell::State::Flagged)
    {
      ++adjacent_flags;
    }
  }
  return adjacent_flags;
}

void Engine::place_mines(const Grid<bool> &mines)
{
  using namespace std::views;
  for (auto [row, col] : cartesian_product(iota(0, rows()), iota(0, cols())))
  {
    Cell &cell = cell_grid_.at(row, col);
    cell.is_mine = mines.at(row, col);

    for (const auto [r, c] : cell_grid_.neighbors(row, col))
    {
      if (mines.at(r, c))
      {
        ++cell.num_adjacent_mines;
      }
    }
  }
}

void Engine::flood_fill_reveal(const int row, const int col)
{
  Cell &cell = cell_grid_.at(row, col);
  if (cell.state != Cell::State::Hidden)
  {
    return;
  }
  cell.state = Cell::State::Revealed;

  if (cell.is_mine || cell.num_adjacent_mines != 0)
  {
    return;
  }

  for (const auto [r, c] : cell_grid_.neighbors(row, col))
  {
    flood_fill_reveal(r, c);
  }
}

std::ostream &operator<<(std::ostream &os, Engine::Cell::State state)
{
  using enum Engine::Cell::State;
  switch (state)
  {
  case Flagged:
    return os << "Flagged";
  case Hidden:
    return os << "Hidden";
  case Revealed:
    return os << "Revealed";
  }
  return os;
}

std::ostream &operator<<(std::ostream &os, Engine::Status status)
{
  using enum Engine::Status;

  switch (status)
  {
  case NotStarted:
    return os << "NotStarted";
  case Playing:
    return os << "Playing";
  case Won:
    return os << "Won";
  case Lost:
    return os << "Lost";
  }
  return os;
}
