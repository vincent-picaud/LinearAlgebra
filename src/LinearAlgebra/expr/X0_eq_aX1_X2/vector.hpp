#pragma once

#include "LinearAlgebra/blas/blas.hpp"
#include "LinearAlgebra/dense/vector_fwd.hpp"
#include "LinearAlgebra/expr/X0_eq_aX1_X2/generic.hpp"
#include "LinearAlgebra/expr/copy.hpp"
#include "LinearAlgebra/expr/expr.hpp"
#include "LinearAlgebra/utils/always.hpp"
#include "LinearAlgebra/utils/has_static_dimension.hpp"
#include "LinearAlgebra/utils/perf_warning.hpp"
#include "LinearAlgebra/utils/same_mathematical_object_p.hpp"
#include "LinearAlgebra/dense/memory_chunk_aliasing_p.hpp"

namespace LinearAlgebra
{
  //////////////////////////////////////////////////////////////////
  // Generic
  //////////////////////////////////////////////////////////////////
  //
  template <typename V0_IMPL, typename ALPHA_IMPL, typename V1_IMPL, typename V2_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Generic> selected,
         Vector_Crtp<V0_IMPL>& v0,
         const _plus_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const Vector_Crtp<V1_IMPL>& v1,
         const Vector_Crtp<V2_IMPL>& v2)
    requires(requires {
      Detail::generic_X0_eq_aX1_X2(v0.impl(), alpha.impl(), v1.impl(), v2.impl());
    })
  {
    Detail::generic_X0_eq_aX1_X2(v0.impl(), alpha.impl(), v1.impl(), v2.impl());

    DEBUG_SET_SELECTED(selected);
  }

//////////////////////////////////////////////////////////////////
// Blas
//////////////////////////////////////////////////////////////////
//
// v0 can be v1 or v2. If v0 only partially overlaps one of them, the
// Generic implementation is used.
//
#if (HAS_BLAS)
  template <typename V0_IMPL, typename ALPHA_IMPL, typename V1_IMPL, typename V2_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Blas> selected,
         Vector_Crtp<V0_IMPL>& v0,
         const _plus_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const Vector_Crtp<V1_IMPL>& v1,
         const Vector_Crtp<V2_IMPL>& v2)
    requires(
        requires { Blas::copy(v2.impl(), v0.impl()); } and
        requires { Blas::scal(alpha.value(), v0.impl()); } and
        requires { Blas::axpy(alpha.value(), v1.impl(), v0.impl()); })
  {
    assert(v0.impl().size() == v1.impl().size() and v0.impl().size() == v2.impl().size());

    const bool v0_is_v1 = same_mathematical_object_p(v0.impl(), v1.impl());
    const bool v0_is_v2 = same_mathematical_object_p(v0.impl(), v2.impl());

    if ((v0_is_v1 and v0_is_v2) or
        not(v0_is_v1 or are_not_aliased_p(v0.impl(), v1.impl())) or
        not(v0_is_v2 or are_not_aliased_p(v0.impl(), v2.impl())))
    {
      LINEARALGEBRA_PERF_WARNING(
          "axpy not used, the destination overlaps an operand (or is both of them)");

      assign(Expr_Selector<Expr_Selector_Enum::Generic>{},
             v0.impl(),
             _plus_,
             _product_,
             alpha.impl(),
             v1.impl(),
             v2.impl());
      return;
    }

    if (v0_is_v1)
    {
      Blas::scal(alpha.value(), v0.impl());
      Blas::axpy(1, v2.impl(), v0.impl());
    }
    else
    {
      if (not v0_is_v2) Blas::copy(v2.impl(), v0.impl());

      Blas::axpy(alpha.value(), v1.impl(), v0.impl());
    }

    DEBUG_SET_SELECTED(selected);
  }
#endif

  //////////////////////////////////////////////////////////////////
  // Static
  //////////////////////////////////////////////////////////////////
  //
  template <typename V0_IMPL, typename ALPHA_IMPL, typename V1_IMPL, typename V2_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Static> selected,
         Vector_Crtp<V0_IMPL>& v0,
         const _plus_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const Vector_Crtp<V1_IMPL>& v1,
         const Vector_Crtp<V2_IMPL>& v2)
    requires(Any_Has_Static_Dimension_v<V0_IMPL, V1_IMPL, V2_IMPL>)
  {
    assign(Expr_Selector<Expr_Selector_Enum::Generic>{},
           v0.impl(),
           _plus_,
           _product_,
           alpha.impl(),
           v1.impl(),
           v2.impl());

    DEBUG_SET_SELECTED(selected);
  }

}  // namespace LinearAlgebra
