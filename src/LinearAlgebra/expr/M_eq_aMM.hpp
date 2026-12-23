// Matrix product without beta M3 term
//
// \begin{equation*}
// M_0=\alpha \text{op}_1(M_1) \text{op}_2(M_2)
// \end{equation*}
//
// M0 is not read. It can be M1 or M2 (M0 = L * M0).
//
#pragma once

#include "LinearAlgebra/dense/matrix_crtp_fwd.hpp"
#include "LinearAlgebra/expr/expr.hpp"

#include "LinearAlgebra/expr/M_eq_aMM/blas.hpp"
#include "LinearAlgebra/expr/M_eq_aMM/generic.hpp"

namespace LinearAlgebra
{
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
         const _matrix_unary_op_t_<OP1> op1,
         const Matrix_Crtp<M1_IMPL>& M1,
         const _matrix_unary_op_t_<OP2> op2,
         const Matrix_Crtp<M2_IMPL>& M2)
  {
    assert(dimension_predicate(M0.impl()) == matrix_op(op1, dimension_predicate(M1.impl())) *
                                                 matrix_op(op2, dimension_predicate(M2.impl())));

    assign(Expr_Selector<>(),
           M0.impl(),
           _product_,
           _product_,
           alpha,
           op1,
           M1.impl(),
           op2,
           M2.impl());
  }
}  // namespace LinearAlgebra
