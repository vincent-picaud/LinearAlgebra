// Generic implementation of M0 = alpha op1(M1) op2(M2) + beta M3
//
// The reference is computed with plain loops on the mathematical
// matrices. Values are small complex integers: every result is exact,
// hence the exact comparisons.
//
#include "LinearAlgebra/dense/matrix_fill.hpp"
#include "LinearAlgebra/matrix.hpp"

#include <gtest/gtest.h>

#include <complex>
#include <functional>

using namespace LinearAlgebra;

namespace
{
  using C = std::complex<double>;

  // op(M) as a function of the indices
  template <typename IMPL>
  C
  op_element(const Matrix_Unary_Op_Enum op,
             const Dense_Matrix_Crtp<IMPL>& M,
             const std::size_t i,
             const std::size_t j)
  {
    const bool trans =
        (op == Matrix_Unary_Op_Enum::Transpose or op == Matrix_Unary_Op_Enum::TransConj);
    const bool conj =
        (op == Matrix_Unary_Op_Enum::Conjugate or op == Matrix_Unary_Op_Enum::TransConj);

    const C m = trans ? M(j, i) : M(i, j);
    return conj ? std::conj(m) : m;
  }

  // alpha op1(M1) op2(M2) + beta M3(i, j)
  template <typename M1_IMPL, typename M2_IMPL>
  C
  reference(const C alpha,
            const Matrix_Unary_Op_Enum op1,
            const Dense_Matrix_Crtp<M1_IMPL>& M1,
            const Matrix_Unary_Op_Enum op2,
            const Dense_Matrix_Crtp<M2_IMPL>& M2,
            const C beta,
            const C m3,
            const std::size_t i,
            const std::size_t j,
            const std::size_t K)
  {
    C sum = 0;
    for (std::size_t k = 0; k < K; ++k) sum += op_element(op1, M1, i, k) * op_element(op2, M2, k, j);
    return alpha * sum + beta * m3;
  }

  // M is I x J
  Matrix<C>
  make_matrix(const std::size_t I, const std::size_t J, const int shift)
  {
    Matrix<C> M(I, J);
    fill_indexed(
        [&](const std::size_t i, const std::size_t j)
        { return C(int(2 * i + j) + shift, int(i) - int(j) - shift); },
        M);
    return M;
  }

  // op1(M1) is 3 x 2, op2(M2) is 2 x 4, M0 is 3 x 4
  template <Matrix_Unary_Op_Enum OP1, Matrix_Unary_Op_Enum OP2>
  void
  check_ops(const _matrix_unary_op_t_<OP1> op1, const _matrix_unary_op_t_<OP2> op2)
  {
    constexpr bool trans1 = does_it_transpose_matrix_dimension(_matrix_unary_op_t_<OP1>{});
    constexpr bool trans2 = does_it_transpose_matrix_dimension(_matrix_unary_op_t_<OP2>{});

    const auto M1 = trans1 ? make_matrix(2, 3, 1) : make_matrix(3, 2, 1);
    const auto M2 = trans2 ? make_matrix(4, 2, -2) : make_matrix(2, 4, -2);
    const auto M3 = make_matrix(3, 4, 3);
    const C alpha(2, -1);
    const C beta(-1, 3);

    Matrix<C> M0(3, 4);
    assign(Expr_Selector<Expr_Selector_Enum::Generic>(),
           M0,
           _plus_,
           _product_,
           _product_,
           Scalar<C>(alpha),
           op1,
           M1,
           op2,
           M2,
           _product_,
           Scalar<C>(beta),
           M3);

    for (std::size_t i = 0; i < 3; ++i)
      for (std::size_t j = 0; j < 4; ++j)
        EXPECT_EQ(M0(i, j), reference(alpha, OP1, M1, OP2, M2, beta, M3(i, j), i, j, 2))
            << "op1 " << int(OP1) << ", op2 " << int(OP2) << ", (i, j) = (" << i << ", " << j
            << ")";
  }

  template <Matrix_Unary_Op_Enum OP1>
  void
  check_op1(const _matrix_unary_op_t_<OP1> op1)
  {
    check_ops(op1, _identity_);
    check_ops(op1, _transpose_);
    check_ops(op1, _conjugate_);
    check_ops(op1, _transConj_);
  }
  // The mathematical matrix of each structure, built from the values
  // g(i, j), independently of how the structured matrix stores it
  using F = std::function<C(std::size_t, std::size_t)>;

  C
  g(const std::size_t i, const std::size_t j)
  {
    return C(double(3 * i + j + 1), double(int(i) - 2 * int(j)));
  }

  const F f_full      = g;
  const F f_symmetric = [](std::size_t i, std::size_t j) { return i >= j ? g(i, j) : g(j, i); };
  const F f_hermitian = [](std::size_t i, std::size_t j)
  {
    if (i == j) return C(g(i, i).real(), 0);
    return i > j ? g(i, j) : std::conj(g(j, i));
  };
  const F f_lower = [](std::size_t i, std::size_t j) { return i >= j ? g(i, j) : C(0); };
  const F f_upper = [](std::size_t i, std::size_t j) { return i <= j ? g(i, j) : C(0); };
  const F f_unit_lower = [](std::size_t i, std::size_t j)
  { return i == j ? C(1) : (i > j ? g(i, j) : C(0)); };
  const F f_unit_upper = [](std::size_t i, std::size_t j)
  { return i == j ? C(1) : (i < j ? g(i, j) : C(0)); };
  const F f_strict_lower = [](std::size_t i, std::size_t j) { return i > j ? g(i, j) : C(0); };
  const F f_strict_upper = [](std::size_t i, std::size_t j) { return i < j ? g(i, j) : C(0); };

  // Only the stored elements are written. The imaginary part of the
  // stored diagonal of a hermitian matrix is set to a non zero value:
  // it must be ignored.
  template <typename MATRIX>
  MATRIX
  make_structured(const F& f, const std::size_t I, const std::size_t J)
  {
    MATRIX M(I, J);
    fill_indexed(
        [&](const std::size_t i, const std::size_t j)
        {
          if (Is_Hermitian_Matrix_v<MATRIX> and i == j) return f(i, i) + C(0, 7);
          return f(i, j);
        },
        M);
    return M;
  }

  // M0 = alpha op1(M1) op2(M2) + beta M3, with M0 full I x J and K the
  // inner dimension. F1 and F2 are the mathematical matrices.
  template <typename M1_IMPL,
            Matrix_Unary_Op_Enum OP1,
            typename M2_IMPL,
            Matrix_Unary_Op_Enum OP2>
  void
  check_product(const Dense_Matrix_Crtp<M1_IMPL>& M1,
                const F& F1,
                const _matrix_unary_op_t_<OP1> op1,
                const Dense_Matrix_Crtp<M2_IMPL>& M2,
                const F& F2,
                const _matrix_unary_op_t_<OP2> op2,
                const std::size_t I,
                const std::size_t K,
                const std::size_t J,
                const char* name)
  {
    const auto M3 = make_matrix(I, J, 3);
    const C alpha(2, -1);
    const C beta(-1, 3);

    Matrix<C> M0(I, J);
    assign(Expr_Selector<Expr_Selector_Enum::Generic>(),
           M0,
           _plus_,
           _product_,
           _product_,
           Scalar<C>(alpha),
           op1,
           M1.impl(),
           op2,
           M2.impl(),
           _product_,
           Scalar<C>(beta),
           M3);

    auto op_f = [](const Matrix_Unary_Op_Enum op, const F& f, std::size_t i, std::size_t j)
    {
      const bool trans =
          (op == Matrix_Unary_Op_Enum::Transpose or op == Matrix_Unary_Op_Enum::TransConj);
      const bool conj =
          (op == Matrix_Unary_Op_Enum::Conjugate or op == Matrix_Unary_Op_Enum::TransConj);
      const C x = trans ? f(j, i) : f(i, j);
      return conj ? std::conj(x) : x;
    };

    for (std::size_t i = 0; i < I; ++i)
      for (std::size_t j = 0; j < J; ++j)
      {
        C sum = 0;
        for (std::size_t k = 0; k < K; ++k) sum += op_f(OP1, F1, i, k) * op_f(OP2, F2, k, j);
        EXPECT_EQ(M0(i, j), alpha * sum + beta * M3(i, j))
            << name << ", op1 " << int(OP1) << ", op2 " << int(OP2) << ", (i, j) = (" << i << ", "
            << j << ")";
      }
  }

  // A structured matrix on the left, then on the right, of a full one,
  // with every op
  template <typename MATRIX>
  void
  check_structure(const F& f, const char* name)
  {
    constexpr std::size_t n = 4;
    const auto S            = make_structured<MATRIX>(f, n, n);
    const auto A            = make_structured<Matrix<C>>(f_full, n, n);

    auto both_sides = [&](const auto op1, const auto op2)
    {
      check_product(S, f, op1, A, f_full, op2, n, n, n, name);
      check_product(A, f_full, op1, S, f, op2, n, n, n, name);
    };
    auto all_op2 = [&](const auto op1)
    {
      both_sides(op1, _identity_);
      both_sides(op1, _transpose_);
      both_sides(op1, _conjugate_);
      both_sides(op1, _transConj_);
    };
    all_op2(_identity_);
    all_op2(_transpose_);
    all_op2(_conjugate_);
    all_op2(_transConj_);
  }
}  // namespace

TEST(M_eq_aMM_bM_generic, structured_operands)
{
  check_structure<Symmetric_Matrix<C>>(f_symmetric, "symmetric");
  check_structure<Hermitian_Matrix<C>>(f_hermitian, "hermitian");
  check_structure<Lower_Triangular_Matrix<C>>(f_lower, "lower triangular");
  check_structure<Upper_Triangular_Matrix<C>>(f_upper, "upper triangular");
  check_structure<Unit_Lower_Triangular_Matrix<C>>(f_unit_lower, "unit lower triangular");
  check_structure<Unit_Upper_Triangular_Matrix<C>>(f_unit_upper, "unit upper triangular");
  check_structure<Strict_Lower_Triangular_Matrix<C>>(f_strict_lower, "strict lower triangular");
  check_structure<Strict_Upper_Triangular_Matrix<C>>(f_strict_upper, "strict upper triangular");
}

// Both operands structured, and rectangular triangular matrices
TEST(M_eq_aMM_bM_generic, two_structured_operands)
{
  const auto H = make_structured<Hermitian_Matrix<C>>(f_hermitian, 3, 3);
  const auto S = make_structured<Symmetric_Matrix<C>>(f_symmetric, 3, 3);
  check_product(H, f_hermitian, _transpose_, S, f_symmetric, _conjugate_, 3, 3, 3, "H S");

  const auto L = make_structured<Lower_Triangular_Matrix<C>>(f_lower, 4, 2);
  const auto U = make_structured<Unit_Upper_Triangular_Matrix<C>>(f_unit_upper, 2, 3);
  check_product(L, f_lower, _identity_, U, f_unit_upper, _identity_, 4, 2, 3, "L U");
  check_product(U, f_unit_upper, _transConj_, L, f_lower, _transpose_, 3, 2, 4, "U^h L^t");
}

// Through the expressions: the Generic implementation is selected
TEST(M_eq_aMM_bM_generic, structured_expression)
{
  constexpr std::size_t n = 3;
  const auto S            = make_structured<Symmetric_Matrix<C>>(f_symmetric, n, n);
  const auto L            = make_structured<Lower_Triangular_Matrix<C>>(f_lower, n, n);

  Matrix<C> M(n, n);
  M = 1;
  M = 2 * S * transpose(L) + 3 * M;
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);

  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j)
    {
      C sum = 0;
      for (std::size_t k = 0; k < n; ++k) sum += f_symmetric(i, k) * f_lower(j, k);
      EXPECT_EQ(M(i, j), C(2) * sum + C(3)) << "(i, j) = (" << i << ", " << j << ")";
    }

  // A Tiny_* operand: Static implementation
  Tiny_Symmetric_Matrix<int, 2> tS;
  Tiny_Matrix<int, 2, 2> tM, tA;
  tS = 1;
  tA = 2;
  tM = 1;
  tM = tS * tA + tM;
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Static);
  for (std::size_t i = 0; i < 2; ++i)
    for (std::size_t j = 0; j < 2; ++j) EXPECT_EQ(tM(i, j), 5);
}

TEST(M_eq_aMM_bM_generic, full_all_ops)
{
  check_op1(_identity_);
  check_op1(_transpose_);
  check_op1(_conjugate_);
  check_op1(_transConj_);
}

// Through the expressions, M0 also in the right hand side
TEST(M_eq_aMM_bM_generic, conjugate_expression_and_alias)
{
  const auto A = make_matrix(3, 2, 1);
  const auto B = make_matrix(2, 3, -2);
  auto C0      = make_matrix(3, 3, 3);
  const auto M = C0;  // the initial value of C0

  C0 = 2 * conjugate(A) * B + 3 * C0;
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);

  for (std::size_t i = 0; i < 3; ++i)
    for (std::size_t j = 0; j < 3; ++j)
      EXPECT_EQ(C0(i, j),
                reference(2, Matrix_Unary_Op_Enum::Conjugate, A, Matrix_Unary_Op_Enum::Identity,
                          B, 3, M(i, j), i, j, 2))
          << "(i, j) = (" << i << ", " << j << ")";
}

// Symmetric M0 that is not a syrk case: conjugate(A) transConj(A)
// = conj(A) conj(A)^T is symmetric. Only the stored triangle is
// computed and compared.
TEST(M_eq_aMM_bM_generic, symmetric_destination)
{
  const auto A = make_matrix(3, 2, 1);

  Symmetric_Matrix<C> S(3, 3);
  S = C(1, 1);

  S = 2 * conjugate(A) * transConj(A) + 3 * S;
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);

  for (std::size_t j = 0; j < 3; ++j)
    for (std::size_t i = j; i < 3; ++i)  // Symmetric_Matrix stores the lower triangle
      EXPECT_EQ(S(i, j),
                reference(2, Matrix_Unary_Op_Enum::Conjugate, A, Matrix_Unary_Op_Enum::TransConj,
                          A, 3, C(1, 1), i, j, 2))
          << "(i, j) = (" << i << ", " << j << ")";
}

// Element type not supported by Blas
TEST(M_eq_aMM_bM_generic, int_elements)
{
  Matrix<int> A(2, 3), B(3, 2), M0(2, 2);
  fill_indexed([](const std::size_t i, const std::size_t j) { return int(i + 2 * j) - 1; }, A);
  fill_indexed([](const std::size_t i, const std::size_t j) { return int(3 * i) - int(j); }, B);
  M0 = 1;

  M0 = 2 * A * B - M0;
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);

  for (std::size_t i = 0; i < 2; ++i)
    for (std::size_t j = 0; j < 2; ++j)
    {
      int sum = 0;
      for (std::size_t k = 0; k < 3; ++k) sum += A(i, k) * B(k, j);
      EXPECT_EQ(M0(i, j), 2 * sum - 1) << "(i, j) = (" << i << ", " << j << ")";
    }
}
