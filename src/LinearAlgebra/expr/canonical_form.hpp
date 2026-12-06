// Canonical form of the expressions
//
// An expression reaches assign() in prefix notation, for instance
//
//   v0 = v2 - transpose(M) * v1
//
// gives
//
//   assign(v0, _minus_, v2, _product_, _transpose_, M, v1)
//
// When no assign() overload matches these arguments, the fallback
// (see assign_fallback.hpp) rewrites the expression in its canonical
// form, defined below, then calls assign() again. Here:
//
//   assign(v0, _plus_, _product_, _product_, Scalar<int>{-1}, _transpose_, M, v1,
//              _product_, Unit_Scalar{}, v2)
//
// which is the master form v0 = alpha op1(M1) v1 + beta v2.
//
// Hence, to support a new operation, it is enough to write its
// assign() overload in canonical form: every other way of writing
// the same expression reaches it. An assign() overload that matches
// the arguments as written always wins: the canonical form is only a
// last resort.
//
// [BEGIN_canonical_form]
//
// *Canonical form*
//
// The expression is a sum of terms, coefficient * factor_1 * ... * factor_n:
//
// - every term has a coefficient: Unit_Scalar when it is 1 at
//   compile time (no coefficient was written, or -(-E)), otherwise a
//   Scalar (Scalar<int>{-1} for -E);
// - the terms are ordered by decreasing number of factors, then the
//   terms with a Unit_Scalar coefficient come last, otherwise the
//   order of the expression is kept;
// - sums and products are left-associative:
//   a + b + c is (a + b) + c, alpha A B is (alpha A) B;
// - in a term with two factors or more, every matrix factor has an
//   explicit op (_identity_, _transpose_...); elsewhere an op is
//   written only if it is not _identity_;
// - an inverse is written inverse(op(M)), with an explicit op.
//
// *Rules*
//
// - -E becomes (-1) E and A - B becomes A + (-1) B;
// - the coefficients of a product are gathered and multiplied:
//   2 * M * (3 * v) becomes 6 M v;
// - op1(op2(X)) becomes op(X), the composition of op1 and op2;
// - op(alpha X) becomes op(alpha) op(X), where op(alpha) is the
//   conjugate of alpha for _conjugate_ and _transConj_;
// - op(inverse(M)) becomes inverse(op(M)).
//
// *Prudence*
//
// Everything else is left as written and handled as a single factor
// (black box), for instance:
// - a product of sums, like M * (v1 + v2): no expansion;
// - op of a product, like transpose(A * B);
// - inverse of anything but op(M), like inverse(2 * M): it is not
//   2 inverse(M).
//
// A new operator tag is a black box as long as no rule is declared
// for it here: its arity must be declared (arity_v below) for the
// canonical form to be computed at all.
//
// [END_canonical_form]
//
#pragma once

#include "LinearAlgebra/dense/matrix_crtp_fwd.hpp"
#include "LinearAlgebra/dense/vmt_crtp_fwd.hpp"
#include "LinearAlgebra/expr/expr_tags.hpp"
#include "LinearAlgebra/expr/scalar_crtp.hpp"
#include "LinearAlgebra/utils/crtp.hpp"

#include <array>
#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace LinearAlgebra
{
  //////////////////////////////////////////////////////////////////
  // Unit_Scalar: the coefficient 1, known at compile time
  //////////////////////////////////////////////////////////////////
  //
  class Unit_Scalar;

  template <>
  struct Crtp_Type_Traits<Unit_Scalar>
  {
    using element_type = int;
  };

  class Unit_Scalar final : public Scalar_Crtp<Unit_Scalar>
  {
    friend Scalar_Crtp<Unit_Scalar>;

    static constexpr int _one = 1;

    constexpr const int&
    impl_value() const noexcept
    {
      return _one;
    }

   public:
    constexpr Unit_Scalar() noexcept = default;
  };

  namespace Detail::Canonical
  {
    //////////////////////////////////////////////////////////////////
    // Prefix notation
    //////////////////////////////////////////////////////////////////
    //
    // Arity of the symbols: 0 for an operand
    //
    template <typename T>
    constexpr int arity_v = 0;

    template <>
    inline constexpr int arity_v<_plus_t_> = 2;
    template <>
    inline constexpr int arity_v<_minus_t_> = 2;
    template <>
    inline constexpr int arity_v<_product_t_> = 2;
    template <>
    inline constexpr int arity_v<_unary_minus_t_> = 1;
    template <>
    inline constexpr int arity_v<_inverse_t_> = 1;
    template <Matrix_Unary_Op_Enum OP>
    constexpr int arity_v<_matrix_unary_op_t_<OP>> = 1;

    // True if ARGS is exactly one expression in prefix notation
    //
    template <typename... ARGS>
    constexpr bool
    is_prefix_expression() noexcept
    {
      constexpr std::array<int, sizeof...(ARGS)> arity{arity_v<ARGS>...};

      int missing = 1;
      for (const int a : arity)
      {
        if (missing == 0) return false;
        missing += a - 1;
      }
      return missing == 0;
    }

    template <typename... ARGS>
    constexpr bool Is_Prefix_Expression_v = is_prefix_expression<ARGS...>();

    // Index one past the end of the subexpression starting at i
    //
    template <typename... ARGS>
    constexpr std::size_t
    subexpression_end(std::size_t i) noexcept
    {
      constexpr std::array<int, sizeof...(ARGS)> arity{arity_v<ARGS>...};

      int missing = 1;
      while (missing != 0)
      {
        missing += arity[i] - 1;
        ++i;
      }
      return i;
    }

    //////////////////////////////////////////////////////////////////
    // Expression tree
    //////////////////////////////////////////////////////////////////
    //
    template <typename T>
    struct Leaf
    {
      const T& ref;
    };

    template <typename TAG, typename... CHILD>
    struct Node
    {
      std::tuple<CHILD...> child;
    };

    template <std::size_t I, typename... ARGS>
    constexpr auto
    parse(const std::tuple<const ARGS&...>& args) noexcept
    {
      using T = std::tuple_element_t<I, std::tuple<ARGS...>>;

      if constexpr (arity_v<T> == 0)
      {
        return Leaf<T>{std::get<I>(args)};
      }
      else if constexpr (arity_v<T> == 1)
      {
        const auto arg = parse<I + 1>(args);
        return Node<T, std::remove_cv_t<decltype(arg)>>{{arg}};
      }
      else
      {
        static_assert(arity_v<T> == 2);

        const auto arg_0 = parse<I + 1>(args);
        const auto arg_1 = parse<subexpression_end<ARGS...>(I + 1)>(args);
        return Node<T, std::remove_cv_t<decltype(arg_0)>, std::remove_cv_t<decltype(arg_1)>>{
            {arg_0, arg_1}};
      }
    }

    //////////////////////////////////////////////////////////////////
    // Sum of terms
    //////////////////////////////////////////////////////////////////
    //
    // Coefficient +1 or -1, known at compile time
    template <int S>
      requires(S == 1 or S == -1)
    struct Sign
    {
    };
    using Unit = Sign<1>;

    // Vector or matrix operand, with its op
    template <Matrix_Unary_Op_Enum OP, typename T>
    struct Op_Leaf
    {
      const T& ref;
    };

    // inverse(op(M))
    template <typename OP_LEAF>
    struct Inverse
    {
      OP_LEAF arg;
    };

    // Black box: a subexpression kept as written
    template <typename NODE>
    struct Opaque
    {
      NODE node;
    };

    // coef * factor_1 * ... * factor_n, coef: Sign<S> or Scalar<A>
    template <typename COEF, typename... FACTOR>
    struct Term
    {
      COEF coef;
      std::tuple<FACTOR...> factor;
    };

    template <typename... TERM>
    struct Sum
    {
      std::tuple<TERM...> term;
    };

    template <typename COEF, typename... FACTOR>
    constexpr Term<COEF, FACTOR...>
    make_term(const COEF& coef, const std::tuple<FACTOR...>& factor) noexcept
    {
      return {coef, factor};
    }

    template <typename... TERM>
    constexpr Sum<TERM...>
    make_sum(const std::tuple<TERM...>& term) noexcept
    {
      return {term};
    }

    template <typename TERM>
    constexpr auto
    make_sum_of_one(const TERM& term) noexcept
    {
      return make_sum(std::make_tuple(term));
    }

    template <typename NODE>
    constexpr auto
    make_opaque(const NODE& node) noexcept
    {
      return make_sum_of_one(make_term(Unit{}, std::make_tuple(Opaque<NODE>{node})));
    }

    template <typename SUM>
    constexpr bool Is_Single_Term_v = std::tuple_size_v<decltype(SUM::term)> == 1;

    //////////////////////////////////////////////////////////////////
    // Coefficients
    //////////////////////////////////////////////////////////////////
    //
    template <int S>
    constexpr Sign<-S>
    coef_negate(Sign<S>) noexcept
    {
      return {};
    }
    template <typename A>
    constexpr Scalar<A>
    coef_negate(const Scalar<A>& a) noexcept
    {
      return Scalar<A>(A(-a.value()));
    }

    template <int S0, int S1>
    constexpr Sign<S0 * S1>
    coef_product(Sign<S0>, Sign<S1>) noexcept
    {
      return {};
    }
    template <int S, typename A>
    constexpr Scalar<A>
    coef_product(Sign<S>, const Scalar<A>& a) noexcept
    {
      return S == 1 ? a : coef_negate(a);
    }
    template <typename A, int S>
    constexpr Scalar<A>
    coef_product(const Scalar<A>& a, Sign<S> s) noexcept
    {
      return coef_product(s, a);
    }
    template <typename A, typename B>
    constexpr auto
    coef_product(const Scalar<A>& a, const Scalar<B>& b) noexcept
    {
      using C = std::common_type_t<A, B>;
      return Scalar<C>(C(a.value()) * C(b.value()));
    }

    // op(alpha): conjugate of alpha for _conjugate_ and _transConj_
    template <Matrix_Unary_Op_Enum OP, int S>
    constexpr Sign<S>
    coef_op(Sign<S> s) noexcept
    {
      return s;
    }
    template <Matrix_Unary_Op_Enum OP, typename A>
    constexpr Scalar<A>
    coef_op(const Scalar<A>& a) noexcept
    {
      return Scalar<A>(transform_scalar(_matrix_unary_op_t_<OP>{}, a.value()));
    }

    //////////////////////////////////////////////////////////////////
    // Op of a factor
    //////////////////////////////////////////////////////////////////
    //
    constexpr bool
    transposes(const Matrix_Unary_Op_Enum op) noexcept
    {
      return op == Matrix_Unary_Op_Enum::Transpose or op == Matrix_Unary_Op_Enum::TransConj;
    }
    constexpr bool
    conjugates(const Matrix_Unary_Op_Enum op) noexcept
    {
      return op == Matrix_Unary_Op_Enum::Conjugate or op == Matrix_Unary_Op_Enum::TransConj;
    }

    // outer(inner(X)) = compose(outer, inner)(X)
    constexpr Matrix_Unary_Op_Enum
    compose(const Matrix_Unary_Op_Enum outer, const Matrix_Unary_Op_Enum inner) noexcept
    {
      const bool t = transposes(outer) != transposes(inner);
      const bool c = conjugates(outer) != conjugates(inner);

      if (t) return c ? Matrix_Unary_Op_Enum::TransConj : Matrix_Unary_Op_Enum::Transpose;
      return c ? Matrix_Unary_Op_Enum::Conjugate : Matrix_Unary_Op_Enum::Identity;
    }

    // Defined for Op_Leaf and Inverse only: an Opaque factor has no rule
    template <Matrix_Unary_Op_Enum OP, Matrix_Unary_Op_Enum INNER_OP, typename T>
    constexpr Op_Leaf<compose(OP, INNER_OP), T>
    apply_op(const Op_Leaf<INNER_OP, T>& factor) noexcept
    {
      return {factor.ref};
    }
    // op(inverse(M)) = inverse(op(M))
    template <Matrix_Unary_Op_Enum OP, typename OP_LEAF>
    constexpr auto
    apply_op(const Inverse<OP_LEAF>& factor) noexcept
    {
      const auto arg = apply_op<OP>(factor.arg);
      return Inverse<std::remove_cv_t<decltype(arg)>>{arg};
    }

    //////////////////////////////////////////////////////////////////
    // Rules on terms
    //////////////////////////////////////////////////////////////////
    //
    // Each rule is written by pattern matching (overloads): a term
    // that matches no pattern gives No_Rule, and the expression is
    // then kept as a black box.
    //
    struct No_Rule
    {
    };

    // -(c F...) = (-c) F...
    template <typename COEF, typename... FACTOR>
    constexpr auto
    negate(const Term<COEF, FACTOR...>& term) noexcept
    {
      return make_term(coef_negate(term.coef), term.factor);
    }

    // (c0 F0...) (c1 F1...) = (c0 c1) F0... F1...
    template <typename COEF_0, typename... FACTOR_0, typename COEF_1, typename... FACTOR_1>
    constexpr auto
    product(const Term<COEF_0, FACTOR_0...>& term_0,
            const Term<COEF_1, FACTOR_1...>& term_1) noexcept
    {
      return make_term(coef_product(term_0.coef, term_1.coef),
                       std::tuple_cat(term_0.factor, term_1.factor));
    }

    // op(alpha)   = op(alpha)
    // op(alpha F) = op(alpha) op(F)
    // op of several factors: no rule
    template <Matrix_Unary_Op_Enum OP, typename TERM>
    constexpr No_Rule
    op_of(const TERM&) noexcept
    {
      return {};
    }
    template <Matrix_Unary_Op_Enum OP, typename COEF>
    constexpr auto
    op_of(const Term<COEF>& term) noexcept
    {
      return make_term(coef_op<OP>(term.coef), std::tuple<>{});
    }
    template <Matrix_Unary_Op_Enum OP, typename COEF, typename FACTOR>
      requires requires(const FACTOR& factor) { apply_op<OP>(factor); }
    constexpr auto
    op_of(const Term<COEF, FACTOR>& term) noexcept
    {
      return make_term(coef_op<OP>(term.coef),
                       std::make_tuple(apply_op<OP>(std::get<0>(term.factor))));
    }

    // inverse(op(M)) only: inverse(2 M) has no rule
    template <typename TERM>
    constexpr No_Rule
    inverse_of(const TERM&) noexcept
    {
      return {};
    }
    template <Matrix_Unary_Op_Enum OP, Crtp_Interface_Of<Matrix_Crtp> T>
    constexpr auto
    inverse_of(const Term<Unit, Op_Leaf<OP, T>>& term) noexcept
    {
      return make_term(Unit{},
                       std::make_tuple(Inverse<Op_Leaf<OP, T>>{std::get<0>(term.factor)}));
    }

    // Applies a rule to a sum of one term. The node is kept as a black
    // box if the sum has several terms, or if the rule does not apply.
    template <typename NODE, typename SUM, typename RULE>
    constexpr auto
    rewrite_single_term(const NODE& node, const SUM& sum, const RULE& rule) noexcept
    {
      if constexpr (not Is_Single_Term_v<SUM>)
      {
        return make_opaque(node);
      }
      else
      {
        const auto term = rule(std::get<0>(sum.term));

        if constexpr (std::is_same_v<std::remove_cv_t<decltype(term)>, No_Rule>)
          return make_opaque(node);
        else
          return make_sum_of_one(term);
      }
    }

    //////////////////////////////////////////////////////////////////
    // Normalization: expression tree -> sum of terms
    //////////////////////////////////////////////////////////////////
    //
    template <typename T>
    constexpr auto
    normalize(const Leaf<T>& leaf) noexcept
    {
      if constexpr (std::is_same_v<T, Unit_Scalar>)
      {
        return make_sum_of_one(make_term(Unit{}, std::tuple<>{}));
      }
      else if constexpr (Crtp_Interface_Of<T, Scalar_Crtp>)
      {
        using E = typename T::element_type;
        return make_sum_of_one(make_term(Scalar<E>(leaf.ref.value()), std::tuple<>{}));
      }
      else if constexpr (Crtp_Interface_Of<T, VMT_Crtp>)
      {
        using F = Op_Leaf<Matrix_Unary_Op_Enum::Identity, T>;
        return make_sum_of_one(make_term(Unit{}, std::make_tuple(F{leaf.ref})));
      }
      else
      {
        return make_opaque(leaf);
      }
    }

    // Any other node: black box
    template <typename TAG, typename... CHILD>
    constexpr auto
    normalize(const Node<TAG, CHILD...>& node) noexcept
    {
      return make_opaque(node);
    }

    template <typename... TERM>
    constexpr auto
    negate(const Sum<TERM...>& sum) noexcept
    {
      return make_sum(
          std::apply([](const auto&... term) { return std::make_tuple(negate(term)...); }, sum.term));
    }

    // A + B
    template <typename A0, typename A1>
    constexpr auto
    normalize(const Node<_plus_t_, A0, A1>& node) noexcept
    {
      const auto sum_0 = normalize(std::get<0>(node.child));
      const auto sum_1 = normalize(std::get<1>(node.child));
      return make_sum(std::tuple_cat(sum_0.term, sum_1.term));
    }

    // A - B = A + (-1) B
    template <typename A0, typename A1>
    constexpr auto
    normalize(const Node<_minus_t_, A0, A1>& node) noexcept
    {
      const auto sum_0 = normalize(std::get<0>(node.child));
      const auto sum_1 = negate(normalize(std::get<1>(node.child)));
      return make_sum(std::tuple_cat(sum_0.term, sum_1.term));
    }

    // -A = (-1) A
    template <typename A>
    constexpr auto
    normalize(const Node<_unary_minus_t_, A>& node) noexcept
    {
      return negate(normalize(std::get<0>(node.child)));
    }

    // A B: product of two terms. A product with a sum of several terms
    // is a black box (no expansion).
    template <typename A0, typename A1>
    constexpr auto
    normalize(const Node<_product_t_, A0, A1>& node) noexcept
    {
      const auto sum_0 = normalize(std::get<0>(node.child));
      const auto sum_1 = normalize(std::get<1>(node.child));

      if constexpr (Is_Single_Term_v<decltype(sum_0)> and Is_Single_Term_v<decltype(sum_1)>)
        return make_sum_of_one(product(std::get<0>(sum_0.term), std::get<0>(sum_1.term)));
      else
        return make_opaque(node);
    }

    // op(A)
    template <Matrix_Unary_Op_Enum OP, typename A>
    constexpr auto
    normalize(const Node<_matrix_unary_op_t_<OP>, A>& node) noexcept
    {
      return rewrite_single_term(node, normalize(std::get<0>(node.child)), [](const auto& term) {
        return op_of<OP>(term);
      });
    }

    // inverse(A)
    template <typename A>
    constexpr auto
    normalize(const Node<_inverse_t_, A>& node) noexcept
    {
      return rewrite_single_term(node, normalize(std::get<0>(node.child)), [](const auto& term) {
        return inverse_of(term);
      });
    }

    //////////////////////////////////////////////////////////////////
    // Order of the terms
    //////////////////////////////////////////////////////////////////
    //
    template <typename TERM>
    struct Term_Info;

    template <typename COEF, typename... FACTOR>
    struct Term_Info<Term<COEF, FACTOR...>>
    {
      static constexpr std::size_t n_factor = sizeof...(FACTOR);
      static constexpr bool unit_coef       = std::is_same_v<COEF, Unit>;
    };

    // Stable sort: decreasing number of factors, then the Unit
    // coefficients last
    template <typename... TERM>
    constexpr std::array<std::size_t, sizeof...(TERM)>
    term_order() noexcept
    {
      constexpr std::size_t n = sizeof...(TERM);

      constexpr std::array<std::size_t, n> n_factor{Term_Info<TERM>::n_factor...};
      constexpr std::array<bool, n> unit_coef{Term_Info<TERM>::unit_coef...};

      auto before = [&](const std::size_t i, const std::size_t j) {
        if (n_factor[i] != n_factor[j]) return n_factor[i] > n_factor[j];
        return (not unit_coef[i]) and unit_coef[j];
      };

      std::array<std::size_t, n> order{};
      for (std::size_t i = 0; i < n; ++i) order[i] = i;

      // insertion sort (stable)
      for (std::size_t i = 1; i < n; ++i)
      {
        const std::size_t x = order[i];
        std::size_t j       = i;
        for (; j > 0 and before(x, order[j - 1]); --j) order[j] = order[j - 1];
        order[j] = x;
      }
      return order;
    }

    template <typename... TERM>
    constexpr std::array<std::size_t, sizeof...(TERM)> term_order_v = term_order<TERM...>();

    //////////////////////////////////////////////////////////////////
    // Emission: sum of terms -> prefix notation
    //////////////////////////////////////////////////////////////////
    //
    template <typename T, std::size_t>
    using Repeat_Type = T;

    template <typename TAG, std::size_t... I>
    constexpr std::tuple<Repeat_Type<TAG, I>...>
    repeat_tag(std::index_sequence<I...>) noexcept
    {
      return {};
    }

    template <typename TAG, std::size_t N>
    constexpr auto
    repeat_tag() noexcept
    {
      return repeat_tag<TAG>(std::make_index_sequence<N>{});
    }

    template <typename T>
    constexpr std::tuple<const T&>
    emit_node(const Leaf<T>& leaf) noexcept
    {
      return {leaf.ref};
    }

    template <typename TAG, typename... CHILD>
    constexpr auto
    emit_node(const Node<TAG, CHILD...>& node) noexcept
    {
      return std::apply(
          [](const auto&... child) { return std::tuple_cat(std::tuple<TAG>{}, emit_node(child)...); },
          node.child);
    }

    constexpr std::tuple<Unit_Scalar>
    emit_coef(Sign<1>) noexcept
    {
      return {};
    }
    constexpr std::tuple<Scalar<int>>
    emit_coef(Sign<-1>) noexcept
    {
      return {Scalar<int>{-1}};
    }
    template <typename A>
    constexpr std::tuple<Scalar<A>>
    emit_coef(const Scalar<A>& a) noexcept
    {
      return {a};
    }

    // EXPLICIT_OP: write _identity_ for a matrix
    template <bool EXPLICIT_OP, Matrix_Unary_Op_Enum OP, typename T>
    constexpr auto
    emit_factor(const Op_Leaf<OP, T>& factor) noexcept
    {
      if constexpr (OP != Matrix_Unary_Op_Enum::Identity or
                    (EXPLICIT_OP and Crtp_Interface_Of<T, Matrix_Crtp>))
      {
        return std::tuple<_matrix_unary_op_t_<OP>, const T&>{{}, factor.ref};
      }
      else
      {
        return std::tuple<const T&>{factor.ref};
      }
    }

    template <bool EXPLICIT_OP, typename OP_LEAF>
    constexpr auto
    emit_factor(const Inverse<OP_LEAF>& factor) noexcept
    {
      return std::tuple_cat(std::tuple<_inverse_t_>{}, emit_factor<true>(factor.arg));
    }

    template <bool EXPLICIT_OP, typename NODE>
    constexpr auto
    emit_factor(const Opaque<NODE>& factor) noexcept
    {
      return emit_node(factor.node);
    }

    template <typename COEF, typename... FACTOR>
    constexpr auto
    emit_term(const Term<COEF, FACTOR...>& term) noexcept
    {
      constexpr bool explicit_op = sizeof...(FACTOR) >= 2;

      return std::apply(
          [&term](const auto&... factor) {
            return std::tuple_cat(repeat_tag<_product_t_, sizeof...(FACTOR)>(),
                                  emit_coef(term.coef),
                                  emit_factor<explicit_op>(factor)...);
          },
          term.factor);
    }

    template <typename... TERM>
    constexpr auto
    emit_sum(const Sum<TERM...>& sum) noexcept
    {
      return [&sum]<std::size_t... I>(std::index_sequence<I...>) {
        return std::tuple_cat(repeat_tag<_plus_t_, sizeof...(TERM) - 1>(),
                              emit_term(std::get<term_order_v<TERM...>[I]>(sum.term))...);
      }(std::make_index_sequence<sizeof...(TERM)>{});
    }

    //////////////////////////////////////////////////////////////////
    // Canonical form
    //////////////////////////////////////////////////////////////////
    //
    // Returns a tuple: operators and computed scalars by value,
    // vectors and matrices by reference (to the args)
    //
    template <typename... ARGS>
      requires Is_Prefix_Expression_v<ARGS...>
    constexpr auto
    canonical_form(const ARGS&... args) noexcept
    {
      const std::tuple<const ARGS&...> args_as_tuple{args...};
      return emit_sum(normalize(parse<0>(args_as_tuple)));
    }

    // True if the canonical form of ARGS is ARGS: the expression
    // cannot be rewritten
    template <typename TUPLE, typename... ARGS>
    constexpr bool Is_Same_Form_v = false;
    template <typename... ELEMENT, typename... ARGS>
    constexpr bool Is_Same_Form_v<std::tuple<ELEMENT...>, ARGS...> =
        std::is_same_v<std::tuple<std::remove_cvref_t<ELEMENT>...>, std::tuple<ARGS...>>;

  }  // namespace Detail::Canonical
}  // namespace LinearAlgebra
