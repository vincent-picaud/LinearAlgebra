#pragma once

#include "LinearAlgebra/blas/blas.hpp"

#if (HAS_BLAS)

#include "LinearAlgebra/expr/M_eq_aMM_bM/generic.hpp"
#include "LinearAlgebra/expr/copy.hpp"

#include "LinearAlgebra/blas/subroutines_dense.hpp"
#include "LinearAlgebra/utils/always.hpp"
#include "LinearAlgebra/utils/perf_warning.hpp"
#include "LinearAlgebra/utils/same_mathematical_object_p.hpp"
#include "LinearAlgebra/utils/sfinae_vmt_helpers.hpp"

namespace LinearAlgebra
{
  // Compute:
  // \begin{equation*}
  // M_0 = \alpha M_1\text{transpose}(M_2) + \beta M_3
  // \end{equation*}
  // where:
  // - $M_1, M_2$ : dense matrices
  // - $M_0, M_3$ : dense symmetric matrices
  //
  // M1 and M2 must be the same object: the Generic implementation is
  // used otherwise.
  //
  template <typename ALPHA_IMPL,
            typename BETA_IMPL,
            typename MATRIX0_IMPL,
            typename MATRIX1_IMPL,
            typename MATRIX2_IMPL,
            typename MATRIX3_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Blas>& selected,
         Dense_Matrix_Crtp<MATRIX0_IMPL>& matrix0,
         const _plus_t_,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _identity_t_ op1,
         const Dense_Matrix_Crtp<MATRIX1_IMPL>& matrix1,
         const _transpose_t_ op2,
         const Dense_Matrix_Crtp<MATRIX2_IMPL>& matrix2,
         const _product_t_,
         const Scalar_Crtp<BETA_IMPL>& beta,
         const Dense_Matrix_Crtp<MATRIX3_IMPL>& matrix3)
    requires(
        Is_Symmetric_Matrix_v<MATRIX0_IMPL> and Is_Symmetric_Matrix_v<MATRIX3_IMPL> and
        Is_Full_Matrix_v<MATRIX1_IMPL> and Is_Full_Matrix_v<MATRIX2_IMPL> and
        requires { assign(matrix0, matrix3); } and
        requires { Blas::syrk_AAt(alpha.value(), matrix1, beta.value(), matrix0); })

  {
    if (not same_mathematical_object_p(matrix1.impl(), matrix2.impl()))
    {
      LINEARALGEBRA_PERF_WARNING("syrk not used, M1 and M2 are different objects");

      assign(Expr_Selector<Expr_Selector_Enum::Generic>{},
             matrix0.impl(),
             _plus_,
             _product_,
             _product_,
             alpha.impl(),
             op1,
             matrix1.impl(),
             op2,
             matrix2.impl(),
             _product_,
             beta.impl(),
             matrix3.impl());
      return;
    }

    if (not same_mathematical_object_p(matrix0.impl(), matrix3.impl()))
    {
      assign(matrix0, matrix3);
    }

    assert(are_not_aliased_p(matrix0.impl(), matrix1.impl()));

    Blas::syrk_AAt(alpha.value(), matrix1, beta.value(), matrix0);

    DEBUG_SET_SELECTED(selected);
  }

  // Compute:
  // \begin{equation*}
  // M_0 = \alpha \text{transpose}(M_1)M_2 + \beta M_3
  // \end{equation*}
  // where:
  // - $M_1, M_2$ : dense matrices
  // - $M_0, M_3$ : dense symmetric matrices
  //
  // M1 and M2 must be the same object: the Generic implementation is
  // used otherwise.
  //
  template <typename ALPHA_IMPL,
            typename BETA_IMPL,
            typename MATRIX0_IMPL,
            typename MATRIX1_IMPL,
            typename MATRIX2_IMPL,
            typename MATRIX3_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Blas>& selected,
         Dense_Matrix_Crtp<MATRIX0_IMPL>& matrix0,
         const _plus_t_,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _transpose_t_ op1,
         const Dense_Matrix_Crtp<MATRIX1_IMPL>& matrix1,
         const _identity_t_ op2,
         const Dense_Matrix_Crtp<MATRIX2_IMPL>& matrix2,
         const _product_t_,
         const Scalar_Crtp<BETA_IMPL>& beta,
         const Dense_Matrix_Crtp<MATRIX3_IMPL>& matrix3)
    requires(
        Is_Symmetric_Matrix_v<MATRIX0_IMPL> and Is_Symmetric_Matrix_v<MATRIX3_IMPL> and
        Is_Full_Matrix_v<MATRIX1_IMPL> and Is_Full_Matrix_v<MATRIX2_IMPL> and
        requires { assign(matrix0, matrix3); } and
        requires { Blas::syrk_AtA(alpha.value(), matrix1, beta.value(), matrix0); })

  {
    if (not same_mathematical_object_p(matrix1.impl(), matrix2.impl()))
    {
      LINEARALGEBRA_PERF_WARNING("syrk not used, M1 and M2 are different objects");

      assign(Expr_Selector<Expr_Selector_Enum::Generic>{},
             matrix0.impl(),
             _plus_,
             _product_,
             _product_,
             alpha.impl(),
             op1,
             matrix1.impl(),
             op2,
             matrix2.impl(),
             _product_,
             beta.impl(),
             matrix3.impl());
      return;
    }

    if (not same_mathematical_object_p(matrix0.impl(), matrix3.impl()))
    {
      assign(matrix0, matrix3);
    }

    assert(are_not_aliased_p(matrix0.impl(), matrix1.impl()));

    Blas::syrk_AtA(alpha.value(), matrix1, beta.value(), matrix0);

    DEBUG_SET_SELECTED(selected);
  }

  // Compute:
  // \begin{equation*}
  //   M_0 = \alpha \text{op}_1(M_1) \text{op}_2(M_2) + \beta M_3
  // \end{equation*}
  // where:
  // - $M_0, M_1, M_2, M_3$ : dense matrices
  //
  template <Matrix_Unary_Op_Enum OP1_ENUM,
            Matrix_Unary_Op_Enum OP2_ENUM,
            typename ALPHA_IMPL,
            typename BETA_IMPL,
            typename MATRIX0_IMPL,
            typename MATRIX1_IMPL,
            typename MATRIX2_IMPL,
            typename MATRIX3_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Blas>& selected,
         Dense_Matrix_Crtp<MATRIX0_IMPL>& matrix0,
         const _plus_t_,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _matrix_unary_op_t_<OP1_ENUM> op1,
         const Dense_Matrix_Crtp<MATRIX1_IMPL>& matrix1,
         const _matrix_unary_op_t_<OP2_ENUM> op2,
         const Dense_Matrix_Crtp<MATRIX2_IMPL>& matrix2,
         const _product_t_,
         const Scalar_Crtp<BETA_IMPL>& beta,
         const Dense_Matrix_Crtp<MATRIX3_IMPL>& matrix3)
    requires(
        Is_Full_Matrix_v<MATRIX0_IMPL> and Is_Full_Matrix_v<MATRIX3_IMPL> and
        Is_Full_Matrix_v<MATRIX1_IMPL> and Is_Full_Matrix_v<MATRIX2_IMPL> and
        requires { assign(matrix0, matrix3); } and
        requires { Blas::gemm(alpha.value(), op1, matrix1, op2, matrix2, beta.value(), matrix0); })

  {
    if (not same_mathematical_object_p(matrix0.impl(), matrix3.impl()))
    {
      assign(matrix0, matrix3);
    }

    assert(are_not_aliased_p(matrix0.impl(), matrix1.impl()) and
           are_not_aliased_p(matrix0.impl(), matrix2.impl()));

    Blas::gemm(alpha.value(), op1, matrix1, op2, matrix2, beta.value(), matrix0);

    DEBUG_SET_SELECTED(selected);
  }

  // Compute:
  // \begin{equation*}
  //   M_0 = \alpha S M_2 + \beta M_3  \text{ (left), or }  M_0 = \alpha M_1 S + \beta M_3  \text{ (right)}
  // \end{equation*}
  // where:
  // - $S$ : symmetric or hermitian matrix, with an op that does not
  //   change it
  // - $M_0, M_3$ and the other factor, without op: dense matrices
  //
  namespace Detail
  {
    // true for a scalar without imaginary part, false for an unknown
    // scalar type
    template <typename T>
    bool
    has_real_value(const T& x)
    {
      if constexpr (std::is_arithmetic_v<T>)
        return true;
      else if constexpr (requires { x.imag(); })
        return x.imag() == 0;
      else
        return false;
    }

    // op(S) = S
    template <typename S_IMPL, Matrix_Unary_Op_Enum OP>
    concept Op_Keeps_Matrix =
        OP == Matrix_Unary_Op_Enum::Identity or
        (Is_Symmetric_Matrix_v<S_IMPL> and OP == Matrix_Unary_Op_Enum::Transpose) or
        (Is_Hermitian_Matrix_v<S_IMPL> and OP == Matrix_Unary_Op_Enum::TransConj);
  }  // namespace Detail

  // S = M1
  template <Matrix_Unary_Op_Enum OP1_ENUM,
            Matrix_Unary_Op_Enum OP2_ENUM,
            typename ALPHA_IMPL,
            typename BETA_IMPL,
            typename MATRIX0_IMPL,
            typename MATRIX1_IMPL,
            typename MATRIX2_IMPL,
            typename MATRIX3_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Blas>& selected,
         Dense_Matrix_Crtp<MATRIX0_IMPL>& matrix0,
         const _plus_t_,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _matrix_unary_op_t_<OP1_ENUM>,
         const Dense_Matrix_Crtp<MATRIX1_IMPL>& matrix1,
         const _matrix_unary_op_t_<OP2_ENUM>,
         const Dense_Matrix_Crtp<MATRIX2_IMPL>& matrix2,
         const _product_t_,
         const Scalar_Crtp<BETA_IMPL>& beta,
         const Dense_Matrix_Crtp<MATRIX3_IMPL>& matrix3)
    requires(
        Detail::Op_Keeps_Matrix<MATRIX1_IMPL, OP1_ENUM> and
        OP2_ENUM == Matrix_Unary_Op_Enum::Identity and Is_Full_Matrix_v<MATRIX0_IMPL> and
        Is_Full_Matrix_v<MATRIX3_IMPL> and requires { assign(matrix0, matrix3); } and
        requires {
          Blas::symm_hemm(CblasLeft, alpha.value(), matrix1, matrix2, beta.value(), matrix0);
        })
  {
    if (not same_mathematical_object_p(matrix0.impl(), matrix3.impl()))
    {
      assign(matrix0, matrix3);
    }

    assert(are_not_aliased_p(matrix0.impl(), matrix1.impl()) and
           are_not_aliased_p(matrix0.impl(), matrix2.impl()));

    Blas::symm_hemm(CblasLeft, alpha.value(), matrix1, matrix2, beta.value(), matrix0);

    DEBUG_SET_SELECTED(selected);
  }

  // S = M2
  template <Matrix_Unary_Op_Enum OP1_ENUM,
            Matrix_Unary_Op_Enum OP2_ENUM,
            typename ALPHA_IMPL,
            typename BETA_IMPL,
            typename MATRIX0_IMPL,
            typename MATRIX1_IMPL,
            typename MATRIX2_IMPL,
            typename MATRIX3_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Blas>& selected,
         Dense_Matrix_Crtp<MATRIX0_IMPL>& matrix0,
         const _plus_t_,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _matrix_unary_op_t_<OP1_ENUM>,
         const Dense_Matrix_Crtp<MATRIX1_IMPL>& matrix1,
         const _matrix_unary_op_t_<OP2_ENUM>,
         const Dense_Matrix_Crtp<MATRIX2_IMPL>& matrix2,
         const _product_t_,
         const Scalar_Crtp<BETA_IMPL>& beta,
         const Dense_Matrix_Crtp<MATRIX3_IMPL>& matrix3)
    requires(
        Detail::Op_Keeps_Matrix<MATRIX2_IMPL, OP2_ENUM> and
        OP1_ENUM == Matrix_Unary_Op_Enum::Identity and Is_Full_Matrix_v<MATRIX0_IMPL> and
        Is_Full_Matrix_v<MATRIX3_IMPL> and requires { assign(matrix0, matrix3); } and
        requires {
          Blas::symm_hemm(CblasRight, alpha.value(), matrix2, matrix1, beta.value(), matrix0);
        })
  {
    if (not same_mathematical_object_p(matrix0.impl(), matrix3.impl()))
    {
      assign(matrix0, matrix3);
    }

    assert(are_not_aliased_p(matrix0.impl(), matrix1.impl()) and
           are_not_aliased_p(matrix0.impl(), matrix2.impl()));

    Blas::symm_hemm(CblasRight, alpha.value(), matrix2, matrix1, beta.value(), matrix0);

    DEBUG_SET_SELECTED(selected);
  }

  // Compute:
  // \begin{equation*}
  //   M_0 = \alpha A A^h + \beta M_3  \text{ or }  M_0 = \alpha A^h A + \beta M_3
  // \end{equation*}
  // where:
  // - $A$ : dense matrix
  // - $M_0, M_3$ : dense hermitian matrices
  // - $\alpha, \beta$ : real *type* scalars (herk has no complex ones)
  //
  // M1 and M2 must be the same object A. The Generic implementation is
  // used otherwise, and for complex type scalars.
  //
  template <typename ALPHA_IMPL,
            typename BETA_IMPL,
            typename MATRIX0_IMPL,
            typename MATRIX1_IMPL,
            typename MATRIX2_IMPL,
            typename MATRIX3_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Blas>& selected,
         Dense_Matrix_Crtp<MATRIX0_IMPL>& matrix0,
         const _plus_t_,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _identity_t_ op1,
         const Dense_Matrix_Crtp<MATRIX1_IMPL>& matrix1,
         const _transConj_t_ op2,
         const Dense_Matrix_Crtp<MATRIX2_IMPL>& matrix2,
         const _product_t_,
         const Scalar_Crtp<BETA_IMPL>& beta,
         const Dense_Matrix_Crtp<MATRIX3_IMPL>& matrix3)
    requires(
        Is_Hermitian_Matrix_v<MATRIX3_IMPL> and Is_Full_Matrix_v<MATRIX2_IMPL> and
        requires { assign(matrix0, matrix3); } and
        requires { Blas::herk(CblasNoTrans, 1, matrix1, 1, matrix0); })
  {
    constexpr bool real_types = std::is_arithmetic_v<Element_Type_t<ALPHA_IMPL>> and
                                std::is_arithmetic_v<Element_Type_t<BETA_IMPL>>;
    const bool same_A = same_mathematical_object_p(matrix1.impl(), matrix2.impl());

    if constexpr (real_types)
    {
      if (same_A)
      {
        if (not same_mathematical_object_p(matrix0.impl(), matrix3.impl()))
        {
          assign(matrix0, matrix3);
        }

        assert(are_not_aliased_p(matrix0.impl(), matrix1.impl()));

        Blas::herk(CblasNoTrans, alpha.value(), matrix1, beta.value(), matrix0);

        DEBUG_SET_SELECTED(selected);
        return;
      }
    }

    if (Detail::has_real_value(alpha.value()) and Detail::has_real_value(beta.value()))
    {
      if (not same_A)
        LINEARALGEBRA_PERF_WARNING("herk not used, M1 and M2 are different objects");
      else
        LINEARALGEBRA_PERF_WARNING(
            "herk not used, alpha or beta has a complex type: use real type scalars");
    }

    assign(Expr_Selector<Expr_Selector_Enum::Generic>{},
           matrix0.impl(),
           _plus_,
           _product_,
           _product_,
           alpha.impl(),
           op1,
           matrix1.impl(),
           op2,
           matrix2.impl(),
           _product_,
           beta.impl(),
           matrix3.impl());
  }

  template <typename ALPHA_IMPL,
            typename BETA_IMPL,
            typename MATRIX0_IMPL,
            typename MATRIX1_IMPL,
            typename MATRIX2_IMPL,
            typename MATRIX3_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Blas>& selected,
         Dense_Matrix_Crtp<MATRIX0_IMPL>& matrix0,
         const _plus_t_,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _transConj_t_ op1,
         const Dense_Matrix_Crtp<MATRIX1_IMPL>& matrix1,
         const _identity_t_ op2,
         const Dense_Matrix_Crtp<MATRIX2_IMPL>& matrix2,
         const _product_t_,
         const Scalar_Crtp<BETA_IMPL>& beta,
         const Dense_Matrix_Crtp<MATRIX3_IMPL>& matrix3)
    requires(
        Is_Hermitian_Matrix_v<MATRIX3_IMPL> and Is_Full_Matrix_v<MATRIX2_IMPL> and
        requires { assign(matrix0, matrix3); } and
        requires { Blas::herk(CblasConjTrans, 1, matrix1, 1, matrix0); })
  {
    constexpr bool real_types = std::is_arithmetic_v<Element_Type_t<ALPHA_IMPL>> and
                                std::is_arithmetic_v<Element_Type_t<BETA_IMPL>>;
    const bool same_A = same_mathematical_object_p(matrix1.impl(), matrix2.impl());

    if constexpr (real_types)
    {
      if (same_A)
      {
        if (not same_mathematical_object_p(matrix0.impl(), matrix3.impl()))
        {
          assign(matrix0, matrix3);
        }

        assert(are_not_aliased_p(matrix0.impl(), matrix1.impl()));

        Blas::herk(CblasConjTrans, alpha.value(), matrix1, beta.value(), matrix0);

        DEBUG_SET_SELECTED(selected);
        return;
      }
    }

    if (Detail::has_real_value(alpha.value()) and Detail::has_real_value(beta.value()))
    {
      if (not same_A)
        LINEARALGEBRA_PERF_WARNING("herk not used, M1 and M2 are different objects");
      else
        LINEARALGEBRA_PERF_WARNING(
            "herk not used, alpha or beta has a complex type: use real type scalars");
    }

    assign(Expr_Selector<Expr_Selector_Enum::Generic>{},
           matrix0.impl(),
           _plus_,
           _product_,
           _product_,
           alpha.impl(),
           op1,
           matrix1.impl(),
           op2,
           matrix2.impl(),
           _product_,
           beta.impl(),
           matrix3.impl());
  }

}  // namespace LinearAlgebra

#endif
