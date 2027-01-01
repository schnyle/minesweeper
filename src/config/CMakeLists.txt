add_library(config INTERFACE)
target_include_directories(config INTERFACE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(config INTERFACE engine gui)

