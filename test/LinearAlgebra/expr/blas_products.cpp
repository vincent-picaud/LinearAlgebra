// The expressions computed by axpy, hemv, symm, hemm, syrk and herk
//
// The reference is computed with plain loops on the mathematical
// matrices. Values are small integers: every result is exact, hence
// the exact comparisons, whatever the Blas library does.
//
// Each expression also checks which implementation is selected.
//
#include "LinearAlgebra/dense/matrix_fill.hpp"
#include "LinearAlgebra/matrix.hpp"
#include "LinearAlgebra/vector.hpp"

#include <gtest/gtest.h>

#include <complex>
#include <type_traits>
#include <utility>
#include <vector>

using namespace LinearAlgebra;

namespace
{
  constexpr auto Blas_or_Generic =
      HAS_BLAS ? Expr_Selector_Enum::Blas : Expr_Selector_Enum::Generic;

  constexpr std::size_t n = 4;
  constexpr std::size_t m = 3;

  template <typename T>
  constexpr bool is_complex_v = not std::is_arithmetic_v<T>;

  // re + i im, the imaginary part being dropped for a real T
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
  T
  g(const std::size_t i, const std::size_t j)
  {
    return value<T>(int(2 * i + j) - 2, int(i) - int(2 * j) + 1);
  }

  // The mathematical symmetric and hermitian matrices stored in the
  // lower triangle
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

  template <typename MATRIX, typename F>
  MATRIX
  make_matrix(const std::size_t I, const std::size_t J, const F& f)
  {
    MATRIX M(I, J);
    fill_indexed([&](const std::size_t i, const std::size_t j) { return f(i, j); }, M);
    return M;
  }

  template <typename T>
  Vector<T>
  make_vector(const std::size_t size, const int shift)
  {
    Vector<T> v(size);
    for (std::size_t i = 0; i < size; ++i) v[i] = value<T>(int(i) + shift, 1 - int(i));
    return v;
  }

  // ----------------------------------------------------------------
  // axpy
  //
  template <typename T>
  void
  check_axpy()
  {
    const auto x = make_vector<T>(n, 1);
    const auto y = make_vector<T>(n, -3);
    const T a    = value<T>(2, -1);

    auto expect = [&](const auto& w, const auto& f, const char* name)
    {
      for (std::size_t i = 0; i < n; ++i) EXPECT_EQ(w[i], f(i)) << name << ", i = " << i;
    };

    Vector<T> w(n);
    w = a * x + y;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect(w, [&](std::size_t i) { return a * x[i] + y[i]; }, "w = a x + y");

    w = x;
    w = a * w + y;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect(w, [&](std::size_t i) { return a * x[i] + y[i]; }, "w = a w + y");

    w = y;
    w = a * x + w;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect(w, [&](std::size_t i) { return a * x[i] + y[i]; }, "w = a x + w");

    w = x;
    w = a * w + w;  // Generic: the three vectors are the same
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
    expect(w, [&](std::size_t i) { return a * x[i] + x[i]; }, "w = a w + w");

    w = x - y;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect(w, [&](std::size_t i) { return x[i] - y[i]; }, "w = x - y");
  }

  // Partially overlapping views: the elements are computed one after
  // the other, as with the Generic implementation
  void
  check_axpy_overlap()
  {
    double data[5] = {1, 2, 3, 4, 5};
    auto source    = create_vector_view(data, 4);
    auto shifted   = create_vector_view(data + 1, 4);
    Vector<double> y(4);
    y = 1;

    shifted = 2. * source + y;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);

    const double expected[5] = {1, 3, 7, 15, 31};
    for (std::size_t i = 0; i < 5; ++i) EXPECT_EQ(data[i], expected[i]) << "i = " << i;
  }

  // ----------------------------------------------------------------
  // hemv
  //
  template <typename T>
  void
  check_hemv()
  {
    const auto H = make_matrix<Hermitian_Matrix<T>>(
        n,
        n,
        [](std::size_t i, std::size_t j)  // the diagonal imaginary part must be ignored
        { return i == j ? hermitian<T>(i, i) + T(0, 7) : hermitian<T>(i, j); });
    const auto x = make_vector<T>(n, 1);
    const auto y = make_vector<T>(n, -3);
    const T a    = value<T>(2, -1);
    const T b    = value<T>(-1, 3);

    auto product = [&](const std::size_t i)
    {
      T sum = 0;
      for (std::size_t j = 0; j < n; ++j) sum += hermitian<T>(i, j) * x[j];
      return sum;
    };

    Vector<T> w(n);
    w = a * H * x;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    for (std::size_t i = 0; i < n; ++i) EXPECT_EQ(w[i], a * product(i)) << "aHx, i = " << i;

    w = a * transConj(H) * x + b * y;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    for (std::size_t i = 0; i < n; ++i)
      EXPECT_EQ(w[i], a * product(i) + b * y[i]) << "aH^hx + by, i = " << i;

    // transpose(H) = conjugate(H): not a Blas operation
    w = transpose(H) * x;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
    for (std::size_t i = 0; i < n; ++i)
    {
      T sum = 0;
      for (std::size_t j = 0; j < n; ++j) sum += hermitian<T>(j, i) * x[j];
      EXPECT_EQ(w[i], sum) << "H^t x, i = " << i;
    }
  }

  // ----------------------------------------------------------------
  // symm, hemm: the structured matrix S is n x n, B is n x m (left)
  // or m x n (right)
  //
  template <typename MATRIX, typename F>
  void
  check_symm_hemm(const F& f, const char* name)
  {
    using T      = Element_Type_t<MATRIX>;
    const auto S = make_matrix<MATRIX>(n, n, f);
    const T a    = value<T>(2, -1);
    const T b    = value<T>(-1, 3);

    // left: M0 = a S B + b M0
    const auto B = make_matrix<Matrix<T>>(n, m, g<T>);
    Matrix<T> C(n, m);
    C = T(1);
    C = a * S * B + b * C;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = 0; j < m; ++j)
      {
        T sum = 0;
        for (std::size_t k = 0; k < n; ++k) sum += f(i, k) * B(k, j);
        EXPECT_EQ(C(i, j), a * sum + b) << name << " left (" << i << ", " << j << ")";
      }

    // right: M0 = a B S + b M3
    const auto B_right = make_matrix<Matrix<T>>(m, n, g<T>);
    const auto M3      = make_matrix<Matrix<T>>(m, n, symmetric<T>);
    Matrix<T> D(m, n);
    D = a * B_right * S + b * M3;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    for (std::size_t i = 0; i < m; ++i)
      for (std::size_t j = 0; j < n; ++j)
      {
        T sum = 0;
        for (std::size_t k = 0; k < n; ++k) sum += B_right(i, k) * f(k, j);
        EXPECT_EQ(D(i, j), a * sum + b * M3(i, j)) << name << " right (" << i << ", " << j << ")";
      }

    // op on the full operand: Generic
    D = a * transpose(B) * S + b * D;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
  }

  template <typename T>
  void
  check_symm()
  {
    check_symm_hemm<Symmetric_Matrix<T>>(symmetric<T>, "symm");
  }

  // ----------------------------------------------------------------
  // Rectangular triangular matrices: trmv only applies to square ones
  //
  // f is the mathematical I x J matrix
  template <typename MATRIX, typename F>
  void
  check_rectangular_trmv(const std::size_t I, const std::size_t J, const F& f)
  {
    using T      = Element_Type_t<MATRIX>;
    const auto M = make_matrix<MATRIX>(I, J, f);
    const T a    = value<T>(2, -1);

    const auto x = make_vector<T>(J, 1);
    Vector<T> y(I);
    y = a * M * x;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
    for (std::size_t i = 0; i < I; ++i)
    {
      T sum = 0;
      for (std::size_t j = 0; j < J; ++j) sum += f(i, j) * x[j];
      EXPECT_EQ(y[i], a * sum) << I << " x " << J << ", i = " << i;
    }

    const auto u = make_vector<T>(I, -2);
    Vector<T> w(J);
    w = transpose(M) * u;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
    for (std::size_t j = 0; j < J; ++j)
    {
      T sum = 0;
      for (std::size_t i = 0; i < I; ++i) sum += f(i, j) * u[i];
      EXPECT_EQ(w[j], sum) << I << " x " << J << " transposed, j = " << j;
    }
  }

  template <typename T>
  void
  check_rectangular_trmv()
  {
    auto lower = [](std::size_t i, std::size_t j) { return i >= j ? g<T>(i, j) : T(0); };
    auto upper = [](std::size_t i, std::size_t j) { return i <= j ? g<T>(i, j) : T(0); };
    auto unit_lower = [](std::size_t i, std::size_t j)
    { return i == j ? T(1) : (i > j ? g<T>(i, j) : T(0)); };

    for (const auto& [I, J] : {std::pair<std::size_t, std::size_t>{n, m}, {m, n}})
    {
      check_rectangular_trmv<Lower_Triangular_Matrix<T>>(I, J, lower);
      check_rectangular_trmv<Upper_Triangular_Matrix<T>>(I, J, upper);
      check_rectangular_trmv<Unit_Lower_Triangular_Matrix<T>>(I, J, unit_lower);
    }
  }

  // ----------------------------------------------------------------
  // Symmetric M0: syrk needs the same object A on both sides. With
  // two different objects, B = 2 A here (A B^t is symmetric), the
  // Generic implementation must use both.
  //
  template <typename T>
  void
  check_syrk_two_objects()
  {
    const auto A = make_matrix<Matrix<T>>(n, m, g<T>);
    const auto B = make_matrix<Matrix<T>>(
        n, m, [](std::size_t i, std::size_t j) { return T(2) * g<T>(i, j); });
    const auto At = make_matrix<Matrix<T>>(m, n, g<T>);
    const auto Bt = make_matrix<Matrix<T>>(
        m, n, [](std::size_t i, std::size_t j) { return T(2) * g<T>(i, j); });

    Symmetric_Matrix<T> S(n, n);
    S = T(1);
    S = T(3) * A * transpose(B) + S;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
    for (std::size_t j = 0; j < n; ++j)
      for (std::size_t i = j; i < n; ++i)
      {
        T sum = 0;
        for (std::size_t k = 0; k < m; ++k) sum += A(i, k) * B(j, k);
        EXPECT_EQ(S(i, j), T(3) * sum + T(1)) << "A B^t (" << i << ", " << j << ")";
      }

    S = T(1);
    S = T(3) * transpose(At) * Bt + S;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
    for (std::size_t j = 0; j < n; ++j)
      for (std::size_t i = j; i < n; ++i)
      {
        T sum = 0;
        for (std::size_t k = 0; k < m; ++k) sum += At(k, i) * Bt(k, j);
        EXPECT_EQ(S(i, j), T(3) * sum + T(1)) << "A^t B (" << i << ", " << j << ")";
      }

    // the same object on both sides: still syrk
    S = T(3) * A * transpose(A) + S;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
  }

  // ----------------------------------------------------------------
  // Hermitian M0: herk and the Generic implementation
  //
  // A is n x m
  //
  template <typename T>
  void
  check_herk()
  {
    using R       = typename T::value_type;
    const auto A  = make_matrix<Matrix<T>>(n, m, g<T>);
    const auto Ah = make_matrix<Matrix<T>>(m, n, g<T>);
    const R a     = 2;
    const R b     = -3;

    // H(i, j) on the stored (lower) triangle
    auto expect = [&](const auto& H, const auto& product, const R beta, const char* name)
    {
      for (std::size_t j = 0; j < n; ++j)
        for (std::size_t i = j; i < n; ++i)
          EXPECT_EQ(H(i, j), a * product(i, j) + beta * hermitian<T>(i, j))
              << name << " (" << i << ", " << j << ")";
    };
    auto AAh = [&](const std::size_t i, const std::size_t j)
    {
      T sum = 0;
      for (std::size_t k = 0; k < m; ++k) sum += A(i, k) * std::conj(A(j, k));
      return sum;
    };
    auto AhA = [&](const std::size_t i, const std::size_t j)
    {
      T sum = 0;
      for (std::size_t k = 0; k < m; ++k) sum += std::conj(Ah(k, i)) * Ah(k, j);
      return sum;
    };

    Hermitian_Matrix<T> H(n, n);
    const auto H0 = make_matrix<Hermitian_Matrix<T>>(n, n, hermitian<T>);

    H = a * A * transConj(A) + b * H0;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect(H, AAh, b, "A A^h");

    H = H0;
    H = a * transConj(Ah) * Ah + H;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Blas_or_Generic);
    expect(H, AhA, R(1), "A^h A");

    // complex alpha type: herk does not apply
    H = T(a) * A * transConj(A) + b * H0;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
    expect(H, AAh, b, "complex alpha type");

    // two different objects for A: Generic
    const auto A_copy = make_matrix<Matrix<T>>(n, m, g<T>);
    H                 = a * A * transConj(A_copy) + b * H0;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
    expect(H, AAh, b, "A and a copy of A");
  }

  // Hermitian M0 with structured operands, Generic implementation: S S
  // is hermitian for a hermitian S. The diagonal of M0 is real.
  void
  check_hermitian_destination()
  {
    using C      = std::complex<double>;
    const auto S = make_matrix<Hermitian_Matrix<C>>(n, n, hermitian<C>);
    Hermitian_Matrix<C> H(n, n);
    fill_indexed([](const std::size_t i, const std::size_t j)
                 { return i == j ? C(1, 5) : hermitian<C>(i, j); },
                 H);

    H = 2. * S * S + H;
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);

    for (std::size_t j = 0; j < n; ++j)
      for (std::size_t i = j; i < n; ++i)
      {
        C sum = 0;
        for (std::size_t k = 0; k < n; ++k) sum += hermitian<C>(i, k) * hermitian<C>(k, j);
        const C previous = i == j ? C(1) : hermitian<C>(i, j);
        EXPECT_EQ(H(i, j), 2. * sum + previous) << "(" << i << ", " << j << ")";
      }
  }
}  // namespace

TEST(blas_products, axpy)
{
  check_axpy<float>();
  check_axpy<double>();
  check_axpy<std::complex<float>>();
  check_axpy<std::complex<double>>();
  check_axpy_overlap();
}

TEST(blas_products, hemv)
{
  check_hemv<std::complex<float>>();
  check_hemv<std::complex<double>>();
}

TEST(blas_products, symm)
{
  check_symm<float>();
  check_symm<double>();
  check_symm<std::complex<float>>();
  check_symm<std::complex<double>>();
}

TEST(blas_products, hemm)
{
  using Cf = std::complex<float>;
  using Cd = std::complex<double>;
  check_symm_hemm<Hermitian_Matrix<Cf>>(hermitian<Cf>, "hemm float");
  check_symm_hemm<Hermitian_Matrix<Cd>>(hermitian<Cd>, "hemm double");
}

TEST(blas_products, rectangular_trmv)
{
  check_rectangular_trmv<float>();
  check_rectangular_trmv<double>();
  check_rectangular_trmv<std::complex<float>>();
  check_rectangular_trmv<std::complex<double>>();
}

TEST(blas_products, syrk_two_objects)
{
  check_syrk_two_objects<float>();
  check_syrk_two_objects<double>();
  check_syrk_two_objects<std::complex<float>>();
  check_syrk_two_objects<std::complex<double>>();
}

TEST(blas_products, herk)
{
  check_herk<std::complex<float>>();
  check_herk<std::complex<double>>();
  check_hermitian_destination();
}
