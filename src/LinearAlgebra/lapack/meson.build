#Dependencies : aptitude install liblapacke - dev
#

#Note : whatever happen always include files
#== == == == == == == == == == == == == == == == == == == == == == == == == == == == == == == ==
#
LinearAlgebra_headers += [
  'lapack/lapack.hpp',
  'lapack/lapack_enum.hpp',
  'lapack/subroutines.hpp',
  'lapack/subroutines_dense.hpp',
  'lapack/to_lapack_uplo.hpp',
  'lapack/to_lapack_transpose.hpp',
  'lapack/is_lapack_supported_scalar.hpp',
]

#Prepare lapack_config.hpp.in
#== == == == == == == == == == == == == == == == == == == == == == == == == == == == == == == ==
#See : https:  //mesonbuild.com/Configuration.html
#
lapack_config = configuration_data({
				  'HAS_LAPACK' : 'false',
				  'LAPACK_INCLUDE' : '""',
				  'LAPACK_COMPLEX' : '""'
				})

#Try to find system lapack library
#== == == == == == == == == == == == == == == == == == == == == == == == == == == == == == == ==
#
cpp = meson.get_compiler('cpp')

#
#find lapack lib
#-- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- --
#
lapack_include = '#include <lapacke.h>'

#try to compile and link with it
#-- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- --
#CAVEAT : important : use ''' and not simply ' as we want to take into
#account end line jumps
#
#has_lapack is used by test/, examples/ and sandbox/ to skip the
#targets that need lapacke
#
#Lapack needs Blas (is_lapack_supported_scalar.hpp uses the Blas
#headers): no Blas, no Lapack.
#
has_lapack = false

if get_option('lapack').disabled() or not has_blas
  lapack_lib = dependency('', required : false)  # a "not found" dependency
else
  lapack_lib = cpp.find_library('lapacke', required : false)

  if cpp.links(lapack_include+'''
     int main()
     {
       return 0;
     }''', dependencies: lapack_lib, name: 'LAPACK') # note: name is used for printed message

    has_lapack = true
    lapack_config.set('HAS_LAPACK','true')
    lapack_config.set('LAPACK_INCLUDE',lapack_include)
    lapack_config.set('LAPACK_COMPLEX','''
#define LAPACK_COMPLEX_CUSTOM
#include <complex>
#define lapack_complex_float std::complex<float>
#define lapack_complex_double std::complex<double>
   	''')
  endif
endif

#################################################################
#Generate configure file
#################################################################
#
if get_option('lapack').enabled() and not has_lapack
  error('Lapack library NOT found (or Blas disabled), but -Dlapack=enabled')
endif

if not has_lapack
  warning('compiling without Lapack')
  lapack_lib = dependency('', required : false)  # do not link with it
endif

configure_file(input : 'lapack_config.hpp.in',
               output : 'lapack_config.hpp',
               configuration : lapack_config,
               install : true,
               install_dir : get_option('includedir') / 'LinearAlgebra' / 'lapack')

#Note : to include lapack_lib dependency do not forget to modify
#
#src / LinearAlgebra / meson.build
#
#as follows:
#
#LinearAlgebra_dep = declare_dependency(include_directories : inc,
#link_with : [LinearAlgebra_lib, ],
#dependencies : [lapack_lib, blas_lib, ])
