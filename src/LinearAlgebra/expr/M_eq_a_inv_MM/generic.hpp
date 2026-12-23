// Generic and Static implementations of the triangular solve with
// several right hand sides
//
#pragma once

#include "LinearAlgebra/dense/matrix_similar.hpp"
#include "LinearAlgebra/dense/memory_chunk_aliasing_p.hpp"
#include "LinearAlgebra/expr/M_eq_aMM_bM/generic.hpp"
#include "LinearAlgebra/utils/same_mathematical_object_p.hpp"

namespace LinearAlgebra
{
  namespace Detail
  {
    template <typename M0_IMPL, typename M1_IMPL>
    concept Triangular_Solve_Arguments =
        Is_Full_Matrix_v<M0_IMPL> and
        (Is_Triangular_Matrix_v<M1_IMPL> or Is_Unit_Triangular_Matrix_v<M1_IMPL>);

    // X = alpha op1(M1)^-1 op2(M2) (LEFT) or
    // X = alpha op2(M2) op1(M1)^-1
    //
    // X solves op1(M1) X = alpha op2(M2) (LEFT) or
    // X op1(M1) = alpha op2(M2), that is, transposed,
    // op1(M1)^t X^t = alpha op2(M2)^t: the same substitutions, on the
    // rows of X instead of its columns.
    //
    // X is computed from alpha op2(M2) by substitution, forward if
    // the matrix of the system is lower triangular, backward if it is
    // upper triangular.
    //
    // If M0 overlaps M1 or M2 (except M0 = M2 with op2 = identity,
    // solved in place), X is computed in a temporary matrix.
    //
    template <bool LEFT,
              typename M0_IMPL,
              typename ALPHA_IMPL,
              Matrix_Unary_Op_Enum OP1,
              typename M1_IMPL,
              Matrix_Unary_Op_Enum OP2,
              typename M2_IMPL>
    void
    generic_triangular_solve(Dense_Matrix_Crtp<M0_IMPL>& M0,
                             const Scalar_Crtp<ALPHA_IMPL>& alpha,
                             const _matrix_unary_op_t_<OP1> op1,
                             const Dense_Matrix_Crtp<M1_IMPL>& M1,
                             const _matrix_unary_op_t_<OP2> op2,
                             const Dense_Matrix_Crtp<M2_IMPL>& M2)
    {
      using T   = Element_Type_t<M0_IMPL>;
      const T a = alpha.value();

      assert(M1.I_size() == M1.J_size());

      constexpr bool transpose1 = does_it_transpose_matrix_dimension(_matrix_unary_op_t_<OP1>{});
      constexpr bool transpose2 = does_it_transpose_matrix_dimension(_matrix_unary_op_t_<OP2>{});
      constexpr bool M1_lower =
          Is_Lower_Matrix_Storage_v<M1_IMPL> or Is_Lower_Strict_Matrix_Storage_v<M1_IMPL>;
      // lower triangular system
      constexpr bool lower = ((M1_lower != transpose1) == LEFT);

      // the matrix of the system, for its non zero elements
      auto system = [&](const std::size_t i, const std::size_t k) -> T
      {
        const std::size_t r = LEFT ? i : k;  // op1(M1)_rc
        const std::size_t c = LEFT ? k : i;
        return transform_scalar(op1, T(transpose1 ? M1(c, r) : M1(r, c)));
      };

      auto solve = [&](auto& X)
      {
        for (std::size_t i = 0; i < X.I_size(); ++i)
          for (std::size_t j = 0; j < X.J_size(); ++j)
            X(i, j) = a * transform_scalar(op2,
                                           transpose2 ? mathematical_element<T>(M2, j, i)
                                                      : mathematical_element<T>(M2, i, j));

        const std::size_t n = M1.I_size();
        const std::size_t m = LEFT ? X.J_size() : X.I_size();

        for (std::size_t j = 0; j < m; ++j)  // one system per j
        {
          auto x = [&](const std::size_t i) -> decltype(auto)
          {
            if constexpr (LEFT)
              return X(i, j);
            else
              return X(j, i);
          };

          for (std::size_t step = 0; step < n; ++step)
          {
            const std::size_t i       = lower ? step : n - 1 - step;
            const std::size_t k_begin = lower ? 0 : i + 1;
            const std::size_t k_end   = lower ? i : n;

            T sum = x(i);
            for (std::size_t k = k_begin; k < k_end; ++k) sum -= system(i, k) * x(k);

            if constexpr (Is_Unit_Triangular_Matrix_v<M1_IMPL>)
              x(i) = sum;
            else
              x(i) = sum / system(i, i);
          }
        }
      };

      const bool in_place = OP2 == Matrix_Unary_Op_Enum::Identity and
                            same_mathematical_object_p(M0.impl(), M2.impl());

      if (are_not_aliased_p(M0.impl(), M1.impl()) and
          (in_place or are_not_aliased_p(M0.impl(), M2.impl())))
      {
        solve(M0.impl());
      }
      else
      {
        auto W = similar(M0.impl());
        solve(W);
        assign(M0.impl(), W);
      }
    }
  }  // namespace Detail

  //================================================================
  //  Implementation: Generic
  //================================================================
  //
  template <typename M0_IMPL,
            typename ALPHA_IMPL,
            Matrix_Unary_Op_Enum OP1,
            typename M1_IMPL,
            Matrix_Unary_Op_Enum OP2,
            typename M2_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Generic> selected,
         Dense_Matrix_Crtp<M0_IMPL>& M0,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _inverse_t_,
         const _matrix_unary_op_t_<OP1> op1,
         const Dense_Matrix_Crtp<M1_IMPL>& M1,
         const _matrix_unary_op_t_<OP2> op2,
         const Dense_Matrix_Crtp<M2_IMPL>& M2)
    requires(Detail::Triangular_Solve_Arguments<M0_IMPL, M1_IMPL>)
  {
    Detail::generic_triangular_solve<true>(M0, alpha, op1, M1, op2, M2);

    DEBUG_SET_SELECTED(selected);
  }

  template <typename M0_IMPL,
            typename ALPHA_IMPL,
            Matrix_Unary_Op_Enum OP1,
            typename M1_IMPL,
            Matrix_Unary_Op_Enum OP2,
            typename M2_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Generic> selected,
         Dense_Matrix_Crtp<M0_IMPL>& M0,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _matrix_unary_op_t_<OP2> op2,
         const Dense_Matrix_Crtp<M2_IMPL>& M2,
         const _inverse_t_,
         const _matrix_unary_op_t_<OP1> op1,
         const Dense_Matrix_Crtp<M1_IMPL>& M1)
    requires(Detail::Triangular_Solve_Arguments<M0_IMPL, M1_IMPL>)
  {
    Detail::generic_triangular_solve<false>(M0, alpha, op1, M1, op2, M2);

    DEBUG_SET_SELECTED(selected);
  }

  //================================================================
  //  Implementation: Static
  //================================================================
  //
  template <typename M0_IMPL,
            typename ALPHA_IMPL,
            Matrix_Unary_Op_Enum OP1,
            typename M1_IMPL,
            Matrix_Unary_Op_Enum OP2,
            typename M2_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Static> selected,
         Dense_Matrix_Crtp<M0_IMPL>& M0,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _inverse_t_,
         const _matrix_unary_op_t_<OP1> op1,
         const Dense_Matrix_Crtp<M1_IMPL>& M1,
         const _matrix_unary_op_t_<OP2> op2,
         const Dense_Matrix_Crtp<M2_IMPL>& M2)
    requires(Any_Has_Static_Dimension_v<M0_IMPL, M1_IMPL, M2_IMPL> and
             Detail::Triangular_Solve_Arguments<M0_IMPL, M1_IMPL>)
  {
    Detail::generic_triangular_solve<true>(M0, alpha, op1, M1, op2, M2);

    DEBUG_SET_SELECTED(selected);
  }

  template <typename M0_IMPL,
            typename ALPHA_IMPL,
            Matrix_Unary_Op_Enum OP1,
            typename M1_IMPL,
            Matrix_Unary_Op_Enum OP2,
            typename M2_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Static> selected,
         Dense_Matrix_Crtp<M0_IMPL>& M0,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _matrix_unary_op_t_<OP2> op2,
         const Dense_Matrix_Crtp<M2_IMPL>& M2,
         const _inverse_t_,
         const _matrix_unary_op_t_<OP1> op1,
         const Dense_Matrix_Crtp<M1_IMPL>& M1)
    requires(Any_Has_Static_Dimension_v<M0_IMPL, M1_IMPL, M2_IMPL> and
             Detail::Triangular_Solve_Arguments<M0_IMPL, M1_IMPL>)
  {
    Detail::generic_triangular_solve<false>(M0, alpha, op1, M1, op2, M2);

    DEBUG_SET_SELECTED(selected);
  }
}  // namespace LinearAlgebra
