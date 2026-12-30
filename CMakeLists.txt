cmake_minimum_required(VERSION 3.21)
project(spider_ports CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(PSXPORT_DIR "${CMAKE_SOURCE_DIR}/external/psxport" CACHE PATH
    "psxport framework source directory")
if(NOT EXISTS "${PSXPORT_DIR}/cmake/psxport.cmake")
  message(FATAL_ERROR
    "PSXPORT_DIR=${PSXPORT_DIR} has no cmake/psxport.cmake; run ./run.sh once to fetch it")
endif()
message(STATUS "psxport framework: ${PSXPORT_DIR}")

find_package(ZLIB REQUIRED)
find_package(Threads REQUIRED)

include(${PSXPORT_DIR}/cmake/psxport.cmake)
include(cmake/title_manifest.cmake)

# A target that sees the shared owners under game/ and the titles under titles/.
function(spider_configure_runtime_target TARGET)
  target_include_directories(${TARGET} PRIVATE game titles)
  target_link_libraries(${TARGET} PRIVATE psxport)
endfunction()

add_library(spider_shared STATIC
  game/execution/guest_execution.cpp
  game/runtime/debug_menu.cpp
  game/runtime/level_warp.cpp
  game/runtime/shell_overlay.cpp
  game/runtime/save_wording.cpp
  game/runtime/stage_autosave.cpp
  game/runtime/controls.cpp
  game/runtime/options_menu.cpp
  game/runtime/sound_settings.cpp
  game/runtime/collision_ray.cpp
  game/runtime/stick_camera.cpp
  game/runtime/web_moves.cpp
  game/runtime/web_zip.cpp
  game/runtime/runtime.cpp
  game/runtime/title_painting.cpp
  game/render/exit_tint.cpp
  game/render/hud_edges.cpp
  game/render/iris_wipe.cpp
  game/render/pause_screen.cpp
  game/render/screen_copy.cpp
  game/render/prompt_icons.cpp
  game/render/screen_window.cpp
  game/render/screen_cull.cpp
  game/render/face_writer.cpp
  game/render/split_grid.cpp
  game/render/view_corner.cpp
  game/render/face_clip.cpp
  game/render/view_publish.cpp
  game/render/screen_widening.cpp
  game/runtime/load_cover.cpp
  game/replay/camera_blend.cpp
  game/replay/draw_replay.cpp
  game/replay/draw_section.cpp
  game/replay/clock_motion.cpp
  game/replay/object_motion.cpp
  game/replay/pose_blend.cpp
  game/replay/pose_parts.cpp)
spider_configure_runtime_target(spider_shared)
# hud_edges.cpp asks psxport's TouchPad whether the touch controls show, and that header needs it.
target_link_libraries(spider_shared PRIVATE touch_ui::touch_ui)

set(SPIDERMAN1_SOURCES
  titles/spiderman1/runtime.cpp
  titles/spiderman1/session.cpp
  titles/spiderman1/frame_driver.cpp
  titles/spiderman1/level_timers.cpp
  titles/spiderman1/load_floor.cpp
  titles/spiderman1/screen_skip.cpp
  titles/spiderman1/stream_driver.cpp
  titles/spiderman1/cd_initialization.cpp
  titles/spiderman1/field_clock.cpp)

set(SPIDERMAN2_SOURCES
  titles/spiderman2/frame_driver.cpp
  titles/spiderman2/overlay_loader.cpp
  titles/spiderman2/runtime.cpp
  titles/spiderman2/session.cpp)

# Both titles' manifest facts, as SPIDER1_TITLE_* and SPIDER2_TITLE_*; only the catalog reads them.
function(spider_add_catalog_manifests TARGET)
  foreach(title IN ITEMS spiderman1:SPIDER1 spiderman2:SPIDER2)
    string(REPLACE ":" ";" title "${title}")
    list(GET title 0 id)
    list(GET title 1 prefix)
    spider_read_title(${id} ${prefix})
    target_compile_definitions(${TARGET} PRIVATE
      ${prefix}_TITLE_ID="${${prefix}_ID}"
      ${prefix}_TITLE_LABEL="${${prefix}_LABEL}"
      ${prefix}_TITLE_SERIAL="${${prefix}_SERIAL}"
      ${prefix}_TITLE_DISC_ENV="${${prefix}_DISCENV}"
      ${prefix}_TITLE_DISC_EXECUTABLE="${${prefix}_DISCEXECUTABLE}"
      ${prefix}_TITLE_EXECUTABLE_SIZE=${${prefix}_FILESIZE}
      ${prefix}_TITLE_EXECUTABLE_SHA256="${${prefix}_EXECUTABLESHA256}"
      ${prefix}_TITLE_HEADER_ENTRY=${${prefix}_HEADER_ENTRY}u
      ${prefix}_TITLE_HEADER_GP=${${prefix}_HEADER_GP}u
      ${prefix}_TITLE_HEADER_TEXT_ADDRESS=${${prefix}_HEADER_TEXTADDRESS}u
      ${prefix}_TITLE_HEADER_TEXT_SIZE=${${prefix}_HEADER_TEXTSIZE}u
      ${prefix}_TITLE_HEADER_STACK_ADDRESS=${${prefix}_HEADER_STACKADDRESS}u
      ${prefix}_TITLE_HEADER_STACK_OFFSET=${${prefix}_HEADER_STACKOFFSET}u)
  endforeach()
endfunction()

# Each title's own sources.
add_library(spiderman1_title OBJECT ${SPIDERMAN1_SOURCES})
add_library(spiderman2_title OBJECT ${SPIDERMAN2_SOURCES})
spider_configure_runtime_target(spiderman1_title)
spider_configure_runtime_target(spiderman2_title)

# Each game's options menu: the document, style and font they share, with the game's own backdrop and sound rows.
function(spider_menu_skin game)
  cmake_parse_arguments(PARSE_ARGV 1 MENU "MUSIC" "NAME" "")
  set(art ${CMAKE_SOURCE_DIR}/assets/menu)
  set(stage ${CMAKE_BINARY_DIR}/menu/${game})
  set(MENU_EFFECTS "Music and effects")
  set(MENU_EFFECTS_HELP "How loud the music and the sounds of a level are.")
  if(MENU_MUSIC)
    set(MENU_EFFECTS "Effects")
    set(MENU_EFFECTS_HELP "How loud punches, webs and everything else are.")
    set(MENU_MUSIC_ROW "<select-button adjust=\"title:music_volume\" help=\"How loud the music of a level is.\"><key>Music</key><value></value></select-button>")
  endif()
  configure_file(${art}/menu.rml.in ${stage}/menu.rml @ONLY)
  foreach(file IN ITEMS menu.rcss ArchivoItalic.ttf Archivo-OFL.txt arrow_left.png arrow_right.png)
    configure_file(${art}/${file} ${stage}/${file} COPYONLY)
  endforeach()
  configure_file(${art}/${game}.png ${stage}/backdrop.png COPYONLY)
  psxport_add_menu_skin(${game}_title NAME ${game} DIR ${stage})
endfunction()
spider_menu_skin(spiderman1 NAME "Spider-Man")
spider_menu_skin(spiderman2 NAME "Spider-Man 2: Enter Electro" MUSIC)

psxport_add_product(spiderman_port
  CATALOG spider::createCatalog
  HEADER product/catalog.h
  SOURCES game/product/catalog.cpp
  LIBRARIES spiderman1_title spiderman2_title spider_shared)
psxport_add_first_run_page(spiderman_port DIR assets/first_run)
spider_configure_runtime_target(spiderman_port)
spider_add_catalog_manifests(spiderman_port)

# Render owners no product target links yet; built as one library so the contracts stay compiling.
add_library(spider_render_contracts STATIC
  game/render/frame_envelope.cpp
  game/render/gpu_env.cpp
  game/render/mesh_animated_vertex.cpp
  game/render/mesh_asset_cook.cpp
  game/render/mesh_face_format.cpp
  game/render/mesh_pose_contract.cpp
  game/render/mesh_transform.cpp
  game/render/mips_fixed_point.cpp
  game/render/scene_id.cpp)
target_include_directories(spider_render_contracts PRIVATE game/render)
target_link_libraries(spider_render_contracts PRIVATE psxport)
