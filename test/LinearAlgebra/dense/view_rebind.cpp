// as_view(), as_const_view() and rebind()
//
#include "LinearAlgebra/matrix.hpp"
#include "LinearAlgebra/vector.hpp"

#include <gtest/gtest.h>

#include <type_traits>
#include <utility>

using namespace LinearAlgebra;

namespace
{
  template <typename VIEW, typename SOURCE>
  concept Rebindable = requires(VIEW view, SOURCE&& source) {
    view.rebind(std::forward<SOURCE>(source));
  };

  using V   = Vector<double>;
  using VV  = decltype(std::declval<V&>().as_view());
  using CVV = decltype(std::declval<const V&>().as_view());

  // mutable view: only from data that can be modified
  static_assert(Rebindable<VV, V&>);
  static_assert(Rebindable<VV, VV&>);
  static_assert(Rebindable<VV, VV>);  // temporary view
  static_assert(not Rebindable<VV, const V&>);
  static_assert(not Rebindable<VV, const VV&>);
  static_assert(not Rebindable<VV, CVV&>);
  static_assert(not Rebindable<VV, CVV>);
  static_assert(not Rebindable<VV, V>);  // temporary container
  static_assert(not Rebindable<VV, Vector<int>&>);

  // constant view: from anything that outlives the call
  static_assert(Rebindable<CVV, V&>);
  static_assert(Rebindable<CVV, const V&>);
  static_assert(Rebindable<CVV, VV>);
  static_assert(Rebindable<CVV, CVV>);
  static_assert(not Rebindable<CVV, V>);
  static_assert(not Rebindable<CVV, Vector<int>&>);

  // a mutable view cannot be built from a constant one
  static_assert(std::is_constructible_v<VV, VV&>);
  static_assert(std::is_constructible_v<VV, VV>);
  static_assert(not std::is_constructible_v<VV, const VV&>);
  static_assert(not std::is_constructible_v<VV, const VV>);
  static_assert(not std::is_constructible_v<VV, CVV&>);
  static_assert(std::is_constructible_v<CVV, const CVV&>);
  using MVV = decltype(std::declval<Matrix<double>&>().as_view());
  static_assert(std::is_constructible_v<MVV, MVV&>);
  static_assert(not std::is_constructible_v<MVV, const MVV&>);

  // static sizes
  using TV3 = decltype(std::declval<Tiny_Vector<double, 3>&>().as_view());
  static_assert(Rebindable<TV3, Tiny_Vector<double, 3>&>);
  static_assert(not Rebindable<TV3, Tiny_Vector<double, 4>&>);
  static_assert(not Rebindable<TV3, V&>);
  static_assert(Rebindable<VV, Tiny_Vector<double, 4>&>);

  // matrices: same special structure
  using MV = decltype(std::declval<Matrix<double>&>().as_view());
  static_assert(Rebindable<MV, Matrix<double>&>);
  static_assert(not Rebindable<MV, const Matrix<double>&>);
  static_assert(not Rebindable<MV, Matrix<double>>);
  static_assert(not Rebindable<MV, Symmetric_Matrix<double>&>);
}  // namespace

TEST(view_rebind, vector)
{
  Vector<double> a(3), b(5);
  a = 1;
  b = 2;

  auto view = a.as_view();
  EXPECT_EQ(view.data(), a.data());
  view = 3;
  EXPECT_EQ(a[2], 3);

  view.rebind(b);  // no copy: a is unchanged
  EXPECT_EQ(view.size(), 5);
  EXPECT_EQ(view.data(), b.data());
  EXPECT_EQ(a[0], 3);

  view.rebind(create_vector_view(b, 1, 4));
  EXPECT_EQ(view.size(), 3);
  EXPECT_EQ(view.data(), b.data() + 1);

  Default_Vector_View<double, std::size_t, std::size_t> empty;
  empty.rebind(a.data(), 3, 1);
  EXPECT_EQ(empty.data(), a.data());

  const Vector<double>& const_a = a;
  auto const_view               = const_a.as_view();
  static_assert(std::is_same_v<decltype(const_view), decltype(a.as_const_view())>);
  EXPECT_EQ(const_view[1], 3);
  const_view.rebind(b);
  EXPECT_EQ(const_view.size(), 5);
  // the view of a constant view is constant
  static_assert(std::is_same_v<decltype(const_view.as_view()), decltype(const_view)>);
}

TEST(view_rebind, static_size_and_increment)
{
  Tiny_Matrix<double, 3, 4> M;
  M        = 1;
  auto row = create_vector_view_matrix_row(M, 1);

  auto view = row.as_view();
  static_assert(std::is_same_v<decltype(view)::size_type, decltype(row)::size_type>);
  static_assert(std::is_same_v<decltype(view)::increment_type, decltype(row)::increment_type>);
  view = 2;
  EXPECT_EQ(M(1, 3), 2);
  EXPECT_EQ(M(0, 3), 1);
}

TEST(view_rebind, moving_a_view_keeps_the_source)
{
  Vector<double> a(3);
  Matrix<double> M(2, 3);

  auto v = a.as_view();
  auto w = std::move(v);
  EXPECT_EQ(w.data(), a.data());
  EXPECT_EQ(v.size(), 3);
  EXPECT_EQ(v.data(), a.data());

  auto m = M.as_view();
  auto n = std::move(m);
  EXPECT_EQ(n.data(), M.data());
  EXPECT_EQ(m.I_size(), 2);
  EXPECT_EQ(m.J_size(), 3);
}

TEST(view_rebind, matrix)
{
  Matrix<double> A(2, 3), B(4, 5);
  A = 1;
  B = 2;

  auto view = A.as_view();
  view      = 3;
  EXPECT_EQ(A(1, 2), 3);

  view.rebind(create_matrix_view(B, 1, 3, 1, 4));
  EXPECT_EQ(view.I_size(), 2);
  EXPECT_EQ(view.J_size(), 3);
  EXPECT_EQ(view.leading_dimension(), 4);
  view = 4;
  EXPECT_EQ(B(1, 1), 4);
  EXPECT_EQ(B(0, 0), 2);

  Symmetric_Matrix<double> S(3, 3);
  S              = 5;
  auto symmetric = std::as_const(S).as_view();
  static_assert(Is_Symmetric_Matrix_v<decltype(symmetric)>);
  EXPECT_EQ(symmetric(2, 0), 5);
}
