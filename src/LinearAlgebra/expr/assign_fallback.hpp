// file:assign_fallback.org
#pragma once

#include "LinearAlgebra/expr/canonical_form.hpp"
#include "LinearAlgebra/expr/expr_selector.hpp"
#include "LinearAlgebra/utils/always.hpp"
#include "LinearAlgebra/utils/crtp.hpp"

#include <tuple>

namespace LinearAlgebra
{
  // [BEGIN_Fallback]
  //
  // No assign() overload matches the expression as written: rewrite
  // it in canonical form (see canonical_form.hpp) and try again.
  //
  template <typename DEST_IMPL, typename... ARG_IMPL>
  void
  assign(Crtp<DEST_IMPL>& dest, const Crtp<ARG_IMPL>&... args)
  {
    if constexpr (not Detail::Canonical::Is_Prefix_Expression_v<ARG_IMPL...>)
    {
      static_assert(Always_False_v<DEST_IMPL>, "Unknown Pattern");
    }
    else
    {
      const auto canonical = Detail::Canonical::canonical_form(args.impl()...);

      if constexpr (Detail::Canonical::Is_Same_Form_v<std::remove_cv_t<decltype(canonical)>,
                                                      ARG_IMPL...>)
      {
        // ARG_IMPL... is already in canonical form
        static_assert(Always_False_v<DEST_IMPL>, "Unknown Pattern (canonical form)");
      }
      else
      {
        std::apply([&dest](const auto&... arg) { assign(dest.impl(), arg...); }, canonical);
      }
    }
  }

  template <typename DEST_IMPL, typename... ARG_IMPL>
  void
  assign(const Expr_Selector<Expr_Selector_Enum::Undefined> selected,
         Crtp<DEST_IMPL>&,
         const Crtp<ARG_IMPL>&...)
  {
    static_assert(Always_False_v<DEST_IMPL>, "Known Pattern, Unknown specialization ");
  }
  // [END_Fallback]
}
