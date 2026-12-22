#include <gtest/gtest.h>
#include <stdexcept>
#include <type_traits>

#include "engine/grid.hpp"

template <typename T> class GridTest : public testing::Test
{
};

using GridTypes = ::testing::Types<int, bool>;
TYPED_TEST_SUITE(GridTest, GridTypes);

// initialization

TYPED_TEST(GridTest, RejectsNonPositiveDimensions)
{
  EXPECT_THROW(Grid<TypeParam>(0, 4), std::invalid_argument);
  EXPECT_THROW(Grid<TypeParam>(-1, 4), std::invalid_argument);
  EXPECT_THROW(Grid<TypeParam>(3, 0), std::invalid_argument);
  EXPECT_THROW(Grid<TypeParam>(3, -1), std::invalid_argument);
}

TYPED_TEST(GridTest, ReportsRowsAndColsItWasConstructedWith)
{
  const int rows = 3;
  const int cols = 4;

  Grid<TypeParam> g(rows, cols);

  EXPECT_EQ(g.rows(), rows);
  EXPECT_EQ(g.cols(), cols);
}

TYPED_TEST(GridTest, NewElementsAreValueInitialized)
{
  Grid<TypeParam> g(3, 4);
  for (int r = 0; r < 3; ++r)
  {
    for (int c = 0; c < 4; ++c)
    {
      EXPECT_EQ(g.at(r, c), TypeParam{});
    }
  }
}

// reading and writing

TEST(GridTest, WrittenValuesAreReadBack)
{
  const int rows = 3;
  const int cols = 4;
  Grid<int> g(rows, cols);

  int value = 1;
  for (int r = 0; r < rows; ++r)
  {
    for (int c = 0; c < cols; ++c)
    {
      g.at(r, c) = value++;
    }
  }

  int expected = 1;
  for (int r = 0; r < rows; ++r)
  {
    for (int c = 0; c < cols; ++c)
    {
      EXPECT_EQ(g.at(r, c), expected++);
    }
  }
}

TYPED_TEST(GridTest, ThrowsOutOfRangeOnInvalidAccess)
{
  const int rows = 3;
  const int cols = 4;

  Grid<TypeParam> g(rows, cols);

  EXPECT_THROW((void)g.at(-1, cols - 1), std::out_of_range);
  EXPECT_THROW((void)g.at(rows - 1, -1), std::out_of_range);
  EXPECT_THROW((void)g.at(rows, cols - 1), std::out_of_range);
  EXPECT_THROW((void)g.at(rows - 1, cols), std::out_of_range);
}

TEST(GridTest, IterationProducesValuesInRowMajorOrder)
{
  const int rows = 3;
  const int cols = 4;
  Grid<int> g(rows, cols);

  int value = 1;
  for (int r = 0; r < rows; ++r)
  {
    for (int c = 0; c < cols; ++c)
    {
      g.at(r, c) = value++;
    }
  }

  int expected = 1;
  for (const int &x : g)
  {
    EXPECT_EQ(x, expected++);
  }

  EXPECT_EQ(expected, (rows * cols) + 1);
}

TEST(GridTest, IterationWritesAreReadBack)
{
  const int rows = 3;
  const int cols = 4;
  Grid<int> g(rows, cols);

  int value = 1;
  for (int &x : g)
  {
    x = value++;
  }

  int expected = 1;
  for (int r = 0; r < rows; ++r)
  {
    for (int c = 0; c < cols; ++c)
    {
      EXPECT_EQ(g.at(r, c), expected++);
    }
  }
}

// const access

TEST(GridTest, ConstGridReadsStoredValue)
{
  Grid<int> g(1, 1);
  g.at(0, 0) = 7;
  ASSERT_EQ(g.at(0, 0), 7);

  const Grid<int> gc = g;
  EXPECT_EQ(gc.at(0, 0), 7);
}

TYPED_TEST(GridTest, ConstGridIsNotWriteable)
{
  const Grid<TypeParam> g(1, 1);
  static_assert(!std::is_assignable_v<decltype(g.at(0, 0)), TypeParam>);
}

TEST(GridTest, ConstGridReadDoesNotCopy)
{
  const Grid<int> g(1, 1);
  static_assert(std::is_same_v<decltype(g.at(0, 0)), const int &>);
}

TYPED_TEST(GridTest, IterableOnConstGridIsNotWriteable)
{
  const Grid<int> g(1, 1);
  static_assert(!std::is_assignable_v<decltype(*g.begin()), TypeParam>);
}
