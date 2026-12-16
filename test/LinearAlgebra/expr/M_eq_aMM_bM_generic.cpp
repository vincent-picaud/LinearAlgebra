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
}  // namespace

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
