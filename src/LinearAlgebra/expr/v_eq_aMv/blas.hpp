#pragma once

#include "LinearAlgebra/blas/blas.hpp"

#if (HAS_BLAS)

#include "LinearAlgebra/dense/memory_chunk_aliasing_p.hpp"
#include "LinearAlgebra/expr/X_eq_aX.hpp"
#include "LinearAlgebra/expr/v_eq_aMv/generic.hpp"
#include "LinearAlgebra/utils/perf_warning.hpp"
#include "LinearAlgebra/utils/same_mathematical_object_p.hpp"

namespace LinearAlgebra
{
  // ////////////////////////////////////////////////////////////////
  //  gemv
  // ////////////////////////////////////////////////////////////////
  //
  template <typename ALPHA_IMPL,
            Matrix_Unary_Op_Enum OP1_ENUM,
            typename VECTOR0_IMPL,
            typename VECTOR1_IMPL,
            typename MATRIX1_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Blas> selected,
         Dense_Vector_Crtp<VECTOR0_IMPL>& vector0,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _matrix_unary_op_t_<OP1_ENUM> op1,
         const Dense_Matrix_Crtp<MATRIX1_IMPL>& matrix1,
         const Dense_Vector_Crtp<VECTOR1_IMPL>& vector1)
    requires(requires { Blas::gemv(alpha.value(), op1, matrix1, vector1, 0, vector0); })
  {
    assert(are_not_aliased_p(vector0, matrix1));
    assert(are_not_aliased_p(vector0, vector1));

    Blas::gemv(alpha.value(), op1, matrix1, vector1, 0, vector0);

    DEBUG_SET_SELECTED(selected);
  }

  // ////////////////////////////////////////////////////////////////
  //  symv
  // ////////////////////////////////////////////////////////////////
  //
  template <typename ALPHA_IMPL,
            Matrix_Unary_Op_Enum OP1_ENUM,
            typename VECTOR0_IMPL,
            typename VECTOR1_IMPL,
            typename MATRIX1_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Blas> selected,
         Dense_Vector_Crtp<VECTOR0_IMPL>& vector0,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _matrix_unary_op_t_<OP1_ENUM> op1,
         const Dense_Matrix_Crtp<MATRIX1_IMPL>& matrix1,
         const Dense_Vector_Crtp<VECTOR1_IMPL>& vector1)
    requires(requires { Blas::symv(alpha.value(), op1, matrix1, vector1, 0, vector0); })
  {
    assert(are_not_aliased_p(vector0, matrix1));
    assert(are_not_aliased_p(vector0, vector1));

    Blas::symv(alpha.value(), op1, matrix1, vector1, 0, vector0);

    DEBUG_SET_SELECTED(selected);
  }

  // ////////////////////////////////////////////////////////////////
  //  hemv
  // ////////////////////////////////////////////////////////////////
  //
  template <typename ALPHA_IMPL,
            Matrix_Unary_Op_Enum OP1_ENUM,
            typename VECTOR0_IMPL,
            typename VECTOR1_IMPL,
            typename MATRIX1_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Blas> selected,
         Dense_Vector_Crtp<VECTOR0_IMPL>& vector0,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _matrix_unary_op_t_<OP1_ENUM> op1,
         const Dense_Matrix_Crtp<MATRIX1_IMPL>& matrix1,
         const Dense_Vector_Crtp<VECTOR1_IMPL>& vector1)
    requires(requires { Blas::hemv(alpha.value(), op1, matrix1, vector1, 0, vector0); })
  {
    assert(are_not_aliased_p(vector0, matrix1));
    assert(are_not_aliased_p(vector0, vector1));

    Blas::hemv(alpha.value(), op1, matrix1, vector1, 0, vector0);

    DEBUG_SET_SELECTED(selected);
  }

  // ////////////////////////////////////////////////////////////////
  //  trmv
  // ////////////////////////////////////////////////////////////////
  //
  template <typename ALPHA_IMPL,
            Matrix_Unary_Op_Enum OP1_ENUM,
            typename VECTOR0_IMPL,
            typename VECTOR1_IMPL,
            typename MATRIX1_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Blas> selected,
         Dense_Vector_Crtp<VECTOR0_IMPL>& vector0,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _matrix_unary_op_t_<OP1_ENUM> op1,
         const Dense_Matrix_Crtp<MATRIX1_IMPL>& matrix1,
         const Dense_Vector_Crtp<VECTOR1_IMPL>& vector1)
    requires(
        requires { Blas::copy(vector1, vector0); } and
        requires { Blas::scal(alpha.value(), vector0); } and
        requires { Blas::trmv(op1, matrix1, vector0); })
  {
    // trmv only applies to square matrices
    if (matrix1.I_size() != matrix1.J_size())
    {
      LINEARALGEBRA_PERF_WARNING("trmv not used, the triangular matrix is not square");

      assign(Expr_Selector<Expr_Selector_Enum::Generic>{},
             vector0.impl(),
             _product_,
             _product_,
             alpha.impl(),
             op1,
             matrix1.impl(),
             vector1.impl());
      return;
    }

    if (not same_mathematical_object_p(vector0, vector1))
    {
      Blas::copy(vector1, vector0);
    }

    assert(are_not_aliased_p(vector0, matrix1));
    assert(same_mathematical_object_p(vector0, vector1));

    Blas::scal(alpha.value(), vector0);
    Blas::trmv(op1, matrix1, vector0);

    DEBUG_SET_SELECTED(selected);
  }

}  // namespace LinearAlgebra

#endif
