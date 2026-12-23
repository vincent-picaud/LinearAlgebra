#pragma once

#include "LinearAlgebra/scalar_functions/norm_inf.hpp"

#include "LinearAlgebra/blas/blas.hpp"
#include "LinearAlgebra/utils/has_static_dimension.hpp"

#include "LinearAlgebra/dense/vector_scan.hpp"
#include "LinearAlgebra/expr/expr_debug.hpp"

namespace LinearAlgebra
{
  //////////////////////////////////////////////////////////////////
  // Implementation
  //////////////////////////////////////////////////////////////////
  //

  //================================================================
  //  Implementation: Generic
  //================================================================
  //

  template <typename IMPL>
  auto
  norm_inf(const Expr_Selector<Expr_Selector_Enum::Generic> selected,
           const Dense_Vector_Crtp<IMPL>& VMT)
  {
    DEBUG_SET_SELECTED(selected);

    return Detail::norm_inf_helper(VMT);
  }

//================================================================
//  Implementation: Blas
//================================================================
//
#if (HAS_BLAS)
  // i?amax gives the index of the largest |re|+|im|
  template <typename IMPL>
  auto
  norm_inf(const Expr_Selector<Expr_Selector_Enum::Blas> selected,
           const Dense_Vector_Crtp<IMPL>& VMT)
      -> decltype(Blas::iamax(VMT.size(), VMT.data(), VMT.increment()),
                  norm_inf(std::declval<Element_Type_t<IMPL>>()))
  {
    DEBUG_SET_SELECTED(selected);

    if (VMT.size() == 0) return Detail::norm_inf_helper(VMT);

    return norm_inf(VMT[Blas::iamax(VMT.size(), VMT.data(), VMT.increment())]);
  }
#endif

  //================================================================
  //  Implementation: Static
  //================================================================
  //
  template <typename IMPL>
  auto
  norm_inf(const Expr_Selector<Expr_Selector_Enum::Static> selected,
           const Dense_Vector_Crtp<IMPL>& VMT)
    requires(Any_Has_Static_Dimension_v<IMPL>)
  {
    DEBUG_SET_SELECTED(selected);

    return Detail::norm_inf_helper(VMT);
  }
}
