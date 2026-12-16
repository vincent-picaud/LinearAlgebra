cmake_minimum_required(VERSION 3.21)

# Note: this CMake build mirrors the meson one (meson.build); keep both
#       in sync when adding a header, a test, an example...

project(LinearAlgebra
  VERSION 0.0.1
  DESCRIPTION "A small C++ linear algebra library"
  LANGUAGES CXX)

# Default build type: Debug, as meson does.
# CAVEAT: the tests check which implementation (Blas, generic...) is
#         selected; these checks are disabled when NDEBUG is defined
#         (Release, RelWithDebInfo, MinSizeRel).
#
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# For clangd (meson always generates it)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(GNUInstallDirs)

# Only build tests, examples... when LinearAlgebra is the top-level
# project (not when it is added by add_subdirectory/FetchContent)
#
option(LINEARALGEBRA_BUILD_TESTS "Build the tests" ${PROJECT_IS_TOP_LEVEL})
option(LINEARALGEBRA_BUILD_EXAMPLES "Build the examples and the sandbox" ${PROJECT_IS_TOP_LEVEL})

# Blas and Lapack are used if they are found; set these options to OFF
# to build without them (same as meson -Dblas=disabled -Dlapack=disabled)
#
option(LINEARALGEBRA_USE_BLAS "Use a CBLAS library, if found" ON)
option(LINEARALGEBRA_USE_LAPACK "Use LAPACKE, if found (needs Blas)" ON)

add_subdirectory(src)

if(LINEARALGEBRA_BUILD_TESTS)
  enable_testing()
  add_subdirectory(test)
endif()

if(LINEARALGEBRA_BUILD_EXAMPLES)
  add_subdirectory(examples)
  add_subdirectory(sandbox)
endif()

