// Generic implementation of M0 = alpha op1(M1) op2(M2) + beta M3
//
// Used when Blas does not apply: op = _conjugate_ (not in the standard
// CBLAS), element types not supported by Blas (int...), a symmetric
// M0 that is not a syrk case, or no Blas at all.
//
#pragma once

#include "LinearAlgebra/dense/matrix_crtp.hpp"
#include "LinearAlgebra/dense/matrix_scan.hpp"
#include "LinearAlgebra/dense/memory_chunk_aliasing_p.hpp"
#include "LinearAlgebra/expr/copy.hpp"
#include "LinearAlgebra/expr/expr.hpp"
#include "LinearAlgebra/utils/element_type.hpp"
#include "LinearAlgebra/utils/has_static_dimension.hpp"
#include "LinearAlgebra/utils/same_mathematical_object_p.hpp"
#include "LinearAlgebra/utils/sfinae_vmt_helpers.hpp"

#include <cassert>
#include <complex>

namespace LinearAlgebra
{
  namespace Detail
  {
    // The element (i, j) of the mathematical matrix M, read from its
    // stored elements. An element that is not stored is:
    //
    // - symmetric M: M(j, i)
    // - hermitian M: conj(M(j, i))
    // - unit triangular M: 1 on the diagonal, 0 elsewhere
    // - any other M: 0
    //
    // For a hermitian M, the imaginary part of the stored diagonal is
    // ignored (taken as 0), the Blas (hemm) and Lapack convention.
    //
    template <typename T, typename M_IMPL>
    T
    mathematical_element(const Dense_Matrix_Crtp<M_IMPL>& M,
                         const std::size_t i,
                         const std::size_t j)
    {
      if constexpr (Is_Full_Matrix_v<M_IMPL>)
      {
        return T(M(i, j));
      }
      else
      {
        const bool stored = (Is_Lower_Matrix_Storage_v<M_IMPL> and i >= j) or
                            (Is_Lower_Strict_Matrix_Storage_v<M_IMPL> and i > j) or
                            (Is_Upper_Matrix_Storage_v<M_IMPL> and i <= j) or
                            (Is_Upper_Strict_Matrix_Storage_v<M_IMPL> and i < j);
        if (stored)
        {
          if constexpr (Is_Hermitian_Matrix_v<M_IMPL>)
          {
            using std::real;
            if (i == j) return T(real(M(i, i)));
          }
          return T(M(i, j));
        }

        if constexpr (Is_Symmetric_Matrix_v<M_IMPL>)
          return T(M(j, i));
        else if constexpr (Is_Hermitian_Matrix_v<M_IMPL>)
          return T(transform_scalar(_conjugate_, M(j, i)));
        else if constexpr (Is_Unit_Triangular_Matrix_v<M_IMPL>)
          return i == j ? T(1) : T(0);
        else
          return T(0);
      }
    }
    // (op1(M1) op2(M2))(i, j), M1 and M2 of any structure
    template <typename T,
              Matrix_Unary_Op_Enum OP1,
              typename M1_IMPL,
              Matrix_Unary_Op_Enum OP2,
              typename M2_IMPL>
    T
    product_element(const _matrix_unary_op_t_<OP1> op1,
                    const Dense_Matrix_Crtp<M1_IMPL>& M1,
                    const _matrix_unary_op_t_<OP2> op2,
                    const Dense_Matrix_Crtp<M2_IMPL>& M2,
                    const std::size_t i,
                    const std::size_t j)
    {
      constexpr bool transpose1 = does_it_transpose_matrix_dimension(_matrix_unary_op_t_<OP1>{});
      constexpr bool transpose2 = does_it_transpose_matrix_dimension(_matrix_unary_op_t_<OP2>{});

      const std::size_t K = transpose1 ? M1.I_size() : M1.J_size();

      T sum = 0;
      for (std::size_t k = 0; k < K; ++k)
      {
        const T op1_M1_ik = transform_scalar(op1,
                                             transpose1 ? mathematical_element<T>(M1, k, i)
                                                        : mathematical_element<T>(M1, i, k));
        const T op2_M2_kj = transform_scalar(op2,
                                             transpose2 ? mathematical_element<T>(M2, j, k)
                                                        : mathematical_element<T>(M2, k, j));
        sum += op1_M1_ik * op2_M2_kj;
      }
      return sum;
    }

    // The structures of the destination M0 = ... + beta M3
    template <typename M0_IMPL, typename M3_IMPL>
    concept Matrix_Product_Destination =
        (Is_Full_Matrix_v<M0_IMPL> and Is_Full_Matrix_v<M3_IMPL>) or
        (Is_Symmetric_Matrix_v<M0_IMPL> and Is_Symmetric_Matrix_v<M3_IMPL>) or
        (Is_Hermitian_Matrix_v<M0_IMPL> and Is_Hermitian_Matrix_v<M3_IMPL>);
  }  // namespace Detail

  //================================================================
  //  Implementation: Generic
  //================================================================
  //
  // M0 = alpha op1(M1) op2(M2) + beta M3
  //
  // where:
  // - M1, M2: matrices of any structure
  // - M0, M3: full matrices, or symmetric (hermitian) matrices with
  //   the same storage. For such an M0, only its stored triangle is
  //   computed: op1(M1) op2(M2) must be symmetric (hermitian). The
  //   diagonal of a hermitian M0 is real.
  //
  // Each stored element of M0 is computed from the same element of
  // M3: M0 can be M3.
  //
  template <typename M0_IMPL,
            typename ALPHA_IMPL,
            Matrix_Unary_Op_Enum OP1,
            typename M1_IMPL,
            Matrix_Unary_Op_Enum OP2,
            typename M2_IMPL,
            typename BETA_IMPL,
            typename M3_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Generic> selected,
         Dense_Matrix_Crtp<M0_IMPL>& M0,
         const _plus_t_,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _matrix_unary_op_t_<OP1> op1,
         const Dense_Matrix_Crtp<M1_IMPL>& M1,
         const _matrix_unary_op_t_<OP2> op2,
         const Dense_Matrix_Crtp<M2_IMPL>& M2,
         const _product_t_,
         const Scalar_Crtp<BETA_IMPL>& beta,
         const Dense_Matrix_Crtp<M3_IMPL>& M3)
    requires(Detail::Matrix_Product_Destination<M0_IMPL, M3_IMPL> and
             requires { assign(M0.impl(), M3.impl()); })
  {
    if (not same_mathematical_object_p(M0.impl(), M3.impl()))
    {
      assign(M0.impl(), M3.impl());
    }

    assert(are_not_aliased_p(M0.impl(), M1.impl()) and are_not_aliased_p(M0.impl(), M2.impl()));

    using T     = Element_Type_t<M0_IMPL>;
    const T a   = alpha.value();
    const T b   = beta.value();
    auto& M0_rw = M0.impl();

    // scan_indexed visits the stored elements of M0 only; the
    // element m0 = M0(i, j) is overwritten through M0_rw
    scan_indexed(
        [&](const std::size_t i, const std::size_t j, const auto& m0)
        {
          const T sum = Detail::product_element<T>(op1, M1, op2, M2, i, j);

          if constexpr (Is_Hermitian_Matrix_v<M0_IMPL>)
          {
            using std::real;
            if (i == j)
            {
              M0_rw(i, i) = T(real(b * T(real(m0)) + a * sum));
              return;
            }
          }

          M0_rw(i, j) = b * T(m0) + a * sum;
        },
        M0.impl());

    DEBUG_SET_SELECTED(selected);
  }

  //================================================================
  //  Implementation: Static
  //================================================================
  //
  // A static size: the generic loops, that the compiler can unroll,
  // rather than a Blas call
  //
  // CAVEAT: the requires-clause repeats the one of the Generic
  //         implementation. Checking that the Generic call is valid
  //         instead (requires { assign(Expr_Selector<Generic>{},...) })
  //         makes the constraint depend on itself.
  //
  template <typename M0_IMPL,
            typename ALPHA_IMPL,
            Matrix_Unary_Op_Enum OP1,
            typename M1_IMPL,
            Matrix_Unary_Op_Enum OP2,
            typename M2_IMPL,
            typename BETA_IMPL,
            typename M3_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Static> selected,
         Dense_Matrix_Crtp<M0_IMPL>& M0,
         const _plus_t_,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _matrix_unary_op_t_<OP1> op1,
         const Dense_Matrix_Crtp<M1_IMPL>& M1,
         const _matrix_unary_op_t_<OP2> op2,
         const Dense_Matrix_Crtp<M2_IMPL>& M2,
         const _product_t_,
         const Scalar_Crtp<BETA_IMPL>& beta,
         const Dense_Matrix_Crtp<M3_IMPL>& M3)
    requires(Any_Has_Static_Dimension_v<M0_IMPL, M1_IMPL, M2_IMPL, M3_IMPL> and
             Detail::Matrix_Product_Destination<M0_IMPL, M3_IMPL> and
             requires { assign(M0.impl(), M3.impl()); })
  {
    assign(Expr_Selector<Expr_Selector_Enum::Generic>{},
           M0.impl(),
           _plus_,
           _product_,
           _product_,
           alpha.impl(),
           op1,
           M1.impl(),
           op2,
           M2.impl(),
           _product_,
           beta.impl(),
           M3.impl());

    DEBUG_SET_SELECTED(selected);
  }
}  // namespace LinearAlgebra
