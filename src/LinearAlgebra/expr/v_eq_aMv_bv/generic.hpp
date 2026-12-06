// Generic implementation of v0 = alpha op(M1) v1 + beta v2
//
// Used when Blas does not apply: op1 = _conjugate_ (not in the
// standard CBLAS), element types not supported by Blas (int...), or
// no Blas at all.
//
#pragma once

#include "LinearAlgebra/expr/v_eq_aMv/generic.hpp"

namespace LinearAlgebra
{
  //================================================================
  //  Implementation: Generic
  //================================================================
  //
  // v0 = alpha op(M1) v1 + beta v2
  //
  // The result is computed in a temporary vector: v0 can be v1 or v2.
  //
  template <typename V0_IMPL,
            typename ALPHA_IMPL,
            Matrix_Unary_Op_Enum OP1,
            typename M1_IMPL,
            typename V1_IMPL,
            typename BETA_IMPL,
            typename V2_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Generic> selected,
         Dense_Vector_Crtp<V0_IMPL>& v0,
         const _plus_t_,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _matrix_unary_op_t_<OP1> op1,
         const Dense_Matrix_Crtp<M1_IMPL>& M1,
         const Dense_Vector_Crtp<V1_IMPL>& v1,
         const _product_t_,
         const Scalar_Crtp<BETA_IMPL>& beta,
         const Dense_Vector_Crtp<V2_IMPL>& v2)
  {
    using T = Element_Type_t<V0_IMPL>;

    auto w    = similar(v0.impl());
    const T b = beta.value();
    for (std::size_t i = 0; i < w.size(); ++i) w[i] = b * v2[i];

    Detail::generic_add_aMv(w, alpha, op1, M1, v1);

    assign(v0.impl(), w);

    DEBUG_SET_SELECTED(selected);
  }
}  // namespace LinearAlgebra
