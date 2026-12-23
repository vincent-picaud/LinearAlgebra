// The opt-in warning of the less obvious uses of the Generic
// implementation (utils/perf_warning.hpp)
//
// Without Blas there is no fallback, hence no warning.
//
#define LINEARALGEBRA_WARN_FALLBACK

#include "LinearAlgebra/matrix.hpp"
#include "LinearAlgebra/vector.hpp"

#include <gtest/gtest.h>

#include <complex>
#include <string>

using namespace LinearAlgebra;

namespace
{
  using C = std::complex<double>;

  // What f writes on std::cerr
  template <typename F>
  std::string
  warnings_of(const F& f)
  {
    testing::internal::CaptureStderr();
    f();
    return testing::internal::GetCapturedStderr();
  }

  // Checks that f warns about reason
  template <typename F>
  void
  expect_warning(const F& f, const std::string& reason)
  {
    const auto output = warnings_of(f);
    if (HAS_BLAS)
      EXPECT_NE(output.find(reason), std::string::npos) << reason << ", got: " << output;
    else
      EXPECT_EQ(output, "");
  }
}  // namespace

TEST(perf_warning, fallbacks)
{
  Matrix<double> A(3, 2), B(3, 2);
  A = 1;
  B = 2;
  Symmetric_Matrix<double> S(3, 3);
  S = 0;
  expect_warning([&] { S = A * transpose(B) + S; }, "syrk not used, M1 and M2");
  Symmetric_Matrix<double> T(2, 2);  // B = 2 A: transpose(A) B is symmetric
  T = 0;
  expect_warning([&] { T = transpose(A) * B + T; }, "syrk not used, M1 and M2");

  Matrix<C> Z(3, 3), W(3, 3);
  Z = C(1, 1);
  W = C(2, 0);
  Hermitian_Matrix<C> H(3, 3);
  H = C(0);
  expect_warning([&] { H = 2. * Z * transConj(W) + H; }, "herk not used, M1 and M2");
  expect_warning([&] { H = C(2) * Z * transConj(Z) + H; }, "has a complex type");

  Lower_Triangular_Matrix<double> L(3, 2);
  L = 1;
  Vector<double> u(2), v(3);
  u = 1;
  expect_warning([&] { v = L * u; }, "trmv not used");

  Lower_Triangular_Matrix<double> R(3, 2);
  R = 1;
  Matrix<double> D(2, 3), K(3, 3);
  D = 1;
  expect_warning([&] { K = R * D; }, "trmm not used, the triangular matrix is not square");
  expect_warning([&] { K = K * K; }, "the destination is also a factor");

  Lower_Triangular_Matrix<double> M(3, 3);
  M = 1;
  EXPECT_EQ(warnings_of([&] { K = inverse(M) * K; }), "");
  auto full_view = create_matrix_view(K, 0, 3, 0, 3);
  auto K_lower   = create_matrix_view_lower_triangular(K);
  expect_warning([&] { full_view = inverse(K_lower) * full_view; },
                 "trsm not used, the destination overlaps");

  Symmetric_Matrix<double> Q(3, 3);
  Vector<double> r(3), t(3);
  Q = 1;
  r = 1;
  t = 1;
  EXPECT_EQ(warnings_of([&] { Q = r * transpose(r) + Q; }), "");
  expect_warning([&] { Q = r * transpose(t) + Q; }, "syr/her not used, v1 and v2");

  Vector<double> x(4);
  x = 1;
  expect_warning([&] { x = 2. * x + x; }, "axpy not used");
}

// Once per call site and combination of types
TEST(perf_warning, only_once)
{
  Vector<float> x(4);
  x           = 1;
  auto update = [&] { x = 2.f * x + x; };

  expect_warning(update, "axpy not used");
  EXPECT_EQ(warnings_of(update), "");
}

// No warning when Blas is used, nor for the expected fallbacks
TEST(perf_warning, silent)
{
  EXPECT_EQ(warnings_of(
                []
                {
                  Matrix<C> Z(3, 3), M(3, 3);
                  Z = C(1, 1);
                  Hermitian_Matrix<C> H(3, 3);
                  H = C(0);
                  H = 2. * Z * transConj(Z) + H;      // herk
                  H = C(2, 1) * Z * transConj(Z) + H;  // truly complex alpha
                  M = 1;
                  M = conjugate(Z) * Z + M;  // conjugate

                  Matrix<int> I(2, 2), J(2, 2);
                  I = 1;
                  J = 1;
                  J = I * I + J;  // int elements

                  Tiny_Vector<double, 3> t;
                  t = 1;
                  t = 2. * t + t;  // static size

                  Vector<double> x(3), y(3);
                  x = 1;
                  y = 1;
                  y = 2. * x + y;  // axpy
                }),
            "");
}
