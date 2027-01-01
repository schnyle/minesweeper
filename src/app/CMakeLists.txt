add_library(app STATIC app.cpp)
target_include_directories(app PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(app PUBLIC config gui engine SDL3::SDL3)

add_library(timer INTERFACE)
target_include_directories(timer INTERFACE ${PROJECT_SOURCE_DIR}/src)
