#pragma once

// Only the declaration of VMT_Crtp is needed (fill() is found at
// instantiation): including expr.hpp here would create an include
// cycle through copy.hpp
#include "LinearAlgebra/dense/vmt_crtp_fwd.hpp"

namespace LinearAlgebra
{
  namespace Detail
  {
    template <typename X0_IMPL, typename X1_IMPL>
    void
    generic_copy(VMT_Crtp<X0_IMPL>& X0, const VMT_Crtp<X1_IMPL>& X1)
    {
      fill([](const auto& X1_i) { return X1_i; }, X0.impl(), X1.impl());
    }
  }  // namespace Detail
}  // namespace LinearAlgebra
