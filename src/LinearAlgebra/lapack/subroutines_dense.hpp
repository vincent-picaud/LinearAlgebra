//
// Wraps "subroutines" with dense (vector/matrix) objects
//
#pragma once

// Note: this a quite "abstract" header, hence we include "lapack.hpp"
// and dense vector & matrix headers
//

#include "LinearAlgebra/lapack/is_lapack_supported_scalar.hpp"
#include "LinearAlgebra/lapack/lapack.hpp"
#include "LinearAlgebra/lapack/to_lapack_transpose.hpp"
#include "LinearAlgebra/lapack/to_lapack_uplo.hpp"

#include "LinearAlgebra/dense/matrix.hpp"
#include "LinearAlgebra/dense/vector.hpp"
#include "LinearAlgebra/dense/vector_similar.hpp"

#include "LinearAlgebra/utils/all_same_type.hpp"
#include "LinearAlgebra/utils/element_type.hpp"
#include "LinearAlgebra/utils/sfinae_vmt_helpers.hpp"

#include <algorithm>
#include <cassert>
#include <concepts>

namespace LinearAlgebra::Lapack
{
  //////////////////////////////////////////////////////////////////
  // Constraints
  //////////////////////////////////////////////////////////////////
  //
  // The Lapack subroutines wrapped here (gels, potrf, potrs, posv)
  // exist with the S, D, C, Z prefixes and modify their arguments
  // in place: the dense objects share the same element type, which
  // is a Lapack scalar, and are writable.
  //
  template <typename... IMPL>
  concept Lapack_Same_Element_Type = All_Same_Type_v<Element_Type_t<IMPL>...>;

  template <typename IMPL>
  concept Lapack_Scalar = Is_Lapack_Supported_Scalar_v<Element_Type_t<IMPL>>;

  template <typename IMPL>
  concept Lapack_Writable = requires(IMPL& x) {
    { x.data() } -> std::same_as<Element_Type_t<IMPL>*>;
  };

  template <typename... IMPL>
  concept Lapack_Arguments = Lapack_Same_Element_Type<IMPL...> and (Lapack_Scalar<IMPL> and ...) and
                             (Lapack_Writable<IMPL> and ...);

  // Right hand side B: a vector, or a full matrix
  template <typename IMPL>
  concept Lapack_Right_Hand_Side =
      Crtp_Interface_Of<IMPL, Dense_Vector_Crtp> or Is_Full_Matrix_v<IMPL>;

  // gels: least squares min |op(A) X - B|_2, A a full matrix
  template <Matrix_Unary_Op_Enum OP, typename MA_IMPL, typename B_IMPL>
  concept Lapack_Gels_Arguments =
      Support_Lapack_Transpose_v<OP> and Is_Full_Matrix_v<MA_IMPL> and
      Lapack_Right_Hand_Side<B_IMPL> and Lapack_Arguments<MA_IMPL, B_IMPL>;

  // potrf: Cholesky factorization of a symmetric or hermitian matrix
  // stored in its lower or upper part
  template <typename MA_IMPL>
  concept Lapack_Cholesky_Matrix =
      Support_Lapack_UpLo_v<MA_IMPL> and
      (Is_Symmetric_Matrix_v<MA_IMPL> or Is_Hermitian_Matrix_v<MA_IMPL>) and
      Lapack_Arguments<MA_IMPL>;

  // potrs, posv: A X = B, A a Cholesky matrix
  template <typename MA_IMPL, typename B_IMPL>
  concept Lapack_Cholesky_Solve_Arguments =
      Lapack_Cholesky_Matrix<MA_IMPL> and Lapack_Right_Hand_Side<B_IMPL> and
      Lapack_Arguments<MA_IMPL, B_IMPL>;

  //////////////////////////////////////////////////////////////////
  // gels
  //////////////////////////////////////////////////////////////////
  //
  template <Matrix_Unary_Op_Enum OP, typename MA_IMPL, typename MB_IMPL>
    requires Lapack_Gels_Arguments<OP, MA_IMPL, MB_IMPL>
  [[nodiscard]] lapack_int
  gels(const _matrix_unary_op_t_<OP>, Dense_Matrix_Crtp<MA_IMPL>& A, Dense_Matrix_Crtp<MB_IMPL>& B)
  {
    return Lapack::gels(Lapack::Lapack_Order_Enum::Column_Major,
                        Lapack::To_Lapack_Transpose_v<OP>,
                        A.I_size(),
                        A.J_size(),
                        B.J_size(),
                        A.data(),
                        A.leading_dimension(),
                        B.data(),
                        B.leading_dimension());
  }

  template <Matrix_Unary_Op_Enum OP, typename MA_IMPL, typename VB_IMPL>
    requires Lapack_Gels_Arguments<OP, MA_IMPL, VB_IMPL>
  [[nodiscard]] lapack_int
  gels(const _matrix_unary_op_t_<OP>, Dense_Matrix_Crtp<MA_IMPL>& A, Dense_Vector_Crtp<VB_IMPL>& B)
  {
    // B: right hand side, then solution
    const std::size_t ldb = std::max<std::size_t>({1, A.I_size(), A.J_size()});
    assert(B.size() >= std::max<std::size_t>(A.I_size(), A.J_size()));

    if (B.increment() == 1)
    {
      return Lapack::gels(Lapack::Lapack_Order_Enum::Column_Major,
                          Lapack::To_Lapack_Transpose_v<OP>,
                          A.I_size(),
                          A.J_size(),
                          1,
                          A.data(),
                          A.leading_dimension(),
                          B.data(),
                          ldb);
    }

    // Lapack needs a unit increment: solve in a copy
    auto B_cpy = similar(B);
    B_cpy      = B;
    assert(B_cpy.increment() == 1);

    const lapack_int info = Lapack::gels(Lapack::Lapack_Order_Enum::Column_Major,
                                         Lapack::To_Lapack_Transpose_v<OP>,
                                         A.I_size(),
                                         A.J_size(),
                                         1,
                                         A.data(),
                                         A.leading_dimension(),
                                         B_cpy.data(),
                                         ldb);
    B = B_cpy;  // the solution

    return info;
  }

  //////////////////////////////////////////////////////////////////
  // potrf
  //////////////////////////////////////////////////////////////////
  //
  template <typename IMPL>
    requires Lapack_Cholesky_Matrix<IMPL>
  [[nodiscard]] lapack_int
  potrf(Dense_Matrix_Crtp<IMPL>& M)
  {
    return Lapack::potrf(Lapack::Lapack_Order_Enum::Column_Major,
                         Lapack::To_Lapack_UpLo_v<IMPL>,
                         M.I_size(),
                         M.data(),
                         M.leading_dimension());
  }

  //////////////////////////////////////////////////////////////////
  // potrs & posv
  //////////////////////////////////////////////////////////////////
  //
  //================================================================
  // potrs
  //================================================================

  template <typename MA_IMPL, typename MB_IMPL>
    requires Lapack_Cholesky_Solve_Arguments<MA_IMPL, MB_IMPL>
  [[nodiscard]] lapack_int
  potrs(Dense_Matrix_Crtp<MA_IMPL>& A, Dense_Matrix_Crtp<MB_IMPL>& B)
  {
    return Lapack::potrs(Lapack::Lapack_Order_Enum::Column_Major,
                         Lapack::To_Lapack_UpLo_v<MA_IMPL>,
                         A.I_size(),
                         B.J_size(),
                         A.data(),
                         A.leading_dimension(),
                         B.data(),
                         B.leading_dimension());
  }

  template <typename MA_IMPL, typename VB_IMPL>
    requires Lapack_Cholesky_Solve_Arguments<MA_IMPL, VB_IMPL>
  [[nodiscard]] lapack_int
  potrs(Dense_Matrix_Crtp<MA_IMPL>& A, Dense_Vector_Crtp<VB_IMPL>& B)
  {
    if (B.increment() == 1)
    {
      return Lapack::potrs(Lapack::Lapack_Order_Enum::Column_Major,
                           Lapack::To_Lapack_UpLo_v<MA_IMPL>,
                           A.I_size(),
                           1,
                           A.data(),
                           A.leading_dimension(),
                           B.data(),
                           A.I_size());
    }

    // Lapack needs a unit increment: solve in a copy
    auto B_cpy = similar(B);
    B_cpy      = B;
    assert(B_cpy.increment() == 1);

    const lapack_int info = Lapack::potrs(Lapack::Lapack_Order_Enum::Column_Major,
                                          Lapack::To_Lapack_UpLo_v<MA_IMPL>,
                                          A.I_size(),
                                          1,
                                          A.data(),
                                          A.leading_dimension(),
                                          B_cpy.data(),
                                          A.I_size());
    B = B_cpy;  // the solution

    return info;
  }

  //================================================================
  // posv
  //================================================================

  template <typename MA_IMPL, typename MB_IMPL>
    requires Lapack_Cholesky_Solve_Arguments<MA_IMPL, MB_IMPL>
  [[nodiscard]] lapack_int
  posv(Dense_Matrix_Crtp<MA_IMPL>& A, Dense_Matrix_Crtp<MB_IMPL>& B)
  {
    return Lapack::posv(Lapack::Lapack_Order_Enum::Column_Major,
                        Lapack::To_Lapack_UpLo_v<MA_IMPL>,
                        A.I_size(),
                        B.J_size(),
                        A.data(),
                        A.leading_dimension(),
                        B.data(),
                        B.leading_dimension());
  }

  template <typename MA_IMPL, typename VB_IMPL>
    requires Lapack_Cholesky_Solve_Arguments<MA_IMPL, VB_IMPL>
  [[nodiscard]] lapack_int
  posv(Dense_Matrix_Crtp<MA_IMPL>& A, Dense_Vector_Crtp<VB_IMPL>& B)
  {
    if (B.increment() == 1)
    {
      return Lapack::posv(Lapack::Lapack_Order_Enum::Column_Major,
                          Lapack::To_Lapack_UpLo_v<MA_IMPL>,
                          A.I_size(),
                          1,
                          A.data(),
                          A.leading_dimension(),
                          B.data(),
                          A.I_size());
    }

    // Lapack needs a unit increment: solve in a copy
    auto B_cpy = similar(B);
    B_cpy      = B;
    assert(B_cpy.increment() == 1);

    const lapack_int info = Lapack::posv(Lapack::Lapack_Order_Enum::Column_Major,
                                         Lapack::To_Lapack_UpLo_v<MA_IMPL>,
                                         A.I_size(),
                                         1,
                                         A.data(),
                                         A.leading_dimension(),
                                         B_cpy.data(),
                                         A.I_size());
    B = B_cpy;  // the solution

    return info;
  }
}  // namespace LinearAlgebra::Lapack
