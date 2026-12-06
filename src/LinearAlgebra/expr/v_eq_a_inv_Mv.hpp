// [[file:v_eq_a_inv_Mv.org]]
#pragma once

#include "LinearAlgebra/dense/matrix_crtp_fwd.hpp"
#include "LinearAlgebra/dense/vector_crtp_fwd.hpp"
#include "LinearAlgebra/expr/expr.hpp"

#include "LinearAlgebra/expr/v_eq_a_inv_Mv/blas.hpp"

namespace LinearAlgebra
{
  // ////////////////////////////////////////////////////////////////
  // v_0 = \alpha \text{op}_1(M_1) v_1
  // ////////////////////////////////////////////////////////////////
  //
  // PRINT_EXPR(v0, alpha * inverse(op1(M1)) * v1);
  //

  // [BEGIN_assign]
  // \begin{equation*}
  // v_0 = \alpha \text{inv}(\text{op}_1(M_1)) v_1
  // \end{equation*}
  //
  template <typename V0_IMPL,
            typename ALPHA_IMPL,
            Matrix_Unary_Op_Enum OP1,
            typename M1_IMPL,
            typename V1_IMPL>
  void
  assign(Vector_Crtp<V0_IMPL>& v0,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _inverse_t_,
         const _matrix_unary_op_t_<OP1> op1,
         const Matrix_Crtp<M1_IMPL>& M1,
         const Vector_Crtp<V1_IMPL>& v1)
  // [END_assign]
  {
    assert(dimension_predicate(v0.impl()) ==
           matrix_op(op1, dimension_predicate(M1)) * dimension_predicate(v1));

    assign(Expr_Selector<>(),
           v0.impl(),
           _product_,
           _product_,
           alpha.impl(),
           _inverse_,
           op1,
           M1.impl(),
           v1.impl());
  }

  // Every other way of writing this expression (inverse(M1) * v1,
  // -transpose(inverse(M1)) * v1, ...) reaches the overload above through
  // its canonical form: see canonical_form.hpp.

}  // namespace LinearAlgebra
