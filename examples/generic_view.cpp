#include "LinearAlgebra/matrix.hpp"
#include "LinearAlgebra/vector.hpp"

#include <iostream>

using namespace LinearAlgebra;

// Not a template: this function could be declared in a header and
// compiled once in a .cpp file. Generic views erase the static sizes
// and increments, hence it accepts vectors of any kind.
double
sum(const Generic_Vector_Const_View<double>& v)
{
  double s = 0;
  for (std::size_t i = 0; i < v.size(); ++i) s += v[i];
  return s;
}

void
set_to_one(Generic_Vector_View<double> v)
{
  v = 1;
}

int
main()
{
  Vector<double> u(4);
  Tiny_Matrix<double, 3, 5> M;

  M = 0;

  set_to_one(u.as_generic_view());
  set_to_one(create_vector_view_matrix_row(M, 1).as_generic_view());

  std::cout << "sum(u) = " << sum(u.as_generic_const_view()) << std::endl;
  std::cout << "M = " << M << std::endl;

  // as_view() keeps the static sizes, and rebind() changes the data a
  // view points to
  auto row = create_vector_view_matrix_row(M, 0);
  auto v   = row.as_view();

  v = 2;  // modifies M
  v.rebind(create_vector_view_matrix_row(M, 2));
  v = 3;  // modifies M, another row

  std::cout << "M = " << M << std::endl;
}
