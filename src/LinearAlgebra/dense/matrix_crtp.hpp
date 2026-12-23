#pragma once

#include <cstddef>
#include <iomanip>

#include "LinearAlgebra/dense/matrix_fwd.hpp"
#include "LinearAlgebra/dense/vmt_crtp.hpp"
#include "LinearAlgebra/expr/X_eq_alpha_matrix.hpp"
#include "LinearAlgebra/expr/copy.hpp"
#include "LinearAlgebra/expr/scalar_crtp.hpp"
#include "LinearAlgebra/metaexpr/metaexpr_crtp_fwd.hpp"

#include "LinearAlgebra/dense/vmt_assignment_operator_define.hpp"

namespace LinearAlgebra
{
  template <typename IMPL>
  class Matrix_Crtp : public Crtp_Find_Impl<Matrix_Crtp, IMPL, VMT_Crtp>
  {
    ///////////
    // Types //
    ///////////
    //
   public:
    using base_type = Crtp_Find_Impl<Matrix_Crtp, IMPL, VMT_Crtp>;
    using base_type::impl;

    using exact_type  = typename base_type::exact_type;
    using traits_type = typename base_type::traits_type;

    using element_type = typename traits_type::element_type;
    using I_size_type  = typename traits_type::I_size_type;
    using J_size_type  = typename traits_type::J_size_type;

    /////////////////////////
    // Protected constructors to prevent object slicing
    /////////////////////////
    //
   protected:
    Matrix_Crtp()                   = default;
    Matrix_Crtp(const Matrix_Crtp&) = default;
    Matrix_Crtp(Matrix_Crtp&&)      = default;
    Matrix_Crtp& operator=(const Matrix_Crtp&) = default;
    Matrix_Crtp& operator=(Matrix_Crtp&&) = default;

    ////////////////////
    // Crtp Interface //
    ////////////////////
    //
   public:
    I_size_type
    I_size() const
    {
      return base_type::impl().impl_I_size();
    }
    J_size_type
    J_size() const
    {
      return base_type::impl().impl_J_size();
    }

    const IMPL&
    as_const() const
    {
      return base_type::impl();
    }
  };

  template <typename IMPL>
  class Dense_Matrix_Crtp : public Crtp_Find_Impl<Dense_Matrix_Crtp, IMPL, Matrix_Crtp>
  {
    ///////////
    // Types //
    ///////////
    //
   public:
    using base_type = Crtp_Find_Impl<Dense_Matrix_Crtp, IMPL, Matrix_Crtp>;

    using exact_type  = typename base_type::exact_type;
    using traits_type = typename base_type::traits_type;

    // Note: take habit to put storage first, as it can be used to
    // compute required_capacity
    using storage_scheme_type    = typename traits_type::storage_scheme_type;
    using memory_chunk_type      = typename traits_type::memory_chunk_type;
    using leading_dimension_type = typename traits_type::leading_dimension_type;
    static_assert(std::is_same_v<typename storage_scheme_type::leading_dimension_type,
                                 leading_dimension_type>);

    using matrix_special_structure_type = typename traits_type::matrix_special_structure_type;

    using matrix_storage_mask_type = typename storage_scheme_type::matrix_storage_mask_type;

    using element_type = typename traits_type::element_type;
    static_assert(std::is_same_v<typename memory_chunk_type::element_type, element_type>);

    using I_size_type = typename base_type::I_size_type;
    static_assert(std::is_same_v<typename storage_scheme_type::I_size_type, I_size_type>);
    using J_size_type = typename base_type::J_size_type;
    static_assert(std::is_same_v<typename storage_scheme_type::J_size_type, J_size_type>);

    /////////////
    // Members //
    /////////////
    //
   protected:
    storage_scheme_type _storage_scheme;
    memory_chunk_type _memory_chunk;

    //////////////////
    // Protected Constructors
    //////////////////
    //
    // "Protected" avoid object slicing
   protected:
    // Copy
    Dense_Matrix_Crtp(const Dense_Matrix_Crtp& src) = default;
    // Move
    Dense_Matrix_Crtp(Dense_Matrix_Crtp&& src)
    {
      if constexpr (Is_Std_Integral_Constant_v<I_size_type> and
                    Is_Std_Integral_Constant_v<J_size_type>)
      {
        // we cannot set src size=0 after move! this would left it in
        // a BROKEN state (data=nullptr but size!=0)
        //
        // To preserve invariant we perform a deep copy instead
        _storage_scheme = src._storage_scheme;
        _memory_chunk   = src._memory_chunk;
      }
      else
      {
        _storage_scheme     = src._storage_scheme;
        _memory_chunk       = std::move(src._memory_chunk);
        src._storage_scheme = storage_scheme_type();  // <- set size = 0, invariant OK
      }
    }

    //////////////////
    // Public constructors
    //////////////////
   public:
    // This constructor assumes than memory_chunk allocates its memory
    Dense_Matrix_Crtp(const storage_scheme_type& storage_scheme)
        : _storage_scheme(storage_scheme), _memory_chunk(_storage_scheme.required_capacity())
    {
      assert(_storage_scheme.required_capacity() <= _memory_chunk.capacity());
    }
    // This constructor assumes a view
    Dense_Matrix_Crtp(const storage_scheme_type& storage_scheme, element_type* p)
        : _storage_scheme(storage_scheme), _memory_chunk(p, _storage_scheme.required_capacity())
    {
      assert(_storage_scheme.required_capacity() <= _memory_chunk.capacity());
    }
    // This constructor assumes a const view
    Dense_Matrix_Crtp(const storage_scheme_type& storage_scheme, const element_type* p)
        : _storage_scheme(storage_scheme), _memory_chunk(p, _storage_scheme.required_capacity())
    {
      assert(_storage_scheme.required_capacity() <= _memory_chunk.capacity());
    }

    ////////////////////
    // Crtp Interface //
    ////////////////////
    //
    auto
    as_generic_view()
    {
      return base_type::impl().impl_as_generic_view();
    }
    auto
    as_generic_view() const
    {
      return base_type::impl().impl_as_generic_view();
    }
    auto
    as_generic_const_view() const
    {
      return base_type::as_const().as_generic_view();
    }

    // A view of the whole matrix which, unlike as_generic_view(),
    // keeps the static sizes and leading dimension. The view is
    // constant if the matrix (or the viewed data) is.
    auto
    as_view()
    {
      if constexpr (std::is_const_v<std::remove_pointer_t<decltype(this->data())>>)
      {
        return as_const_view();
      }
      else
      {
        return Default_Matrix_View<element_type,
                                   matrix_special_structure_type::value,
                                   storage_scheme_type::matrix_storage_mask_type::value,
                                   typename storage_scheme_type::I_size_type,
                                   typename storage_scheme_type::J_size_type,
                                   leading_dimension_type>(
            data(), this->I_size(), this->J_size(), this->leading_dimension());
      }
    }
    auto
    as_view() const
    {
      return as_const_view();
    }
    auto
    as_const_view() const
    {
      return Default_Matrix_Const_View<element_type,
                                       matrix_special_structure_type::value,
                                       storage_scheme_type::matrix_storage_mask_type::value,
                                       typename storage_scheme_type::I_size_type,
                                       typename storage_scheme_type::J_size_type,
                                       leading_dimension_type>(
          data(), this->I_size(), this->J_size(), this->leading_dimension());
    }

    // auto makes sense for const views
    auto*
    data()
    {
      return base_type::impl().impl_data();
    }
    const element_type*
    data() const
    {
      return base_type::impl().impl_data();
    }

    leading_dimension_type
    leading_dimension() const
    {
      return base_type::impl().impl_leading_dimension();
    }

    // Note: for mutable version important to use auto, as
    // memory_chunk.data() maybe returns "const element_type*".
    // This is the case for Const_View for instance.
    auto&
    operator()(const size_t i, const size_t j)
    {
      return base_type::impl().impl_random_access(i, j);
    }
    const element_type&
    operator()(const size_t i, const size_t j) const
    {
      return base_type::impl().impl_random_access(i, j);
    }

    const storage_scheme_type&
    storage_scheme() const
    {
      return base_type::impl().impl_storage_scheme();
    };
    const memory_chunk_type&
    memory_chunk() const
    {
      return base_type::impl().impl_memory_chunk();
    };

    /////////////////////////
    // Assignment operators
    /////////////////////////
    //
    VMT_ASSIGNMENT_OPERATOR(Dense_Matrix_Crtp);

    /////////////////////////
    // Crtp Implementation //
    /////////////////////////
    //
   protected:
    friend base_type;
    friend typename base_type::base_type;

    template <typename METAEXPR_IMPL>
    IMPL&
    impl_assign(const Detail::MetaExpr_Crtp<METAEXPR_IMPL>& metaExpr)
    {
      call_assign_from_MetaExpr(*this, metaExpr);
      return base_type::impl();
    }

    IMPL&
    impl_assign(const element_type& scalar)
    {
      assign(*this, Scalar<element_type>(scalar));
      return base_type::impl();
    }

    template <typename OTHER_IMPL>
    IMPL&
    impl_assign(const Matrix_Crtp<OTHER_IMPL>& other_matrix)
    {
      assign(*this, other_matrix);
      return base_type::impl();
    }

    I_size_type
    impl_I_size() const
    {
      return _storage_scheme.I_size();
    }
    J_size_type
    impl_J_size() const
    {
      return _storage_scheme.J_size();
    }

    auto*
    impl_data()
    {
      return _memory_chunk.data();
    };
    const element_type*
    impl_data() const
    {
      return _memory_chunk.data();
    };

    leading_dimension_type
    impl_leading_dimension() const
    {
      return _storage_scheme.leading_dimension();
    }
    const storage_scheme_type&
    impl_storage_scheme() const
    {
      return _storage_scheme;
    }
    const memory_chunk_type&
    impl_memory_chunk() const
    {
      return _memory_chunk;
    }

    auto&
    impl_random_access(const size_t i, const size_t j)
    {
      assert(_storage_scheme.check_index(i, j));
      assert(data() != nullptr);
      return *(data() + _storage_scheme.offset(i, j));
    }
    const element_type&
    impl_random_access(const size_t i, const size_t j) const
    {
      assert(_storage_scheme.check_index(i, j));
      assert(data() != nullptr);
      return *(data() + _storage_scheme.offset(i, j));
    }
  };

  template <typename IMPL>
  std::ostream&
  operator<<(std::ostream& out, const Dense_Matrix_Crtp<IMPL>& to_print)
  {
    const auto& storage_scheme = to_print.storage_scheme();

    const auto n = to_print.I_size();
    const auto m = to_print.J_size();

    for (size_t i = 0; i < n; ++i)
    {
      out << "\n";
      for (size_t j = 0; j < m; ++j)
      {
        out << std::setw(16);
        if (storage_scheme.check_index(i, j))
        {
          out << to_print(i, j);
        }
        else
        {
          out << "X";
        }
      }
    }
    return out;
  }
}
