#include <pluss/tils/let.h>
#include <pluss/coden/note_factory.h>
#include <pluss/codeh/timeline_factory.h>
#include <concepts>
#include <sstream>
#include <string>
#include <vector>

template<class T>
concept CanBind = requires(T&& x) { let{std::forward<T>(x)}; };

struct Reading { double value; };
static_assert(CanBind<pluss::Series> && CanBind<const pluss::Note&>);
static_assert(CanBind<pluss::Timeline> && CanBind<pluss::Duration> && CanBind<pluss::Queue>);
static_assert(!CanBind<int> && !CanBind<double> && !CanBind<std::string>);
static_assert(!CanBind<Reading> && !CanBind<std::vector<double>>);

template<class T> concept HasMean = requires(const T& x) { x.mean(); };
template<class T> concept HasMulInPlace = requires(const T& x) { x.mul_(2.0); };
static_assert(!HasMean<let<pluss::Note>>);
static_assert(!HasMulInPlace<let<pluss::Series>>);

static std::string report(const auto& binding) {
  std::ostringstream out;
  inspect(binding, out);
  return out.str();
}

int main() {
  const int line = __LINE__ + 1;
  let scores = pluss::make_series({34.55, 79.24, 94.0, 23.0, 60.21, 77.38});
  let copy = scores;
  pluss::tils::let original = *scores;
  const auto location = [](int n) {
    return "Declared in   let_tests.cpp\nLine          " + std::to_string(n) + "\nFunction      main\n";
  };
  if (report(scores) != "Type          pluss::Series\nBinding       Immutable\nOwnership     Owned\n"
                        "State         Initialized\n" + location(line)) return 12;
  if (!report(copy).ends_with(location(line + 1))) return 13;
  let empty = pluss::series::undefined();
  if (report(empty).find("State         Undefined") == std::string::npos) return 14;
  static_assert(std::same_as<decltype(scores), pluss::tils::let<pluss::Series>>);
  static_assert(std::same_as<decltype(copy), decltype(original)>);
  static_assert(!std::is_assignable_v<decltype(scores)&, pluss::Series>);
  static_assert(!std::is_reference_v<decltype(*scores)>);
  if (copy->numel() != 6 || original->numel() != 6) return 1;

  auto source = pluss::make_series({2.0, 3.0});
  let bound = source;
  let boxed = pluss::Queue(source);
  source.mul_(2);
  // Generated const overloads can mutate even through const Series handles.
  bound->mul_(2.0);
  (*bound).mul_(4.0);
  boxed->series().mul_(5.0);
  auto read = (*bound);
  read.mul_(3);
  auto dereferenced = *bound;
  dereferenced.mul_(4);
  pluss::Series converted = bound;
  converted.mul_(5);
  auto queued = boxed->series();
  queued.mul_(6);
  const int move_line = __LINE__ + 1;
  let moved = std::move(copy);
  if (!report(moved).ends_with(location(move_line)) ||
      report(copy).find("State         Moved from") == std::string::npos) return 15;
  if (bound.items<double>()[0] != 2 ||
      boxed->series().items<double>()[0] != 2) return 2;

  auto dates = pluss::make_timeline({"2024-01-05", "2024-02-10"});
  let saved = dates;
  const auto ticks = dates.unsafe_ticks().items<std::int64_t>();
  dates.unsafe_ticks().mul_(0);
  auto exposed = saved->unsafe_ticks();
  exposed.mul_(0);
  if (saved->unsafe_ticks().items<std::int64_t>() != ticks) return 3;

  auto nanos = pluss::make_series(std::vector<std::int64_t>{1, 2}, {2});
  let duration = pluss::codeh::ops_internal::duration_from_series(nanos);
  nanos.mul_(0);
  if (pluss::codeh::detail::impl_to_nanos_flat(*duration) !=
      std::vector<std::int64_t>{1, 2}) return 4;

  auto names = pluss::make_note({"a", "b"});
  let labels = names;
  names = pluss::make_note({"c"});
  if (labels.numel() != 2 || labels.upper().numel() != 2) return 5;
  static_assert(std::same_as<decltype(bound.mean()), pluss::Series>);
  if (bound.mean().item<double>() != 2.5 || bound.sum().item<double>() != 5 ||
      bound.mean(0, false).item<double>() != 2.5) return 6;
  if (bound.mean(0).item<double>() != 2.5 || bound.view({2}).numel() != 2) return 11;
  if (bound.size(0) != 2 || bound.sizes()[0] != 2 || bound.dim() != 1) return 7;
  auto reshaped = bound.reshape({1, 2});
  reshaped.mul_(2);
  auto from_queue = boxed.series();
  from_queue.mul_(2);
  if (bound.items<double>()[0] != 2 || boxed.as<pluss::Series>().items<double>()[0] != 2)
    return 8;
  if (saved.year().numel() != 2 || duration.abs().numel() != 2) return 9;
  if (!report(labels).starts_with("Type          pluss::Note\n") ||
      !report(saved).starts_with("Type          pluss::Timeline\n") ||
      !report(duration).starts_with("Type          pluss::Duration\n") ||
      !report(boxed).starts_with("Type          pluss::Queue\n")) return 16;
  return 0;
}
