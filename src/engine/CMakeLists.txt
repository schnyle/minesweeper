add_library(grid INTERFACE)
target_include_directories(grid INTERFACE ${PROJECT_SOURCE_DIR}/src)

add_library(engine STATIC engine.cpp)
target_include_directories(engine PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(engine PUBLIC grid)

