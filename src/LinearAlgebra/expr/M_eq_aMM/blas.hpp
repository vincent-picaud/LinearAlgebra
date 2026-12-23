// Blas implementation of M0 = alpha op1(M1) op2(M2): trmm, gemm, symm,
// hemm, syrk or herk (with beta = 0, M0 is not read)
//
#pragma once

#include "LinearAlgebra/blas/blas.hpp"

#if (HAS_BLAS)

#include "LinearAlgebra/dense/memory_chunk_aliasing_p.hpp"
#include "LinearAlgebra/expr/M_eq_aMM/generic.hpp"
#include "LinearAlgebra/expr/M_eq_aMM_bM/blas.hpp"
#include "LinearAlgebra/expr/copy.hpp"
#include "LinearAlgebra/utils/perf_warning.hpp"
#include "LinearAlgebra/utils/same_mathematical_object_p.hpp"

#include <concepts>

namespace LinearAlgebra
{
  namespace Detail
  {
    // Which routine can compute M0 = alpha op1(M1) op2(M2), according
    // to the types

    template <typename M0,
              Matrix_Unary_Op_Enum OP1,
              typename M1,
              Matrix_Unary_Op_Enum OP2,
              typename M2>
    concept Gemm_Applies = Is_Full_Matrix_v<M0> and
                           requires(M0& c, const M1& a, const M2& b, Element_Type_t<M0> s) {
                             Blas::gemm(s,
                                        _matrix_unary_op_t_<OP1>{},
                                        a,
                                        _matrix_unary_op_t_<OP2>{},
                                        b,
                                        s,
                                        c);
                           };

    // S: symmetric or hermitian factor, B: the other one
    template <typename M0,
              Matrix_Unary_Op_Enum OP_S,
              typename S,
              Matrix_Unary_Op_Enum OP_B,
              typename B>
    concept Symm_Applies = Is_Full_Matrix_v<M0> and Op_Keeps_Matrix<S, OP_S> and
                           OP_B == Matrix_Unary_Op_Enum::Identity and
                           requires(M0& c, const S& a, const B& b, Element_Type_t<M0> s) {
                             Blas::symm_hemm(CblasLeft, s, a, b, s, c);
                           };

    // T: triangular factor, B: the other one
    template <typename M0,
              Matrix_Unary_Op_Enum OP_T,
              typename T,
              Matrix_Unary_Op_Enum OP_B,
              typename B>
    concept Trmm_Applies = Is_Full_Matrix_v<M0> and Is_Full_Matrix_v<B> and
                           OP_B == Matrix_Unary_Op_Enum::Identity and
                           requires(M0& c, const T& a, const B& b, Element_Type_t<M0> s) {
                             Blas::trmm(CblasLeft, _matrix_unary_op_t_<OP_T>{}, a, s, c);
                             assign(c, b);
                           };

    template <typename M0,
              Matrix_Unary_Op_Enum OP1,
              typename M1,
              Matrix_Unary_Op_Enum OP2,
              typename M2>
    concept Syrk_Applies =
        Is_Symmetric_Matrix_v<M0> and Is_Full_Matrix_v<M2> and
        ((OP1 == Matrix_Unary_Op_Enum::Identity and OP2 == Matrix_Unary_Op_Enum::Transpose) or
         (OP1 == Matrix_Unary_Op_Enum::Transpose and OP2 == Matrix_Unary_Op_Enum::Identity)) and
        requires(M0& c, const M1& a, Element_Type_t<M0> s) { Blas::syrk_AAt(s, a, s, c); };

    // herk also needs real type scalars, checked in the implementation
    template <typename M0,
              Matrix_Unary_Op_Enum OP1,
              typename M1,
              Matrix_Unary_Op_Enum OP2,
              typename M2>
    concept Herk_Applies =
        Is_Hermitian_Matrix_v<M0> and Is_Full_Matrix_v<M2> and
        ((OP1 == Matrix_Unary_Op_Enum::Identity and OP2 == Matrix_Unary_Op_Enum::TransConj) or
         (OP1 == Matrix_Unary_Op_Enum::TransConj and OP2 == Matrix_Unary_Op_Enum::Identity)) and
        requires(M0& c, const M1& a) { Blas::herk(CblasNoTrans, 1, a, 1, c); };

    // C = alpha op(T) B (side = CblasLeft) or C = alpha B op(T), in
    // place in C after a copy of B. Returns false if trmm does not
    // apply to these objects.
    template <Matrix_Unary_Op_Enum OP_T, typename C_IMPL, typename T_IMPL, typename B_IMPL>
    bool
    try_trmm(const CBLAS_SIDE side,
             Dense_Matrix_Crtp<C_IMPL>& C,
             const Element_Type_t<C_IMPL>& alpha,
             const _matrix_unary_op_t_<OP_T> op,
             const Dense_Matrix_Crtp<T_IMPL>& T,
             const Dense_Matrix_Crtp<B_IMPL>& B)
    {
      if (T.I_size() != T.J_size())
      {
        LINEARALGEBRA_PERF_WARNING("trmm not used, the triangular matrix is not square");
        return false;
      }

      const bool C_is_B = same_mathematical_object_p(C.impl(), B.impl());

      if (not are_not_aliased_p(C.impl(), T.impl()) or
          not(C_is_B or are_not_aliased_p(C.impl(), B.impl())))
      {
        LINEARALGEBRA_PERF_WARNING("trmm not used, the destination overlaps a factor");
        return false;
      }

      if (not C_is_B) assign(C.impl(), B.impl());

      Blas::trmm(side, op, T.impl(), alpha, C.impl());

      return true;
    }
  }  // namespace Detail

  template <typename M0_IMPL,
            typename ALPHA_IMPL,
            Matrix_Unary_Op_Enum OP1,
            typename M1_IMPL,
            Matrix_Unary_Op_Enum OP2,
            typename M2_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Blas> selected,
         Dense_Matrix_Crtp<M0_IMPL>& M0,
         const _product_t_,
         const _product_t_,
         const Scalar_Crtp<ALPHA_IMPL>& alpha,
         const _matrix_unary_op_t_<OP1> op1,
         const Dense_Matrix_Crtp<M1_IMPL>& M1,
         const _matrix_unary_op_t_<OP2> op2,
         const Dense_Matrix_Crtp<M2_IMPL>& M2)
    requires(std::convertible_to<Element_Type_t<ALPHA_IMPL>, Element_Type_t<M0_IMPL>> and
             (Detail::Gemm_Applies<M0_IMPL, OP1, M1_IMPL, OP2, M2_IMPL> or
              Detail::Symm_Applies<M0_IMPL, OP1, M1_IMPL, OP2, M2_IMPL> or
              Detail::Symm_Applies<M0_IMPL, OP2, M2_IMPL, OP1, M1_IMPL> or
              Detail::Trmm_Applies<M0_IMPL, OP1, M1_IMPL, OP2, M2_IMPL> or
              Detail::Trmm_Applies<M0_IMPL, OP2, M2_IMPL, OP1, M1_IMPL> or
              Detail::Syrk_Applies<M0_IMPL, OP1, M1_IMPL, OP2, M2_IMPL> or
              Detail::Herk_Applies<M0_IMPL, OP1, M1_IMPL, OP2, M2_IMPL>))
  {
    using T   = Element_Type_t<M0_IMPL>;
    const T a = alpha.value();

    // Only the routines that need M0 apart from the factors
    [[maybe_unused]] const auto M0_is_apart = [&]
    {
      const bool apart =
          are_not_aliased_p(M0.impl(), M1.impl()) and are_not_aliased_p(M0.impl(), M2.impl());
      if (not apart)
        LINEARALGEBRA_PERF_WARNING("Blas not used, the destination is also a factor");
      return apart;
    };
    [[maybe_unused]] const bool M1_is_M2 = same_mathematical_object_p(M1.impl(), M2.impl());

    bool done = false;

    if constexpr (Detail::Gemm_Applies<M0_IMPL, OP1, M1_IMPL, OP2, M2_IMPL>)
    {
      if (M0_is_apart())
      {
        Blas::gemm(a, op1, M1.impl(), op2, M2.impl(), T(0), M0.impl());
        done = true;
      }
    }
    else if constexpr (Detail::Symm_Applies<M0_IMPL, OP1, M1_IMPL, OP2, M2_IMPL>)
    {
      if (M0_is_apart())
      {
        Blas::symm_hemm(CblasLeft, a, M1.impl(), M2.impl(), T(0), M0.impl());
        done = true;
      }
    }
    else if constexpr (Detail::Symm_Applies<M0_IMPL, OP2, M2_IMPL, OP1, M1_IMPL>)
    {
      if (M0_is_apart())
      {
        Blas::symm_hemm(CblasRight, a, M2.impl(), M1.impl(), T(0), M0.impl());
        done = true;
      }
    }
    else if constexpr (Detail::Trmm_Applies<M0_IMPL, OP1, M1_IMPL, OP2, M2_IMPL>)
    {
      done = Detail::try_trmm(CblasLeft, M0, a, op1, M1, M2);
    }
    else if constexpr (Detail::Trmm_Applies<M0_IMPL, OP2, M2_IMPL, OP1, M1_IMPL>)
    {
      done = Detail::try_trmm(CblasRight, M0, a, op2, M2, M1);
    }
    else if constexpr (Detail::Syrk_Applies<M0_IMPL, OP1, M1_IMPL, OP2, M2_IMPL>)
    {
      if (not M1_is_M2)
      {
        LINEARALGEBRA_PERF_WARNING("syrk not used, M1 and M2 are different objects");
      }
      else if (M0_is_apart())
      {
        if constexpr (OP1 == Matrix_Unary_Op_Enum::Identity)
          Blas::syrk_AAt(a, M1.impl(), T(0), M0.impl());
        else
          Blas::syrk_AtA(a, M1.impl(), T(0), M0.impl());
        done = true;
      }
    }
    else if constexpr (std::is_arithmetic_v<Element_Type_t<ALPHA_IMPL>>)  // herk
    {
      if (not M1_is_M2)
      {
        LINEARALGEBRA_PERF_WARNING("herk not used, M1 and M2 are different objects");
      }
      else if (M0_is_apart())
      {
        Blas::herk(OP1 == Matrix_Unary_Op_Enum::Identity ? CblasNoTrans : CblasConjTrans,
                   alpha.value(),
                   M1.impl(),
                   0,
                   M0.impl());
        done = true;
      }
    }
    else if (Detail::has_real_value(alpha.value()))
    {
      LINEARALGEBRA_PERF_WARNING("herk not used, alpha has a complex type: use a real type scalar");
    }

    if (done)
    {
      DEBUG_SET_SELECTED(selected);
      return;
    }

    assign(Expr_Selector<Expr_Selector_Enum::Generic>{},
           M0.impl(),
           _product_,
           _product_,
           alpha.impl(),
           op1,
           M1.impl(),
           op2,
           M2.impl());
  }
}  // namespace LinearAlgebra

#endif
