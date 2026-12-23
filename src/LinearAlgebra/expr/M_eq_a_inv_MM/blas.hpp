// Blas implementation of the triangular solve with several right
// hand sides: trsm
//
#pragma once

#include "LinearAlgebra/blas/blas.hpp"

#if (HAS_BLAS)

#include "LinearAlgebra/expr/M_eq_a_inv_MM/generic.hpp"
#include "LinearAlgebra/expr/copy.hpp"
#include "LinearAlgebra/utils/perf_warning.hpp"

namespace LinearAlgebra
{
  namespace Detail
  {
    template <typename M0,
              Matrix_Unary_Op_Enum OP1,
              typename M1,
              Matrix_Unary_Op_Enum OP2,
              typename M2>
    concept Trsm_Applies =
        Triangular_Solve_Arguments<M0, M1> and Is_Full_Matrix_v<M2> and
        OP2 == Matrix_Unary_Op_Enum::Identity and
        requires(M0& c, const M1& a, const M2& b, Element_Type_t<M0> s) {
          Blas::trsm(CblasLeft, _matrix_unary_op_t_<OP1>{}, a, s, c);
          assign(c, b);
        };

    // In place in M0, after a copy of M2. Returns false if trsm does
    // not apply to these objects.
    template <Matrix_Unary_Op_Enum OP1, typename M0_IMPL, typename M1_IMPL, typename M2_IMPL>
    bool
    try_trsm(const CBLAS_SIDE side,
             Dense_Matrix_Crtp<M0_IMPL>& M0,
             const Element_Type_t<M0_IMPL>& alpha,
             const _matrix_unary_op_t_<OP1> op1,
             const Dense_Matrix_Crtp<M1_IMPL>& M1,
             const Dense_Matrix_Crtp<M2_IMPL>& M2)
    {
      const bool M0_is_M2 = same_mathematical_object_p(M0.impl(), M2.impl());

      if (not are_not_aliased_p(M0.impl(), M1.impl()) or
          not(M0_is_M2 or are_not_aliased_p(M0.impl(), M2.impl())))
      {
        LINEARALGEBRA_PERF_WARNING("trsm not used, the destination overlaps an operand");
        return false;
      }

      if (not M0_is_M2) assign(M0.impl(), M2.impl());

      Blas::trsm(side, op1, M1.impl(), alpha, M0.impl());

      return true;
    }
  }  // namespace Detail

  template <typename M0_IMPL,
            typename ALPHA_IMPL,
            Matrix_Unary_Op_Enum OP1,
            typename M1_IMPL,
            Matrix_Unary_Op_Enum OP2,
            typename M2_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Blas> selected,
         Dense_Matrix_Crtp<M0_IMPL>& M0,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _inverse_t_,
         const _matrix_unary_op_t_<OP1> op1,
         const Dense_Matrix_Crtp<M1_IMPL>& M1,
         const _matrix_unary_op_t_<OP2> op2,
         const Dense_Matrix_Crtp<M2_IMPL>& M2)
    requires(Detail::Trsm_Applies<M0_IMPL, OP1, M1_IMPL, OP2, M2_IMPL>)
  {
    if (not Detail::try_trsm(CblasLeft, M0, alpha.value(), op1, M1, M2))
    {
      Detail::generic_triangular_solve<true>(M0, alpha, op1, M1, op2, M2);
      DEBUG_SET_SELECTED(Expr_Selector_Enum::Generic);
      return;
    }

    DEBUG_SET_SELECTED(selected);
  }

  template <typename M0_IMPL,
            typename ALPHA_IMPL,
            Matrix_Unary_Op_Enum OP1,
            typename M1_IMPL,
            Matrix_Unary_Op_Enum OP2,
            typename M2_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Blas> selected,
         Dense_Matrix_Crtp<M0_IMPL>& M0,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _matrix_unary_op_t_<OP2> op2,
         const Dense_Matrix_Crtp<M2_IMPL>& M2,
         const _inverse_t_,
         const _matrix_unary_op_t_<OP1> op1,
         const Dense_Matrix_Crtp<M1_IMPL>& M1)
    requires(Detail::Trsm_Applies<M0_IMPL, OP1, M1_IMPL, OP2, M2_IMPL>)
  {
    if (not Detail::try_trsm(CblasRight, M0, alpha.value(), op1, M1, M2))
    {
      Detail::generic_triangular_solve<false>(M0, alpha, op1, M1, op2, M2);
      DEBUG_SET_SELECTED(Expr_Selector_Enum::Generic);
      return;
    }

    DEBUG_SET_SELECTED(selected);
  }
}  // namespace LinearAlgebra

#endif
