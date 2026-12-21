set(TIDELINE_SCENE_HEADER "" CACHE FILEPATH "Cross-compiled scene pipelines for this target")
set(gen "${CMAKE_CURRENT_BINARY_DIR}")
set(game "${CMAKE_CURRENT_SOURCE_DIR}/../src")
if(TIDELINE_SCENE_HEADER)
  configure_file("${TIDELINE_SCENE_HEADER}" "${gen}/scene.h" COPYONLY)
else()
  if(NOT chart_args)
    message(FATAL_ERROR "Supply both shader headers or generate both on this host.")
  endif()
  add_custom_command(OUTPUT scene.h
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/stages.py" "${SURFACES}" "${gen}/stages"
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/native_shaders.py"
      "${gen}/stages" "${gen}/scene.h" ${chart_args}
    DEPENDS stages.py native_shaders.py shaders/coverage.glsl device.hpp aurora-data
      "${game}/view.cpp" "${game}/aurora.inc" "${game}/atmosphere.inc"
      "${game}/radiance.inc" "${game}/sun.inc" "${game}/post.inc"
      "${game}/weather_fx.inc" "${game}/terrain.inc" "${game}/distant.inc" "${game}/insignia.inc"
      "${SURFACES}/surface.vert" "${SURFACES}/surface.frag" VERBATIM)
endif()
add_library(tide-device STATIC commands.cpp device.cpp raster.cpp window.cpp shaders.cpp
  "${gen}/chart.h" "${gen}/scene.h")
target_include_directories(tide-device PRIVATE "${gen}" "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_definitions(tide-device PUBLIC TIDE_NATIVE PRIVATE SDL_MAIN_HANDLED)
target_link_libraries(tide-device PRIVATE ${tide_platform})
target_link_libraries(tideline PRIVATE tide-device)
if(WIN32)
  foreach(lib SDL3::SDL3-shared SDL3_ttf::SDL3_ttf-shared)
    if(TARGET ${lib})
      add_custom_command(TARGET tide-device POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:${lib}>" "$<TARGET_FILE_DIR:tideline>" VERBATIM)
      install(FILES "$<TARGET_FILE:${lib}>" DESTINATION .)
    endif()
  endforeach()
endif()
install(FILES ../third_party/SDL3-LICENSE.txt ../third_party/SDL3_ttf-LICENSE.txt DESTINATION .)
