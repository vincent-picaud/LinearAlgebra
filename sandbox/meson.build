
executable('garbage',
	   'garbage.cpp',
	   dependencies : [LinearAlgebra_dep])


executable('cg_with_static_size_detection',
	   'cg_with_static_size_detection.cpp',
	   dependencies : [LinearAlgebra_dep])

executable('experimental_meta_expr',
	   'experimental_meta_expr.cpp',
	   dependencies : [LinearAlgebra_dep])

executable('scalar_ref',
	   'scalar_ref.cpp',
	   dependencies : [LinearAlgebra_dep])

if has_lapack
  executable('lapack_example',
	     'lapack_example.cpp',
	     dependencies : [LinearAlgebra_dep])

  executable('lapack_Cholesky',
	     'lapack_Cholesky.cpp',
	     dependencies : [LinearAlgebra_dep])
endif

executable('function',
	   'function.cpp',
	   dependencies : [LinearAlgebra_dep])

executable('print_expr',
	   'print_expr.cpp',
	   dependencies : [LinearAlgebra_dep])
