cmake_minimum_required(VERSION 3.25)
project(MicroTeX LANGUAGES CXX)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
file(GLOB alphabet_data CONFIGURE_DEPENDS res/greek/*.xml res/cyrillic/*.xml)
add_custom_command(OUTPUT alphabets.cpp
  COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/src/res/alphabets.py"
          "${CMAKE_CURRENT_SOURCE_DIR}/res" "${CMAKE_CURRENT_BINARY_DIR}/alphabets.cpp"
  DEPENDS src/res/alphabets.py ${alphabet_data}
  VERBATIM)

file(GLOB_RECURSE font_files CONFIGURE_DEPENDS res/*.ttf)
add_custom_command(OUTPUT embedded_fonts.cpp
  COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/src/res/embed_fonts.py"
          "${CMAKE_CURRENT_SOURCE_DIR}/res" "${CMAKE_CURRENT_BINARY_DIR}/embedded_fonts.cpp"
          ${font_files}
  DEPENDS src/res/embed_fonts.py ${font_files}
  VERBATIM)

set(notices "")
file(GLOB font_licenses CONFIGURE_DEPENDS res/fonts/licences/*.txt res/*/LICENSE)
foreach(license IN ITEMS "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE" ${font_licenses})
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${license}")
  file(RELATIVE_PATH name "${CMAKE_CURRENT_SOURCE_DIR}" "${license}")
  file(READ "${license}" text)
  string(APPEND notices "MicroTeX - ${name}\n${text}\n")
endforeach()
file(CONFIGURE OUTPUT MicroTeXNotices.txt CONTENT "@notices@" @ONLY)

file(GLOB sources CONFIGURE_DEPENDS
  src/atom/*.cpp src/box/*.cpp src/core/*.cpp src/fonts/*.cpp src/utils/*.cpp
  src/res/builtin/*.cpp src/res/font/*.cpp src/res/reg/*.cpp src/res/sym/*.cpp)
add_library(microtex STATIC src/layout.cpp alphabets.cpp embedded_fonts.cpp ${sources})
add_library(MicroTeX::Core ALIAS microtex)
target_compile_features(microtex PUBLIC cxx_std_20)
target_include_directories(microtex PUBLIC include PRIVATE src)
if(MSVC)
  target_compile_options(microtex PRIVATE /utf-8)
endif()

if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
  if(BUILD_TESTING)
    add_executable(layout_tests tests/layout.cpp)
    target_link_libraries(layout_tests PRIVATE MicroTeX::Core)
    add_test(NAME layout COMMAND layout_tests)
  endif()
endif()
