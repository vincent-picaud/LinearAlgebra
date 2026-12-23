// Blas implementation of the rank one update: ger, geru, gerc, syr,
// her
//
#pragma once

#include "LinearAlgebra/blas/blas.hpp"

#if (HAS_BLAS)

#include "LinearAlgebra/expr/M_eq_aMM_bM/blas.hpp"
#include "LinearAlgebra/expr/M_eq_avv_bM/generic.hpp"
#include "LinearAlgebra/expr/X_eq_aX.hpp"
#include "LinearAlgebra/expr/copy.hpp"
#include "LinearAlgebra/utils/perf_warning.hpp"
#include "LinearAlgebra/utils/same_mathematical_object_p.hpp"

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

    // syr: symmetric M0, real elements (transConj is then transpose)
    template <typename M0, typename V1, typename V2>
    concept Syr_Applies = std::is_same_v<V1, V2> and requires(M0& a,
                                                              const V1& x,
                                                              Element_Type_t<M0> s) {
      Blas::syr(s, x, a);
    };

    // her: hermitian M0, complex elements
    template <typename M0, typename V1, Matrix_Unary_Op_Enum OP, typename V2>
    concept Her_Applies =
        OP == Matrix_Unary_Op_Enum::TransConj and std::is_same_v<V1, V2> and
        requires(M0& a, const V1& x, typename Element_Type_t<M0>::value_type s) {
          Blas::her(s, x, a);
        };

    // Checks what is only known at run time, with a warning if syr or
    // her cannot be used
    template <typename M0_IMPL, typename V1_IMPL, typename V2_IMPL, typename... SCALAR>
    bool
    rank_one_symmetric_applies(const Dense_Vector_Crtp<V1_IMPL>& v1,
                               const Dense_Vector_Crtp<V2_IMPL>& v2,
                               const SCALAR&... scalar)
    {
      if (not same_mathematical_object_p(v1.impl(), v2.impl()))
      {
        LINEARALGEBRA_PERF_WARNING("syr/her not used, v1 and v2 are different objects");
        return false;
      }
      if constexpr (Is_Hermitian_Matrix_v<M0_IMPL>)
      {
        if (not(has_real_value(scalar) and ...))
        {
          LINEARALGEBRA_PERF_WARNING("her not used, alpha or beta is not real");
          return false;
        }
      }
      return true;
    }

    // A = alpha x x^t + A or A = alpha x x^h + A, according to A
    template <typename A_IMPL, typename X_IMPL>
    void
    syr_or_her(const Element_Type_t<A_IMPL>& alpha,
               const Dense_Vector_Crtp<X_IMPL>& x,
               Dense_Matrix_Crtp<A_IMPL>& A)
    {
      if constexpr (Is_Hermitian_Matrix_v<A_IMPL>)
        Blas::her(std::real(alpha), x, A);
      else
        Blas::syr(alpha, x, A);
    }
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
  // symmetric and hermitian M0: syr, her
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
    requires((Detail::Syr_Applies<M0_IMPL, V1_IMPL, V2_IMPL> or
              Detail::Her_Applies<M0_IMPL, V1_IMPL, OP, V2_IMPL>) and
             Is_Symmetric_Matrix_v<M0_IMPL> == Is_Symmetric_Matrix_v<M3_IMPL> and
             Is_Hermitian_Matrix_v<M0_IMPL> == Is_Hermitian_Matrix_v<M3_IMPL>)
  {
    if (not Detail::rank_one_symmetric_applies<M0_IMPL>(v1, v2, alpha.value(), beta.value()))
    {
      assign(Expr_Selector<Expr_Selector_Enum::Generic>{},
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
      DEBUG_SET_SELECTED(Expr_Selector_Enum::Generic);
      return;
    }

    Detail::with_vector_apart(M0,
                              v1,
                              [&](const auto& x)
                              {
                                if constexpr (std::is_same_v<BETA_IMPL, Unit_Scalar>)
                                {
                                  if (not same_mathematical_object_p(M0.impl(), M3.impl())) assign(M0.impl(), M3.impl());
                                }
                                else
                                {
                                  assign(M0.impl(), _product_, beta.impl(), M3.impl());
                                }
                                Detail::syr_or_her(alpha.value(), x, M0);
                              });

    DEBUG_SET_SELECTED(selected);
  }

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
    requires((Detail::Syr_Applies<M0_IMPL, V1_IMPL, V2_IMPL> or
              Detail::Her_Applies<M0_IMPL, V1_IMPL, OP, V2_IMPL>))
  {
    if (not Detail::rank_one_symmetric_applies<M0_IMPL>(v1, v2, alpha.value()))
    {
      assign(Expr_Selector<Expr_Selector_Enum::Generic>{},
             M0.impl(),
             _product_,
             _product_,
             alpha.impl(),
             v1.impl(),
             op,
             v2.impl());
      DEBUG_SET_SELECTED(Expr_Selector_Enum::Generic);
      return;
    }

    Detail::with_vector_apart(M0,
                              v1,
                              [&](const auto& x)
                              {
                                M0.impl() = Element_Type_t<M0_IMPL>(0);
                                Detail::syr_or_her(alpha.value(), x, M0);
                              });

    DEBUG_SET_SELECTED(selected);
  }
}  // namespace LinearAlgebra

#endif
