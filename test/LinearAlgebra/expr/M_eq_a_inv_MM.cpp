// M0 = alpha op1(M1)^-1 op2(M2) and M0 = alpha op2(M2) op1(M1)^-1,
// M1 triangular
//
// The right hand side M2 is built from a chosen solution X, so that
// the expected M0 is alpha X. The diagonal of M1 is 2 (1 for a unit
// triangular matrix) and the other values are small integers: every
// result is exact, hence the exact comparisons. The destinations are
// filled with NaN.
//
// Each expression also checks which implementation is selected.
//
#include "LinearAlgebra/dense/matrix_fill.hpp"
#include "LinearAlgebra/matrix.hpp"

#include <gtest/gtest.h>

#include <complex>
#include <limits>
#include <type_traits>

using namespace LinearAlgebra;

namespace
{
  constexpr auto Blas_or_Generic =
      HAS_BLAS ? Expr_Selector_Enum::Blas : Expr_Selector_Enum::Generic;

  constexpr std::size_t n = 4;
  constexpr std::size_t m = 3;

  template <typename T>
  constexpr bool is_complex_v = not std::is_arithmetic_v<T>;

  template <typename T>
  T
  value(const int re, const int im)
  {
    if constexpr (is_complex_v<T>)
      return T(re, im);
    else
      return T(re);
  }

  template <typename T>
  T
  nan_value()
  {
    if constexpr (is_complex_v<T>)
    {
      const auto nan = std::numeric_limits<typename T::value_type>::quiet_NaN();
      return T(nan, nan);
    }
    else
      return std::numeric_limits<T>::quiet_NaN();
  }

  template <typename T>
  T
  conjugate_of(const T x)
  {
    if constexpr (is_complex_v<T>)
      return std::conj(x);
    else
      return x;
  }

  // Off diagonal values of M1
  template <typename T>
  T
  g(const std::size_t i, const std::size_t j)
  {
    return value<T>(int(i + j) % 3 - 1, int(i) % 2 - int(j) % 2);
  }

  // The mathematical matrices M1
  template <typename T>
  T
  lower(const std::size_t i, const std::size_t j)
  {
    return i == j ? T(2) : (i > j ? g<T>(i, j) : T(0));
  }
  template <typename T>
  T
  upper(const std::size_t i, const std::size_t j)
  {
    return i == j ? T(2) : (i < j ? g<T>(i, j) : T(0));
  }
  template <typename T>
  T
  unit_lower(const std::size_t i, const std::size_t j)
  {
    return i == j ? T(1) : lower<T>(i, j);
  }
  template <typename T>
  T
  unit_upper(const std::size_t i, const std::size_t j)
  {
    return i == j ? T(1) : upper<T>(i, j);
  }

  // The solution
  template <typename T>
  T
  solution(const std::size_t i, const std::size_t j)
  {
    return value<T>(int(2 * i + j) - 3, int(i) - int(j));
  }

  template <typename MATRIX, typename F>
  MATRIX
  make_matrix(const std::size_t I, const std::size_t J, const F& f)
  {
    MATRIX M(I, J);
    fill_indexed([&](const std::size_t i, const std::size_t j) { return f(i, j); }, M);
    return M;
  }

  // M2 such that op2(M2) = F1 F2, K being the inner dimension
  template <typename T, typename F1, typename F2>
  Matrix<T>
  make_rhs(const std::size_t I,
           const std::size_t J,
           const F1& f1,
           const F2& f2,
           const std::size_t K,
           const bool transpose = false,
           const bool conjugate = false)
  {
    return make_matrix<Matrix<T>>(transpose ? J : I,
                                  transpose ? I : J,
                                  [&](std::size_t i, std::size_t j)
                                  {
                                    if (transpose) std::swap(i, j);
                                    T sum = 0;
                                    for (std::size_t k = 0; k < K; ++k) sum += f1(i, k) * f2(k, j);
                                    return conjugate ? conjugate_of(sum) : sum;
                                  });
  }

  // M == alpha solution
  template <typename IMPL, typename T>
  void
  expect_solution(const Dense_Matrix_Crtp<IMPL>& M, const T alpha, const char* name)
  {
    for (std::size_t i = 0; i < M.I_size(); ++i)
      for (std::size_t j = 0; j < M.J_size(); ++j)
        EXPECT_EQ(M(i, j), alpha * solution<T>(i, j)) << name << " (" << i << ", " << j << ")";
  }

  template <typename MATRIX, typename F>
  void
  check_solve(const F& f, const char* name)
  {
    using T      = Element_Type_t<MATRIX>;
    const auto M = make_matrix<MATRIX>(n, n, f);
    const T a    = value<T>(2, -1);
    const auto x = solution<T>;
    auto ft      = [&](std::size_t i, std::size_t j) { return f(j, i); };
    auto fh      = [&](std::size_t i, std::size_t j) { return conjugate_of(f(j, i)); };

    // left, n x m
    Matrix<T> X(n, m);

    X = nan_value<T>();
    X = a * inverse(M) * make_rhs<T>(n, m, f, x, n);
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_solution(X, a, name);

    X = inverse(transpose(M)) * make_rhs<T>(n, m, ft, x, n);
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_solution(X, T(1), name);

    X = inverse(transConj(M)) * make_rhs<T>(n, m, fh, x, n);
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_solution(X, T(1), name);

    // right, m x n
    Matrix<T> Y(m, n);

    Y = nan_value<T>();
    Y = a * make_rhs<T>(m, n, x, f, n) * inverse(M);
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_solution(Y, a, name);

    Y = make_rhs<T>(m, n, x, ft, n) * inverse(transpose(M));
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_solution(Y, T(1), name);

    // in place
    X = make_rhs<T>(n, m, f, x, n);
    X = a * inverse(M) * X;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_solution(X, a, name);

    Y = make_rhs<T>(m, n, x, f, n);
    Y = Y * inverse(M);
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_solution(Y, T(1), name);

    // op on the right hand side: not a trsm operation
    const auto Bt = make_rhs<T>(n, m, f, x, n, true);
    X             = inverse(M) * transpose(Bt);
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
    expect_solution(X, T(1), name);

    const auto Bh = make_rhs<T>(m, n, x, f, n, true, true);
    Y             = transConj(Bh) * inverse(M);
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
    expect_solution(Y, T(1), name);
  }

  template <typename T>
  void
  check_structures()
  {
    check_solve<Lower_Triangular_Matrix<T>>(lower<T>, "lower");
    check_solve<Upper_Triangular_Matrix<T>>(upper<T>, "upper");
    check_solve<Unit_Lower_Triangular_Matrix<T>>(unit_lower<T>, "unit lower");
    check_solve<Unit_Upper_Triangular_Matrix<T>>(unit_upper<T>, "unit upper");
  }
}  // namespace

TEST(M_eq_a_inv_MM, all_structures)
{
  check_structures<float>();
  check_structures<double>();
  check_structures<std::complex<float>>();
  check_structures<std::complex<double>>();
}

// No Blas routine: conjugate, int elements, static size
TEST(M_eq_a_inv_MM, generic_and_static)
{
  using C      = std::complex<double>;
  const auto L = make_matrix<Lower_Triangular_Matrix<C>>(n, n, lower<C>);
  auto Lc      = [](std::size_t i, std::size_t j) { return std::conj(lower<C>(i, j)); };
  Matrix<C> X(n, m);
  X = inverse(conjugate(L)) * make_rhs<C>(n, m, Lc, solution<C>, n);
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
  expect_solution(X, C(1), "conjugate");

  const auto U = make_matrix<Unit_Upper_Triangular_Matrix<int>>(n, n, unit_upper<int>);
  Matrix<int> Y(n, m);
  Y = inverse(U) * make_rhs<int>(n, m, unit_upper<int>, solution<int>, n);
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
  expect_solution(Y, 1, "int");

  const auto tL = make_matrix<Tiny_Lower_Triangular_Matrix<double, 3, 3>>(3, 3, lower<double>);
  Tiny_Matrix<double, 3, 2> tX;
  tX = inverse(tL) * make_rhs<double>(3, 2, lower<double>, solution<double>, 3);
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Static);
  expect_solution(tX, 1., "static");
}
