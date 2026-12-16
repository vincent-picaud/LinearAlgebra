include(CheckCXXSourceCompiles)
include(CMakePackageConfigHelpers)

set(LA_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/LinearAlgebra)
set(LA_GEN_DIR ${CMAKE_CURRENT_BINARY_DIR}/LinearAlgebra)

#################################################################
# Blas: same detection as src/LinearAlgebra/blas/meson.build
#################################################################
#
# Note: a priori for Debian, one has to search blas.so lib and NOT
#       cblas.so lib.
#
set(HAS_BLAS false)
set(BLAS_INCLUDE "")
set(has_blas OFF)

if(LINEARALGEBRA_USE_BLAS)
  find_library(LINEARALGEBRA_BLAS_LIBRARY NAMES blas)
endif()

if(LINEARALGEBRA_USE_BLAS AND LINEARALGEBRA_BLAS_LIBRARY)
  set(CMAKE_REQUIRED_LIBRARIES ${LINEARALGEBRA_BLAS_LIBRARY})
  check_cxx_source_compiles([[
#include <cblas.h>
int main()
{
  double v[6] = {1, 3, 5, 2, 4, 6};
  cblas_dnrm2(6, v, 1);
  return 0;
}]] LINEARALGEBRA_CBLAS_LINKS)
  unset(CMAKE_REQUIRED_LIBRARIES)

  if(LINEARALGEBRA_CBLAS_LINKS)
    set(HAS_BLAS true)
    set(BLAS_INCLUDE "#include <cblas.h>")
    set(has_blas ON)
  endif()
endif()

if(NOT has_blas)
  message(WARNING "compiling without Blas")
endif()

configure_file(${LA_SRC_DIR}/blas/blas_config.hpp.in
               ${LA_GEN_DIR}/blas/blas_config.hpp @ONLY)

#################################################################
# Lapack: same detection as src/LinearAlgebra/lapack/meson.build
#################################################################
#
# Dependencies : aptitude install liblapacke-dev
#
# Lapack needs Blas (is_lapack_supported_scalar.hpp uses the Blas
# headers): no Blas, no Lapack.
#
set(HAS_LAPACK false)
set(LAPACK_INCLUDE [[""]])
set(LAPACK_COMPLEX [[""]])
set(has_lapack OFF)

if(LINEARALGEBRA_USE_LAPACK AND has_blas)
  find_library(LINEARALGEBRA_LAPACKE_LIBRARY NAMES lapacke)
endif()

if(LINEARALGEBRA_USE_LAPACK AND has_blas AND LINEARALGEBRA_LAPACKE_LIBRARY)
  set(CMAKE_REQUIRED_LIBRARIES ${LINEARALGEBRA_LAPACKE_LIBRARY})
  check_cxx_source_compiles([[
#include <lapacke.h>
int main()
{
  return 0;
}]] LINEARALGEBRA_LAPACKE_LINKS)
  unset(CMAKE_REQUIRED_LIBRARIES)

  if(LINEARALGEBRA_LAPACKE_LINKS)
    set(HAS_LAPACK true)
    set(LAPACK_INCLUDE "#include <lapacke.h>")
    set(LAPACK_COMPLEX [[
#define LAPACK_COMPLEX_CUSTOM
#include <complex>
#define lapack_complex_float std::complex<float>
#define lapack_complex_double std::complex<double>
]])
    set(has_lapack ON)
  endif()
endif()

if(NOT has_lapack)
  message(WARNING "compiling without Lapack")
endif()

configure_file(${LA_SRC_DIR}/lapack/lapack_config.hpp.in
               ${LA_GEN_DIR}/lapack/lapack_config.hpp @ONLY)

# Used by test/, examples/ and sandbox/
set(has_blas ${has_blas} PARENT_SCOPE)
set(has_lapack ${has_lapack} PARENT_SCOPE)

#################################################################
# Library
#################################################################
#
add_library(LinearAlgebra ${LA_SRC_DIR}/expr/expr_debug.cpp)
add_library(LinearAlgebra::LinearAlgebra ALIAS LinearAlgebra)

target_compile_features(LinearAlgebra PUBLIC cxx_std_20)

target_include_directories(LinearAlgebra PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
  $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)

if(has_blas)
  target_link_libraries(LinearAlgebra PUBLIC ${LINEARALGEBRA_BLAS_LIBRARY})
endif()
if(has_lapack)
  target_link_libraries(LinearAlgebra PUBLIC ${LINEARALGEBRA_LAPACKE_LIBRARY})
endif()

set_target_properties(LinearAlgebra PROPERTIES
  VERSION ${PROJECT_VERSION}
  SOVERSION ${PROJECT_VERSION_MAJOR})

#################################################################
# Installation & find_package(LinearAlgebra)
#################################################################
#
install(TARGETS LinearAlgebra
  EXPORT LinearAlgebraTargets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

# All the headers, keeping the directory tree
install(DIRECTORY ${LA_SRC_DIR}
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
  FILES_MATCHING PATTERN "*.hpp")

# Generated headers
install(FILES ${LA_GEN_DIR}/blas/blas_config.hpp
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/LinearAlgebra/blas)
install(FILES ${LA_GEN_DIR}/lapack/lapack_config.hpp
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/LinearAlgebra/lapack)

set(LA_CMAKE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/LinearAlgebra)

install(EXPORT LinearAlgebraTargets
  NAMESPACE LinearAlgebra::
  DESTINATION ${LA_CMAKE_DIR})

configure_package_config_file(
  ${PROJECT_SOURCE_DIR}/cmake/LinearAlgebraConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/LinearAlgebraConfig.cmake
  INSTALL_DESTINATION ${LA_CMAKE_DIR})

write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/LinearAlgebraConfigVersion.cmake
  COMPATIBILITY SameMinorVersion)

install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/LinearAlgebraConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/LinearAlgebraConfigVersion.cmake
  DESTINATION ${LA_CMAKE_DIR})
