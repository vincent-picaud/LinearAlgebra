// Rank one update: M0 = alpha x op(y) + beta M3 and M0 = alpha x op(y)
//
// The reference is computed with plain loops. Values are small
// integers: every result is exact, hence the exact comparisons.
//
// Each expression also checks which implementation is selected.
//
#include "LinearAlgebra/dense/matrix_fill.hpp"
#include "LinearAlgebra/matrix.hpp"
#include "LinearAlgebra/vector.hpp"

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
  conjugate_of(const T x)
  {
    if constexpr (is_complex_v<T>)
      return std::conj(x);
    else
      return x;
  }

  template <typename T>
  Vector<T>
  make_vector(const std::size_t size, const int shift)
  {
    Vector<T> v(size);
    for (std::size_t i = 0; i < size; ++i) v[i] = value<T>(int(i) + shift, 1 - int(i));
    return v;
  }

  template <typename T>
  T
  g(const std::size_t i, const std::size_t j)
  {
    return value<T>(int(2 * i + j) - 2, int(i) - int(j));
  }

  template <typename T>
  Matrix<T>
  make_matrix(const std::size_t I, const std::size_t J)
  {
    Matrix<T> M(I, J);
    fill_indexed(g<T>, M);
    return M;
  }

  // M == f
  template <typename IMPL, typename F>
  void
  expect_matrix(const Dense_Matrix_Crtp<IMPL>& M, const F& f, const char* name)
  {
    for (std::size_t i = 0; i < M.I_size(); ++i)
      for (std::size_t j = 0; j < M.J_size(); ++j)
        EXPECT_EQ(M(i, j), f(i, j)) << name << " (" << i << ", " << j << ")";
  }

  template <typename T>
  void
  check_ger()
  {
    const auto x  = make_vector<T>(n, 1);
    const auto y  = make_vector<T>(m, -2);
    const auto M0 = make_matrix<T>(n, m);
    const T a     = value<T>(2, -1);
    const T b     = value<T>(-1, 3);

    auto xyt = [&](std::size_t i, std::size_t j) { return x[i] * y[j]; };
    auto xyh = [&](std::size_t i, std::size_t j) { return x[i] * conjugate_of(y[j]); };

    Matrix<T> M(n, m);

    M = M0;
    M = a * x * transpose(y) + M;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_matrix(M, [&](auto i, auto j) { return a * xyt(i, j) + M0(i, j); }, "a x y^t + M");

    M = x * transConj(y) + b * M0;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_matrix(M, [&](auto i, auto j) { return xyh(i, j) + b * M0(i, j); }, "x y^h + b M0");

    M = M0 - x * transpose(y);
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_matrix(M, [&](auto i, auto j) { return M0(i, j) - xyt(i, j); }, "M0 - x y^t");

    // no M3: the NaN of M must not be read
    if constexpr (not is_complex_v<T>) M = std::numeric_limits<T>::quiet_NaN();
    M = a * x * transpose(y);
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_matrix(M, [&](auto i, auto j) { return a * xyt(i, j); }, "a x y^t");
  }

  // The vectors are a column and a row of the updated matrix, or of
  // the whole matrix for an update of a block (LU factorization step)
  template <typename T>
  void
  check_views()
  {
    auto M         = make_matrix<T>(n, n);
    const auto M0  = make_matrix<T>(n, n);
    auto column    = create_vector_view_matrix_column(M, 1);
    auto row       = create_vector_view_matrix_row(M, 2);

    M = M - column * transpose(row);
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_matrix(
        M, [&](auto i, auto j) { return M0(i, j) - M0(i, 1) * M0(2, j); }, "column row^t");

    M                  = M0;
    auto block         = create_matrix_view(M, 1, n, 1, n);
    auto first_column  = create_vector_view_matrix_column(M, 0);
    auto first_row     = create_vector_view_matrix_row(M, 0);
    auto below         = create_vector_view(first_column, 1, n);
    auto right         = create_vector_view(first_row, 1, n);

    block = block - below * transpose(right);
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_matrix(
        M,
        [&](auto i, auto j)
        { return (i > 0 and j > 0) ? M0(i, j) - M0(i, 0) * M0(0, j) : M0(i, j); },
        "block");
  }
}  // namespace

TEST(M_eq_avv_bM, ger)
{
  check_ger<float>();
  check_ger<double>();
  check_ger<std::complex<float>>();
  check_ger<std::complex<double>>();
}

TEST(M_eq_avv_bM, views_of_the_updated_matrix)
{
  check_views<double>();
  check_views<std::complex<double>>();
}

namespace
{
  // Stored (lower) triangle of M == f
  template <typename IMPL, typename F>
  void
  expect_lower(const Dense_Matrix_Crtp<IMPL>& M, const F& f, const char* name)
  {
    for (std::size_t j = 0; j < M.J_size(); ++j)
      for (std::size_t i = j; i < M.I_size(); ++i)
        EXPECT_EQ(M(i, j), f(i, j)) << name << " (" << i << ", " << j << ")";
  }

  // syr (real symmetric M0) and her (complex hermitian M0)
  template <typename MATRIX>
  void
  check_syr_her()
  {
    using T = Element_Type_t<MATRIX>;

    const auto x = make_vector<T>(n, 1);
    const auto y = make_vector<T>(n, -2);
    MATRIX M0(n, n), M(n, n);
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = 0; j <= i; ++j) M0(i, j) = value<T>(int(i + j), i == j ? 0 : 1);

    auto xxh = [&](std::size_t i, std::size_t j) { return x[i] * conjugate_of(x[j]); };

    M = T(2) * x * transConj(x) + M0;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_lower(M, [&](auto i, auto j) { return T(2) * xxh(i, j) + M0(i, j); }, "a x x^h + M0");

    M = x * transConj(x) + T(3) * M0;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_lower(M, [&](auto i, auto j) { return xxh(i, j) + T(3) * M0(i, j); }, "x x^h + b M0");

    M = x * transConj(x);
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_lower(M, xxh, "x x^h");

    // two different vectors: not a syr/her operation
    M = x * transConj(y) + M0;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);

    // a column of the updated matrix
    M           = M0;
    auto column = create_vector_view_matrix_column(M, 0);
    Vector<T> c(n);
    for (std::size_t i = 0; i < n; ++i) c[i] = column[i];
    M = M - column * transConj(column);
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_lower(
        M, [&](auto i, auto j) { return M0(i, j) - c[i] * conjugate_of(c[j]); }, "column");
  }
}  // namespace

TEST(M_eq_avv_bM, syr)
{
  check_syr_her<Symmetric_Matrix<float>>();
  check_syr_her<Symmetric_Matrix<double>>();
}

TEST(M_eq_avv_bM, her)
{
  check_syr_her<Hermitian_Matrix<std::complex<float>>>();
  check_syr_her<Hermitian_Matrix<std::complex<double>>>();
}

// No Blas routine: int elements, complex symmetric destination, static
// size
TEST(M_eq_avv_bM, generic_and_static)
{
  const auto x = make_vector<int>(n, 1);
  const auto y = make_vector<int>(m, -2);
  Matrix<int> M(n, m);
  M = 1;
  M = 2 * x * transpose(y) + M;
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
  expect_matrix(M, [&](auto i, auto j) { return 2 * x[i] * y[j] + 1; }, "int");

  using C      = std::complex<double>;
  const auto z = make_vector<C>(n, 1);

  Symmetric_Matrix<C> S(n, n);
  S = C(1);
  S = z * transpose(z) + S;
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
  for (std::size_t j = 0; j < n; ++j)
    for (std::size_t i = j; i < n; ++i)  // lower triangle
      EXPECT_EQ(S(i, j), z[i] * z[j] + C(1)) << "symmetric (" << i << ", " << j << ")";

  Tiny_Vector<double, 2> tx, ty;
  Tiny_Matrix<double, 2, 2> tM;
  tx = 2;
  ty = 3;
  tM = tx * transpose(ty);
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Static);
  expect_matrix(tM, [](auto, auto) { return 6.; }, "static");
}
