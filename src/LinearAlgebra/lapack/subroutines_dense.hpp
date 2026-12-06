//
// Wraps "subroutines" with dense (vector/matrix) objects
//
#pragma once

// Note: this a quite "abstract" header, hence we include "lapack.hpp"
// and dense vector & matrix headers
//

#include "LinearAlgebra/lapack/lapack.hpp"
#include "LinearAlgebra/lapack/to_lapack_transpose.hpp"
#include "LinearAlgebra/lapack/to_lapack_uplo.hpp"

#include "LinearAlgebra/dense/matrix.hpp"
#include "LinearAlgebra/dense/vector.hpp"

//#include "LinearAlgebra/utils/sfinae_vmt_helpers.hpp"

namespace LinearAlgebra::Lapack
{
  //////////////////////////////////////////////////////////////////
  // gels
  //////////////////////////////////////////////////////////////////
  //
  template <Matrix_Unary_Op_Enum OP, typename MA_IMPL, typename MB_IMPL>
    requires(Support_Lapack_Transpose_v<OP>)
  [[nodiscard]] auto
  gels(const _matrix_unary_op_t_<OP>, Dense_Matrix_Crtp<MA_IMPL>& A, Dense_Matrix_Crtp<MB_IMPL>& B)
      -> lapack_int
    requires(requires {
      Lapack::gels(Lapack::Lapack_Order_Enum::Column_Major,
                   Lapack::To_Lapack_Transpose_v<OP>,
                   A.I_size(),
                   A.J_size(),
                   B.J_size(),
                   A.data(),
                   A.leading_dimension(),
                   B.data(),
                   B.leading_dimension());
    } and Is_Full_Matrix_v<MA_IMPL> and Is_Full_Matrix_v<MB_IMPL>)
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
    requires(Support_Lapack_Transpose_v<OP>)
  [[nodiscard]] auto
  gels(const _matrix_unary_op_t_<OP>, Dense_Matrix_Crtp<MA_IMPL>& A, Dense_Vector_Crtp<VB_IMPL>& B)
      -> lapack_int
    requires(requires {
      Lapack::gels(Lapack::Lapack_Order_Enum::Column_Major,
                   Lapack::To_Lapack_Transpose_v<OP>,
                   A.I_size(),
                   A.J_size(),
                   1,
                   A.data(),
                   A.leading_dimension(),
                   B.data(),
                   A.I_size());
    } and Is_Full_Matrix_v<MA_IMPL>)
  {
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
                          A.I_size());
    }

    // Must copy B to have
    auto B_cpy = similar(B);
    B_cpy      = B;
    assert(B_cpy.increment() == 1);

    return Lapack::gels(Lapack::Lapack_Order_Enum::Column_Major,
                        Lapack::To_Lapack_Transpose_v<OP>,
                        A.I_size(),
                        A.J_size(),
                        1,
                        A.data(),
                        A.leading_dimension(),
                        B_cpy.data(),
                        A.I_size());
  }

  //////////////////////////////////////////////////////////////////
  // potrf
  //////////////////////////////////////////////////////////////////
  //
  template <typename IMPL>
    requires(Support_Lapack_UpLo_v<IMPL>)
  [[nodiscard]] auto
  potrf(Dense_Matrix_Crtp<IMPL>& M) -> lapack_int
    requires(requires {
      Lapack::potrf(Lapack::Lapack_Order_Enum::Column_Major,
                    Lapack::To_Lapack_UpLo_v<IMPL>,
                    M.I_size(),
                    M.data(),
                    M.leading_dimension());
    } and (Is_Hermitian_Matrix_v<IMPL> or Is_Symmetric_Matrix_v<IMPL>))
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
    requires(Support_Lapack_UpLo_v<MA_IMPL>)
  [[nodiscard]] auto
  potrs(Dense_Matrix_Crtp<MA_IMPL>& A, Dense_Matrix_Crtp<MB_IMPL>& B) -> lapack_int
    requires(requires {
      Lapack::potrs(Lapack::Lapack_Order_Enum::Column_Major,
                    Lapack::To_Lapack_UpLo_v<MA_IMPL>,
                    A.I_size(),
                    B.J_size(),
                    A.data(),
                    A.leading_dimension(),
                    B.data(),
                    B.leading_dimension());
    } and (Is_Symmetric_Matrix_v<MA_IMPL> or Is_Hermitian_Matrix_v<MA_IMPL>) and
             Is_Full_Matrix_v<MB_IMPL>)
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
    requires(Support_Lapack_UpLo_v<MA_IMPL>)
  [[nodiscard]] auto
  potrs(Dense_Matrix_Crtp<MA_IMPL>& A, Dense_Vector_Crtp<VB_IMPL>& B) -> lapack_int
    requires(requires {
      Lapack::potrs(Lapack::Lapack_Order_Enum::Column_Major,
                    Lapack::To_Lapack_UpLo_v<MA_IMPL>,
                    A.I_size(),
                    1,
                    A.data(),
                    A.leading_dimension(),
                    B.data(),
                    A.I_size());
    } and (Is_Symmetric_Matrix_v<MA_IMPL> or Is_Hermitian_Matrix_v<MA_IMPL>))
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

    // Must copy B to have
    auto B_cpy = similar(B);
    B_cpy      = B;
    assert(B_cpy.increment() == 1);

    return Lapack::potrs(Lapack::Lapack_Order_Enum::Column_Major,
                         Lapack::To_Lapack_UpLo_v<MA_IMPL>,
                         A.I_size(),
                         1,
                         A.data(),
                         A.leading_dimension(),
                         B_cpy.data(),
                         A.I_size());
  }

  //================================================================
  // posv
  //================================================================

  template <typename MA_IMPL, typename MB_IMPL>
    requires(Support_Lapack_UpLo_v<MA_IMPL>)
  [[nodiscard]] auto
  posv(Dense_Matrix_Crtp<MA_IMPL>& A, Dense_Matrix_Crtp<MB_IMPL>& B) -> lapack_int
    requires(requires {
      Lapack::posv(Lapack::Lapack_Order_Enum::Column_Major,
                   Lapack::To_Lapack_UpLo_v<MA_IMPL>,
                   A.I_size(),
                   B.J_size(),
                   A.data(),
                   A.leading_dimension(),
                   B.data(),
                   B.leading_dimension());
    } and (Is_Symmetric_Matrix_v<MA_IMPL> or Is_Hermitian_Matrix_v<MA_IMPL>) and
             Is_Full_Matrix_v<MB_IMPL>)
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
    requires(Support_Lapack_UpLo_v<MA_IMPL>)
  [[nodiscard]] auto
  posv(Dense_Matrix_Crtp<MA_IMPL>& A, Dense_Vector_Crtp<VB_IMPL>& B) -> lapack_int
    requires(requires {
      Lapack::posv(Lapack::Lapack_Order_Enum::Column_Major,
                   Lapack::To_Lapack_UpLo_v<MA_IMPL>,
                   A.I_size(),
                   1,
                   A.data(),
                   A.leading_dimension(),
                   B.data(),
                   A.I_size());
    } and (Is_Symmetric_Matrix_v<MA_IMPL> or Is_Hermitian_Matrix_v<MA_IMPL>))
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

    // Must copy B to have
    auto B_cpy = similar(B);
    B_cpy      = B;
    assert(B_cpy.increment() == 1);

    return Lapack::posv(Lapack::Lapack_Order_Enum::Column_Major,
                        Lapack::To_Lapack_UpLo_v<MA_IMPL>,
                        A.I_size(),
                        1,
                        A.data(),
                        A.leading_dimension(),
                        B_cpy.data(),
                        A.I_size());
  }
}  // namespace LinearAlgebra::Lapack
