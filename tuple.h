#pragma once

#include <utility>

// This is a tuple class based upon logarithmic rather than linear recursion,
//  which improves efficiency for large templates.
// Not all features of the std::tuple class are present, but the most common
//  ones are here.  Also, a for_each operator has been added for utility.

namespace kdb {

template <std::size_t... Is>
struct index_sequence {};

template <std::size_t s, class S>
struct Concat;

template <std::size_t s, std::size_t... i>
struct Concat<s, index_sequence<i...>> {
  using type = index_sequence<i..., (s + i)...>;
};

template <bool, class S>
struct IncSeq_if {
  using type = S;
};

template <std::size_t... Is>
struct IncSeq_if<true, index_sequence<Is...>> {
  using type = index_sequence<Is..., sizeof...(Is)>;
};

template <std::size_t N>
struct _make_index_sequence {
  using type = typename IncSeq_if<
      (N % 2 != 0),
      typename Concat<N / 2,
                      typename _make_index_sequence<N / 2>::type>::type>::type;
};

// break condition
template <>
struct _make_index_sequence<0> {
  using type = index_sequence<>;
};

// alias template
template <std::size_t N>
using make_index_sequence = typename _make_index_sequence<N>::type;

template <typename... Ts>
using index_sequence_for = make_index_sequence<sizeof...(Ts)>;

template <std::size_t... Is>
constexpr unsigned size(index_sequence<Is...>) {
  return sizeof...(Is);
}

template <std::size_t I, typename T>
struct _tuple_leaf {
  _tuple_leaf() {}

  template <typename V>
  _tuple_leaf(V&& v)
      : _value(std::forward<V>(v)) {}

  T _value;
};

template <typename Is, typename... Ts>
struct _tuple_impl;

template <std::size_t... Is, typename... Ts>
struct _tuple_impl<index_sequence<Is...>, Ts...>
    : _tuple_leaf<Is, Ts>... {  // base-specifier expansion
  _tuple_impl() {}

  template <typename... Us>
  _tuple_impl(Us&&... vs)
      : _tuple_leaf<Is, Ts>(
            std::forward<Us>(vs))...  // member-initializer expansion
  {}

  template <std::size_t I, typename T>
  static _tuple_leaf<I, T>& _select(_tuple_leaf<I, T>& leaf) noexcept {
    return leaf;
  }

  template <std::size_t I, typename T>
  static const _tuple_leaf<I, T>& _selectc(
      const _tuple_leaf<I, T>& leaf) noexcept {
    return leaf;
  }

  template <std::size_t I>
  auto& get() noexcept {
    // let overload resolution take its course
    return _select<I>(*this)._value;
  }

  template <std::size_t I>
  const auto& get() const noexcept {
    // let overload resolution take its course
    return _selectc<I>(*this)._value;
  }
};

template <typename... Ts>
class tuple {
  _tuple_impl<index_sequence_for<Ts...>, Ts...> _impl;

 public:
  tuple() : _impl() {}

  template <typename... Us>
  tuple(Us&&... vs)
      : _impl(std::forward<Us>(vs)...)  // member-initializer expansion
  {}

  template <std::size_t I>
  auto& get() noexcept {
    return _impl.template get<I>();
  }

  template <std::size_t I>
  const auto& get() const noexcept {
    return _impl.template get<I>();
  }
};

template <class T>
struct unwrap_refwrapper {
  using type = T;
};

template <class T>
struct unwrap_refwrapper<std::reference_wrapper<T>> {
  using type = T&;
};

template <class T>
using special_decay_t =
    typename unwrap_refwrapper<typename std::decay<T>::type>::type;

template <class... Types>
auto make_tuple(Types&&... args) {
  return tuple<special_decay_t<Types>...>(std::forward<Types>(args)...);
}

template <std::size_t I, typename T>
auto& get(T& t) noexcept {
  return t.template get<I>();
}

template <std::size_t I, typename T>
const auto& get(const T& t) noexcept {
  return t.template get<I>();
}

template <typename T, typename F, std::size_t... Is>
void for_each(T&& t, F&& f, index_sequence<Is...>) {
  auto l = {(f.template operator() < Is > (get<Is>(t)), 0)...};
  static_cast<void>(l);
}

template <typename... Ts, typename F>
void for_each_in_tuple(tuple<Ts...>& t, F&& f) {
  for_each(t, f, index_sequence_for<Ts...>());
}

template <typename _Tp>
struct tuple_size;

template <typename _Tp>
struct tuple_size<const _Tp>
    : public std::integral_constant<std::size_t, tuple_size<_Tp>::value> {};

template <typename _Tp>
struct tuple_size<volatile _Tp>
    : public std::integral_constant<std::size_t, tuple_size<_Tp>::value> {};

template <typename _Tp>
struct tuple_size<const volatile _Tp>
    : public std::integral_constant<std::size_t, tuple_size<_Tp>::value> {};

/// class tuple_size
template <typename... _Elements>
struct tuple_size<tuple<_Elements...>>
    : public std::integral_constant<std::size_t, sizeof...(_Elements)> {};

// This class helps construct the various comparison operations on tuples
template <std::size_t __check_equal_size,
          std::size_t __i,
          std::size_t __j,
          typename _Tp,
          typename _Up>
struct __tuple_compare;

template <std::size_t __i, std::size_t __j, typename _Tp, typename _Up>
struct __tuple_compare<0, __i, __j, _Tp, _Up> {
  static constexpr bool __eq(const _Tp& __t, const _Up& __u) {
    return (get<__i>(__t) == get<__i>(__u) &&
            __tuple_compare<0, __i + 1, __j, _Tp, _Up>::__eq(__t, __u));
  }

  static constexpr bool __less(const _Tp& __t, const _Up& __u) {
    return ((get<__i>(__t) < get<__i>(__u)) ||
            (!(get<__i>(__u) < get<__i>(__t)) &&
             __tuple_compare<0, __i + 1, __j, _Tp, _Up>::__less(__t, __u)));
  }
};

template <std::size_t __i, typename _Tp, typename _Up>
struct __tuple_compare<0, __i, __i, _Tp, _Up> {
  static constexpr bool __eq(const _Tp&, const _Up&) { return true; }

  static constexpr bool __less(const _Tp&, const _Up&) { return false; }
};

template <typename... _TElements, typename... _UElements>
constexpr bool operator==(const tuple<_TElements...>& __t,
                          const tuple<_UElements...>& __u) {
  typedef tuple<_TElements...> _Tp;
  typedef tuple<_UElements...> _Up;
  return bool(
      __tuple_compare<tuple_size<_Tp>::value - tuple_size<_Up>::value, 0,
                      tuple_size<_Tp>::value, _Tp, _Up>::__eq(__t, __u));
}

template <typename... _TElements, typename... _UElements>
constexpr bool operator<(const tuple<_TElements...>& __t,
                         const tuple<_UElements...>& __u) {
  typedef tuple<_TElements...> _Tp;
  typedef tuple<_UElements...> _Up;
  return bool(
      __tuple_compare<tuple_size<_Tp>::value - tuple_size<_Up>::value, 0,
                      tuple_size<_Tp>::value, _Tp, _Up>::__less(__t, __u));
}

template <typename... _TElements, typename... _UElements>
constexpr bool operator!=(const tuple<_TElements...>& __t,
                          const tuple<_UElements...>& __u) {
  return !(__t == __u);
}

template <typename... _TElements, typename... _UElements>
constexpr bool operator>(const tuple<_TElements...>& __t,
                         const tuple<_UElements...>& __u) {
  return __u < __t;
}

template <typename... _TElements, typename... _UElements>
constexpr bool operator<=(const tuple<_TElements...>& __t,
                          const tuple<_UElements...>& __u) {
  return !(__u < __t);
}

template <typename... _TElements, typename... _UElements>
constexpr bool operator>=(const tuple<_TElements...>& __t,
                          const tuple<_UElements...>& __u) {
  return !(__t < __u);
}

template <std::size_t I, typename T>
struct _indexed {
  using type = T;
};

template <typename Is, typename... Ts>
struct _indexer;

template <std::size_t... Is, typename... Ts>
struct _indexer<index_sequence<Is...>, Ts...> : _indexed<Is, Ts>... {};

template <std::size_t I, typename... Ts>
struct _at_index {
  template <typename T>
  static _indexed<I, T> _select(_indexed<I, T>);

  using _impl = _indexer<index_sequence_for<Ts...>, Ts...>;
  using type = typename decltype(_select(_impl{}))::type;
};

template <std::size_t I, typename Tuple>
struct tuple_element;

template <std::size_t I, typename... Ts>
struct tuple_element<I, tuple<Ts...>> : _at_index<I, Ts...> {};
}
