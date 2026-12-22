include(FetchContent)

FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/releases/download/v1.18.0/googletest-1.18.0.tar.gz
  URL_HASH SHA256=6e3191c1455468b3fc35a417fb565c1c5071aee1b7e7f85e30cf48a98d37d8b5
)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(timer_test app/timer_test.cpp)
target_link_libraries(timer_test PRIVATE timer GTest::gtest_main)

add_executable(engine_test engine/engine_test.cpp)
target_link_libraries(engine_test PRIVATE engine GTest::gtest_main)

add_executable(grid_test engine/grid_test.cpp)
target_link_libraries(grid_test PRIVATE grid GTest::gtest_main)

add_executable(input_test gui/input_test.cpp)
target_link_libraries(input_test PRIVATE gui GTest::gtest_main)

add_executable(layout_test gui/layout_test.cpp)
target_link_libraries(layout_test PRIVATE gui GTest::gtest_main)

include(GoogleTest)

gtest_discover_tests(timer_test)
gtest_discover_tests(engine_test)
gtest_discover_tests(grid_test)
gtest_discover_tests(input_test)
gtest_discover_tests(layout_test)
