// Generic implementation of v0 = alpha op(M1) v1
//
// Used when Blas does not apply: op1 = _conjugate_ (not in the
// standard CBLAS), element types not supported by Blas (int...), or
// no Blas at all.
//
#pragma once

#include "LinearAlgebra/dense/matrix_crtp.hpp"
#include "LinearAlgebra/dense/matrix_scan.hpp"
#include "LinearAlgebra/dense/vector_crtp.hpp"
#include "LinearAlgebra/dense/vector_similar.hpp"
#include "LinearAlgebra/expr/expr.hpp"
#include "LinearAlgebra/utils/element_type.hpp"
#include "LinearAlgebra/utils/has_static_dimension.hpp"
#include "LinearAlgebra/utils/sfinae_vmt_helpers.hpp"

#include <algorithm>
#include <complex>

namespace LinearAlgebra
{
  namespace Detail
  {
    // w <- w + alpha op(M) v
    //
    // M is seen as the sum of its stored elements: scan_indexed
    // visits the stored elements (i, j, m) only, according to the
    // storage mask of M. The elements that are not stored are:
    //
    // - symmetric M:  M(j, i) = m,       i != j
    // - hermitian M:  M(j, i) = conj(m), i != j
    // - unit triangular M: M(i, i) = 1 (strict storage mask)
    // - any other M: 0
    //
    // For a hermitian M, the imaginary part of the stored diagonal is
    // ignored (taken as 0), the Blas (hemv) and Lapack convention.
    //
    // An element x of M at (i, j) is an element op(x) of op(M) at (i, j),
    // or at (j, i) if op transposes; op(x) is conj(x) if op conjugates.
    //
    template <typename W_IMPL,
              typename ALPHA_IMPL,
              Matrix_Unary_Op_Enum OP,
              typename M_IMPL,
              typename V_IMPL>
    void
    generic_add_aMv(Dense_Vector_Crtp<W_IMPL>& w,
                    const Scalar_Crtp<ALPHA_IMPL>& alpha,
                    const _matrix_unary_op_t_<OP> op,
                    const Dense_Matrix_Crtp<M_IMPL>& M,
                    const Dense_Vector_Crtp<V_IMPL>& v)
    {
      using T      = Element_Type_t<W_IMPL>;
      const T a    = alpha.value();
      auto& w_impl = w.impl();

      // M has the element x at (i, j)
      auto add_element = [&](const std::size_t i, const std::size_t j, const auto& x)
      {
        const T op_x = transform_scalar(op, T(x));

        if constexpr (does_it_transpose_matrix_dimension(_matrix_unary_op_t_<OP>{}))
          w_impl[j] += a * op_x * v[i];
        else
          w_impl[i] += a * op_x * v[j];
      };

      scan_indexed(
          [&](const std::size_t i, const std::size_t j, const auto& m)
          {
            if constexpr (Is_Hermitian_Matrix_v<M_IMPL>)
            {
              using std::real;
              if (i == j)
              {
                add_element(i, i, real(m));
                return;
              }
            }

            add_element(i, j, m);

            if (i != j)
            {
              if constexpr (Is_Symmetric_Matrix_v<M_IMPL>) add_element(j, i, m);
              if constexpr (Is_Hermitian_Matrix_v<M_IMPL>)
                add_element(j, i, transform_scalar(_conjugate_, m));
            }
          },
          M);

      if constexpr (Is_Unit_Triangular_Matrix_v<M_IMPL>)
      {
        const std::size_t n = std::min<std::size_t>(M.I_size(), M.J_size());
        for (std::size_t i = 0; i < n; ++i) add_element(i, i, T(1));
      }
    }
  }  // namespace Detail

  //================================================================
  //  Implementation: Generic
  //================================================================
  //
  // v0 = alpha op(M1) v1
  //
  // The result is computed in a temporary vector: v0 can be v1.
  //
  template <typename V0_IMPL,
            typename ALPHA_IMPL,
            Matrix_Unary_Op_Enum OP1,
            typename M1_IMPL,
            typename V1_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Generic> selected,
         Dense_Vector_Crtp<V0_IMPL>& v0,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _matrix_unary_op_t_<OP1> op1,
         const Dense_Matrix_Crtp<M1_IMPL>& M1,
         const Dense_Vector_Crtp<V1_IMPL>& v1)
  {
    auto w = similar(v0.impl());
    w      = 0;

    Detail::generic_add_aMv(w, alpha, op1, M1, v1);

    assign(v0.impl(), w);

    DEBUG_SET_SELECTED(selected);
  }

  //================================================================
  //  Implementation: Static
  //================================================================
  //
  // A static size: the generic loops, that the compiler can unroll,
  // rather than a Blas call
  //
  template <typename V0_IMPL,
            typename ALPHA_IMPL,
            Matrix_Unary_Op_Enum OP1,
            typename M1_IMPL,
            typename V1_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Static> selected,
         Dense_Vector_Crtp<V0_IMPL>& v0,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _matrix_unary_op_t_<OP1> op1,
         const Dense_Matrix_Crtp<M1_IMPL>& M1,
         const Dense_Vector_Crtp<V1_IMPL>& v1)
    requires(Any_Has_Static_Dimension_v<V0_IMPL, M1_IMPL, V1_IMPL>)
  {
    assign(Expr_Selector<Expr_Selector_Enum::Generic>{},
           v0.impl(),
           _product_,
           _product_,
           alpha.impl(),
           op1,
           M1.impl(),
           v1.impl());

    DEBUG_SET_SELECTED(selected);
  }
}  // namespace LinearAlgebra
