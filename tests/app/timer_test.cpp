#include "app/timer.hpp"

#include <gtest/gtest.h>
#include <stdexcept>

TEST(TimerTest, InitialState)
{
  Timer timer;
  EXPECT_FALSE(timer.started());
  EXPECT_FALSE(timer.running());
  EXPECT_FALSE(timer.elapsed());
}

TEST(TimerTest, StartedState)
{
  Timer timer;
  timer.start();
  EXPECT_TRUE(timer.started());
  EXPECT_TRUE(timer.running());
  EXPECT_TRUE(timer.elapsed());
}

TEST(TimerTest, StartedThenStoppedState)
{
  Timer timer;
  timer.start();
  timer.stop();
  EXPECT_TRUE(timer.started());
  EXPECT_FALSE(timer.running());
  EXPECT_TRUE(timer.elapsed());
}

TEST(TimerTest, StartingARunningTimerThrows)
{
  Timer timer;
  timer.start();
  EXPECT_THROW(timer.start(), std::logic_error);
}

TEST(TimerTest, StoppingAnIdleTimerThrows)
{
  Timer timer;
  EXPECT_THROW(timer.stop(), std::logic_error);
}

TEST(TimerTest, StoppedTimerIsFrozen)
{
  Timer timer;
  timer.start();
  timer.stop();

  const auto elapsed1 = timer.elapsed();
  ASSERT_TRUE(elapsed1);

  const auto elapsed2 = timer.elapsed();
  ASSERT_TRUE(elapsed2);

  EXPECT_EQ(*elapsed1, *elapsed2);
}

TEST(TimerTest, ResetBehavior)
{
  Timer timer;
  timer.start();
  ASSERT_TRUE(timer.elapsed());

  timer.reset();
  EXPECT_FALSE(timer.started());
  EXPECT_FALSE(timer.running());
  EXPECT_FALSE(timer.elapsed());
}
