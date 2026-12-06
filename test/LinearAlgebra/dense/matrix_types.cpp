// Every matrix type alias of matrix_fwd.hpp, dynamic and Tiny: its
// structure, its storage mask, the matching type predicates of
// sfinae_vmt_helpers.hpp, and the elements it really stores.
//
#include "LinearAlgebra/dense/matrix_scan.hpp"
#include "LinearAlgebra/matrix.hpp"
#include "LinearAlgebra/utils/sfinae_vmt_helpers.hpp"
#include "LinearAlgebra/vector.hpp"

#include <gtest/gtest.h>

#include <complex>

using namespace LinearAlgebra;

using S = Matrix_Special_Structure_Enum;
using K = Matrix_Storage_Mask_Enum;

// Macros defined by matrix.hpp and vector.hpp
#ifndef HAS_MATRIX
#error "HAS_MATRIX must be defined by LinearAlgebra/matrix.hpp"
#endif
#ifndef HAS_VECTOR
#error "HAS_VECTOR must be defined by LinearAlgebra/vector.hpp"
#endif

namespace
{
  // Is the element (i, j) stored, according to the mask?
  bool
  is_stored(const K mask, const std::size_t i, const std::size_t j)
  {
    switch (mask)
    {
      case K::None:
        return true;
      case K::Lower:
        return i >= j;
      case K::Lower_Strict:
        return i > j;
      case K::Upper:
        return i <= j;
      case K::Upper_Strict:
        return i < j;
    }
    return false;
  }

  // Checks the structure, the mask, the predicates (both the _v and
  // the struct forms) and the stored elements of a 3x3 matrix M
  template <S STRUCTURE, K MASK, typename MATRIX>
  void
  check_matrix_type(MATRIX& M)
  {
    EXPECT_EQ(MATRIX::matrix_special_structure_type::value, STRUCTURE);
    EXPECT_EQ(MATRIX::matrix_storage_mask_type::value, MASK);

    EXPECT_EQ(Is_Full_Matrix_v<MATRIX>, STRUCTURE == S::None);
    EXPECT_EQ(Is_Symmetric_Matrix_v<MATRIX>, STRUCTURE == S::Symmetric);
    EXPECT_EQ(Is_Hermitian_Matrix_v<MATRIX>, STRUCTURE == S::Hermitian);
    EXPECT_EQ(Is_Triangular_Matrix_v<MATRIX>, STRUCTURE == S::Triangular);
    EXPECT_EQ(Is_Unit_Triangular_Matrix_v<MATRIX>, STRUCTURE == S::Unit_Triangular);

    EXPECT_EQ(Is_Full_Matrix<MATRIX>::value, Is_Full_Matrix_v<MATRIX>);
    EXPECT_EQ(Is_Symmetric_Matrix<MATRIX>::value, Is_Symmetric_Matrix_v<MATRIX>);
    EXPECT_EQ(Is_Hermitian_Matrix<MATRIX>::value, Is_Hermitian_Matrix_v<MATRIX>);
    EXPECT_EQ(Is_Triangular_Matrix<MATRIX>::value, Is_Triangular_Matrix_v<MATRIX>);
    EXPECT_EQ(Is_Unit_Triangular_Matrix<MATRIX>::value, Is_Unit_Triangular_Matrix_v<MATRIX>);

    EXPECT_EQ(Is_Lower_Matrix_Storage_v<MATRIX>, MASK == K::Lower);
    EXPECT_EQ(Is_Lower_Strict_Matrix_Storage_v<MATRIX>, MASK == K::Lower_Strict);
    EXPECT_EQ(Is_Upper_Matrix_Storage_v<MATRIX>, MASK == K::Upper);
    EXPECT_EQ(Is_Upper_Strict_Matrix_Storage_v<MATRIX>, MASK == K::Upper_Strict);

    EXPECT_EQ(Is_Lower_Matrix_Storage<MATRIX>::value, Is_Lower_Matrix_Storage_v<MATRIX>);
    EXPECT_EQ(Is_Lower_Strict_Matrix_Storage<MATRIX>::value,
              Is_Lower_Strict_Matrix_Storage_v<MATRIX>);
    EXPECT_EQ(Is_Upper_Matrix_Storage<MATRIX>::value, Is_Upper_Matrix_Storage_v<MATRIX>);
    EXPECT_EQ(Is_Upper_Strict_Matrix_Storage<MATRIX>::value,
              Is_Upper_Strict_Matrix_Storage_v<MATRIX>);

    EXPECT_EQ(M.I_size(), 3);
    EXPECT_EQ(M.J_size(), 3);

    // scan_indexed visits exactly the stored elements
    std::size_t count = 0;
    M                 = 1;
    scan_indexed(
        [&](const std::size_t i, const std::size_t j, const auto& m)
        {
          EXPECT_TRUE(is_stored(MASK, i, j)) << "i = " << i << ", j = " << j;
          EXPECT_EQ(m, Element_Type_t<MATRIX>(1));
          ++count;
        },
        M);

    std::size_t expected = 0;
    for (std::size_t i = 0; i < 3; ++i)
      for (std::size_t j = 0; j < 3; ++j) expected += is_stored(MASK, i, j);
    EXPECT_EQ(count, expected);
  }
}  // namespace

TEST(Matrix_Types, dynamic)
{
  Matrix<double> full(3, 3);
  Strict_Lower_Triangular_Matrix<double> strict_lower(3, 3);
  Strict_Upper_Triangular_Matrix<double> strict_upper(3, 3);
  Lower_Triangular_Matrix<double> lower(3, 3);
  Upper_Triangular_Matrix<double> upper(3, 3);
  Unit_Lower_Triangular_Matrix<double> unit_lower(3, 3);
  Unit_Upper_Triangular_Matrix<double> unit_upper(3, 3);
  Symmetric_Matrix<double> symmetric(3, 3);
  Hermitian_Matrix<std::complex<double>> hermitian(3, 3);

  check_matrix_type<S::None, K::None>(full);
  check_matrix_type<S::Triangular_Strict, K::Lower_Strict>(strict_lower);
  check_matrix_type<S::Triangular_Strict, K::Upper_Strict>(strict_upper);
  check_matrix_type<S::Triangular, K::Lower>(lower);
  check_matrix_type<S::Triangular, K::Upper>(upper);
  check_matrix_type<S::Unit_Triangular, K::Lower_Strict>(unit_lower);
  check_matrix_type<S::Unit_Triangular, K::Upper_Strict>(unit_upper);
  check_matrix_type<S::Symmetric, K::Lower>(symmetric);
  check_matrix_type<S::Hermitian, K::Lower>(hermitian);
}

TEST(Matrix_Types, tiny)
{
  Tiny_Matrix<double, 3, 3> full;
  Tiny_Strict_Lower_Triangular_Matrix<double, 3, 3> strict_lower;
  Tiny_Strict_Upper_Triangular_Matrix<double, 3, 3> strict_upper;
  Tiny_Lower_Triangular_Matrix<double, 3, 3> lower;
  Tiny_Upper_Triangular_Matrix<double, 3, 3> upper;
  Tiny_Unit_Lower_Triangular_Matrix<double, 3, 3> unit_lower;
  Tiny_Unit_Upper_Triangular_Matrix<double, 3, 3> unit_upper;
  Tiny_Symmetric_Matrix<double, 3> symmetric;
  Tiny_Hermitian_Matrix<std::complex<double>, 3> hermitian;

  static_assert(Has_Static_I_Size_v<decltype(full)> and Has_Static_J_Size_v<decltype(full)>);
  static_assert(Has_Static_I_Size_v<decltype(hermitian)> and
                Has_Static_J_Size_v<decltype(hermitian)>);

  check_matrix_type<S::None, K::None>(full);
  check_matrix_type<S::Triangular_Strict, K::Lower_Strict>(strict_lower);
  check_matrix_type<S::Triangular_Strict, K::Upper_Strict>(strict_upper);
  check_matrix_type<S::Triangular, K::Lower>(lower);
  check_matrix_type<S::Triangular, K::Upper>(upper);
  check_matrix_type<S::Unit_Triangular, K::Lower_Strict>(unit_lower);
  check_matrix_type<S::Unit_Triangular, K::Upper_Strict>(unit_upper);
  check_matrix_type<S::Symmetric, K::Lower>(symmetric);
  check_matrix_type<S::Hermitian, K::Lower>(hermitian);
}

// The generic view of a matrix has dynamic sizes
TEST(Matrix_Types, generic_views)
{
  Tiny_Matrix<int, 3, 3> full;
  Tiny_Symmetric_Matrix<int, 3> symmetric;
  const auto& const_full      = full;
  const auto& const_symmetric = symmetric;

  static_assert(std::is_same_v<decltype(full.as_generic_view()), Generic_Full_Matrix_View<int>>);
  static_assert(
      std::is_same_v<decltype(const_full.as_generic_view()), Generic_Full_Matrix_Const_View<int>>);
  static_assert(
      std::is_same_v<decltype(symmetric.as_generic_view()), Generic_Symmetric_Matrix_View<int>>);
  static_assert(std::is_same_v<decltype(const_symmetric.as_generic_view()),
                               Generic_Symmetric_Matrix_Const_View<int>>);

  // Writes through the view reach the matrix
  full                 = 1;
  auto full_view       = full.as_generic_view();
  full_view(1, 2)      = 5;
  auto symmetric_view  = symmetric.as_generic_view();
  symmetric            = 1;
  symmetric_view(2, 0) = 7;
  EXPECT_EQ(full(1, 2), 5);
  EXPECT_EQ(symmetric(2, 0), 7);
  EXPECT_EQ(const_full.as_generic_view()(1, 2), 5);
  EXPECT_EQ(const_symmetric.as_generic_view()(2, 0), 7);
}
