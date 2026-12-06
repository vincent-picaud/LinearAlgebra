# Doxygen documentation: mirror of docs/meson.build
#
# Usage: cmake --build <build> --target doc
#        -> <build>/docs/docs/index.html

find_package(Doxygen QUIET OPTIONAL_COMPONENTS dot)

if(NOT DOXYGEN_FOUND)
  message(STATUS "Doxygen not found: no 'doc' target")
  return()
endif()

set(VERSION ${PROJECT_VERSION})

if(DOXYGEN_DOT_FOUND)
  set(HAVE_DOT YES)
else()
  set(HAVE_DOT NO)
endif()

set(PROJECT_SRCDIR ${PROJECT_SOURCE_DIR}/src/${PROJECT_NAME})
set(PROJECT_EXAMPLESDIR ${PROJECT_SOURCE_DIR}/examples)
set(PROJECT_DOCDIR ${CMAKE_CURRENT_SOURCE_DIR})
set(PROJECT_BUILDDIR ${PROJECT_BINARY_DIR})

configure_file(Doxyfile.in ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile @ONLY)

add_custom_target(doc
  COMMAND Doxygen::doxygen ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  COMMENT "Generating the Doxygen documentation"
  VERBATIM)
