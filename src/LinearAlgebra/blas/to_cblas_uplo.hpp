// Role:
// - To_CBlas_UpLo_v: convert a Matrix_Unary_Op_Enum into a CBLAS_UPLOW compatible value
// - Support_CBlas_UpLow_v: compile-time if this conversion is possible
//
#pragma once

#include "LinearAlgebra/blas/blas_config.hpp"

#if !(HAS_BLAS)
#error
#endif

#include "LinearAlgebra/dense/matrix_crtp_fwd.hpp"
#include "LinearAlgebra/dense/matrix_storage_mask_enum.hpp"
#include "LinearAlgebra/utils/crtp.hpp"

namespace LinearAlgebra
{
  namespace Blas
  {
    template <typename T>
    struct To_CBlas_UpLo;

    //================================================================

    template <>
    struct To_CBlas_UpLo<
        std::integral_constant<Matrix_Storage_Mask_Enum, Matrix_Storage_Mask_Enum::Upper>>
    {
      static constexpr CBLAS_UPLO value = CblasUpper;
    };
    template <>
    struct To_CBlas_UpLo<
        std::integral_constant<Matrix_Storage_Mask_Enum, Matrix_Storage_Mask_Enum::Upper_Strict>>
    {
      static constexpr CBLAS_UPLO value = CblasUpper;
    };

    template <>
    struct To_CBlas_UpLo<
        std::integral_constant<Matrix_Storage_Mask_Enum, Matrix_Storage_Mask_Enum::Lower>>
    {
      static constexpr CBLAS_UPLO value = CblasLower;
    };
    template <>
    struct To_CBlas_UpLo<
        std::integral_constant<Matrix_Storage_Mask_Enum, Matrix_Storage_Mask_Enum::Lower_Strict>>
    {
      static constexpr CBLAS_UPLO value = CblasLower;
    };

    //================================================================
    //
    // Now specializations using Matrix Type
    //
    // Note: the requires-clause makes To_CBlas_UpLo<T> incomplete (hence
    //       Support_CBlas_UpLo_v<T> false) when the
    //       storage mask of the matrix T is not supported.
    //
    template <Crtp_Interface_Of<Dense_Matrix_Crtp> T>
      requires requires { To_CBlas_UpLo<typename T::matrix_storage_mask_type>::value; }
    struct To_CBlas_UpLo<T> : To_CBlas_UpLo<typename T::matrix_storage_mask_type>
    {
    };

    //================================================================
    //
    // Syntactic sugar
    //
    template <typename T>
    constexpr auto To_CBlas_UpLo_v = To_CBlas_UpLo<T>::value;

    template <typename T>
    constexpr bool Support_CBlas_UpLo_v = requires { To_CBlas_UpLo<T>::value; };

  }  // namespace Blas
}  // namespace LinearAlgebra
