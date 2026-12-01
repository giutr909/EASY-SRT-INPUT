cmake_minimum_required(VERSION 3.20)
project(easy-srt-input VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Dependencies are prepared by scripts/setup-deps.bat
set(DEPS_DIR "${CMAKE_SOURCE_DIR}/deps" CACHE PATH "Directory created by scripts/setup-deps.bat")

foreach(_lib obs avcodec avformat avutil swscale swresample)
  file(GLOB _found "${DEPS_DIR}/lib/${_lib}*.lib")
  if(NOT _found)
	message(FATAL_ERROR "Missing ${_lib} import library in ${DEPS_DIR}/lib. Run scripts/setup-deps.bat first.")
  endif()
  list(GET _found 0 _path)
  set(LIB_${_lib} "${_path}")
endforeach()

add_library(easy-srt-input MODULE
  src/plugin-main.cpp
  src/srt-source.cpp
  src/srt-source.hpp
  resources/easy-srt-input.rc)

target_include_directories(easy-srt-input PRIVATE
  "${DEPS_DIR}/obs-studio/libobs"
  "${DEPS_DIR}/ffmpeg")

target_compile_definitions(easy-srt-input PRIVATE
  PLUGIN_VERSION="${PROJECT_VERSION}"
  PLUGIN_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
  PLUGIN_VERSION_MINOR=${PROJECT_VERSION_MINOR}
  PLUGIN_VERSION_PATCH=${PROJECT_VERSION_PATCH}
  _CRT_SECURE_NO_WARNINGS
  NOMINMAX)

target_compile_options(easy-srt-input PRIVATE /W3 /utf-8)

target_link_libraries(easy-srt-input PRIVATE
  "${LIB_obs}" "${LIB_avcodec}" "${LIB_avformat}" "${LIB_avutil}" "${LIB_swscale}" "${LIB_swresample}")

set_target_properties(easy-srt-input PROPERTIES PREFIX "")

# Staging directory used by the installer: dist/easy-srt-input/{easy-srt-input.dll,data/...}
set(DIST_DIR "${CMAKE_SOURCE_DIR}/dist/easy-srt-input")
add_custom_command(TARGET easy-srt-input POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E make_directory "${DIST_DIR}/data"
  COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:easy-srt-input>" "${DIST_DIR}/"
  COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/data" "${DIST_DIR}/data")
