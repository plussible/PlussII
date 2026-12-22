#pragma once

// Include <pluss/tils/let.h> or <pluss/tils.h>.
//   let scores = pluss::make_series({34.55, 79.24, 94.23});
// Define PLUSSTILS_NO_GLOBAL_LET before including Pluss headers to use
// only pluss::tils::let.
//
// Bindings cannot be reassigned. Operations that can expose mutable handles
// use snapshots. Keep *binding in a local variable before borrowing a view.

#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <source_location>
#include <string_view>
#include <type_traits>
#include <utility>

#include "pluss/codem/codem.h"
#include "pluss/coden/coden.h"
#include "pluss/codeh/codeh.h"
#include "pluss/queue.h"

namespace pluss::tils {

// Only these five Pluss types participate in deduction.
template <class T>
concept let_payload =
    std::is_same_v<std::remove_cvref_t<T>, ::pluss::Series> ||
    std::is_same_v<std::remove_cvref_t<T>, ::pluss::Note> ||
    std::is_same_v<std::remove_cvref_t<T>, ::pluss::Timeline> ||
    std::is_same_v<std::remove_cvref_t<T>, ::pluss::Duration> ||
    std::is_same_v<std::remove_cvref_t<T>, ::pluss::Queue>;

// Retain the existing query for callers. Specializations cannot widen let_payload.
template <class T>
inline constexpr bool enable_let = let_payload<T>;

namespace detail {
// A const handle can still be copied into a writable alias. Isolate both
// incoming values (including temporaries that are views) and outgoing reads.
template <let_payload V>
V let_snapshot(const V& value) {
  if (!value.defined()) return value;
  if constexpr (std::is_same_v<V, ::pluss::Series>) {
    return value.clone();
  } else if constexpr (std::is_same_v<V, ::pluss::Timeline>) {
    auto result = value;
    result.unsafe_ticks() = value.unsafe_ticks().clone();
    return result;
  } else if constexpr (std::is_same_v<V, ::pluss::Duration>) {
    // A Duration can have been built from a shared nanoseconds Series.
    return ::pluss::codeh::ops_internal::duration_from_nanos(
        ::pluss::codeh::detail::impl_to_nanos_flat(value), value.sizes().vec());
  } else if constexpr (std::is_same_v<V, ::pluss::Queue>) {
    return value.visit([](const auto& item) -> V { return let_snapshot(item); });
  } else {
    // Note lanes are immutable. Operations that change a Note replace its handle.
    static_assert(std::is_same_v<V, ::pluss::Note>);
    return value;
  }
}

template <class V>
constexpr std::string_view let_type_name() {
  if constexpr (std::is_same_v<V, ::pluss::Series>) return "pluss::Series";
  if constexpr (std::is_same_v<V, ::pluss::Note>) return "pluss::Note";
  if constexpr (std::is_same_v<V, ::pluss::Timeline>) return "pluss::Timeline";
  if constexpr (std::is_same_v<V, ::pluss::Duration>) return "pluss::Duration";
  if constexpr (std::is_same_v<V, ::pluss::Queue>) return "pluss::Queue";
}
}  // namespace detail

template <let_payload T> class let;

template <let_payload T>
void inspect(const let<T>& binding, std::ostream& out = std::cout);

template <let_payload T>
class let {
  using V = std::remove_cvref_t<T>;
  V value_;
  std::source_location origin_;
  bool moved_ = false;

  const V read_snapshot() const { return detail::let_snapshot(value_); }

 public:
  using value_type = V;

  let(const V& value, std::source_location origin = std::source_location::current())
      : value_(detail::let_snapshot(value)), origin_(origin) {}

  // Default arguments capture the caller even for copy and move construction.
  let(const let& other, std::source_location origin = std::source_location::current())
      : value_(other.read_snapshot()), origin_(origin) {}
  let(let&& other, std::source_location origin = std::source_location::current())
      noexcept(std::is_nothrow_move_constructible_v<V>)
      : value_(std::move(other.value_)), origin_(origin),
        moved_(std::exchange(other.moved_, true)) {}

  // The binding itself cannot be reassigned.
  let& operator=(const let&) = delete;
  let& operator=(let&&) = delete;

  [[nodiscard]] const V operator*() const { return read_snapshot(); }
  operator V() const { return read_snapshot(); }

 private:
  struct arrow_snapshot {
    V value;
    const V* operator->() const noexcept { return &value; }
  };

 public:
  [[nodiscard]] arrow_snapshot operator->() const { return {read_snapshot()}; }

  // Read metadata directly without handing out a mutable payload handle.
#define PLUSS_TILS_LET_METADATA(name)                                      \
  template <class... A>                                                    \
    requires requires(const V& v, A&&... a) { v.name(std::forward<A>(a)...); } \
  [[nodiscard]] auto name(A&&... args) const {                             \
    return value_.name(std::forward<A>(args)...);                       \
  }
  PLUSS_TILS_LET_METADATA(defined)
  PLUSS_TILS_LET_METADATA(dim)
  PLUSS_TILS_LET_METADATA(numel)
  PLUSS_TILS_LET_METADATA(size)
  PLUSS_TILS_LET_METADATA(dtype)
  PLUSS_TILS_LET_METADATA(scalar_type)
  PLUSS_TILS_LET_METADATA(platform)
  PLUSS_TILS_LET_METADATA(is_contiguous)
  PLUSS_TILS_LET_METADATA(kind)
  PLUSS_TILS_LET_METADATA(kind_name)
  PLUSS_TILS_LET_METADATA(is_series)
  PLUSS_TILS_LET_METADATA(is_note)
  PLUSS_TILS_LET_METADATA(is_timeline)
  PLUSS_TILS_LET_METADATA(is_duration)
#undef PLUSS_TILS_LET_METADATA

  // These views borrow storage from the binding, never a temporary snapshot.
  auto sizes() const& requires requires(const V& v) { v.sizes(); } { return value_.sizes(); }
  auto strides() const& requires requires(const V& v) { v.strides(); } { return value_.strides(); }
  auto tz() const& requires requires(const V& v) { v.tz(); } { return value_.tz(); }
  auto sizes() const&& = delete;
  auto strides() const&& = delete;
  auto tz() const&& = delete;

  // Forward operations on a snapshot, since even a const method can return
  // a writable alias (e.g. reshape). Decay reference results to owned values.
#define PLUSS_TILS_LET_METHOD(name)                                        \
  template <class... A>                                                    \
    requires requires(const V& v, A&&... a) { v.name(std::forward<A>(a)...); } \
  auto name(A&&... args) const {                                           \
    return read_snapshot().name(std::forward<A>(args)...);                 \
  }
#include "pluss/tils/detail/let_methods.h"
#undef PLUSS_TILS_LET_METHOD

  // Explicit template arguments and braced lists cannot be deduced by A&&...
  template <class U> requires std::is_same_v<V, ::pluss::Series>
  auto item() const { return value_.template item<U>(); }
  template <class U> requires std::is_same_v<V, ::pluss::Series>
  auto items() const { return value_.template items<U>(); }
  template <class U> requires std::is_same_v<V, ::pluss::Series>
  auto host() const { return value_.template host<U>(); }
  template <class U> requires std::is_same_v<V, ::pluss::Queue>
  bool is() const { return value_.template is<U>(); }
  template <class U> requires std::is_same_v<V, ::pluss::Queue>
  auto as() const { return read_snapshot().template as<U>(); }

  auto reshape(std::initializer_list<std::int64_t> dims) const
      requires std::is_same_v<V, ::pluss::Series> { return read_snapshot().reshape(dims); }
  auto view(std::initializer_list<std::int64_t> dims) const
      requires std::is_same_v<V, ::pluss::Series> { return read_snapshot().view(dims); }

  friend void inspect<T>(const let&, std::ostream&);
};

template <let_payload T>
let(T) -> let<std::remove_cvref_t<T>>;

// Read metadata only. Inspection must never clone the bound data.
template <let_payload T>
void inspect(const let<T>& binding, std::ostream& out) {
  const auto& origin = binding.origin_;
  std::string_view file = origin.file_name();
  const auto slash = file.find_last_of("/\\");
  if (slash != file.npos) file.remove_prefix(slash + 1);

  // Compilers can report a signature such as "int main()" or a bare name.
  std::string_view function = origin.function_name();
  function = function.substr(0, function.find('('));
  const auto space = function.rfind(' ');
  if (space != function.npos) function.remove_prefix(space + 1);

  const auto state = binding.moved_ ? "Moved from" :
                     binding.value_.defined() ? "Initialized" : "Undefined";
  out << "Type          " << detail::let_type_name<typename let<T>::value_type>()
      << "\nBinding       Immutable"
      << "\nOwnership     " << (binding.moved_ ? "None" : "Owned")
      << "\nState         " << state
      << "\nDeclared in   " << file
      << "\nLine          " << origin.line()
      << "\nFunction      " << (function.empty() ? "<global>" : function) << '\n';
}

}  // namespace pluss::tils

#ifndef PLUSSTILS_NO_GLOBAL_LET
using pluss::tils::let;
#endif
