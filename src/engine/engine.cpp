#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <format>
#include <iterator>
#include <ostream>
#include <random>
#include <ranges>
#include <stdexcept>
#include <tuple>
#include <vector>

#include "engine/engine.hpp"
#include "engine/grid.hpp"

Engine::Engine(const Config &config)
    : cell_grid_{config.rows, config.cols}, mines_(mine_count(config)), safe_radius_(config.safe_radius)
{
  if (mines_ <= 0)
  {
    throw std::invalid_argument(
        std::format(
            "Engine requires positive mine count (rows={}, cols={}, mine_frequency={} yields {} mines).",
            config.rows,
            config.cols,
            config.mine_frequency,
            mines_
        )
    );
  }

  if (config.safe_radius < 0)
  {
    throw std::invalid_argument(std::format("Engine requires non-negative safe radius (got {}).", config.safe_radius));
  }

  const int num_cells = config.rows * config.cols;
  const int safe_area_width = (2 * config.safe_radius) + 1;
  const int safe_area_cells = safe_area_width * safe_area_width;
  if (num_cells < (safe_area_cells + mines_))
  {
    throw std::invalid_argument(
        std::format(
            "grid with {}x{}={} cells too small for {} mines and safe area with {} cells (radius {})",
            config.rows,
            config.cols,
            num_cells,
            mines_,
            safe_area_cells,
            config.safe_radius
        )
    );
  }
}

Engine::Engine(const Grid<bool> &mines)
    : status_(Status::Playing), cell_grid_(mines.rows(), mines.cols()),
      mines_(static_cast<int>(std::ranges::count(mines, true))), safe_radius_(0)
{
  place_mines(mines);
}

int Engine::num_flags_placed() const
{
  return static_cast<int>(std::ranges::count(cell_grid_, Cell::State::Flagged, &Cell::state));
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
  const Cell &cell = cell_grid_.at(row, col);
  const bool is_hidden = cell.state == Cell::State::Hidden;
  if (game_is_finished() || !is_hidden)
  {
    return;
  }

  if (status() == Status::NotStarted)
  {
    place_mines(generate_minefield(row, col, rng_));
    status_ = Status::Playing;
  }

  flood_fill_reveal(row, col);
  update_status();
}

void Engine::chord(const int row, const int col)
{
  const Cell &cell = cell_grid_.at(row, col);
  const bool is_revealed = cell.state == Cell::State::Revealed;
  const bool flags_matches_mines = count_adjacent_flags(row, col) == cell.num_adjacent_mines;
  if (game_is_finished() || !is_revealed || !flags_matches_mines)
  {
    return;
  }

  for (const auto [r, c] : cell_grid_.neighbors(row, col))
  {
    flood_fill_reveal(r, c);
  }

  update_status();
}

void Engine::reset()
{
  status_ = Status::NotStarted;
  cell_grid_ = Grid<Cell>(rows(), cols());
}

int Engine::mine_count(const Config &config)
{
  return static_cast<int>(std::lround(config.rows * config.cols * config.mine_frequency));
}

bool Engine::game_is_finished() const { return status_ == Status::Lost || status_ == Status::Won; }

Grid<bool> Engine::generate_minefield(const int row_start, const int col_start, std::mt19937 &rng) const
{
  using namespace std::views;
  using Position = std::tuple<int, int>; // row, col
  auto candidates =
      cartesian_product(iota(0, rows()), iota(0, cols())) |
      filter(
          [&](const Position &pos)
          {
            const auto [row, col] = pos;
            return std::abs(row - row_start) > safe_radius_ || std::abs(col - col_start) > safe_radius_;
          }
      );

  std::vector<Position> chosen;
  std::ranges::sample(candidates, std::back_inserter(chosen), mines(), rng);

  Grid<bool> mines(rows(), cols());
  for (const auto &[row, col] : chosen)
  {
    mines.at(row, col) = true;
  }

  return mines;
}

int Engine::count_adjacent_flags(const int row, const int col) const
{
  return static_cast<int>(std::ranges::count_if(
      cell_grid_.neighbors(row, col),
      [this](const auto &pos)
      {
        const auto &[r, c] = pos;
        return cell_grid_.at(r, c).state == Cell::State::Flagged;
      }
  ));
}

int Engine::count_adjacent_mines(const int row, const int col) const
{
  return static_cast<int>(std::ranges::count_if(
      cell_grid_.neighbors(row, col),
      [this](const auto &pos)
      {
        const auto &[r, c] = pos;
        return cell_grid_.at(r, c).is_mine;
      }
  ));
}

void Engine::place_mines(const Grid<bool> &mines)
{
  using namespace std::views;

  for (auto [row, col] : cartesian_product(iota(0, rows()), iota(0, cols())))
  {
    Cell &cell = cell_grid_.at(row, col);
    cell.is_mine = mines.at(row, col);
  }

  for (auto [row, col] : cartesian_product(iota(0, rows()), iota(0, cols())))
  {
    Cell &cell = cell_grid_.at(row, col);
    cell.num_adjacent_mines = count_adjacent_mines(row, col);
  }
}

void Engine::flood_fill_reveal(const int row, const int col)
{
  std::vector<std::tuple<int, int>> pending{{row, col}};

  while (!pending.empty())
  {
    const auto [r, c] = pending.back();
    pending.pop_back();

    Cell &cell = cell_grid_.at(r, c);
    if (cell.state != Cell::State::Hidden)
    {
      continue;
    }
    cell.state = Cell::State::Revealed;

    if (cell.is_mine || cell.num_adjacent_mines != 0)
    {
      continue;
    }

    pending.append_range(cell_grid_.neighbors(r, c));
  }
}

void Engine::update_status()
{
  const bool any_mine_cell_revealed = std::ranges::any_of(
      cell_grid_, [](const Cell &cell) { return cell.is_mine && cell.state == Cell::State::Revealed; }
  );
  if (any_mine_cell_revealed)
  {
    status_ = Status::Lost;
    return;
  }

  const bool all_safe_cells_revealed = std::ranges::all_of(
      cell_grid_, [](const Cell &cell) { return cell.is_mine || cell.state == Cell::State::Revealed; }
  );
  if (all_safe_cells_revealed)
  {
    status_ = Status::Won;
    for (Cell &cell : cell_grid_ | std::views::filter(&Cell::is_mine))
    {
      cell.state = Cell::State::Flagged;
    }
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
