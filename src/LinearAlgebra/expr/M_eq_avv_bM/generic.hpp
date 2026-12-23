// Generic and Static implementations of the rank one update
//
#pragma once

#include "LinearAlgebra/dense/matrix_scan.hpp"
#include "LinearAlgebra/dense/memory_chunk_aliasing_p.hpp"
#include "LinearAlgebra/dense/vector_similar.hpp"
#include "LinearAlgebra/expr/M_eq_aMM_bM/generic.hpp"
#include "LinearAlgebra/expr/copy.hpp"

namespace LinearAlgebra
{
  namespace Detail
  {
    // Calls f(v), or f(copy of v) if v overlaps M: a row or a column
    // of M can then be used to update M
    template <typename M_IMPL, typename V_IMPL, typename F>
    void
    with_vector_apart(const Dense_Matrix_Crtp<M_IMPL>& M,
                      const Dense_Vector_Crtp<V_IMPL>& v,
                      const F& f)
    {
      if (are_not_aliased_p(M.impl(), v.impl()))
      {
        f(v.impl());
      }
      else
      {
        auto v_copy = similar(v.impl());
        assign(v_copy, v.impl());
        f(v_copy);
      }
    }
  }  // namespace Detail

  //================================================================
  //  Implementation: Generic
  //================================================================
  //
  // M0, M3: full, symmetric or hermitian matrices. For a symmetric
  // (hermitian) M0, only its stored triangle is computed: v1 op(v2)
  // must be symmetric (hermitian).
  //
  template <typename M0_IMPL,
            typename ALPHA_IMPL,
            typename V1_IMPL,
            Matrix_Unary_Op_Enum OP,
            typename V2_IMPL,
            typename BETA_IMPL,
            typename M3_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Generic> selected,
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
    requires(Detail::Matrix_Product_Destination<M0_IMPL, M3_IMPL>)
  {
    using T   = Element_Type_t<M0_IMPL>;
    const T a = alpha.value();
    const T b = beta.value();

    // the vectors first: M0 is then modified
    auto update = [&](const auto& x, const auto& y)
    {
        if (not same_mathematical_object_p(M0.impl(), M3.impl()))
        {
          assign(M0.impl(), M3.impl());
        }

      scan_indexed(
          [&](const std::size_t i, const std::size_t j, const auto& m)
          {
            const T product = a * T(x[i]) * transform_scalar(op, T(y[j]));

            T m3 = T(m);
            if constexpr (Is_Hermitian_Matrix_v<M0_IMPL>)
            {
              using std::real;
              if (i == j) m3 = T(real(m3));
            }
            const T value = b * m3 + product;

            if constexpr (Is_Hermitian_Matrix_v<M0_IMPL>)
            {
              using std::real;
              if (i == j)
              {
                M0.impl()(i, i) = T(real(value));
                return;
              }
            }

            M0.impl()(i, j) = value;
          },
          M0.impl());
    };

    Detail::with_vector_apart(
        M0,
        v1,
        [&](const auto& x)
        { Detail::with_vector_apart(M0, v2, [&](const auto& y) { update(x, y); }); });

    DEBUG_SET_SELECTED(selected);
  }

  template <typename M0_IMPL,
            typename ALPHA_IMPL,
            typename V1_IMPL,
            Matrix_Unary_Op_Enum OP,
            typename V2_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Generic> selected,
         Dense_Matrix_Crtp<M0_IMPL>& M0,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const Dense_Vector_Crtp<V1_IMPL>& v1,
         const _matrix_unary_op_t_<OP> op,
         const Dense_Vector_Crtp<V2_IMPL>& v2)
    requires(Detail::Matrix_Product_Destination<M0_IMPL, M0_IMPL>)
  {
    using T   = Element_Type_t<M0_IMPL>;
    const T a = alpha.value();

    // the vectors first: M0 is then modified
    auto update = [&](const auto& x, const auto& y)
    {
      scan_indexed(
          [&](const std::size_t i, const std::size_t j, const auto&)
          {
            const T value = a * T(x[i]) * transform_scalar(op, T(y[j]));

            if constexpr (Is_Hermitian_Matrix_v<M0_IMPL>)
            {
              using std::real;
              if (i == j)
              {
                M0.impl()(i, i) = T(real(value));
                return;
              }
            }

            M0.impl()(i, j) = value;
          },
          M0.impl());
    };

    Detail::with_vector_apart(
        M0,
        v1,
        [&](const auto& x)
        { Detail::with_vector_apart(M0, v2, [&](const auto& y) { update(x, y); }); });

    DEBUG_SET_SELECTED(selected);
  }

  //================================================================
  //  Implementation: Static
  //================================================================
  //
  template <typename M0_IMPL,
            typename ALPHA_IMPL,
            typename V1_IMPL,
            Matrix_Unary_Op_Enum OP,
            typename V2_IMPL,
            typename BETA_IMPL,
            typename M3_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Static> selected,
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
    requires(Any_Has_Static_Dimension_v<M0_IMPL, V1_IMPL, V2_IMPL> and
             Detail::Matrix_Product_Destination<M0_IMPL, M3_IMPL>)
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

    DEBUG_SET_SELECTED(selected);
  }

  template <typename M0_IMPL,
            typename ALPHA_IMPL,
            typename V1_IMPL,
            Matrix_Unary_Op_Enum OP,
            typename V2_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Static> selected,
         Dense_Matrix_Crtp<M0_IMPL>& M0,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const Dense_Vector_Crtp<V1_IMPL>& v1,
         const _matrix_unary_op_t_<OP> op,
         const Dense_Vector_Crtp<V2_IMPL>& v2)
    requires(Any_Has_Static_Dimension_v<M0_IMPL, V1_IMPL, V2_IMPL> and
             Detail::Matrix_Product_Destination<M0_IMPL, M0_IMPL>)
  {
    assign(Expr_Selector<Expr_Selector_Enum::Generic>{},
           M0.impl(),
           _product_,
           _product_,
           alpha.impl(),
           v1.impl(),
           op,
           v2.impl());

    DEBUG_SET_SELECTED(selected);
  }
}  // namespace LinearAlgebra
