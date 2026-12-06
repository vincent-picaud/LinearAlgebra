test_array = [
  ['blas_test','blas_exe','blas.cpp'],
  ['blas_subroutines_dense_test','blas_subroutines_dense_exe','blas_subroutines_dense.cpp'],
]

foreach test : test_array
  test(test.get(0),
       executable(test.get(1),
		  test.get(2),
		  dependencies
 		  : [ LinearAlgebra_dep, gtest_dep ]))
endforeach
