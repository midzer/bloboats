cmake_minimum_required(VERSION 3.13)
project(bloboats VERSION 1.1.0 LANGUAGES C CXX)

option(BLOBOATS_GLES2 "Use OpenGL ES 2.0 instead of OpenGL 2.1 (always so on the web)" OFF)
option(BLOBOATS_SANITIZE "Build with address and undefined behaviour sanitizers" OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(GNUInstallDirs)
include(CheckIPOSupported)
check_ipo_supported(RESULT HAVE_LTO OUTPUT LTO_OUTPUT)
if(HAVE_LTO AND CMAKE_BUILD_TYPE STREQUAL "Release" AND NOT BLOBOATS_SANITIZE)
  set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
endif()

add_library(bloboats_options INTERFACE)
if(NOT MSVC)
  # Replays store only the keys, so every computer has to calculate alike:
  # never add -ffast-math or the like.
  target_compile_options(bloboats_options INTERFACE -Wall -Wextra -Wno-unused-parameter
                         -ffp-contract=off)
endif()
if(BLOBOATS_SANITIZE)
  target_compile_options(bloboats_options INTERFACE -fsanitize=address,undefined
                         -fno-omit-frame-pointer)
  target_link_options(bloboats_options INTERFACE -fsanitize=address,undefined)
endif()

if(EMSCRIPTEN)
  # SDL2 comes with Emscripten, and WebGL 1 is close to OpenGL ES 2.0.
  set(BLOBOATS_GLES2 ON)
  add_library(SDL2::SDL2 INTERFACE IMPORTED)
  target_compile_options(SDL2::SDL2 INTERFACE --use-port=sdl2)
  target_link_options(SDL2::SDL2 INTERFACE --use-port=sdl2)
  target_compile_options(bloboats_options INTERFACE -fno-exceptions -fno-rtti)
else()
  find_package(SDL2 REQUIRED)
  if(BLOBOATS_GLES2)
    find_library(GLES2_LIBRARY GLESv2 REQUIRED)
    target_link_libraries(bloboats_options INTERFACE ${GLES2_LIBRARY})
  else()
    set(OpenGL_GL_PREFERENCE GLVND)
    find_package(OpenGL REQUIRED)
    target_link_libraries(bloboats_options INTERFACE OpenGL::GL)
  endif()
endif()
if(BLOBOATS_GLES2)
  target_compile_definitions(bloboats_options INTERFACE BLOBOATS_GLES2)
endif()

# See third_party/README.md
add_library(stb OBJECT third_party/stb_image.c third_party/stb_vorbis.c)
target_compile_definitions(stb PRIVATE STBI_ONLY_PNG STB_VORBIS_NO_PUSHDATA_API STB_VORBIS_NO_STDIO)
if(NOT MSVC)
  target_compile_options(stb PRIVATE -w)
endif()

# Everything but the menus and the main loop
add_library(bloboats_core STATIC
  src/config.cpp
  src/font.cpp
  src/game.cpp
  src/gles2_shim.cpp
  src/graphics.cpp
  src/keyboard.cpp
  src/level.cpp
  src/media.cpp
  src/model.cpp
  src/model_tex.cpp
  src/models/boulder.cpp
  src/models/broken.cpp
  src/models/canvas.cpp
  src/models/hirvio.cpp
  src/models/invader.cpp
  src/models/paatti.cpp
  src/models/tux.cpp
  src/particle.cpp
  src/path.cpp
  src/recording.cpp
  src/sound.cpp
  src/spring.cpp
  src/text.cpp
  src/wall.cpp
  src/water.cpp
  src/window.cpp
  $<TARGET_OBJECTS:stb>)
target_link_libraries(bloboats_core PUBLIC bloboats_options SDL2::SDL2)
if(EMSCRIPTEN)
  target_sources(bloboats_core PRIVATE src/web.cpp)
  target_link_options(bloboats_core INTERFACE -sEXPORTED_FUNCTIONS=_main,_malloc,_free)
else()
  target_compile_definitions(bloboats_core PRIVATE
    BLOBOATS_DATADIR="${CMAKE_INSTALL_FULL_DATADIR}/bloboats")
endif()

add_executable(bloboats src/main.cpp src/menu.cpp src/menutext.cpp src/players.cpp src/race.cpp)
target_link_libraries(bloboats PRIVATE bloboats_core)
if(TARGET SDL2::SDL2main)
  target_link_libraries(bloboats PRIVATE SDL2::SDL2main)
endif()

if(EMSCRIPTEN)
  set(WEB ${CMAKE_CURRENT_BINARY_DIR}/web)
  set(DATA ${CMAKE_CURRENT_SOURCE_DIR}/data)
  set_target_properties(bloboats PROPERTIES OUTPUT_NAME index RUNTIME_OUTPUT_DIRECTORY ${WEB})
  target_link_options(bloboats PRIVATE -sENVIRONMENT=web --closure 1
    --preload-file ${DATA}@/data
    "SHELL:--exclude-file *.ogg" "SHELL:--exclude-file *.ico" "SHELL:--exclude-file *.txt")
  # Music is only fetched when a level wants it.
  add_custom_target(web_page ALL COMMAND ${CMAKE_COMMAND} -E copy_if_different
    ${CMAKE_CURRENT_SOURCE_DIR}/web/index.html ${CMAKE_CURRENT_SOURCE_DIR}/web/touch.js
    ${DATA}/sounds/music0.ogg ${DATA}/sounds/music1.ogg
    ${DATA}/sounds/music2.ogg ${DATA}/sounds/music3.ogg ${WEB})
  add_dependencies(web_page bloboats)
else()
  install(TARGETS bloboats DESTINATION ${CMAKE_INSTALL_BINDIR})
  install(DIRECTORY data/ DESTINATION ${CMAKE_INSTALL_DATADIR}/bloboats)
endif()

include(CTest)
if(BUILD_TESTING)
  # Runs recorded with the original 1.0.2 must stay the same to the last bit.
  add_executable(test_physics tests/test_physics.cpp)
  target_link_libraries(test_physics PRIVATE bloboats_core)
  if(EMSCRIPTEN)
    target_link_options(test_physics PRIVATE -sNODERAWFS=1 -sEXIT_RUNTIME=1 -sENVIRONMENT=node
                        -sALLOW_MEMORY_GROWTH=1)
  endif()
  foreach(level RANGE 17)
    add_test(NAME physics_${level} COMMAND test_physics
             ${CMAKE_CURRENT_SOURCE_DIR}/data ${CMAKE_CURRENT_SOURCE_DIR}/tests/runs/meri${level}.txt)
  endforeach()
endif()
