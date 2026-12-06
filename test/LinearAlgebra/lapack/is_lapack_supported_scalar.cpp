#include "LinearAlgebra/lapack/is_lapack_supported_scalar.hpp"

#include <gtest/gtest.h>

using namespace LinearAlgebra::Lapack;

TEST(Is_Lapack_Supported_Scalar, demo)
{
  EXPECT_FALSE((Is_Lapack_Supported_Scalar_v<int>));
  EXPECT_TRUE((Is_Lapack_Supported_Scalar_v<double>));
  EXPECT_TRUE((Is_Lapack_Supported_Scalar_v<std::complex<float>>));
}

TEST(Is_Lapack_Supported_Scalar, real_and_complex)
{
  EXPECT_TRUE((Is_Lapack_Supported_Real_Scalar_v<float>));
  EXPECT_TRUE((Is_Lapack_Supported_Real_Scalar_v<double>));
  EXPECT_FALSE((Is_Lapack_Supported_Real_Scalar_v<std::complex<double>>));
  EXPECT_FALSE((Is_Lapack_Supported_Real_Scalar_v<int>));

  EXPECT_TRUE((Is_Lapack_Supported_Complex_Scalar_v<std::complex<float>>));
  EXPECT_TRUE((Is_Lapack_Supported_Complex_Scalar_v<std::complex<double>>));
  EXPECT_FALSE((Is_Lapack_Supported_Complex_Scalar_v<double>));
  EXPECT_FALSE((Is_Lapack_Supported_Complex_Scalar_v<std::complex<int>>));
}
