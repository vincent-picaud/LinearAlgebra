//
// ||x||_2 and ||x||_2^2
//
#pragma once

#include "LinearAlgebra/dense/vmt_crtp_fwd.hpp"
#include "LinearAlgebra/expr/expr_selector.hpp"
#include "LinearAlgebra/utils/always.hpp"
#include "LinearAlgebra/utils/complex.hpp"

#include <cmath>
#include <complex>
#include <type_traits>

namespace LinearAlgebra
{
  //////////////////////////////////////////////////////////////////
  // Fallback
  //////////////////////////////////////////////////////////////////
  //
  template <typename IMPL>
  void
  squared_norm_2(const Expr_Selector<Expr_Selector_Enum::Undefined>&,  //
                 const VMT_Crtp<IMPL>& VMT)
  {
    static_assert(Always_False_v<IMPL>, "Undefined implementation");
  }

  template <typename IMPL>
  void
  norm_2(const Expr_Selector<Expr_Selector_Enum::Undefined>&,  //
         const VMT_Crtp<IMPL>& VMT)
  {
    static_assert(Always_False_v<IMPL>, "Undefined implementation");
  }

  //////////////////////////////////////////////////////////////////
  // User interface
  //////////////////////////////////////////////////////////////////
  //
  template <typename IMPL>
  auto
  squared_norm_2(const VMT_Crtp<IMPL>& VMT)

  {
    return squared_norm_2(Expr_Selector<>(), VMT.impl());
  }

  template <typename IMPL>
  auto
  norm_2(const VMT_Crtp<IMPL>& VMT)

  {
    return norm_2(Expr_Selector<>(), VMT.impl());
  }

  //================================================================
  //  Implementation: Scalar
  //================================================================
  //
  // CAVEAT: these overloads must only accept scalars. If they also
  //         accept vectors or matrices, overload resolution for
  //         norm_2(VMT) considers them and recursively tries to deduce
  //         the auto return type of norm_2(const VMT_Crtp&)
  //         (-Wsfinae-incomplete with GCC >= 16).
  //
  template <typename T>
  constexpr bool Is_Norm_2_Scalar_v = std::is_arithmetic_v<T> or Is_Complex_v<T>;

  template <typename T>
  auto
  norm_2(const T& alpha) -> std::enable_if_t<Is_Norm_2_Scalar_v<T>, decltype(std::abs(alpha))>
  {
    return std::abs(alpha);
  }

  // Note: returns the real type of alpha (float for float or
  //       std::complex<float>, int for int), computed without any
  //       square root.
  //
  template <typename T>
  auto
  squared_norm_2(const T& alpha) -> std::enable_if_t<std::is_arithmetic_v<T>, decltype(alpha * alpha)>
  {
    return alpha * alpha;
  }

  template <typename T>
  T
  squared_norm_2(const std::complex<T>& alpha)
  {
    return std::norm(alpha);  // |alpha|^2 = re^2 + im^2
  }

}
