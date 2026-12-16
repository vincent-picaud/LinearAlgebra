// Generic implementation of v0 = alpha op(M1)^-1 v1
//
// Used when Blas does not apply: op1 = _conjugate_ (not in the
// standard CBLAS), element types not supported by Blas (int...), or
// no Blas at all.
//
#pragma once

#include "LinearAlgebra/dense/matrix_crtp.hpp"
#include "LinearAlgebra/dense/memory_chunk_aliasing_p.hpp"
#include "LinearAlgebra/dense/vector_crtp.hpp"
#include "LinearAlgebra/expr/copy.hpp"
#include "LinearAlgebra/expr/expr.hpp"
#include "LinearAlgebra/utils/element_type.hpp"
#include "LinearAlgebra/utils/same_mathematical_object_p.hpp"
#include "LinearAlgebra/utils/sfinae_vmt_helpers.hpp"
#include "LinearAlgebra/utils/has_static_dimension.hpp"

#include <cassert>

namespace LinearAlgebra
{
  //================================================================
  //  Implementation: Generic
  //================================================================
  //
  // v0 = alpha op(M1)^-1 v1, M1 square triangular or unit triangular
  //
  // x = v0 solves op(M1) x = alpha v1, by substitution:
  //
  // - op(M1) lower triangular, forward:
  //   x_i = (alpha v1_i - sum_{j < i} op(M1)_ij x_j) / op(M1)_ii, i = 0, 1...
  // - op(M1) upper triangular, backward:
  //   x_i = (alpha v1_i - sum_{j > i} op(M1)_ij x_j) / op(M1)_ii, i = n-1, n-2...
  //
  // op(M1) is lower triangular if M1 is lower triangular and op does
  // not transpose, or if M1 is upper triangular and op transposes.
  // For a unit triangular M1, op(M1)_ii = 1.
  //
  // v0 can be v1: v1_i is only read to compute x_i.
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
         const _inverse_t_,
         const _matrix_unary_op_t_<OP1> op1,
         const Dense_Matrix_Crtp<M1_IMPL>& M1,
         const Dense_Vector_Crtp<V1_IMPL>& v1)
    requires(Is_Triangular_Matrix_v<M1_IMPL> or Is_Unit_Triangular_Matrix_v<M1_IMPL>)
  {
    assert(M1.I_size() == M1.J_size());  // TODO: extend to the rectangular case

    if (not same_mathematical_object_p(v0, v1))
    {
      assign(v0.impl(), v1.impl());
    }

    assert(are_not_aliased_p(v0, M1));

    using T             = Element_Type_t<V0_IMPL>;
    const T a           = alpha.value();
    const std::size_t n = M1.I_size();

    constexpr bool transpose = does_it_transpose_matrix_dimension(_matrix_unary_op_t_<OP1>{});
    constexpr bool M1_lower =
        Is_Lower_Matrix_Storage_v<M1_IMPL> or Is_Lower_Strict_Matrix_Storage_v<M1_IMPL>;
    constexpr bool op_M1_lower = (M1_lower != transpose);

    // op(M1)_ij, for a stored element of op(M1)
    auto op_M1 = [&](const std::size_t i, const std::size_t j) -> T
    {
      return transform_scalar(op1, T(transpose ? M1(j, i) : M1(i, j)));
    };

    // x_i, once the x_j it needs are known
    auto solve_i = [&](const std::size_t i, const std::size_t j_begin, const std::size_t j_end)
    {
      T sum = a * v0[i];
      for (std::size_t j = j_begin; j < j_end; ++j) sum -= op_M1(i, j) * v0[j];

      if constexpr (Is_Unit_Triangular_Matrix_v<M1_IMPL>)
        v0[i] = sum;
      else
        v0[i] = sum / op_M1(i, i);
    };

    if constexpr (op_M1_lower)
    {
      for (std::size_t i = 0; i < n; ++i) solve_i(i, 0, i);
    }
    else
    {
      for (std::size_t i = n; i-- > 0;) solve_i(i, i + 1, n);
    }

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
         const _inverse_t_,
         const _matrix_unary_op_t_<OP1> op1,
         const Dense_Matrix_Crtp<M1_IMPL>& M1,
         const Dense_Vector_Crtp<V1_IMPL>& v1)
    requires(Any_Has_Static_Dimension_v<V0_IMPL, M1_IMPL, V1_IMPL> and
             (Is_Triangular_Matrix_v<M1_IMPL> or Is_Unit_Triangular_Matrix_v<M1_IMPL>))
  {
    assign(Expr_Selector<Expr_Selector_Enum::Generic>{},
           v0.impl(),
           _product_,
           _product_,
           alpha.impl(),
           _inverse_,
           op1,
           M1.impl(),
           v1.impl());

    DEBUG_SET_SELECTED(selected);
  }
}  // namespace LinearAlgebra
