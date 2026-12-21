add_library(gui STATIC 
  gui.cpp
  input.cpp
  layout.cpp
  renderer.cpp
  textures.cpp
  art/sprites.cpp
  art/draw/common.cpp
  art/draw/face.cpp
  art/draw/flag.cpp
  art/draw/mine.cpp
  art/draw/digits.cpp
)
target_include_directories(gui PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(gui PRIVATE SDL3::SDL3 engine)
