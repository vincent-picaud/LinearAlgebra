// Triangular solve with several right hand sides
//
// \begin{equation*}
// M_0=\alpha \text{op}_1(M_1)^{-1} \text{op}_2(M_2) \text{  or  }
// M_0=\alpha \text{op}_2(M_2) \text{op}_1(M_1)^{-1}
// \end{equation*}
//
// M1: square triangular or unit triangular, M0: full. M0 can be M2.
//
#pragma once

#include "LinearAlgebra/dense/matrix_crtp_fwd.hpp"
#include "LinearAlgebra/expr/expr.hpp"

#include "LinearAlgebra/expr/M_eq_a_inv_MM/blas.hpp"
#include "LinearAlgebra/expr/M_eq_a_inv_MM/generic.hpp"

namespace LinearAlgebra
{
  // left: M1 is on the left of M2
  //
  template <typename M0_IMPL,
            typename ALPHA_IMPL,
            Matrix_Unary_Op_Enum OP1,
            typename M1_IMPL,
            Matrix_Unary_Op_Enum OP2,
            typename M2_IMPL>
  void
  assign(Matrix_Crtp<M0_IMPL>& M0,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _inverse_t_,
         const _matrix_unary_op_t_<OP1> op1,
         const Matrix_Crtp<M1_IMPL>& M1,
         const _matrix_unary_op_t_<OP2> op2,
         const Matrix_Crtp<M2_IMPL>& M2)
  {
    // M1 is square: its inverse has the same dimensions
    assert(dimension_predicate(M0.impl()) ==
           matrix_op(op1, dimension_predicate(M1.impl())) * matrix_op(op2, dimension_predicate(M2.impl())));

    assign(Expr_Selector<>(),
           M0.impl(),
           _product_,
           _product_,
           alpha,
           _inverse_, op1, M1.impl(), op2, M2.impl());
  }

  // right: M1 is on the right of M2
  //
  template <typename M0_IMPL,
            typename ALPHA_IMPL,
            Matrix_Unary_Op_Enum OP1,
            typename M1_IMPL,
            Matrix_Unary_Op_Enum OP2,
            typename M2_IMPL>
  void
  assign(Matrix_Crtp<M0_IMPL>& M0,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _matrix_unary_op_t_<OP2> op2,
         const Matrix_Crtp<M2_IMPL>& M2,
         const _inverse_t_,
         const _matrix_unary_op_t_<OP1> op1,
         const Matrix_Crtp<M1_IMPL>& M1)
  {
    // M1 is square: its inverse has the same dimensions
    assert(dimension_predicate(M0.impl()) ==
           matrix_op(op2, dimension_predicate(M2.impl())) * matrix_op(op1, dimension_predicate(M1.impl())));

    assign(Expr_Selector<>(),
           M0.impl(),
           _product_,
           _product_,
           alpha,
           op2, M2.impl(), _inverse_, op1, M1.impl());
  }
}  // namespace LinearAlgebra
