#include "LinearAlgebra/expr/dimension.hpp"
#include "LinearAlgebra/dense/matrix.hpp"
#include "LinearAlgebra/dense/vector.hpp"

#include <gtest/gtest.h>

using namespace LinearAlgebra;

TEST(Dimension, vector_dimension)
{
  Tiny_Vector<int, 3> V;
  Vector<int> W(2);

  auto V_dim = dimension_predicate(V);
  auto W_dim = dimension_predicate(W);

  EXPECT_TRUE(V_dim);
  EXPECT_TRUE(W_dim);

  EXPECT_EQ(V_dim.size(), 3);
  EXPECT_EQ(W_dim.size(), 2);

  EXPECT_FALSE(V_dim + W_dim);
  EXPECT_TRUE(V_dim + V_dim);
  EXPECT_TRUE(W_dim + W_dim);

  EXPECT_EQ((V_dim + V_dim).size(), 3);
  EXPECT_EQ((W_dim + W_dim).size(), 2);
}

TEST(Dimension, matrix_dimension)
{
  Tiny_Matrix<int, 3, 2> M;
  auto M_dim = dimension_predicate(M);

  EXPECT_EQ(M_dim.I_size(), 3);
  EXPECT_EQ(M_dim.J_size(), 2);

  EXPECT_FALSE(M_dim * M_dim);

  auto Mt_dim = matrix_op(_transConj_, M_dim);

  EXPECT_EQ(Mt_dim.I_size(), 2);
  EXPECT_EQ(Mt_dim.J_size(), 3);

  auto M_Mt_dim = M_dim * Mt_dim;

  EXPECT_TRUE(M_Mt_dim);

  EXPECT_EQ(M_Mt_dim.I_size(), 3);
  EXPECT_EQ(M_Mt_dim.J_size(), 3);

  /////////////////

  auto M_p_Mt_dim = M_dim + Mt_dim;

  EXPECT_FALSE(M_p_Mt_dim);

  auto M_p_M_dim = M_dim + M_dim;

  EXPECT_TRUE(M_p_M_dim);
  EXPECT_EQ(M_p_M_dim.I_size(), 3);
  EXPECT_EQ(M_p_M_dim.J_size(), 2);
}

// The sum keeps the static size of an operand, whatever its position
TEST(Dimension, sum_keeps_static_size)
{
  using static_3 = std::integral_constant<std::size_t, 3>;
  using static_2 = std::integral_constant<std::size_t, 2>;

  Tiny_Vector<int, 3> V;
  Vector<int> W(3);

  auto WV_dim = dimension_predicate(W) + dimension_predicate(V);
  auto VW_dim = dimension_predicate(V) + dimension_predicate(W);
  auto WW_dim = dimension_predicate(W) + dimension_predicate(W);

  static_assert(std::is_same_v<decltype(WV_dim.size()), static_3>);
  static_assert(std::is_same_v<decltype(VW_dim.size()), static_3>);
  static_assert(std::is_same_v<decltype(WW_dim.size()), std::size_t>);
  EXPECT_TRUE(WV_dim);
  EXPECT_EQ(WV_dim.size(), 3);

  Tiny_Matrix<int, 3, 2> M;
  Matrix<int> N(3, 2);

  auto NM_dim = dimension_predicate(N) + dimension_predicate(M);

  static_assert(std::is_same_v<decltype(NM_dim.I_size()), static_3>);
  static_assert(std::is_same_v<decltype(NM_dim.J_size()), static_2>);
  EXPECT_TRUE(NM_dim);

  Matrix<int> P(2, 2);
  EXPECT_FALSE(dimension_predicate(P) + dimension_predicate(M));
}
