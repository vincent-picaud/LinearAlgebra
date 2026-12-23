// Blas implementation of the rank one update: ger, geru, gerc
//
#pragma once

#include "LinearAlgebra/blas/blas.hpp"

#if (HAS_BLAS)

#include "LinearAlgebra/expr/M_eq_avv_bM/generic.hpp"
#include "LinearAlgebra/expr/X_eq_aX.hpp"
#include "LinearAlgebra/expr/copy.hpp"

#include <type_traits>

namespace LinearAlgebra
{
  namespace Detail
  {
    template <typename M0, typename V1, Matrix_Unary_Op_Enum OP, typename V2>
    concept Ger_Applies =
        requires(M0& a, const V1& x, const V2& y, Element_Type_t<M0> s) {
          Blas::ger(s, x, _matrix_unary_op_t_<OP>{}, y, a);
        };
  }  // namespace Detail

  // M0 = beta M3, then ger. A coefficient 1 known at compile time is a
  // plain copy: scalars are not simplified at run time.
  template <typename M0_IMPL,
            typename ALPHA_IMPL,
            typename V1_IMPL,
            Matrix_Unary_Op_Enum OP,
            typename V2_IMPL,
            typename BETA_IMPL,
            typename M3_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Blas> selected,
         Dense_Matrix_Crtp<M0_IMPL>& M0,
         const _plus_t_,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const Dense_Vector_Crtp<V1_IMPL>& v1,
         const _matrix_unary_op_t_<OP> op,
         const Dense_Vector_Crtp<V2_IMPL>& v2,
         const _product_t_,
         const Scalar_Crtp<BETA_IMPL>& beta,
         const Dense_Matrix_Crtp<M3_IMPL>& M3)
    requires(Detail::Ger_Applies<M0_IMPL, V1_IMPL, OP, V2_IMPL> and Is_Full_Matrix_v<M3_IMPL>)
  {
    // the vectors first: M0 is then modified
    auto update = [&](const auto& x, const auto& y)
    {
      if constexpr (std::is_same_v<BETA_IMPL, Unit_Scalar>)
      {
        if (not same_mathematical_object_p(M0.impl(), M3.impl())) assign(M0.impl(), M3.impl());
      }
      else
      {
        assign(M0.impl(), _product_, beta.impl(), M3.impl());
      }

      Blas::ger(alpha.value(), x, op, y, M0.impl());
    };

    Detail::with_vector_apart(
        M0,
        v1,
        [&](const auto& x)
        { Detail::with_vector_apart(M0, v2, [&](const auto& y) { update(x, y); }); });

    DEBUG_SET_SELECTED(selected);
  }


  // M0 = 0, then ger: M0 is not read
  template <typename M0_IMPL,
            typename ALPHA_IMPL,
            typename V1_IMPL,
            Matrix_Unary_Op_Enum OP,
            typename V2_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Blas> selected,
         Dense_Matrix_Crtp<M0_IMPL>& M0,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const Dense_Vector_Crtp<V1_IMPL>& v1,
         const _matrix_unary_op_t_<OP> op,
         const Dense_Vector_Crtp<V2_IMPL>& v2)
    requires(Detail::Ger_Applies<M0_IMPL, V1_IMPL, OP, V2_IMPL>)
  {
    // the vectors first: M0 is then modified
    auto update = [&](const auto& x, const auto& y)
    {
      M0.impl() = Element_Type_t<M0_IMPL>(0);

      Blas::ger(alpha.value(), x, op, y, M0.impl());
    };

    Detail::with_vector_apart(
        M0,
        v1,
        [&](const auto& x)
        { Detail::with_vector_apart(M0, v2, [&](const auto& y) { update(x, y); }); });

    DEBUG_SET_SELECTED(selected);
  }
}  // namespace LinearAlgebra

#endif
