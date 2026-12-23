//
// Wraps "subroutines" with dense (vector/matrix) objects
//
// This is the "abstract subroutine" one must preferably use.
//
#pragma once

// Note: this a quite "abstract" header, hence we include "blas.hpp"
// and dense vector & matrix headers
//
#include <cblas.h>
#include "LinearAlgebra/blas/blas.hpp"

#include "LinearAlgebra/blas/is_cblas_supported_scalar.hpp"
#include "LinearAlgebra/blas/subroutines.hpp"
#include "LinearAlgebra/blas/to_cblas_diag.hpp"
#include "LinearAlgebra/blas/to_cblas_transpose.hpp"
#include "LinearAlgebra/blas/to_cblas_uplo.hpp"
#include "LinearAlgebra/dense/matrix.hpp"
#include "LinearAlgebra/dense/matrix_crtp.hpp"
#include "LinearAlgebra/dense/matrix_view.hpp"
#include "LinearAlgebra/dense/memory_chunk_aliasing_p.hpp"
#include "LinearAlgebra/dense/vector.hpp"

#include "LinearAlgebra/dense/vector_crtp.hpp"
#include "LinearAlgebra/expr/expr_tags.hpp"
#include "LinearAlgebra/utils/all_same_type.hpp"
#include "LinearAlgebra/utils/element_type.hpp"
#include "LinearAlgebra/utils/sfinae_vmt_helpers.hpp"

#include <concepts>

namespace LinearAlgebra::Blas
{
  //////////////////////////////////////////////////////////////////
  // Constraints
  //////////////////////////////////////////////////////////////////
  //
  // A Blas subroutine is called with dense objects that all share the
  // same element type T, Blas providing the subroutine for T. The
  // object it writes to must give a mutable data() pointer (this is
  // not the case of a const view).
  //
  // Note: a requires-clause is a conjunction evaluated from left to
  //       right that stops at the first unsatisfied constraint. Hence
  //       To_CBlas_UpLo_v<M_IMPL> (by example) is only used in the
  //       function body, once Support_CBlas_UpLo_v<M_IMPL> has been
  //       checked: no more hard error, as it was the case in C++17
  //       with enable_if.
  //
  template <typename... IMPL>
  concept Blas_Same_Element_Type = All_Same_Type_v<Element_Type_t<IMPL>...>;

  // Blas subroutines with S, D, C, Z prefixes
  template <typename IMPL>
  concept Blas_Scalar = Is_CBlas_Supported_Scalar_v<Element_Type_t<IMPL>>;

  // Blas subroutines with S, D prefixes only
  template <typename IMPL>
  concept Blas_Real_Scalar = Is_CBlas_Supported_Real_Scalar_v<Element_Type_t<IMPL>>;

  // Blas subroutines with C, Z prefixes only
  template <typename IMPL>
  concept Blas_Complex_Scalar = Is_CBlas_Supported_Complex_Scalar_v<Element_Type_t<IMPL>>;

  template <typename IMPL>
  concept Blas_Writable = requires(IMPL& x) {
    { x.data() } -> std::same_as<Element_Type_t<IMPL>*>;
  };

  // #+begin_example
  //                            dim scalar vector   vector   scalars              5-element prefixes
  //
  // - [ ] : SUBROUTINE _ROTG (                                      A, B, C, S )          S, D
  // - [ ] : SUBROUTINE _ROTMG(                              D1, D2, A, B,        PARAM )  S, D
  // - [ ] : SUBROUTINE _ROT  ( N,         X, INCX, Y, INCY,               C, S )          S, D
  // - [ ] : SUBROUTINE _ROTM ( N,         X, INCX, Y, INCY,                      PARAM )  S, D
  // - [ ] : SUBROUTINE _SWAP ( N,         X, INCX, Y, INCY )                              S, D, C, Z
  // - [X] : SUBROUTINE _SCAL ( N,  ALPHA, X, INCX )                                       S, D, C, Z, CS, ZD
  // - [X] : SUBROUTINE _COPY ( N,         X, INCX, Y, INCY )                              S, D, C, Z
  // - [X] : SUBROUTINE _AXPY ( N,  ALPHA, X, INCX, Y, INCY )                              S, D, C, Z
  // - [ ] : FUNCTION   _DOT  ( N,         X, INCX, Y, INCY )                              S, D, DS
  // - [ ] : FUNCTION   _DOTU ( N,         X, INCX, Y, INCY )                              C, Z
  // - [ ] : FUNCTION   _DOTC ( N,         X, INCX, Y, INCY )                              C, Z
  // - [ ] : FUNCTION   __DOT ( N,  ALPHA, X, INCX, Y, INCY )                              SDS
  // - [ ] : FUNCTION   _NRM2 ( N,         X, INCX )                                       S, D, SC, DZ
  // - [ ] : FUNCTION   _ASUM ( N,         X, INCX )                                       S, D, SC, DZ
  // - [X] : FUNCTION   I_AMAX( N,         X, INCX )                                       S, D, C, Z
  //
  // #+end_example

  //==== copy ====
  //
  template <typename V0_IMPL, typename V1_IMPL>
    requires Blas_Same_Element_Type<V0_IMPL, V1_IMPL> and Blas_Scalar<V0_IMPL> and
             Blas_Writable<V0_IMPL>
  void
  copy(const Dense_Vector_Crtp<V1_IMPL>& V1, Dense_Vector_Crtp<V0_IMPL>& V0)
  {
    assert(V0.size() == V1.size());

    Blas::copy(V0.size(), V1.data(), V1.increment(), V0.data(), V0.increment());
  }

  //==== scal ====
  //
  template <typename V_IMPL>
    requires Blas_Scalar<V_IMPL> and Blas_Writable<V_IMPL>
  void
  scal(const Element_Type_t<V_IMPL>& alpha, Dense_Vector_Crtp<V_IMPL>& V)
  {
    Blas::scal(V.size(), alpha, V.data(), V.increment());
  }

  //==== axpy ====
  //
  template <typename V0_IMPL, typename V1_IMPL>
    requires Blas_Same_Element_Type<V0_IMPL, V1_IMPL> and Blas_Scalar<V0_IMPL> and
             Blas_Writable<V0_IMPL>
  void
  axpy(const Element_Type_t<V0_IMPL>& alpha,
       const Dense_Vector_Crtp<V1_IMPL>& V1,
       Dense_Vector_Crtp<V0_IMPL>& V0)
  {
    assert(V0.size() == V1.size());

    Blas::axpy(V0.size(), alpha, V1.data(), V1.increment(), V0.data(), V0.increment());
  }

  // #+begin_example
  //
  //                 options            dim   b-width scalar matrix  vector   scalar vector   prefixes
  //
  // - [ ] : _GEMV (        TRANS,      M, N,         ALPHA, A, LDA, X, INCX, BETA,  Y, INCY ) S, D, C, Z
  // - [ ] : _GBMV (        TRANS,      M, N, KL, KU, ALPHA, A, LDA, X, INCX, BETA,  Y, INCY ) S, D, C, Z
  // - [X] : _HEMV ( UPLO,                 N,         ALPHA, A, LDA, X, INCX, BETA,  Y, INCY ) C, Z
  // - [ ] : _HBMV ( UPLO,                 N, K,      ALPHA, A, LDA, X, INCX, BETA,  Y, INCY ) C, Z
  // - [ ] : _HPMV ( UPLO,                 N,         ALPHA, AP,     X, INCX, BETA,  Y, INCY ) C, Z
  // - [X] : _SYMV ( UPLO,                 N,         ALPHA, A, LDA, X, INCX, BETA,  Y, INCY ) S, D
  // - [ ] : _SBMV ( UPLO,                 N, K,      ALPHA, A, LDA, X, INCX, BETA,  Y, INCY ) S, D
  // - [ ] : _SPMV ( UPLO,                 N,         ALPHA, AP,     X, INCX, BETA,  Y, INCY ) S, D
  // - [X] : _TRMV ( UPLO, TRANS, DIAG,    N,                A, LDA, X, INCX )                 S, D, C, Z
  // - [ ] : _TBMV ( UPLO, TRANS, DIAG,    N, K,             A, LDA, X, INCX )                 S, D, C, Z
  // - [ ] : _TPMV ( UPLO, TRANS, DIAG,    N,                AP,     X, INCX )                 S, D, C, Z
  // - [X] : _TRSV ( UPLO, TRANS, DIAG,    N,                A, LDA, X, INCX )                 S, D, C, Z
  // - [ ] : _TBSV ( UPLO, TRANS, DIAG,    N, K,             A, LDA, X, INCX )                 S, D, C, Z
  // - [ ] : _TPSV ( UPLO, TRANS, DIAG,    N,                AP,     X, INCX )                 S, D, C, Z
  //
  // - [ ] :         options            dim   scalar vector   vector   matrix  prefixes
  //
  // - [X] : _GER  (                    M, N, ALPHA, X, INCX, Y, INCY, A, LDA ) S, D
  // - [X] : _GERU (                    M, N, ALPHA, X, INCX, Y, INCY, A, LDA ) C, Z
  // - [X] : _GERC (                    M, N, ALPHA, X, INCX, Y, INCY, A, LDA ) C, Z
  // - [X] : _HER  ( UPLO,                 N, ALPHA, X, INCX,          A, LDA ) C, Z
  // - [ ] : _HPR  ( UPLO,                 N, ALPHA, X, INCX,          AP )     C, Z
  // - [ ] : _HER2 ( UPLO,                 N, ALPHA, X, INCX, Y, INCY, A, LDA ) C, Z
  // - [ ] : _HPR2 ( UPLO,                 N, ALPHA, X, INCX, Y, INCY, AP )     C, Z
  // - [X] : _SYR  ( UPLO,                 N, ALPHA, X, INCX,          A, LDA ) S, D
  // - [ ] : _SPR  ( UPLO,                 N, ALPHA, X, INCX,          AP )     S, D
  // - [ ] : _SYR2 ( UPLO,                 N, ALPHA, X, INCX, Y, INCY, A, LDA ) S, D
  // - [ ] : _SPR2 ( UPLO,                 N, ALPHA, X, INCX, Y, INCY, AP )     S, D
  // - [ ] :
  //
  // #+end_example

  //==== trmv ====
  //
  template <Matrix_Unary_Op_Enum OP, typename X_IMPL, typename M_IMPL>
    requires(Is_Triangular_Matrix_v<M_IMPL> or Is_Unit_Triangular_Matrix_v<M_IMPL>) and
            Support_CBlas_UpLo_v<M_IMPL> and Support_CBlas_Transpose_v<OP> and
            Support_CBlas_Diag_v<M_IMPL> and Blas_Same_Element_Type<M_IMPL, X_IMPL> and
            Blas_Scalar<X_IMPL> and Blas_Writable<X_IMPL>
  void
  trmv(const _matrix_unary_op_t_<OP>,
       const Dense_Matrix_Crtp<M_IMPL>& M,
       Dense_Vector_Crtp<X_IMPL>& x)
  {
    Blas::trmv(CblasColMajor,
               To_CBlas_UpLo_v<M_IMPL>,
               To_CBlas_Transpose_v<OP>,
               To_CBlas_Diag_v<M_IMPL>,
               M.I_size(),
               M.data(),
               M.leading_dimension(),
               x.data(),
               x.increment());
  }

  //==== trsv ====
  //
  template <Matrix_Unary_Op_Enum OP, typename X_IMPL, typename M_IMPL>
    requires(Is_Triangular_Matrix_v<M_IMPL> or Is_Unit_Triangular_Matrix_v<M_IMPL>) and
            Support_CBlas_UpLo_v<M_IMPL> and Support_CBlas_Transpose_v<OP> and
            Support_CBlas_Diag_v<M_IMPL> and Blas_Same_Element_Type<M_IMPL, X_IMPL> and
            Blas_Scalar<X_IMPL> and Blas_Writable<X_IMPL>
  void
  trsv(const _matrix_unary_op_t_<OP>,
       const Dense_Matrix_Crtp<M_IMPL>& M,
       Dense_Vector_Crtp<X_IMPL>& x)
  {
    Blas::trsv(CblasColMajor,
               To_CBlas_UpLo_v<M_IMPL>,
               To_CBlas_Transpose_v<OP>,
               To_CBlas_Diag_v<M_IMPL>,
               M.I_size(),
               M.data(),
               M.leading_dimension(),
               x.data(),
               x.increment());
  }

  //==== symv ====
  //
  // CAVEAT: blas only provides float, double
  //
  template <Matrix_Unary_Op_Enum OP, typename M_IMPL, typename X_IMPL, typename Y_IMPL>
    requires Is_Symmetric_Matrix_v<M_IMPL> and
             ((OP == Matrix_Unary_Op_Enum::Identity) or (OP == Matrix_Unary_Op_Enum::Transpose)) and
             Support_CBlas_UpLo_v<M_IMPL> and Blas_Same_Element_Type<M_IMPL, X_IMPL, Y_IMPL> and
             Blas_Real_Scalar<Y_IMPL> and Blas_Writable<Y_IMPL>
  void
  symv(const Element_Type_t<Y_IMPL>& alpha,
       const _matrix_unary_op_t_<OP>,
       const Dense_Matrix_Crtp<M_IMPL>& M,
       const Dense_Vector_Crtp<X_IMPL>& X,
       const Element_Type_t<Y_IMPL>& beta,
       Dense_Vector_Crtp<Y_IMPL>& Y)
  {
    assert(are_not_aliased_p(M, Y) and are_not_aliased_p(X, Y));

    symv(CblasColMajor,
         To_CBlas_UpLo_v<M_IMPL>,
         M.I_size(),
         alpha,
         M.data(),
         M.leading_dimension(),
         X.data(),
         X.increment(),
         beta,
         Y.data(),
         Y.increment());
  }

  //==== hemv ====
  //
  template <Matrix_Unary_Op_Enum OP, typename M_IMPL, typename X_IMPL, typename Y_IMPL>
    requires Is_Hermitian_Matrix_v<M_IMPL> and
             ((OP == Matrix_Unary_Op_Enum::Identity) or (OP == Matrix_Unary_Op_Enum::TransConj)) and
             Support_CBlas_UpLo_v<M_IMPL> and Blas_Same_Element_Type<M_IMPL, X_IMPL, Y_IMPL> and
             Blas_Complex_Scalar<Y_IMPL> and Blas_Writable<Y_IMPL>
  void
  hemv(const Element_Type_t<Y_IMPL>& alpha,
       const _matrix_unary_op_t_<OP>,
       const Dense_Matrix_Crtp<M_IMPL>& M,
       const Dense_Vector_Crtp<X_IMPL>& X,
       const Element_Type_t<Y_IMPL>& beta,
       Dense_Vector_Crtp<Y_IMPL>& Y)
  {
    assert(are_not_aliased_p(M, Y) and are_not_aliased_p(X, Y));

    hemv(CblasColMajor,
         To_CBlas_UpLo_v<M_IMPL>,
         M.I_size(),
         alpha,
         M.data(),
         M.leading_dimension(),
         X.data(),
         X.increment(),
         beta,
         Y.data(),
         Y.increment());
  }

  //==== ger, geru, gerc ====
  //
  // A = alpha x op(y) + A, op = transpose or transConj, A: full
  //
  template <Matrix_Unary_Op_Enum OP, typename X_IMPL, typename Y_IMPL, typename A_IMPL>
    requires((OP == Matrix_Unary_Op_Enum::Transpose) or
             (OP == Matrix_Unary_Op_Enum::TransConj)) and
            Is_Full_Matrix_v<A_IMPL> and Blas_Same_Element_Type<X_IMPL, Y_IMPL, A_IMPL> and
            Blas_Scalar<A_IMPL> and Blas_Writable<A_IMPL>
  void
  ger(const Element_Type_t<A_IMPL>& alpha,
      const Dense_Vector_Crtp<X_IMPL>& x,
      const _matrix_unary_op_t_<OP>,
      const Dense_Vector_Crtp<Y_IMPL>& y,
      Dense_Matrix_Crtp<A_IMPL>& A)
  {
    assert(A.I_size() == x.size() and A.J_size() == y.size());
    assert(are_not_aliased_p(A, x) and are_not_aliased_p(A, y));

    const auto call = [&](const auto subroutine)
    {
      subroutine(CblasColMajor,
                 A.I_size(),
                 A.J_size(),
                 alpha,
                 x.data(),
                 x.increment(),
                 y.data(),
                 y.increment(),
                 A.data(),
                 A.leading_dimension());
    };

    if constexpr (Blas_Real_Scalar<A_IMPL>)
      call([](const auto&... args) { ger(args...); });
    else if constexpr (OP == Matrix_Unary_Op_Enum::Transpose)
      call([](const auto&... args) { geru(args...); });
    else
      call([](const auto&... args) { gerc(args...); });
  }

  //==== syr, her ====
  //
  // A = alpha x x^t + A (syr, A: real symmetric) or
  // A = alpha x x^h + A (her, A: complex hermitian, alpha real)
  //
  template <typename X_IMPL, typename A_IMPL>
    requires Is_Symmetric_Matrix_v<A_IMPL> and Support_CBlas_UpLo_v<A_IMPL> and
             Blas_Same_Element_Type<X_IMPL, A_IMPL> and Blas_Real_Scalar<A_IMPL> and
             Blas_Writable<A_IMPL>
  void
  syr(const Element_Type_t<A_IMPL>& alpha,
      const Dense_Vector_Crtp<X_IMPL>& x,
      Dense_Matrix_Crtp<A_IMPL>& A)
  {
    assert(A.I_size() == x.size() and A.J_size() == x.size());
    assert(are_not_aliased_p(A, x));

    syr(CblasColMajor,
        To_CBlas_UpLo_v<A_IMPL>,
        A.I_size(),
        alpha,
        x.data(),
        x.increment(),
        A.data(),
        A.leading_dimension());
  }

  template <typename X_IMPL, typename A_IMPL>
    requires Is_Hermitian_Matrix_v<A_IMPL> and Support_CBlas_UpLo_v<A_IMPL> and
             Blas_Same_Element_Type<X_IMPL, A_IMPL> and Blas_Scalar<A_IMPL> and
             (not Blas_Real_Scalar<A_IMPL>)and Blas_Writable<A_IMPL>
  void
  her(const typename Element_Type_t<A_IMPL>::value_type alpha,
      const Dense_Vector_Crtp<X_IMPL>& x,
      Dense_Matrix_Crtp<A_IMPL>& A)
  {
    assert(A.I_size() == x.size() and A.J_size() == x.size());
    assert(are_not_aliased_p(A, x));

    her(CblasColMajor,
        To_CBlas_UpLo_v<A_IMPL>,
        A.I_size(),
        alpha,
        x.data(),
        x.increment(),
        A.data(),
        A.leading_dimension());
  }

  //==== gemv ====
  //
  template <Matrix_Unary_Op_Enum OP, typename M_IMPL, typename X_IMPL, typename Y_IMPL>
    requires Is_Full_Matrix_v<M_IMPL> and Support_CBlas_Transpose_v<OP> and
             Blas_Same_Element_Type<M_IMPL, X_IMPL, Y_IMPL> and Blas_Scalar<Y_IMPL> and
             Blas_Writable<Y_IMPL>
  void
  gemv(const Element_Type_t<Y_IMPL>& alpha,
       const _matrix_unary_op_t_<OP>,
       const Dense_Matrix_Crtp<M_IMPL>& M,
       const Dense_Vector_Crtp<X_IMPL>& X,
       const Element_Type_t<Y_IMPL>& beta,
       Dense_Vector_Crtp<Y_IMPL>& Y)
  {
    gemv(CblasColMajor,
         To_CBlas_Transpose_v<OP>,
         M.I_size(),
         M.J_size(),
         alpha,
         M.data(),
         M.leading_dimension(),
         X.data(),
         X.increment(),
         beta,
         Y.data(),
         Y.increment());
  }

  // #+begin_example
  //
  //                 options                          dim      scalar matrix  matrix  scalar matrix  prefixes
  //
  // - [X] : _GEMM (             TRANSA, TRANSB,      M, N, K, ALPHA, A, LDA, B, LDB, BETA,  C, LDC ) S, D, C, Z
  // - [X] : _SYMM ( SIDE, UPLO,                      M, N,    ALPHA, A, LDA, B, LDB, BETA,  C, LDC ) S, D, C, Z
  // - [X] : _HEMM ( SIDE, UPLO,                      M, N,    ALPHA, A, LDA, B, LDB, BETA,  C, LDC ) C, Z
  // - [X] : _SYRK (       UPLO, TRANS,                  N, K, ALPHA, A, LDA,         BETA,  C, LDC ) S, D, C, Z
  // - [X] : _HERK (       UPLO, TRANS,                  N, K, ALPHA, A, LDA,         BETA,  C, LDC ) C, Z
  // - [ ] : _SYR2K(       UPLO, TRANS,                  N, K, ALPHA, A, LDA, B, LDB, BETA,  C, LDC ) S, D, C, Z
  // - [ ] : _HER2K(       UPLO, TRANS,                  N, K, ALPHA, A, LDA, B, LDB, BETA,  C, LDC ) C, Z
  // - [X] : _TRMM ( SIDE, UPLO, TRANSA,        DIAG, M, N,    ALPHA, A, LDA, B, LDB )                S, D, C, Z
  // - [X] : _TRSM ( SIDE, UPLO, TRANSA,        DIAG, M, N,    ALPHA, A, LDA, B, LDB )                S, D, C, Z
  //
  // #+end_example

  //==== syrk ====
  //
  template <typename C_IMPL, typename A_IMPL>
  concept Blas_Syrk_Arguments = Is_Full_Matrix_v<A_IMPL> and Is_Symmetric_Matrix_v<C_IMPL> and
                                Support_CBlas_UpLo_v<C_IMPL> and
                                Blas_Same_Element_Type<A_IMPL, C_IMPL> and Blas_Scalar<C_IMPL> and
                                Blas_Writable<C_IMPL>;

  // AAt
  template <typename C_IMPL, typename A_IMPL>
    requires Blas_Syrk_Arguments<C_IMPL, A_IMPL>
  void
  syrk_AAt(const Element_Type_t<A_IMPL>& alpha,
           const Dense_Matrix_Crtp<A_IMPL>& A,
           const Element_Type_t<C_IMPL>& beta,
           Dense_Matrix_Crtp<C_IMPL>& C)
  {
    syrk(CblasColMajor,
         To_CBlas_UpLo_v<C_IMPL>,
         CblasNoTrans,  // AAt
         C.I_size(),
         A.J_size(),
         alpha,
         A.data(),
         A.leading_dimension(),
         beta,
         C.data(),
         C.leading_dimension());
  }

  // AtA
  template <typename C_IMPL, typename A_IMPL>
    requires Blas_Syrk_Arguments<C_IMPL, A_IMPL>
  void
  syrk_AtA(const Element_Type_t<A_IMPL>& alpha,
           const Dense_Matrix_Crtp<A_IMPL>& A,
           const Element_Type_t<C_IMPL>& beta,
           Dense_Matrix_Crtp<C_IMPL>& C)
  {
    syrk(CblasColMajor,
         To_CBlas_UpLo_v<C_IMPL>,
         CblasTrans,  // AtA
         C.I_size(),
         A.I_size(),
         alpha,
         A.data(),
         A.leading_dimension(),
         beta,
         C.data(),
         C.leading_dimension());
  }

  //==== gemm ====
  //
  template <Matrix_Unary_Op_Enum OP1,
            Matrix_Unary_Op_Enum OP2,
            typename A_IMPL,
            typename B_IMPL,
            typename C_IMPL>
    requires Is_Full_Matrix_v<A_IMPL> and Is_Full_Matrix_v<B_IMPL> and Is_Full_Matrix_v<C_IMPL> and
             Support_CBlas_Transpose_v<OP1> and Support_CBlas_Transpose_v<OP2> and
             Blas_Same_Element_Type<A_IMPL, B_IMPL, C_IMPL> and Blas_Scalar<C_IMPL> and
             Blas_Writable<C_IMPL>
  void
  gemm(const Element_Type_t<C_IMPL>& alpha,
       const _matrix_unary_op_t_<OP1> op1,
       const Dense_Matrix_Crtp<A_IMPL>& A,
       const _matrix_unary_op_t_<OP2>,
       const Dense_Matrix_Crtp<B_IMPL>& B,
       const Element_Type_t<C_IMPL>& beta,
       Dense_Matrix_Crtp<C_IMPL>& C)
  {
    gemm(CblasColMajor,
         To_CBlas_Transpose_v<OP1>,
         To_CBlas_Transpose_v<OP2>,
         C.I_size(),
         C.J_size(),
         (does_it_transpose_matrix_dimension(op1) ? A.I_size() : A.J_size()),
         alpha,
         A.data(),
         A.leading_dimension(),
         B.data(),
         B.leading_dimension(),
         beta,
         C.data(),
         C.leading_dimension());
  }

  //==== symm, hemm ====
  //
  // C = alpha A B + beta C (side = CblasLeft) or
  // C = alpha B A + beta C (side = CblasRight)
  //
  // A: symmetric (symm) or hermitian (hemm), B and C: full
  //
  template <typename A_IMPL, typename B_IMPL, typename C_IMPL>
    requires(Is_Symmetric_Matrix_v<A_IMPL> or
             (Is_Hermitian_Matrix_v<A_IMPL> and Blas_Complex_Scalar<A_IMPL>)) and
            Support_CBlas_UpLo_v<A_IMPL> and Is_Full_Matrix_v<B_IMPL> and
            Is_Full_Matrix_v<C_IMPL> and Blas_Same_Element_Type<A_IMPL, B_IMPL, C_IMPL> and
            Blas_Scalar<C_IMPL> and Blas_Writable<C_IMPL>
  void
  symm_hemm(const CBLAS_SIDE side,
            const Element_Type_t<C_IMPL>& alpha,
            const Dense_Matrix_Crtp<A_IMPL>& A,
            const Dense_Matrix_Crtp<B_IMPL>& B,
            const Element_Type_t<C_IMPL>& beta,
            Dense_Matrix_Crtp<C_IMPL>& C)
  {
    const auto call = [&](const auto subroutine)
    {
      subroutine(CblasColMajor,
                 side,
                 To_CBlas_UpLo_v<A_IMPL>,
                 C.I_size(),
                 C.J_size(),
                 alpha,
                 A.data(),
                 A.leading_dimension(),
                 B.data(),
                 B.leading_dimension(),
                 beta,
                 C.data(),
                 C.leading_dimension());
    };

    if constexpr (Is_Symmetric_Matrix_v<A_IMPL>)
      call([](const auto&... args) { symm(args...); });
    else
      call([](const auto&... args) { hemm(args...); });
  }

  //==== herk ====
  //
  template <typename C_IMPL, typename A_IMPL>
  concept Blas_Herk_Arguments = Is_Full_Matrix_v<A_IMPL> and Is_Hermitian_Matrix_v<C_IMPL> and
                                Support_CBlas_UpLo_v<C_IMPL> and
                                Blas_Same_Element_Type<A_IMPL, C_IMPL> and
                                Blas_Complex_Scalar<C_IMPL> and Blas_Writable<C_IMPL>;

  // C = alpha A A^h + beta C (trans = CblasNoTrans) or
  // C = alpha A^h A + beta C (trans = CblasConjTrans)
  template <typename C_IMPL, typename A_IMPL>
    requires Blas_Herk_Arguments<C_IMPL, A_IMPL>
  void
  herk(const CBLAS_TRANSPOSE trans,
       const typename Element_Type_t<C_IMPL>::value_type alpha,
       const Dense_Matrix_Crtp<A_IMPL>& A,
       const typename Element_Type_t<C_IMPL>::value_type beta,
       Dense_Matrix_Crtp<C_IMPL>& C)
  {
    herk(CblasColMajor,
         To_CBlas_UpLo_v<C_IMPL>,
         trans,
         C.I_size(),
         (trans == CblasNoTrans ? A.J_size() : A.I_size()),
         alpha,
         A.data(),
         A.leading_dimension(),
         beta,
         C.data(),
         C.leading_dimension());
  }

  //==== trmm ====
  //
  // B = alpha op(A) B (side = CblasLeft) or B = alpha B op(A)
  // (side = CblasRight), A: square triangular, B: full
  //
  template <Matrix_Unary_Op_Enum OP, typename A_IMPL, typename B_IMPL>
    requires(Is_Triangular_Matrix_v<A_IMPL> or Is_Unit_Triangular_Matrix_v<A_IMPL>) and
            Support_CBlas_UpLo_v<A_IMPL> and Support_CBlas_Transpose_v<OP> and
            Support_CBlas_Diag_v<A_IMPL> and Is_Full_Matrix_v<B_IMPL> and
            Blas_Same_Element_Type<A_IMPL, B_IMPL> and Blas_Scalar<B_IMPL> and
            Blas_Writable<B_IMPL>
  void
  trmm(const CBLAS_SIDE side,
       const _matrix_unary_op_t_<OP>,
       const Dense_Matrix_Crtp<A_IMPL>& A,
       const Element_Type_t<B_IMPL>& alpha,
       Dense_Matrix_Crtp<B_IMPL>& B)
  {
    assert(A.I_size() == A.J_size());
    assert(are_not_aliased_p(A, B));

    trmm(CblasColMajor,
         side,
         To_CBlas_UpLo_v<A_IMPL>,
         To_CBlas_Transpose_v<OP>,
         To_CBlas_Diag_v<A_IMPL>,
         B.I_size(),
         B.J_size(),
         alpha,
         A.data(),
         A.leading_dimension(),
         B.data(),
         B.leading_dimension());
  }

  //==== trsm ====
  //
  // B = alpha op(A)^-1 B (side = CblasLeft) or B = alpha B op(A)^-1
  // (side = CblasRight), A: square triangular, B: full
  //
  template <Matrix_Unary_Op_Enum OP, typename A_IMPL, typename B_IMPL>
    requires(Is_Triangular_Matrix_v<A_IMPL> or Is_Unit_Triangular_Matrix_v<A_IMPL>) and
            Support_CBlas_UpLo_v<A_IMPL> and Support_CBlas_Transpose_v<OP> and
            Support_CBlas_Diag_v<A_IMPL> and Is_Full_Matrix_v<B_IMPL> and
            Blas_Same_Element_Type<A_IMPL, B_IMPL> and Blas_Scalar<B_IMPL> and
            Blas_Writable<B_IMPL>
  void
  trsm(const CBLAS_SIDE side,
       const _matrix_unary_op_t_<OP>,
       const Dense_Matrix_Crtp<A_IMPL>& A,
       const Element_Type_t<B_IMPL>& alpha,
       Dense_Matrix_Crtp<B_IMPL>& B)
  {
    assert(A.I_size() == A.J_size());
    assert(are_not_aliased_p(A, B));

    trsm(CblasColMajor,
         side,
         To_CBlas_UpLo_v<A_IMPL>,
         To_CBlas_Transpose_v<OP>,
         To_CBlas_Diag_v<A_IMPL>,
         B.I_size(),
         B.J_size(),
         alpha,
         A.data(),
         A.leading_dimension(),
         B.data(),
         B.leading_dimension());
  }

}  // namespace LinearAlgebra::Blas
