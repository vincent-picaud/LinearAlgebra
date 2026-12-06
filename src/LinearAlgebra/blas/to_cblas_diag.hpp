// Role:
//
// - To_CBlas_Diag_v: convert a Matrix_Special_Structure_Enum into a
//        CBLAS_DIAG compatible value
//
// - Support_CBlas_Diag_v: compile-time check if this conversion is
//        possible
//
#pragma once

#include "LinearAlgebra/blas/blas_config.hpp"

#if !(HAS_BLAS)
#error
#endif

#include "LinearAlgebra/dense/matrix_crtp_fwd.hpp"
#include "LinearAlgebra/dense/matrix_special_structure_enum.hpp"
#include "LinearAlgebra/utils/crtp.hpp"

namespace LinearAlgebra
{
  namespace Blas
  {
    template <typename T>
    struct To_CBlas_Diag;

    //================================================================

    template <>
    struct To_CBlas_Diag<std::integral_constant<Matrix_Special_Structure_Enum,
                                                Matrix_Special_Structure_Enum::Triangular>>
    {
      static constexpr CBLAS_DIAG value = CblasNonUnit;
    };
    template <>
    struct To_CBlas_Diag<std::integral_constant<Matrix_Special_Structure_Enum,
                                                Matrix_Special_Structure_Enum::Unit_Triangular>>
    {
      static constexpr CBLAS_DIAG value = CblasUnit;
    };

    //================================================================
    //
    // Now specializations using Matrix Type
    //
    // Note: the requires-clause makes To_CBlas_Diag<T> incomplete (hence
    //       Support_CBlas_Diag_v<T> false) when the
    //       special structure of the matrix T is not supported.
    //
    template <Crtp_Interface_Of<Dense_Matrix_Crtp> T>
      requires requires { To_CBlas_Diag<typename T::matrix_special_structure_type>::value; }
    struct To_CBlas_Diag<T> : To_CBlas_Diag<typename T::matrix_special_structure_type>
    {
    };

    //================================================================
    //
    // Syntactic sugar
    //
    template <typename T>
    constexpr auto To_CBlas_Diag_v = To_CBlas_Diag<T>::value;

    template <typename T>
    constexpr bool Support_CBlas_Diag_v = requires { To_CBlas_Diag<T>::value; };

  }  // namespace Blas
}  // namespace LinearAlgebra
