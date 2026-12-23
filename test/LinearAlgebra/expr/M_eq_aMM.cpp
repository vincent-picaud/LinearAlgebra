// M0 = alpha op1(M1) op2(M2), without beta M3 term
//
// The reference is computed with plain loops on the mathematical
// matrices. Values are small integers: every result is exact, hence
// the exact comparisons. The destinations are filled with NaN: M0
// must not be read.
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

  template <typename T>
  T
  g(const std::size_t i, const std::size_t j)
  {
    return value<T>(int(2 * i + j) - 2, int(i) - int(2 * j) + 1);
  }

  // The mathematical matrices of the structures
  template <typename T>
  T
  full(const std::size_t i, const std::size_t j)
  {
    return g<T>(i, j);
  }
  template <typename T>
  T
  symmetric(const std::size_t i, const std::size_t j)
  {
    return i >= j ? g<T>(i, j) : g<T>(j, i);
  }
  template <typename T>
  T
  hermitian(const std::size_t i, const std::size_t j)
  {
    if (i == j) return value<T>(int(3 * i) - 2, 0);
    return i > j ? g<T>(i, j) : conjugate_of(g<T>(j, i));
  }
  template <typename T>
  T
  lower(const std::size_t i, const std::size_t j)
  {
    return i >= j ? g<T>(i, j) : T(0);
  }
  template <typename T>
  T
  upper(const std::size_t i, const std::size_t j)
  {
    return i <= j ? g<T>(i, j) : T(0);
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

  template <typename MATRIX, typename F>
  MATRIX
  make_matrix(const std::size_t I, const std::size_t J, const F& f)
  {
    MATRIX M(I, J);
    fill_indexed([&](const std::size_t i, const std::size_t j) { return f(i, j); }, M);
    return M;
  }

  // alpha (F1 F2)(i, j), K being the inner dimension
  template <typename F1, typename F2, typename T>
  T
  product(const T alpha,
          const F1& f1,
          const F2& f2,
          const std::size_t K,
          const std::size_t i,
          const std::size_t j)
  {
    T sum = 0;
    for (std::size_t k = 0; k < K; ++k) sum += f1(i, k) * f2(k, j);
    return alpha * sum;
  }

  // M == alpha F1 F2 (all the elements of a full M)
  template <typename IMPL, typename F1, typename F2, typename T>
  void
  expect_product(const Dense_Matrix_Crtp<IMPL>& M,
                 const T alpha,
                 const F1& f1,
                 const F2& f2,
                 const std::size_t K,
                 const char* name)
  {
    for (std::size_t i = 0; i < M.I_size(); ++i)
      for (std::size_t j = 0; j < M.J_size(); ++j)
        EXPECT_EQ(M(i, j), product(alpha, f1, f2, K, i, j))
            << name << " (" << i << ", " << j << ")";
  }

  // transpose and conjugate transpose of a mathematical matrix
  template <typename F>
  auto
  t(const F& f)
  {
    return [f](const std::size_t i, const std::size_t j) { return f(j, i); };
  }
  template <typename F>
  auto
  h(const F& f)
  {
    return [f](const std::size_t i, const std::size_t j) { return conjugate_of(f(j, i)); };
  }

  // ----------------------------------------------------------------
  // gemm
  //
  template <typename T>
  void
  check_gemm()
  {
    const auto f  = full<T>;
    const auto A  = make_matrix<Matrix<T>>(n, m, f);
    const auto B  = make_matrix<Matrix<T>>(m, n, f);
    const auto A2 = make_matrix<Matrix<T>>(n, m, f);
    const T a     = value<T>(2, -1);

    Matrix<T> C(n, n);
    C = nan_value<T>();
    C = A * B;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_product(C, T(1), f, f, m, "A B");

    C = a * A * transpose(A2);
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_product(C, a, f, t(f), m, "a A A2^t");

    C = -transConj(B) * B;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_product(C, T(-1), h(f), f, m, "-B^h B");

    // the destination is also a factor
    auto S = make_matrix<Matrix<T>>(n, n, f);
    S      = a * S * S;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
    expect_product(S, a, f, f, n, "S = a S S");
  }

  // ----------------------------------------------------------------
  // symm, hemm
  //
  template <typename MATRIX, typename F>
  void
  check_symm_hemm(const F& f, const char* name)
  {
    using T      = Element_Type_t<MATRIX>;
    const auto S = make_matrix<MATRIX>(n, n, f);
    const T a    = value<T>(2, -1);

    const auto B = make_matrix<Matrix<T>>(n, m, full<T>);
    Matrix<T> C(n, m);
    C = nan_value<T>();
    C = a * S * B;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_product(C, a, f, full<T>, n, name);

    const auto B_right = make_matrix<Matrix<T>>(m, n, full<T>);
    Matrix<T> D(m, n);
    D = nan_value<T>();
    D = a * B_right * S;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_product(D, a, full<T>, f, n, name);
  }

  // ----------------------------------------------------------------
  // trmm
  //
  template <typename MATRIX, typename F>
  void
  check_trmm(const F& f, const char* name)
  {
    using T       = Element_Type_t<MATRIX>;
    const auto Tr = make_matrix<MATRIX>(n, n, f);
    const T a     = value<T>(2, -1);
    const auto b  = full<T>;

    // left, B rectangular
    const auto B = make_matrix<Matrix<T>>(n, m, b);
    Matrix<T> C(n, m);
    C = nan_value<T>();
    C = a * Tr * B;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_product(C, a, f, b, n, name);

    C = transpose(Tr) * B;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_product(C, T(1), t(f), b, n, name);

    C = transConj(Tr) * B;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_product(C, T(1), h(f), b, n, name);

    // right
    const auto B_right = make_matrix<Matrix<T>>(m, n, b);
    Matrix<T> D(m, n);
    D = nan_value<T>();
    D = a * B_right * Tr;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_product(D, a, b, f, n, name);

    D = B_right * transpose(Tr);
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_product(D, T(1), b, t(f), n, name);

    // in place
    auto E = make_matrix<Matrix<T>>(n, m, b);
    E      = a * Tr * E;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_product(E, a, f, b, n, name);

    auto G = make_matrix<Matrix<T>>(m, n, b);
    G      = G * Tr;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_product(G, T(1), b, f, n, name);

    // op on the full factor: not a trmm operation
    C = Tr * transpose(B_right);
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
    expect_product(C, T(1), f, t(b), n, name);
  }

  template <typename T>
  void
  check_trmm_structures()
  {
    check_trmm<Lower_Triangular_Matrix<T>>(lower<T>, "lower");
    check_trmm<Upper_Triangular_Matrix<T>>(upper<T>, "upper");
    check_trmm<Unit_Lower_Triangular_Matrix<T>>(unit_lower<T>, "unit lower");
    check_trmm<Unit_Upper_Triangular_Matrix<T>>(unit_upper<T>, "unit upper");

    // rectangular triangular matrix: Generic
    const auto L = make_matrix<Lower_Triangular_Matrix<T>>(n, m, lower<T>);
    const auto B = make_matrix<Matrix<T>>(m, n, full<T>);
    Matrix<T> C(n, n);
    C = L * B;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
    expect_product(C, T(1), lower<T>, full<T>, m, "rectangular");
  }

  // ----------------------------------------------------------------
  // syrk, herk: only the stored (lower) triangle is compared
  //
  template <typename MATRIX, typename F1, typename F2, typename T>
  void
  expect_lower(const MATRIX& S,
               const T alpha,
               const F1& f1,
               const F2& f2,
               const std::size_t K,
               const char* name)
  {
    for (std::size_t j = 0; j < S.J_size(); ++j)
      for (std::size_t i = j; i < S.I_size(); ++i)
        EXPECT_EQ(S(i, j), product(alpha, f1, f2, K, i, j))
            << name << " (" << i << ", " << j << ")";
  }

  template <typename T>
  void
  check_syrk()
  {
    const auto f = full<T>;
    const auto A = make_matrix<Matrix<T>>(n, m, f);
    const T a    = value<T>(2, -1);

    Symmetric_Matrix<T> S(n, n);
    S = nan_value<T>();
    S = a * A * transpose(A);
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_lower(S, a, f, t(f), m, "A A^t");

    Symmetric_Matrix<T> S2(m, m);
    S2 = transpose(A) * A;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_lower(S2, T(1), t(f), f, n, "A^t A");

    // two different objects
    const auto A2 = make_matrix<Matrix<T>>(n, m, f);
    S             = A * transpose(A2);
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
    expect_lower(S, T(1), f, t(f), m, "A A2^t");
  }

  template <typename T>
  void
  check_herk()
  {
    using R      = typename T::value_type;
    const auto f = full<T>;
    const auto A = make_matrix<Matrix<T>>(n, m, f);
    const R a    = 2;

    Hermitian_Matrix<T> H(n, n);
    H = nan_value<T>();
    H = a * A * transConj(A);
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_lower(H, T(a), f, h(f), m, "A A^h");

    Hermitian_Matrix<T> H2(m, m);
    H2 = transConj(A) * A;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect_lower(H2, T(1), h(f), f, n, "A^h A");

    H = T(a) * A * transConj(A);  // complex alpha type
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
    expect_lower(H, T(a), f, h(f), m, "complex alpha type");
  }
}  // namespace

TEST(M_eq_aMM, gemm)
{
  check_gemm<float>();
  check_gemm<double>();
  check_gemm<std::complex<float>>();
  check_gemm<std::complex<double>>();
}

TEST(M_eq_aMM, symm_hemm)
{
  using Cf = std::complex<float>;
  using Cd = std::complex<double>;
  check_symm_hemm<Symmetric_Matrix<float>>(symmetric<float>, "symm float");
  check_symm_hemm<Symmetric_Matrix<double>>(symmetric<double>, "symm double");
  check_symm_hemm<Symmetric_Matrix<Cd>>(symmetric<Cd>, "symm complex");
  check_symm_hemm<Hermitian_Matrix<Cf>>(hermitian<Cf>, "hemm float");
  check_symm_hemm<Hermitian_Matrix<Cd>>(hermitian<Cd>, "hemm double");
}

TEST(M_eq_aMM, trmm)
{
  check_trmm_structures<float>();
  check_trmm_structures<double>();
  check_trmm_structures<std::complex<float>>();
  check_trmm_structures<std::complex<double>>();
}

TEST(M_eq_aMM, syrk_herk)
{
  check_syrk<double>();
  check_syrk<std::complex<float>>();
  check_herk<std::complex<float>>();
  check_herk<std::complex<double>>();
}

// No Blas routine: int elements, two structured factors, static size
TEST(M_eq_aMM, generic_and_static)
{
  Matrix<int> A(2, 3), B(3, 2), C(2, 2);
  fill_indexed([](const std::size_t i, const std::size_t j) { return int(i + 2 * j) - 1; }, A);
  fill_indexed([](const std::size_t i, const std::size_t j) { return int(3 * i) - int(j); }, B);
  C = 2 * A * B;
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
  for (std::size_t i = 0; i < 2; ++i)
    for (std::size_t j = 0; j < 2; ++j)
    {
      int sum = 0;
      for (std::size_t k = 0; k < 3; ++k) sum += A(i, k) * B(k, j);
      EXPECT_EQ(C(i, j), 2 * sum) << "int (" << i << ", " << j << ")";
    }

  using Cd     = std::complex<double>;
  const auto H = make_matrix<Hermitian_Matrix<Cd>>(n, n, hermitian<Cd>);
  Hermitian_Matrix<Cd> H2(n, n);
  H2 = H * H;  // hermitian destination, structured factors
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
  expect_lower(H2, Cd(1), hermitian<Cd>, hermitian<Cd>, n, "H H");

  H2 = H;
  H2 = H2 * H2;  // in place, through a temporary
  expect_lower(H2, Cd(1), hermitian<Cd>, hermitian<Cd>, n, "H2 = H2 H2");

  Tiny_Matrix<double, 2, 2> tA, tB, tC;
  tA = 2;
  tB = 3;
  tC = tA * tB;
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Static);
  for (std::size_t i = 0; i < 2; ++i)
    for (std::size_t j = 0; j < 2; ++j) EXPECT_EQ(tC(i, j), 12);
}
