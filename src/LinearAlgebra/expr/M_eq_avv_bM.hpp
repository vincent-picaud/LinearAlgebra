// Rank one update
//
// \begin{equation*}
// M_0=\alpha v_1 \text{op}(v_2) + \beta M_3  \text{ or }  M_0=\alpha v_1 \text{op}(v_2)
// \end{equation*}
//
// op: transpose or transConj. v1 and v2 can be parts of M0 (rows,
// columns).
//
#pragma once

#include "LinearAlgebra/dense/matrix_crtp_fwd.hpp"
#include "LinearAlgebra/dense/vector_crtp_fwd.hpp"
#include "LinearAlgebra/expr/expr.hpp"

#include "LinearAlgebra/expr/M_eq_avv_bM/blas.hpp"
#include "LinearAlgebra/expr/M_eq_avv_bM/generic.hpp"

namespace LinearAlgebra
{
  template <typename M0_IMPL,
            typename ALPHA_IMPL,
            typename V1_IMPL,
            Matrix_Unary_Op_Enum OP,
            typename V2_IMPL,
            typename BETA_IMPL,
            typename M3_IMPL>
  void
  assign(Matrix_Crtp<M0_IMPL>& M0,
         const _plus_t_,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const Vector_Crtp<V1_IMPL>& v1,
         const _matrix_unary_op_t_<OP> op,
         const Vector_Crtp<V2_IMPL>& v2,
         const _product_t_,
         const Scalar_Crtp<BETA_IMPL>& beta,
         const Matrix_Crtp<M3_IMPL>& M3)
    requires(does_it_transpose_matrix_dimension(_matrix_unary_op_t_<OP>{}))
  {
    assert(M0.impl().I_size() == v1.impl().size() and M0.impl().J_size() == v2.impl().size());
    assert(dimension_predicate(M0.impl()) == dimension_predicate(M3.impl()));

    assign(Expr_Selector<>(),
           M0.impl(),
           _plus_,
           _product_,
           _product_,
           alpha.impl(),
           v1.impl(),
           op,
           v2.impl(),
           _product_,
           beta.impl(),
           M3.impl());
  }

  template <typename M0_IMPL,
            typename ALPHA_IMPL,
            typename V1_IMPL,
            Matrix_Unary_Op_Enum OP,
            typename V2_IMPL>
  void
  assign(Matrix_Crtp<M0_IMPL>& M0,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const Vector_Crtp<V1_IMPL>& v1,
         const _matrix_unary_op_t_<OP> op,
         const Vector_Crtp<V2_IMPL>& v2)
    requires(does_it_transpose_matrix_dimension(_matrix_unary_op_t_<OP>{}))
  {
    assert(M0.impl().I_size() == v1.impl().size() and M0.impl().J_size() == v2.impl().size());

    assign(Expr_Selector<>(),
           M0.impl(),
           _product_,
           _product_,
           alpha.impl(),
           v1.impl(),
           op,
           v2.impl());
  }
}  // namespace LinearAlgebra
