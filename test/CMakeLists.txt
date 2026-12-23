# Tests: mirror of test/meson.build and test/LinearAlgebra/*/meson.build

#################################################################
# googletest: same version as subprojects/gtest.wrap
#################################################################
#
include(FetchContent)

FetchContent_Declare(googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.18.0.tar.gz
  URL_HASH SHA256=6e3191c1455468b3fc35a417fb565c1c5071aee1b7e7f85e30cf48a98d37d8b5
  DOWNLOAD_EXTRACT_TIMESTAMP ON)

set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

#################################################################
# la_add_tests(<dir> <name>...)
#################################################################
#
# For each <name>: builds test/LinearAlgebra/<dir>/<name>.cpp into
# <build>/test/LinearAlgebra/<dir>/<name>_exe, registered in ctest as
# "<dir>/<name>".
#
# Note: target and test names are prefixed by <dir> because the same
#       test name can appear in two directories
#       (V0_assign_alpha_op_M_VX_header in expr/ and metaexpr/).
#
function(la_add_tests dir)
  foreach(name IN LISTS ARGN)
    set(target ${dir}_${name}_exe)
    add_executable(${target} LinearAlgebra/${dir}/${name}.cpp)
    target_link_libraries(${target} PRIVATE LinearAlgebra::LinearAlgebra GTest::gtest_main)
    target_compile_options(${target} PRIVATE
      $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall>)
    set_target_properties(${target} PROPERTIES
      OUTPUT_NAME ${name}_exe
      RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/LinearAlgebra/${dir})
    add_test(NAME ${dir}/${name} COMMAND ${target})
  endforeach()
endfunction()

#################################################################
# Tests
#################################################################
#
la_add_tests(utils
  crtp
  is_std_integral_constant
  size_utils
  is_complete
  all_same_type
  element_type
  has_static_dimension
  same_mathematical_object_p
  enum_class_to_value
  lower_upper_bound)

la_add_tests(dense
  vector
  matrix_storage_scheme
  matrix_types
  matrix
  vector_crtp_size_utils
  vector_transform
  vector_map
  matrix_map
  vector_are_compatible
  matrix_are_compatible
  vector_view
  matrix_view
  matrix_view_row_column
  memory_chunk
  memory_chunk_aliasing_p
  vector_comparison_operators
  matrix_comparison_operators
  vector_create_generic_view
  view_rebind
  matrix_create_generic_view)

la_add_tests(expr
  expr_tags
  dimension
  V0_assign_alpha
  M0_assign_alpha
  V0_assign_V1
  M0_assign_M1
  X_eq_aX
  X0_assign_alpha_X1_plus_X0
  V0_assign_alpha_op_M_VX_header
  M_eq_aMM_bM
  M_eq_aMM
  M_eq_a_inv_MM
  M_eq_avv_bM
  v_eq_aMv_bv
  v_eq_a_inv_Mv
  X_eq_neg_X
  X0_eq_aX1_X2
  expression_forms
  v_eq_aMv_generic
  v_eq_a_inv_Mv_generic
  M_eq_aMM_bM_generic
  tiny_matrix_products
  blas_products
  perf_warning)

la_add_tests(metaexpr
  metaexpr_crtp
  call_assign_from_metaexpr
  some_expressions
  V0_assign_alpha_op_M_VX_header
  V0_assign_alpha_op_M_V1_plus_beta_VX_header
  V0_assign_alpha_V1_plus_V0
  operator_overloading
  syrk)

la_add_tests(scalar_functions
  dot_vector
  norm_2_vector
  dist_2_vector
  norm_inf_vector
  min_max_vector
  min_max_matrix)

if(has_blas)
  la_add_tests(blas
    blas
    blas_subroutines_dense)
endif()

if(has_lapack)
  la_add_tests(lapack
    cholesky
    is_lapack_supported_scalar
    to_lapack_uplo
    posv
    gels
    subroutines_dense)
endif()
