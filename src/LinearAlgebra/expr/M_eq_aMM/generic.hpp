// Generic and Static implementations of M0 = alpha op1(M1) op2(M2)
//
#pragma once

#include "LinearAlgebra/dense/matrix_similar.hpp"
#include "LinearAlgebra/expr/M_eq_aMM_bM/generic.hpp"

namespace LinearAlgebra
{
  //================================================================
  //  Implementation: Generic
  //================================================================
  //
  // M1, M2: any structure. M0: full, symmetric or hermitian, as for
  // M0 = alpha op1(M1) op2(M2) + beta M3.
  //
  // If M0 is (or overlaps) M1 or M2, the product is computed in a
  // temporary matrix.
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
         const _matrix_unary_op_t_<OP1> op1,
         const Dense_Matrix_Crtp<M1_IMPL>& M1,
         const _matrix_unary_op_t_<OP2> op2,
         const Dense_Matrix_Crtp<M2_IMPL>& M2)
    requires(Detail::Matrix_Product_Destination<M0_IMPL, M0_IMPL>)
  {
    using T   = Element_Type_t<M0_IMPL>;
    const T a = alpha.value();

    // destination(i, j) = a (op1(M1) op2(M2))(i, j), on the stored
    // elements of the destination
    auto compute = [&](auto& destination)
    {
      scan_indexed(
          [&](const std::size_t i, const std::size_t j, const auto&)
          {
            const T value = a * Detail::product_element<T>(op1, M1, op2, M2, i, j);

            if constexpr (Is_Hermitian_Matrix_v<M0_IMPL>)
            {
              using std::real;
              if (i == j)
              {
                destination(i, i) = T(real(value));
                return;
              }
            }

            destination(i, j) = value;
          },
          destination);
    };

    if (are_not_aliased_p(M0.impl(), M1.impl()) and are_not_aliased_p(M0.impl(), M2.impl()))
    {
      compute(M0.impl());
    }
    else
    {
      auto W = similar(M0.impl());
      compute(W);
      assign(M0.impl(), W);
    }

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
         const _matrix_unary_op_t_<OP1> op1,
         const Dense_Matrix_Crtp<M1_IMPL>& M1,
         const _matrix_unary_op_t_<OP2> op2,
         const Dense_Matrix_Crtp<M2_IMPL>& M2)
    requires(Any_Has_Static_Dimension_v<M0_IMPL, M1_IMPL, M2_IMPL> and
             Detail::Matrix_Product_Destination<M0_IMPL, M0_IMPL>)
  {
    assign(Expr_Selector<Expr_Selector_Enum::Generic>{},
           M0.impl(),
           _product_,
           _product_,
           alpha.impl(),
           op1,
           M1.impl(),
           op2,
           M2.impl());

    DEBUG_SET_SELECTED(selected);
  }
}  // namespace LinearAlgebra
