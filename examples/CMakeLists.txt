# Examples: mirror of examples/meson.build

set(la_examples
  some_matrix_types
  expr_usage
  expr_usage_2
  vector_block
  matrix_view
  generic_view
  conjugate_gradients
  lb_ub
  vector_extra_constructors
  custom_matrix
  doc_size_utils
  how_to_new_vector_type)

if(has_lapack)
  list(APPEND la_examples lapack_potrf)
endif()

foreach(name IN LISTS la_examples)
  add_executable(example_${name} ${name}.cpp)
  target_link_libraries(example_${name} PRIVATE LinearAlgebra::LinearAlgebra)
  set_target_properties(example_${name} PROPERTIES OUTPUT_NAME ${name})
endforeach()
