#include "LinearAlgebra/dense/matrix_crtp.hpp"
#include "LinearAlgebra/dense/matrix_fwd.hpp"
#include "LinearAlgebra/lapack/subroutines.hpp"
#include "LinearAlgebra/lapack/subroutines_dense.hpp"
#include "LinearAlgebra/lapack/to_lapack_uplo.hpp"

#include "LinearAlgebra/dense/matrix.hpp"
#include "LinearAlgebra/dense/vector.hpp"

#include "LinearAlgebra/utils/sfinae_vmt_helpers.hpp"

#include <gtest/gtest.h>

namespace LinearAlgebra
{
  template <typename MA_IMPL, typename MB_IMPL>
  auto
  posv(Dense_Matrix_Crtp<MA_IMPL>& A, Dense_Matrix_Crtp<MB_IMPL>& B) -> std::enable_if_t<
      //
      // CAVEAT: check if we can use potentially use an incomplete
      //         type Lapack::To_Lapack_UpLo_v<MA_IMPL> instead of
      //         Lapack::Lapack_UpLo_Enum::Low in a SFINEA context.
      //
      Always_True_v<decltype(Lapack::posv(Lapack::Lapack_Order_Enum::Column_Major,  //
                                          Lapack::Lapack_UpLo_Enum::Low,            // <- here
                                          A.I_size(),                               //
                                          B.J_size(),                               //
                                          A.data(),                                 //
                                          A.leading_dimension(),                    //
                                          B.data(),                                 //
                                          B.leading_dimension()))>                  //
                                                                                    //
          and
          //
          (Is_Symmetric_Matrix_v<MA_IMPL> or Is_Hermitian_Matrix_v<MA_IMPL>)
          //
          and
          //
          Is_Full_Matrix_v<MB_IMPL>,
      //
      lapack_int>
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
}

using namespace LinearAlgebra;
using namespace LinearAlgebra::Lapack;

TEST(Posv, sfinae)
{
  Matrix<double> A(5, 5);
  Tiny_Symmetric_Matrix<double, 5> B;

  posv(B, A);

  EXPECT_FALSE(Is_Symmetric_Matrix_v<Vector<double>>);
}

// Right hand side with an increment: the solution is written back
TEST(posv, vector_rhs_with_increment)
{
  Symmetric_Matrix<double> A(2, 2);
  A       = 0;
  A(0, 0) = A(1, 1) = 4;
  std::vector<double> data(4, 8.);
  auto b = create_vector_view(data.data(), 2, 2);

  EXPECT_EQ(Lapack::posv(A, b), 0);  // A now holds its Cholesky factor
  EXPECT_DOUBLE_EQ(b[0], 2);
  EXPECT_DOUBLE_EQ(b[1], 2);

  b = 8;
  EXPECT_EQ(Lapack::potrs(A, b), 0);
  EXPECT_DOUBLE_EQ(b[0], 2);
  EXPECT_DOUBLE_EQ(b[1], 2);
  EXPECT_EQ(data[1], 8);  // between the elements: untouched
}
