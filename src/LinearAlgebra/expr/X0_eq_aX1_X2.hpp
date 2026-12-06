/** 
    Defines \f$ x_0 = \alpha x_1 + x_2 \f$ pattern

    @file
    @ingroup Group_Vector_Patterns 
    @ingroup Group_Matrix_Patterns

    Other ways of writing it (x_2 + alpha x_1, x_2 - alpha x_1,
    x_1 - x_2...) reach it through their canonical form: see
    canonical_form.hpp.
*/
#pragma once

#include "LinearAlgebra/expr/X0_eq_aX1_X2/matrix.hpp"
#include "LinearAlgebra/expr/X0_eq_aX1_X2/vector.hpp"

#include "LinearAlgebra/expr/expr.hpp"

namespace LinearAlgebra
{
  /** Master \f$ x_0 = \alpha x_1 + x_2 \f$
   */
  template <typename X0_IMPL, typename ALPHA_IMPL, typename X1_IMPL, typename X2_IMPL>
  void
  assign(VMT_Crtp<X0_IMPL>& X0,
         const _plus_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const VMT_Crtp<X1_IMPL>& X1,
         const VMT_Crtp<X2_IMPL>& X2)
  {
    // note: do not check X0 as there is still the opportunity to resize it
    assert(dimension_predicate(X1.impl()) == dimension_predicate(X2.impl()));

    assign(Expr_Selector<>(), X0.impl(), _plus_, _product_, alpha.impl(), X1.impl(), X2.impl());
  }

  /** Canonical form of \f$ x_0 = \alpha x_1 + x_2 \f$, that is
      \f$ x_0 = \alpha x_1 + 1 x_2 \f$ (see canonical_form.hpp)
   */
  template <typename X0_IMPL, typename ALPHA_IMPL, typename X1_IMPL, typename X2_IMPL>
  void
  assign(VMT_Crtp<X0_IMPL>& X0,
         const _plus_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const VMT_Crtp<X1_IMPL>& X1,
         const _product_t_,
         const Unit_Scalar&,
         const VMT_Crtp<X2_IMPL>& X2)
  {
    assign(X0.impl(), _plus_, _product_, alpha.impl(), X1.impl(), X2.impl());
  }

}  // namespace LinearAlgebra
