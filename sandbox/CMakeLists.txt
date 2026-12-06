# Sandbox: mirror of sandbox/meson.build

set(la_sandbox
  garbage
  cg_with_static_size_detection
  experimental_meta_expr
  scalar_ref
  function
  print_expr)

if(has_lapack)
  list(APPEND la_sandbox lapack_example lapack_Cholesky)
endif()

foreach(name IN LISTS la_sandbox)
  add_executable(sandbox_${name} ${name}.cpp)
  target_link_libraries(sandbox_${name} PRIVATE LinearAlgebra::LinearAlgebra)
  set_target_properties(sandbox_${name} PROPERTIES OUTPUT_NAME ${name})
endforeach()
