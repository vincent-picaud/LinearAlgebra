#pragma once

#include <cassert>
#include <iostream>
#include <type_traits>

namespace LinearAlgebra
{
  struct Crtp_Final_Impl;

  template <template <typename> class THIS, typename IMPL, template <typename> class SUPERCLASS>
  using Crtp_Find_Impl = SUPERCLASS<
      std::conditional_t<std::is_same_v<IMPL, Crtp_Final_Impl>, THIS<Crtp_Final_Impl>, IMPL>>;

  //! @brief Crtp_Type_Traits
  template <typename IMPL>
  struct Crtp_Type_Traits;

  // [BEGIN_Crtp]
  template <typename IMPL>
  class Crtp
  {
   public:
    using exact_type  = IMPL;
    using traits_type = Crtp_Type_Traits<exact_type>;

   public:
    constexpr const exact_type&
    impl() const noexcept
    {
      return static_cast<const exact_type&>(*this);
    };
    constexpr exact_type&
    impl() noexcept 
    {
      return static_cast<exact_type&>(*this);
    };

   protected:
    // fight against object slicing
    constexpr Crtp& operator=(const Crtp&) = default;
  };
 // [END_Crtp]
  
  // Crtp_Interface_Of<OBJ, CRTP_INTERFACE>: OBJ implements the
  // CRTP_INTERFACE static interface
  //
  // Usage:
  //
  //   template <Crtp_Interface_Of<Dense_Matrix_Crtp> T>
  //   void f(const T& M);
  //
  template <typename OBJ, template <typename> class CRTP_INTERFACE>
  concept Crtp_Interface_Of =
      std::is_same_v<CRTP_INTERFACE<Crtp_Final_Impl>, OBJ> or requires {
        typename OBJ::exact_type;
        requires std::is_base_of_v<CRTP_INTERFACE<typename OBJ::exact_type>, OBJ>;
      };

  // Type trait version (kept for backward compatibility)
  //
  template <template <typename> class CRTP_INTERFACE, typename OBJ>
  struct Is_Crtp_Interface_Of : std::bool_constant<Crtp_Interface_Of<OBJ, CRTP_INTERFACE>>
  {
  };

  template <template <typename> class CRTP_INTERFACE, typename... OBJ>
  constexpr bool Is_Crtp_Interface_Of_v = (Crtp_Interface_Of<OBJ, CRTP_INTERFACE> and ...);

}  // namespace LinearAlgebra
