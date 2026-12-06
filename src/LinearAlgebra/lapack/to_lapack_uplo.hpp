// Role:
// - To_Lapack_UpLo_v: convert a Matrix_Unary_Op_Enum into a LAPACK_UPLOW compatible value
// - Support_Lapack_UpLow_v: compile-time if this conversion is possible
//
#pragma once

#include "LinearAlgebra/lapack/lapack_config.hpp"

#if !(HAS_LAPACK)
#error
#endif

#include "LinearAlgebra/dense/matrix_crtp.hpp"
#include "LinearAlgebra/dense/matrix_crtp_fwd.hpp"
#include "LinearAlgebra/dense/matrix_storage_mask_enum.hpp"
#include "LinearAlgebra/lapack/lapack_enum.hpp"
#include "LinearAlgebra/utils/crtp.hpp"

namespace LinearAlgebra
{
  namespace Lapack
  {
    template <typename T>
    struct To_Lapack_UpLo;

    template <>
    struct To_Lapack_UpLo<
        std::integral_constant<Matrix_Storage_Mask_Enum, Matrix_Storage_Mask_Enum::Upper>>
    {
      static constexpr Lapack_UpLo_Enum value = Lapack_UpLo_Enum::Up;
    };
    template <>
    struct To_Lapack_UpLo<
        std::integral_constant<Matrix_Storage_Mask_Enum, Matrix_Storage_Mask_Enum::Upper_Strict>>
    {
      static constexpr Lapack_UpLo_Enum value = Lapack_UpLo_Enum::Up;
    };

    template <>
    struct To_Lapack_UpLo<
        std::integral_constant<Matrix_Storage_Mask_Enum, Matrix_Storage_Mask_Enum::Lower>>
    {
      static constexpr Lapack_UpLo_Enum value = Lapack_UpLo_Enum::Low;
    };

    template <>
    struct To_Lapack_UpLo<
        std::integral_constant<Matrix_Storage_Mask_Enum, Matrix_Storage_Mask_Enum::Lower_Strict>>
    {
      static constexpr Lapack_UpLo_Enum value = Lapack_UpLo_Enum::Low;
    };

    //================================================================
    //
    // Now specializations using Matrix Type
    //
    // Note: the requires-clause makes To_Lapack_UpLo<T> incomplete (hence
    //       Support_Lapack_UpLo_v<T> false) when the
    //       storage mask of the matrix T is not supported.
    //
    template <Crtp_Interface_Of<Dense_Matrix_Crtp> T>
      requires requires { To_Lapack_UpLo<typename T::matrix_storage_mask_type>::value; }
    struct To_Lapack_UpLo<T> : To_Lapack_UpLo<typename T::matrix_storage_mask_type>
    {
    };

    //================================================================
    //
    // Syntactic sugar
    //
    template <typename T>
    constexpr auto To_Lapack_UpLo_v = To_Lapack_UpLo<T>::value;

    template <typename T>
    constexpr bool Support_Lapack_UpLo_v = requires { To_Lapack_UpLo<T>::value; };

  }  // namespace Lapack
}  // namespace LinearAlgebra
