# Note: whatever happen always include files
#================================================================
#
LinearAlgebra_headers += [
  'blas/blas.hpp',
  'blas/subroutines.hpp',
  'blas/subroutines_dense.hpp',
  'blas/to_cblas_transpose.hpp',
  'blas/to_cblas_uplo.hpp',
  'blas/to_cblas_diag.hpp',
  'blas/is_cblas_supported_scalar.hpp',
]

# Prepare blas_config.hpp.in
#================================================================
# See: https://mesonbuild.com/Configuration.html
#
blas_config = configuration_data({
				  'HAS_BLAS' : 'false',
				  'BLAS_INCLUDE' : '""'
				})


# Try to find system blas library
#================================================================
#
# TODO: for the moment only one attempt (=OpenBlas), would be nice to
#       have a list of candidate BLAS lib (MKL...)

cpp = meson.get_compiler('cpp')

#
# find cblas lib 
#----------------------------------------------------------------
# Note: a priori for Debian, one has to search blas.so lib and NOT
#       cblas.so lib.
#


blas_include = '#include <cblas.h>'

# try to compile and link with it
#----------------------------------------------------------------
# CAVEAT: important: use ''' and not simply ' as we want to take into
#         account end line jumps
#
# has_blas is used by test/ to skip the targets that need cblas
#
has_blas = false

if get_option('blas').disabled()
  blas_lib = dependency('', required : false)  # a "not found" dependency
else
  blas_lib = cpp.find_library('blas', required : false)

  if cpp.links(blas_include+'''
     int main()
     {
       double v[6] = {1, 3, 5, 2, 4, 6};
       cblas_dnrm2(6,v,1);
       return 0;
     }''', dependencies: blas_lib, name: 'CBLAS')

    has_blas = true
    blas_config.set('HAS_BLAS','true')
    blas_config.set('BLAS_INCLUDE',blas_include)
  endif
endif

#################################################################
# Generate configure file
#################################################################
#
if get_option('blas').enabled() and not has_blas
  error('Blas library NOT found, but -Dblas=enabled')
endif

if not has_blas
  warning('compiling without Blas')
  blas_lib = dependency('', required : false)  # do not link with it
endif

configure_file(input : 'blas_config.hpp.in',
               output : 'blas_config.hpp',
               configuration : blas_config,
               install : true,
               install_dir : get_option('includedir') / 'LinearAlgebra' / 'blas')


# TODO/NOTE: for the moment, I directly use blas_lib:
#
#----------------
# LinearAlgebra/src/LinearAlgebra/meson.build
#
# LinearAlgebra_dep = declare_dependency(include_directories : inc,
# 				       link_with : [LinearAlgebra_lib,],
# 				       dependencies : [blas_lib,])
#----------------
#
# However It must certainly be better to use:
# https://mesonbuild.com/Reference-manual.html#declare_dependency
#
# I guess something like:
#
# blas_dep=dependency_object declare_dependency(include_directories : ???,
#    	                                        link_with : [blas_lib,])
#
# but I do know how to fill the ???
#


