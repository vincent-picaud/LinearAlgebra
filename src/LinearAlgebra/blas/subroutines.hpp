#pragma once

#include "LinearAlgebra/blas/blas_config.hpp"

#if !(HAS_BLAS)
#error
#endif

#include <complex>
#include <cstddef>

// A (temporary) patch to see which routines are used
// (comment me out in production)
// #define BLAS_DEBUG

#ifdef BLAS_DEBUG
#include <iostream>  // For debug

#define BLAS_DEBUG_LOG std::cerr << __PRETTY_FUNCTION__ << std::endl;

#else

#define BLAS_DEBUG_LOG

#endif

namespace LinearAlgebra::Blas
{
  /////////////
  // Level 1 //
  /////////////
  //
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
  // - [X] : FUNCTION   _DOT  ( N,         X, INCX, Y, INCY )                              S, D, DS
  // - [ ] : FUNCTION   _DOTU ( N,         X, INCX, Y, INCY )                              C, Z
  // - [X] : FUNCTION   _DOTC ( N,         X, INCX, Y, INCY )                              C, Z
  // - [ ] : FUNCTION   __DOT ( N,  ALPHA, X, INCX, Y, INCY )                              SDS
  // - [X] : FUNCTION   _NRM2 ( N,         X, INCX )                                       S, D, SC, DZ
  // - [ ] : FUNCTION   _ASUM ( N,         X, INCX )                                       S, D, SC, DZ
  // - [X] : FUNCTION   I_AMAX( N,         X, INCX )                                       S, D, C, Z

  // Xscal
  //================
  //
  inline auto
  scal(const std::size_t n, const float alpha, float *x, const std::size_t incx)
  {
    cblas_sscal(n, alpha, x, incx);
  }
  inline auto
  scal(const std::size_t n, const double alpha, double *x, const std::size_t incx)
  {
    cblas_dscal(n, alpha, x, incx);
  }
  inline auto
  scal(const std::size_t n,
       const std::complex<float> &alpha,
       std::complex<float> *x,
       const std::size_t incx)
  {
    cblas_cscal(n, &alpha, x, incx);
  }
  inline auto
  scal(const std::size_t n,
       const std::complex<double> &alpha,
       std::complex<double> *x,
       const std::size_t incx)
  {
    cblas_zscal(n, &alpha, x, incx);
  }
  // Xnrm2
  //================
  //
  inline auto
  nrm2(const std::size_t n, const float *x, const std::size_t incx)
  {
    return cblas_snrm2(n, x, incx);
  }
  inline auto
  nrm2(const std::size_t n, const double *x, const std::size_t incx)
  {
    return cblas_dnrm2(n, x, incx);
  }
  inline auto
  nrm2(const std::size_t n, const std::complex<float> *x, const std::size_t incx)
  {
    return cblas_scnrm2(n, x, incx);
  }
  inline auto
  nrm2(const std::size_t n, const std::complex<double> *x, const std::size_t incx)
  {
    return cblas_dznrm2(n, x, incx);
  }

  // Xdot
  //================
  //
  inline auto
  dot(const std::size_t n,
      const float *x,
      const std::size_t incx,
      const float *y,
      const std::size_t incy)
  {
    BLAS_DEBUG_LOG;

    return cblas_sdot(n, x, incx, y, incy);
  }
  inline auto
  dot(const std::size_t n,
      const double *x,
      const std::size_t incx,
      const double *y,
      const std::size_t incy)
  {
    BLAS_DEBUG_LOG;

    return cblas_ddot(n, x, incx, y, incy);
  }
  inline std::complex<float>
  dot(const std::size_t n,
      const std::complex<float> *x,
      const std::size_t incx,
      const std::complex<float> *y,
      const std::size_t incy)
  {
    BLAS_DEBUG_LOG;

    // dotc x^H.y <- hermitian inner prod.
    // (standard CBLAS: the _sub variant returns its result through a pointer)
    std::complex<float> result;
    cblas_cdotc_sub(n, x, incx, y, incy, &result);
    return result;
  }
  inline std::complex<double>
  dot(const std::size_t n,
      const std::complex<double> *x,
      const std::size_t incx,
      const std::complex<double> *y,
      const std::size_t incy)
  {
    BLAS_DEBUG_LOG;

    // dotc x^H.y <- hermitian inner prod.
    // (standard CBLAS: the _sub variant returns its result through a pointer)
    std::complex<double> result;
    cblas_zdotc_sub(n, x, incx, y, incy, &result);
    return result;
  }

  // Xcopy
  //================
  //
  inline void
  copy(
      const std::size_t n, const float *x, const std::size_t incx, float *y, const std::size_t incy)
  {
    BLAS_DEBUG_LOG;

    cblas_scopy(n, x, incx, y, incy);
  }

  inline void
  copy(const std::size_t n,
       const double *x,
       const std::size_t incx,
       double *y,
       const std::size_t incy)
  {
    BLAS_DEBUG_LOG;

    cblas_dcopy(n, x, incx, y, incy);
  }

  inline void
  copy(const std::size_t n,
       const std::complex<float> *x,
       const std::size_t incx,
       std::complex<float> *y,
       const std::size_t incy)
  {
    BLAS_DEBUG_LOG;

    cblas_ccopy(n, x, incx, y, incy);
  }

  inline void
  copy(const std::size_t n,
       const std::complex<double> *x,
       const std::size_t incx,
       std::complex<double> *y,
       const std::size_t incy)
  {
    BLAS_DEBUG_LOG;

    cblas_zcopy(n, x, incx, y, incy);
  }

  /////////////
  // Level 2 //
  /////////////
  //                 options            dim   b-width scalar matrix  vector   scalar vector   prefixes
  //
  // - [X] : _GEMV (        TRANS,      M, N,         ALPHA, A, LDA, X, INCX, BETA,  Y, INCY ) S, D, C, Z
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

  // Xtrmv: y=α.M.x, M triangular
  //================
  //
  inline void
  trmv(const enum CBLAS_ORDER order,
       const enum CBLAS_UPLO uplo,
       const enum CBLAS_TRANSPOSE trans,
       const enum CBLAS_DIAG diag,
       const std::size_t n,
       const float *a,
       const std::size_t lda,
       float *x,
       const std::size_t incx)
  {
    BLAS_DEBUG_LOG;

    cblas_strmv(order, uplo, trans, diag, n, a, lda, x, incx);
  }
  inline void
  trmv(const enum CBLAS_ORDER order,
       const enum CBLAS_UPLO uplo,
       const enum CBLAS_TRANSPOSE trans,
       const enum CBLAS_DIAG diag,
       const std::size_t n,
       const double *a,
       const std::size_t lda,
       double *x,
       const std::size_t incx)
  {
    BLAS_DEBUG_LOG;

    cblas_dtrmv(order, uplo, trans, diag, n, a, lda, x, incx);
  }
  inline void
  trmv(const enum CBLAS_ORDER order,
       const enum CBLAS_UPLO uplo,
       const enum CBLAS_TRANSPOSE trans,
       const enum CBLAS_DIAG diag,
       const std::size_t n,
       const std::complex<float> *a,
       const std::size_t lda,
       std::complex<float> *x,
       const std::size_t incx)
  {
    BLAS_DEBUG_LOG;

    cblas_ctrmv(order, uplo, trans, diag, n, a, lda, x, incx);
  }
  inline void
  trmv(const enum CBLAS_ORDER order,
       const enum CBLAS_UPLO uplo,
       const enum CBLAS_TRANSPOSE trans,
       const enum CBLAS_DIAG diag,
       const std::size_t n,
       const std::complex<double> *a,
       const std::size_t lda,
       std::complex<double> *x,
       const std::size_t incx)
  {
    BLAS_DEBUG_LOG;

    cblas_ztrmv(order, uplo, trans, diag, n, a, lda, x, incx);
  }

  // Xtrsv: y=α.inverse(M).x, M triangular
  //================
  //
  inline void
  trsv(const enum CBLAS_ORDER order,
       const enum CBLAS_UPLO uplo,
       const enum CBLAS_TRANSPOSE trans,
       const enum CBLAS_DIAG diag,
       const std::size_t n,
       const float *a,
       const std::size_t lda,
       float *x,
       const std::size_t incx)
  {
    BLAS_DEBUG_LOG;

    cblas_strsv(order, uplo, trans, diag, n, a, lda, x, incx);
  }
  inline void
  trsv(const enum CBLAS_ORDER order,
       const enum CBLAS_UPLO uplo,
       const enum CBLAS_TRANSPOSE trans,
       const enum CBLAS_DIAG diag,
       const std::size_t n,
       const double *a,
       const std::size_t lda,
       double *x,
       const std::size_t incx)
  {
    BLAS_DEBUG_LOG;

    cblas_dtrsv(order, uplo, trans, diag, n, a, lda, x, incx);
  }
  inline void
  trsv(const enum CBLAS_ORDER order,
       const enum CBLAS_UPLO uplo,
       const enum CBLAS_TRANSPOSE trans,
       const enum CBLAS_DIAG diag,
       const std::size_t n,
       const std::complex<float> *a,
       const std::size_t lda,
       std::complex<float> *x,
       const std::size_t incx)
  {
    BLAS_DEBUG_LOG;

    cblas_ctrsv(order, uplo, trans, diag, n, a, lda, x, incx);
  }
  inline void
  trsv(const enum CBLAS_ORDER order,
       const enum CBLAS_UPLO uplo,
       const enum CBLAS_TRANSPOSE trans,
       const enum CBLAS_DIAG diag,
       const std::size_t n,
       const std::complex<double> *a,
       const std::size_t lda,
       std::complex<double> *x,
       const std::size_t incx)
  {
    BLAS_DEBUG_LOG;

    cblas_ztrsv(order, uplo, trans, diag, n, a, lda, x, incx);
  }

  // Xsymv: y=α.M.x+βy, M symmetric
  //================
  // CAVEAT: blas only provides float, double
  //
  inline void
  symv(const enum CBLAS_ORDER order,
       const enum CBLAS_UPLO uplo,
       const std::size_t n,
       const float alpha,
       const float *a,
       const std::size_t lda,
       const float *x,
       const std::size_t incx,
       const float beta,
       float *y,
       const std::size_t incy)
  {
    BLAS_DEBUG_LOG;

    cblas_ssymv(order, uplo, n, alpha, a, lda, x, incx, beta, y, incy);
  }
  inline void
  symv(const enum CBLAS_ORDER order,
       const enum CBLAS_UPLO uplo,
       const std::size_t n,
       const double alpha,
       const double *a,
       const std::size_t lda,
       const double *x,
       const std::size_t incx,
       const double beta,
       double *y,
       const std::size_t incy)
  {
    BLAS_DEBUG_LOG;

    cblas_dsymv(order, uplo, n, alpha, a, lda, x, incx, beta, y, incy);
  }

  // Xgemv: y=α.M.x+βy
  //================
  //
  inline void
  gemv(const enum CBLAS_ORDER order,
       const enum CBLAS_TRANSPOSE trans,
       const std::size_t m,
       const std::size_t n,
       const float alpha,
       const float *a,
       const std::size_t lda,
       const float *x,
       const std::size_t incx,
       const float beta,
       float *y,
       const std::size_t incy)
  {
    BLAS_DEBUG_LOG;

    cblas_sgemv(order, trans, m, n, alpha, a, lda, x, incx, beta, y, incy);
  }
  inline void
  gemv(const enum CBLAS_ORDER order,
       const enum CBLAS_TRANSPOSE trans,
       const std::size_t m,
       const std::size_t n,
       const double alpha,
       const double *a,
       const std::size_t lda,
       const double *x,
       const std::size_t incx,
       const double beta,
       double *y,
       const std::size_t incy)
  {
    BLAS_DEBUG_LOG;

    cblas_dgemv(order, trans, m, n, alpha, a, lda, x, incx, beta, y, incy);
  }
  inline void
  gemv(const enum CBLAS_ORDER order,
       const enum CBLAS_TRANSPOSE trans,
       const std::size_t m,
       const std::size_t n,
       const std::complex<float> &alpha,
       const std::complex<float> *a,
       const std::size_t lda,
       const std::complex<float> *x,
       const std::size_t incx,
       const std::complex<float> &beta,
       std::complex<float> *y,
       const std::size_t incy)
  {
    BLAS_DEBUG_LOG;

    cblas_cgemv(order, trans, m, n, &alpha, a, lda, x, incx, &beta, y, incy);
  }
  inline void
  gemv(const enum CBLAS_ORDER order,
       const enum CBLAS_TRANSPOSE trans,
       const std::size_t m,
       const std::size_t n,
       const std::complex<double> &alpha,
       const std::complex<double> *a,
       const std::size_t lda,
       const std::complex<double> *x,
       const std::size_t incx,
       const std::complex<double> &beta,
       std::complex<double> *y,
       const std::size_t incy)
  {
    BLAS_DEBUG_LOG;

    cblas_zgemv(order, trans, m, n, &alpha, a, lda, x, incx, &beta, y, incy);
  }

  /////////////
  // Level 3 //
  /////////////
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

  //==== _gemm ====
  //

  inline void
  gemm(const enum CBLAS_ORDER Order,
       const enum CBLAS_TRANSPOSE TransA,
       const enum CBLAS_TRANSPOSE TransB,
       const std::size_t M,
       const std::size_t N,
       const std::size_t K,
       const float alpha,
       const float *A,
       const std::size_t lda,
       const float *B,
       const std::size_t ldb,
       const float beta,
       float *C,
       const std::size_t ldc)
  {
    BLAS_DEBUG_LOG;

    cblas_sgemm(Order, TransA, TransB, M, N, K, alpha, A, lda, B, ldb, beta, C, ldc);
  }

  inline void
  gemm(const enum CBLAS_ORDER Order,
       const enum CBLAS_TRANSPOSE TransA,
       const enum CBLAS_TRANSPOSE TransB,
       const std::size_t M,
       const std::size_t N,
       const std::size_t K,
       const double alpha,
       const double *A,
       const std::size_t lda,
       const double *B,
       const std::size_t ldb,
       const double beta,
       double *C,
       const std::size_t ldc)
  {
    BLAS_DEBUG_LOG;

    cblas_dgemm(Order, TransA, TransB, M, N, K, alpha, A, lda, B, ldb, beta, C, ldc);
  }

  inline void
  gemm(const enum CBLAS_ORDER Order,
       const enum CBLAS_TRANSPOSE TransA,
       const enum CBLAS_TRANSPOSE TransB,
       const std::size_t M,
       const std::size_t N,
       const std::size_t K,
       const std::complex<float> &alpha,
       const std::complex<float> *A,
       const std::size_t lda,
       const std::complex<float> *B,
       const std::size_t ldb,
       const std::complex<float> &beta,
       std::complex<float> *C,
       const std::size_t ldc)
  {
    BLAS_DEBUG_LOG;

    cblas_cgemm(Order, TransA, TransB, M, N, K, &alpha, A, lda, B, ldb, &beta, C, ldc);
  }

  inline void
  gemm(const enum CBLAS_ORDER Order,
       const enum CBLAS_TRANSPOSE TransA,
       const enum CBLAS_TRANSPOSE TransB,
       const std::size_t M,
       const std::size_t N,
       const std::size_t K,
       const std::complex<double> &alpha,
       const std::complex<double> *A,
       const std::size_t lda,
       const std::complex<double> *B,
       const std::size_t ldb,
       const std::complex<double> &beta,
       std::complex<double> *C,
       const std::size_t ldc)
  {
    BLAS_DEBUG_LOG;

    cblas_zgemm(Order, TransA, TransB, M, N, K, &alpha, A, lda, B, ldb, &beta, C, ldc);
  }

  //==== Xsyrk ====
  //
  // C := alpha*A*A' + beta*C,
  // or
  // C := alpha*A'*A + beta*C,
  //
  inline void
  syrk(const enum CBLAS_ORDER Order,
       const enum CBLAS_UPLO Uplo,
       const enum CBLAS_TRANSPOSE Trans,
       const std::size_t N,
       const std::size_t K,
       const float alpha,
       const float *A,
       const std::size_t lda,
       const float beta,
       float *C,
       const std::size_t ldc)
  {
    BLAS_DEBUG_LOG;

    cblas_ssyrk(Order, Uplo, Trans, N, K, alpha, A, lda, beta, C, ldc);
  }
  inline void
  syrk(const enum CBLAS_ORDER Order,
       const enum CBLAS_UPLO Uplo,
       const enum CBLAS_TRANSPOSE Trans,
       const std::size_t N,
       const std::size_t K,
       const double alpha,
       const double *A,
       const std::size_t lda,
       const double beta,
       double *C,
       const std::size_t ldc)
  {
    BLAS_DEBUG_LOG;

    cblas_dsyrk(Order, Uplo, Trans, N, K, alpha, A, lda, beta, C, ldc);
  }
  inline void
  syrk(const enum CBLAS_ORDER Order,
       const enum CBLAS_UPLO Uplo,
       const enum CBLAS_TRANSPOSE Trans,
       const std::size_t N,
       const std::size_t K,
       const std::complex<float> &alpha,
       const std::complex<float> *A,
       const std::size_t lda,
       const std::complex<float> &beta,
       std::complex<float> *C,
       const std::size_t ldc)
  {
    BLAS_DEBUG_LOG;

    cblas_csyrk(Order, Uplo, Trans, N, K, &alpha, A, lda, &beta, C, ldc);
  }
  inline void
  syrk(const enum CBLAS_ORDER Order,
       const enum CBLAS_UPLO Uplo,
       const enum CBLAS_TRANSPOSE Trans,
       const std::size_t N,
       const std::size_t K,
       const std::complex<double> &alpha,
       const std::complex<double> *A,
       const std::size_t lda,
       const std::complex<double> &beta,
       std::complex<double> *C,
       const std::size_t ldc)
  {
    BLAS_DEBUG_LOG;

    cblas_zsyrk(Order, Uplo, Trans, N, K, &alpha, A, lda, &beta, C, ldc);
  }

  // Xaxpy: y=α.x+y
  //================
  //
  inline void
  axpy(const std::size_t n,
       const float alpha,
       const float *x,
       const std::size_t incx,
       float *y,
       const std::size_t incy)
  {
    BLAS_DEBUG_LOG;

    cblas_saxpy(n, alpha, x, incx, y, incy);
  }
  inline void
  axpy(const std::size_t n,
       const double alpha,
       const double *x,
       const std::size_t incx,
       double *y,
       const std::size_t incy)
  {
    BLAS_DEBUG_LOG;

    cblas_daxpy(n, alpha, x, incx, y, incy);
  }
  inline void
  axpy(const std::size_t n,
       const std::complex<float> &alpha,
       const std::complex<float> *x,
       const std::size_t incx,
       std::complex<float> *y,
       const std::size_t incy)
  {
    BLAS_DEBUG_LOG;

    cblas_caxpy(n, &alpha, x, incx, y, incy);
  }
  inline void
  axpy(const std::size_t n,
       const std::complex<double> &alpha,
       const std::complex<double> *x,
       const std::size_t incx,
       std::complex<double> *y,
       const std::size_t incy)
  {
    BLAS_DEBUG_LOG;

    cblas_zaxpy(n, &alpha, x, incx, y, incy);
  }

  // I_amax: index of the largest |re|+|im|
  //================
  //
  inline std::size_t
  iamax(const std::size_t n, const float *x, const std::size_t incx)
  {
    BLAS_DEBUG_LOG;

    return cblas_isamax(n, x, incx);
  }
  inline std::size_t
  iamax(const std::size_t n, const double *x, const std::size_t incx)
  {
    BLAS_DEBUG_LOG;

    return cblas_idamax(n, x, incx);
  }
  inline std::size_t
  iamax(const std::size_t n, const std::complex<float> *x, const std::size_t incx)
  {
    BLAS_DEBUG_LOG;

    return cblas_icamax(n, x, incx);
  }
  inline std::size_t
  iamax(const std::size_t n, const std::complex<double> *x, const std::size_t incx)
  {
    BLAS_DEBUG_LOG;

    return cblas_izamax(n, x, incx);
  }

  // Xhemv: y=α.M.x+β.y, M hermitian
  //================
  //
  inline void
  hemv(const enum CBLAS_ORDER order,
       const enum CBLAS_UPLO uplo,
       const std::size_t n,
       const std::complex<float> &alpha,
       const std::complex<float> *a,
       const std::size_t lda,
       const std::complex<float> *x,
       const std::size_t incx,
       const std::complex<float> &beta,
       std::complex<float> *y,
       const std::size_t incy)
  {
    BLAS_DEBUG_LOG;

    cblas_chemv(order, uplo, n, &alpha, a, lda, x, incx, &beta, y, incy);
  }
  inline void
  hemv(const enum CBLAS_ORDER order,
       const enum CBLAS_UPLO uplo,
       const std::size_t n,
       const std::complex<double> &alpha,
       const std::complex<double> *a,
       const std::size_t lda,
       const std::complex<double> *x,
       const std::size_t incx,
       const std::complex<double> &beta,
       std::complex<double> *y,
       const std::size_t incy)
  {
    BLAS_DEBUG_LOG;

    cblas_zhemv(order, uplo, n, &alpha, a, lda, x, incx, &beta, y, incy);
  }

  // Xsymm: C=α.A.B+β.C (side = left) or C=α.B.A+β.C (side = right),
  // A symmetric
  //================
  //
  inline void
  symm(const enum CBLAS_ORDER order,
       const enum CBLAS_SIDE side,
       const enum CBLAS_UPLO uplo,
       const std::size_t m,
       const std::size_t n,
       const float alpha,
       const float *a,
       const std::size_t lda,
       const float *b,
       const std::size_t ldb,
       const float beta,
       float *c,
       const std::size_t ldc)
  {
    BLAS_DEBUG_LOG;

    cblas_ssymm(order, side, uplo, m, n, alpha, a, lda, b, ldb, beta, c, ldc);
  }
  inline void
  symm(const enum CBLAS_ORDER order,
       const enum CBLAS_SIDE side,
       const enum CBLAS_UPLO uplo,
       const std::size_t m,
       const std::size_t n,
       const double alpha,
       const double *a,
       const std::size_t lda,
       const double *b,
       const std::size_t ldb,
       const double beta,
       double *c,
       const std::size_t ldc)
  {
    BLAS_DEBUG_LOG;

    cblas_dsymm(order, side, uplo, m, n, alpha, a, lda, b, ldb, beta, c, ldc);
  }
  inline void
  symm(const enum CBLAS_ORDER order,
       const enum CBLAS_SIDE side,
       const enum CBLAS_UPLO uplo,
       const std::size_t m,
       const std::size_t n,
       const std::complex<float> &alpha,
       const std::complex<float> *a,
       const std::size_t lda,
       const std::complex<float> *b,
       const std::size_t ldb,
       const std::complex<float> &beta,
       std::complex<float> *c,
       const std::size_t ldc)
  {
    BLAS_DEBUG_LOG;

    cblas_csymm(order, side, uplo, m, n, &alpha, a, lda, b, ldb, &beta, c, ldc);
  }
  inline void
  symm(const enum CBLAS_ORDER order,
       const enum CBLAS_SIDE side,
       const enum CBLAS_UPLO uplo,
       const std::size_t m,
       const std::size_t n,
       const std::complex<double> &alpha,
       const std::complex<double> *a,
       const std::size_t lda,
       const std::complex<double> *b,
       const std::size_t ldb,
       const std::complex<double> &beta,
       std::complex<double> *c,
       const std::size_t ldc)
  {
    BLAS_DEBUG_LOG;

    cblas_zsymm(order, side, uplo, m, n, &alpha, a, lda, b, ldb, &beta, c, ldc);
  }

  // Xhemm: C=α.A.B+β.C (side = left) or C=α.B.A+β.C (side = right),
  // A hermitian
  //================
  //
  inline void
  hemm(const enum CBLAS_ORDER order,
       const enum CBLAS_SIDE side,
       const enum CBLAS_UPLO uplo,
       const std::size_t m,
       const std::size_t n,
       const std::complex<float> &alpha,
       const std::complex<float> *a,
       const std::size_t lda,
       const std::complex<float> *b,
       const std::size_t ldb,
       const std::complex<float> &beta,
       std::complex<float> *c,
       const std::size_t ldc)
  {
    BLAS_DEBUG_LOG;

    cblas_chemm(order, side, uplo, m, n, &alpha, a, lda, b, ldb, &beta, c, ldc);
  }
  inline void
  hemm(const enum CBLAS_ORDER order,
       const enum CBLAS_SIDE side,
       const enum CBLAS_UPLO uplo,
       const std::size_t m,
       const std::size_t n,
       const std::complex<double> &alpha,
       const std::complex<double> *a,
       const std::size_t lda,
       const std::complex<double> *b,
       const std::size_t ldb,
       const std::complex<double> &beta,
       std::complex<double> *c,
       const std::size_t ldc)
  {
    BLAS_DEBUG_LOG;

    cblas_zhemm(order, side, uplo, m, n, &alpha, a, lda, b, ldb, &beta, c, ldc);
  }

  // Xherk: C=α.A.A^h+β.C or C=α.A^h.A+β.C, C hermitian, α and β real
  //================
  //
  inline void
  herk(const enum CBLAS_ORDER order,
       const enum CBLAS_UPLO uplo,
       const enum CBLAS_TRANSPOSE trans,
       const std::size_t n,
       const std::size_t k,
       const float alpha,
       const std::complex<float> *a,
       const std::size_t lda,
       const float beta,
       std::complex<float> *c,
       const std::size_t ldc)
  {
    BLAS_DEBUG_LOG;

    cblas_cherk(order, uplo, trans, n, k, alpha, a, lda, beta, c, ldc);
  }
  inline void
  herk(const enum CBLAS_ORDER order,
       const enum CBLAS_UPLO uplo,
       const enum CBLAS_TRANSPOSE trans,
       const std::size_t n,
       const std::size_t k,
       const double alpha,
       const std::complex<double> *a,
       const std::size_t lda,
       const double beta,
       std::complex<double> *c,
       const std::size_t ldc)
  {
    BLAS_DEBUG_LOG;

    cblas_zherk(order, uplo, trans, n, k, alpha, a, lda, beta, c, ldc);
  }

  // Xtrmm: B=α.op(A).B (side = left) or B=α.B.op(A) (side = right), A triangular
  //================
  //
  inline void
  trmm(const enum CBLAS_ORDER order,
       const enum CBLAS_SIDE side,
       const enum CBLAS_UPLO uplo,
       const enum CBLAS_TRANSPOSE trans,
       const enum CBLAS_DIAG diag,
       const std::size_t m,
       const std::size_t n,
       const float alpha,
       const float *a,
       const std::size_t lda,
       float *b,
       const std::size_t ldb)
  {
    BLAS_DEBUG_LOG;

    cblas_strmm(order, side, uplo, trans, diag, m, n, alpha, a, lda, b, ldb);
  }
  inline void
  trmm(const enum CBLAS_ORDER order,
       const enum CBLAS_SIDE side,
       const enum CBLAS_UPLO uplo,
       const enum CBLAS_TRANSPOSE trans,
       const enum CBLAS_DIAG diag,
       const std::size_t m,
       const std::size_t n,
       const double alpha,
       const double *a,
       const std::size_t lda,
       double *b,
       const std::size_t ldb)
  {
    BLAS_DEBUG_LOG;

    cblas_dtrmm(order, side, uplo, trans, diag, m, n, alpha, a, lda, b, ldb);
  }
  inline void
  trmm(const enum CBLAS_ORDER order,
       const enum CBLAS_SIDE side,
       const enum CBLAS_UPLO uplo,
       const enum CBLAS_TRANSPOSE trans,
       const enum CBLAS_DIAG diag,
       const std::size_t m,
       const std::size_t n,
       const std::complex<float> &alpha,
       const std::complex<float> *a,
       const std::size_t lda,
       std::complex<float> *b,
       const std::size_t ldb)
  {
    BLAS_DEBUG_LOG;

    cblas_ctrmm(order, side, uplo, trans, diag, m, n, &alpha, a, lda, b, ldb);
  }
  inline void
  trmm(const enum CBLAS_ORDER order,
       const enum CBLAS_SIDE side,
       const enum CBLAS_UPLO uplo,
       const enum CBLAS_TRANSPOSE trans,
       const enum CBLAS_DIAG diag,
       const std::size_t m,
       const std::size_t n,
       const std::complex<double> &alpha,
       const std::complex<double> *a,
       const std::size_t lda,
       std::complex<double> *b,
       const std::size_t ldb)
  {
    BLAS_DEBUG_LOG;

    cblas_ztrmm(order, side, uplo, trans, diag, m, n, &alpha, a, lda, b, ldb);
  }

  // Xtrsm: B=α.op(A)^-1.B (side = left) or B=α.B.op(A)^-1 (side = right), A triangular
  //================
  //
  inline void
  trsm(const enum CBLAS_ORDER order,
       const enum CBLAS_SIDE side,
       const enum CBLAS_UPLO uplo,
       const enum CBLAS_TRANSPOSE trans,
       const enum CBLAS_DIAG diag,
       const std::size_t m,
       const std::size_t n,
       const float alpha,
       const float *a,
       const std::size_t lda,
       float *b,
       const std::size_t ldb)
  {
    BLAS_DEBUG_LOG;

    cblas_strsm(order, side, uplo, trans, diag, m, n, alpha, a, lda, b, ldb);
  }
  inline void
  trsm(const enum CBLAS_ORDER order,
       const enum CBLAS_SIDE side,
       const enum CBLAS_UPLO uplo,
       const enum CBLAS_TRANSPOSE trans,
       const enum CBLAS_DIAG diag,
       const std::size_t m,
       const std::size_t n,
       const double alpha,
       const double *a,
       const std::size_t lda,
       double *b,
       const std::size_t ldb)
  {
    BLAS_DEBUG_LOG;

    cblas_dtrsm(order, side, uplo, trans, diag, m, n, alpha, a, lda, b, ldb);
  }
  inline void
  trsm(const enum CBLAS_ORDER order,
       const enum CBLAS_SIDE side,
       const enum CBLAS_UPLO uplo,
       const enum CBLAS_TRANSPOSE trans,
       const enum CBLAS_DIAG diag,
       const std::size_t m,
       const std::size_t n,
       const std::complex<float> &alpha,
       const std::complex<float> *a,
       const std::size_t lda,
       std::complex<float> *b,
       const std::size_t ldb)
  {
    BLAS_DEBUG_LOG;

    cblas_ctrsm(order, side, uplo, trans, diag, m, n, &alpha, a, lda, b, ldb);
  }
  inline void
  trsm(const enum CBLAS_ORDER order,
       const enum CBLAS_SIDE side,
       const enum CBLAS_UPLO uplo,
       const enum CBLAS_TRANSPOSE trans,
       const enum CBLAS_DIAG diag,
       const std::size_t m,
       const std::size_t n,
       const std::complex<double> &alpha,
       const std::complex<double> *a,
       const std::size_t lda,
       std::complex<double> *b,
       const std::size_t ldb)
  {
    BLAS_DEBUG_LOG;

    cblas_ztrsm(order, side, uplo, trans, diag, m, n, &alpha, a, lda, b, ldb);
  }

  // Xger: A=α.x.y^t+A (ger, geru) or A=α.x.y^h+A (gerc)
  //================
  //
  inline void
  ger(const enum CBLAS_ORDER order,
       const std::size_t m,
       const std::size_t n,
       const float alpha,
       const float *x,
       const std::size_t incx,
       const float *y,
       const std::size_t incy,
       float *a,
       const std::size_t lda)
  {
    BLAS_DEBUG_LOG;

    cblas_sger(order, m, n, alpha, x, incx, y, incy, a, lda);
  }
  inline void
  ger(const enum CBLAS_ORDER order,
       const std::size_t m,
       const std::size_t n,
       const double alpha,
       const double *x,
       const std::size_t incx,
       const double *y,
       const std::size_t incy,
       double *a,
       const std::size_t lda)
  {
    BLAS_DEBUG_LOG;

    cblas_dger(order, m, n, alpha, x, incx, y, incy, a, lda);
  }
  inline void
  geru(const enum CBLAS_ORDER order,
       const std::size_t m,
       const std::size_t n,
       const std::complex<float> &alpha,
       const std::complex<float> *x,
       const std::size_t incx,
       const std::complex<float> *y,
       const std::size_t incy,
       std::complex<float> *a,
       const std::size_t lda)
  {
    BLAS_DEBUG_LOG;

    cblas_cgeru(order, m, n, &alpha, x, incx, y, incy, a, lda);
  }
  inline void
  gerc(const enum CBLAS_ORDER order,
       const std::size_t m,
       const std::size_t n,
       const std::complex<float> &alpha,
       const std::complex<float> *x,
       const std::size_t incx,
       const std::complex<float> *y,
       const std::size_t incy,
       std::complex<float> *a,
       const std::size_t lda)
  {
    BLAS_DEBUG_LOG;

    cblas_cgerc(order, m, n, &alpha, x, incx, y, incy, a, lda);
  }
  inline void
  geru(const enum CBLAS_ORDER order,
       const std::size_t m,
       const std::size_t n,
       const std::complex<double> &alpha,
       const std::complex<double> *x,
       const std::size_t incx,
       const std::complex<double> *y,
       const std::size_t incy,
       std::complex<double> *a,
       const std::size_t lda)
  {
    BLAS_DEBUG_LOG;

    cblas_zgeru(order, m, n, &alpha, x, incx, y, incy, a, lda);
  }
  inline void
  gerc(const enum CBLAS_ORDER order,
       const std::size_t m,
       const std::size_t n,
       const std::complex<double> &alpha,
       const std::complex<double> *x,
       const std::size_t incx,
       const std::complex<double> *y,
       const std::size_t incy,
       std::complex<double> *a,
       const std::size_t lda)
  {
    BLAS_DEBUG_LOG;

    cblas_zgerc(order, m, n, &alpha, x, incx, y, incy, a, lda);
  }

  // Xsyr: A=α.x.x^t+A, Xher: A=α.x.x^h+A (α real), one triangle of A
  //================
  //
  inline void
  syr(const enum CBLAS_ORDER order,
      const enum CBLAS_UPLO uplo,
      const std::size_t n,
      const float alpha,
      const float *x,
      const std::size_t incx,
      float *a,
      const std::size_t lda)
  {
    BLAS_DEBUG_LOG;

    cblas_ssyr(order, uplo, n, alpha, x, incx, a, lda);
  }
  inline void
  syr(const enum CBLAS_ORDER order,
      const enum CBLAS_UPLO uplo,
      const std::size_t n,
      const double alpha,
      const double *x,
      const std::size_t incx,
      double *a,
      const std::size_t lda)
  {
    BLAS_DEBUG_LOG;

    cblas_dsyr(order, uplo, n, alpha, x, incx, a, lda);
  }
  inline void
  her(const enum CBLAS_ORDER order,
      const enum CBLAS_UPLO uplo,
      const std::size_t n,
      const float alpha,
      const std::complex<float> *x,
      const std::size_t incx,
      std::complex<float> *a,
      const std::size_t lda)
  {
    BLAS_DEBUG_LOG;

    cblas_cher(order, uplo, n, alpha, x, incx, a, lda);
  }
  inline void
  her(const enum CBLAS_ORDER order,
      const enum CBLAS_UPLO uplo,
      const std::size_t n,
      const double alpha,
      const std::complex<double> *x,
      const std::size_t incx,
      std::complex<double> *a,
      const std::size_t lda)
  {
    BLAS_DEBUG_LOG;

    cblas_zher(order, uplo, n, alpha, x, incx, a, lda);
  }
}  // namespace LinearAlgebra::Blas
