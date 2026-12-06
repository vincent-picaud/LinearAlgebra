// A collection of compile-time predicates on dense matrix types
//
// Each predicate exists in two forms: a bool variable Is_XXX_v<T>,
// to use in requires-clauses, and a type trait Is_XXX<T> (kept for
// backward compatibility). Both are false for a type that is not a
// dense matrix.
//
#pragma once

#include "LinearAlgebra/dense/matrix_crtp_fwd.hpp"
#include "LinearAlgebra/dense/vector_crtp_fwd.hpp"

#include "LinearAlgebra/dense/matrix_special_structure_enum.hpp"
#include "LinearAlgebra/dense/matrix_storage_mask_enum.hpp"

#include <type_traits>

namespace LinearAlgebra
{
  //////////////////////////////////////////////////////////////////
  // Generic tests
  //////////////////////////////////////////////////////////////////
  //
  template <typename T, Matrix_Storage_Mask_Enum MASK>
  constexpr bool Has_Matrix_Storage_Mask_v = false;

  template <Crtp_Interface_Of<Dense_Matrix_Crtp> T, Matrix_Storage_Mask_Enum MASK>
  constexpr bool Has_Matrix_Storage_Mask_v<T, MASK> = (T::matrix_storage_mask_type::value == MASK);

  template <typename T, Matrix_Special_Structure_Enum STRUCTURE>
  constexpr bool Has_Matrix_Special_Structure_v = false;

  template <Crtp_Interface_Of<Dense_Matrix_Crtp> T, Matrix_Special_Structure_Enum STRUCTURE>
  constexpr bool Has_Matrix_Special_Structure_v<T, STRUCTURE> =
      (T::matrix_special_structure_type::value == STRUCTURE);

  //////////////////////////////////////////////////////////////////
  // Tests using Matrix_Storage_Mask_Enum
  //////////////////////////////////////////////////////////////////
  //
  template <typename T>
  constexpr bool Is_Upper_Matrix_Storage_v =
      Has_Matrix_Storage_Mask_v<T, Matrix_Storage_Mask_Enum::Upper>;
  template <typename T>
  struct Is_Upper_Matrix_Storage : std::bool_constant<Is_Upper_Matrix_Storage_v<T>>
  {
  };

  template <typename T>
  constexpr bool Is_Upper_Strict_Matrix_Storage_v =
      Has_Matrix_Storage_Mask_v<T, Matrix_Storage_Mask_Enum::Upper_Strict>;
  template <typename T>
  struct Is_Upper_Strict_Matrix_Storage : std::bool_constant<Is_Upper_Strict_Matrix_Storage_v<T>>
  {
  };

  template <typename T>
  constexpr bool Is_Lower_Matrix_Storage_v =
      Has_Matrix_Storage_Mask_v<T, Matrix_Storage_Mask_Enum::Lower>;
  template <typename T>
  struct Is_Lower_Matrix_Storage : std::bool_constant<Is_Lower_Matrix_Storage_v<T>>
  {
  };

  template <typename T>
  constexpr bool Is_Lower_Strict_Matrix_Storage_v =
      Has_Matrix_Storage_Mask_v<T, Matrix_Storage_Mask_Enum::Lower_Strict>;
  template <typename T>
  struct Is_Lower_Strict_Matrix_Storage : std::bool_constant<Is_Lower_Strict_Matrix_Storage_v<T>>
  {
  };

  //////////////////////////////////////////////////////////////////
  // Tests using Matrix_Special_Structure_Enum
  //////////////////////////////////////////////////////////////////
  //
  template <typename T>
  constexpr bool Is_Full_Matrix_v =
      Has_Matrix_Special_Structure_v<T, Matrix_Special_Structure_Enum::None>;
  template <typename T>
  struct Is_Full_Matrix : std::bool_constant<Is_Full_Matrix_v<T>>
  {
  };

  template <typename T>
  constexpr bool Is_Symmetric_Matrix_v =
      Has_Matrix_Special_Structure_v<T, Matrix_Special_Structure_Enum::Symmetric>;
  template <typename T>
  struct Is_Symmetric_Matrix : std::bool_constant<Is_Symmetric_Matrix_v<T>>
  {
  };

  template <typename T>
  constexpr bool Is_Hermitian_Matrix_v =
      Has_Matrix_Special_Structure_v<T, Matrix_Special_Structure_Enum::Hermitian>;
  template <typename T>
  struct Is_Hermitian_Matrix : std::bool_constant<Is_Hermitian_Matrix_v<T>>
  {
  };

  template <typename T>
  constexpr bool Is_Triangular_Matrix_v =
      Has_Matrix_Special_Structure_v<T, Matrix_Special_Structure_Enum::Triangular>;
  template <typename T>
  struct Is_Triangular_Matrix : std::bool_constant<Is_Triangular_Matrix_v<T>>
  {
  };

  template <typename T>
  constexpr bool Is_Unit_Triangular_Matrix_v =
      Has_Matrix_Special_Structure_v<T, Matrix_Special_Structure_Enum::Unit_Triangular>;
  template <typename T>
  struct Is_Unit_Triangular_Matrix : std::bool_constant<Is_Unit_Triangular_Matrix_v<T>>
  {
  };

}  // namespace LinearAlgebra
