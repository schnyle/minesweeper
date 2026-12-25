#pragma once

#include <format>
#include <ranges>
#include <stdexcept>
#include <vector>

// Fixed-size 2D grid stored contiguously in row-major order. Elements start value-initialized; non-positive dimensions
// and out-of-range access throw.

template <typename T> class Grid
{
public:
  Grid(int rows, int cols) : rows_(rows), cols_(cols)
  {
    if (rows <= 0 || cols <= 0)
    {
      throw std::invalid_argument(std::format("Grid requires positive dimensions (got rows={}, cols={})", rows, cols));
    }

    data_ = std::vector<T>(rows * cols);
  }

  [[nodiscard]] int rows() const { return rows_; }
  [[nodiscard]] int cols() const { return cols_; }
  [[nodiscard]] bool in_bounds(const int row, const int col) const
  {
    return (0 <= row && row < rows() && 0 <= col && col < cols());
  }

  // Return the underlying container's element reference type instead of a plain reference (T&). Booleans are stored
  // bit-packed, so a std::vector<bool>'s elements are accessed through a proxy, not a bool&.
  [[nodiscard]] std::vector<T>::reference at(const int row, const int col) { return at_impl(row, col); }
  [[nodiscard]] std::vector<T>::const_reference at(const int row, const int col) const { return at_impl(row, col); }

  [[nodiscard]] auto begin(this auto &self) { return self.data_.begin(); }
  [[nodiscard]] auto end(this auto &self) { return self.data_.end(); }

  [[nodiscard]] auto neighbors(const int row, const int col) const
  {
    using namespace std::views;

    const auto is_neighbor = [this, row, col](const auto &pos)
    {
      const auto &[r, c] = pos;
      return in_bounds(r, c) && !(r == row && c == col);
    };

    return cartesian_product(iota(row - 1, row + 2), iota(col - 1, col + 2)) | filter(is_neighbor);
  }

private:
  int rows_;
  int cols_;
  std::vector<T> data_;

  decltype(auto) at_impl(this auto &self, const int row, const int col)
  {
    if (!self.in_bounds(row, col))
    {
      throw std::out_of_range(
          std::format(
              "(row={}, col={}) out of valid range (rows=[0, {}), cols=[0, {}))", row, col, self.rows_, self.cols_
          )
      );
    }
    return self.data_[(row * self.cols_) + col];
  }
};
