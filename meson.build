project('LinearAlgebra', 'cpp',
	version : '0.0.1',
	meson_version : '>=0.63.0', # install_headers(preserve_path)
	default_options : ['cpp_std=c++20'])

gtest_proj = subproject('gtest')
gtest_dep = gtest_proj.get_variable('gtest_main_dep')

subdir('src')
subdir('test')
subdir('sandbox')
subdir('examples')

