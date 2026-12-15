// Errors raised by Stream and Slot methods name the type the caller used. Both types do their work in other layers (Stream hands
// numbers to the table layer, Slot to the stream layer), and those layers used to put their own names in the message:
// "Shelf::add(Shelf): positional operation requires identical lengths" from Stream::add. These tests call every arithmetic,
// comparison, logic and numeric-column method with arguments that must fail, and require that
//   - the call still raises pluss::Error,
//   - the message names no other layer ("Shelf" or, for a Slot, "Stream"),
//   - the message keeps the detail of what went wrong.
// They also pin the clip range rule, the successful results (the error handling must not change them) and the messages that never
// went through another layer.
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <cmath>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include <pluss/pluss.h>

namespace {

using pluss::kindle::Stream;
using pluss::scribble::Slot;
namespace Policy = pluss::scribble::Policy;

bool has_word(const std::string& text, const std::string& word) {
  const auto is_word_char = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_'; };
  for (std::size_t at = text.find(word); at != std::string::npos; at = text.find(word, at + 1)) {
    const bool left = at == 0 || !is_word_char(text[at - 1]);
    const bool right = at + word.size() >= text.size() || !is_word_char(text[at + word.size()]);
    if (left && right) return true;
  }
  return false;
}

// The message of the pluss::Error the call raises; fails the test when it raises nothing or something else.
std::string failure_of(const std::function<void()>& call) {
  try {
    call();
  } catch (const pluss::Error& e) {
    return e.message();
  }
  FAIL("the call did not raise pluss::Error");
  return {};
}

template <class T>
T numbers(std::initializer_list<double> values) {
  return T(pluss::make_series(std::vector<double>(values)));
}

template <class T>
T words(std::initializer_list<const char*> values) {
  return T(pluss::make_note(std::vector<std::string>(values.begin(), values.end())));
}

struct Call {
  std::string name;
  std::function<void()> run;
};

template <class T>
std::vector<Call> mismatched_length_calls() {
  const T three = numbers<T>({1.0, 2.0, 3.0});
  const T two = numbers<T>({1.0, 2.0});
  std::vector<Call> calls;
  const auto add = [&](const std::string& name, std::function<void()> run) { calls.push_back({name, std::move(run)}); };
  add("add", [=] { (void)three.add(two); });
  add("radd", [=] { (void)three.radd(two); });
  add("sub", [=] { (void)three.sub(two); });
  add("rsub", [=] { (void)three.rsub(two); });
  add("mul", [=] { (void)three.mul(two); });
  add("rmul", [=] { (void)three.rmul(two); });
  add("div", [=] { (void)three.div(two); });
  add("rdiv", [=] { (void)three.rdiv(two); });
  add("truediv", [=] { (void)three.truediv(two); });
  add("rtruediv", [=] { (void)three.rtruediv(two); });
  add("floordiv", [=] { (void)three.floordiv(two); });
  add("rfloordiv", [=] { (void)three.rfloordiv(two); });
  add("mod", [=] { (void)three.mod(two); });
  add("rmod", [=] { (void)three.rmod(two); });
  add("pow", [=] { (void)three.pow(two); });
  add("rpow", [=] { (void)three.rpow(two); });
  add("eq", [=] { (void)three.eq(two); });
  add("ne", [=] { (void)three.ne(two); });
  add("lt", [=] { (void)three.lt(two); });
  add("le", [=] { (void)three.le(two); });
  add("gt", [=] { (void)three.gt(two); });
  add("ge", [=] { (void)three.ge(two); });
  return calls;
}

template <class T>
std::vector<Call> note_payload_calls() {
  const T text = words<T>({"a", "b"});
  std::vector<Call> calls;
  const auto add = [&](const std::string& name, std::function<void()> run) { calls.push_back({name, std::move(run)}); };
  add("abs", [=] { (void)text.abs(); });
  add("clip", [=] { (void)text.clip(0.0, 1.0); });
  add("log", [=] { (void)text.log(); });
  add("exp", [=] { (void)text.exp(); });
  add("round", [=] { (void)text.round(1); });
  add("add", [=] { (void)text.add(1.0); });
  add("sub", [=] { (void)text.sub(1.0); });
  add("div", [=] { (void)text.div(2.0); });
  add("floordiv", [=] { (void)text.floordiv(2.0); });
  add("mod", [=] { (void)text.mod(2.0); });
  add("pow", [=] { (void)text.pow(2.0); });
  add("radd", [=] { (void)text.radd(1.0); });
  add("rsub", [=] { (void)text.rsub(1.0); });
  add("rpow", [=] { (void)text.rpow(2.0); });
  return calls;
}

void require_named(const std::string& message, const std::string& type, const std::string& method) {
  INFO(method << ": " << message);
  REQUIRE_FALSE(message.empty());
  REQUIRE_FALSE(has_word(message, "Shelf"));
  if (type == "Slot") REQUIRE_FALSE(has_word(message, "Stream"));
}

}  // namespace

TEST_CASE("Stream: arithmetic and comparison on streams of different lengths name Stream", "[stream][errors]") {
  for (const auto& call : mismatched_length_calls<Stream>()) {
    const auto message = failure_of(call.run);
    require_named(message, "Stream", call.name);
    REQUIRE(message.find("identical lengths") != std::string::npos);
    REQUIRE(message.rfind("Stream::", 0) == 0);
  }
}

TEST_CASE("Slot: arithmetic and comparison on slots of different lengths name Slot", "[slot][errors]") {
  for (const auto& call : mismatched_length_calls<Slot>()) {
    const auto message = failure_of(call.run);
    require_named(message, "Slot", call.name);
    REQUIRE(message.find("identical lengths") != std::string::npos);
    REQUIRE(message.rfind("Slot::", 0) == 0);
  }
}

TEST_CASE("Stream: numeric methods on a text stream name Stream", "[stream][errors]") {
  for (const auto& call : note_payload_calls<Stream>()) {
    const auto message = failure_of(call.run);
    require_named(message, "Stream", call.name);
    REQUIRE(message.rfind("Stream::", 0) == 0);
  }
}

TEST_CASE("Slot: numeric methods on a text slot name Slot", "[slot][errors]") {
  for (const auto& call : note_payload_calls<Slot>()) {
    const auto message = failure_of(call.run);
    require_named(message, "Slot", call.name);
    REQUIRE(message.rfind("Slot::", 0) == 0);
  }
}

TEST_CASE("Stream: operators on streams of different lengths name Stream", "[stream][errors]") {
  const Stream three = numbers<Stream>({1.0, 2.0, 3.0});
  const Stream two = numbers<Stream>({1.0, 2.0});
  const std::vector<std::pair<std::string, std::function<void()>>> operators{
      {"+", [&] { (void)(three + two); }}, {"-", [&] { (void)(three - two); }}, {"*", [&] { (void)(three * two); }},
      {"/", [&] { (void)(three / two); }}, {"%", [&] { (void)(three % two); }}, {"==", [&] { (void)(three == two); }},
      {"<", [&] { (void)(three < two); }}, {">=", [&] { (void)(three >= two); }},
  };
  for (const auto& [symbol, run] : operators) {
    const auto message = failure_of(run);
    INFO("operator " << symbol << ": " << message);
    REQUIRE_FALSE(has_word(message, "Shelf"));
    REQUIRE(message.find("identical lengths") != std::string::npos);
  }
}

TEST_CASE("Stream: logic methods on streams of different lengths name Stream", "[stream][errors]") {
  const Stream three(pluss::make_series({true, false, true}));
  const Stream two(pluss::make_series({true, false}));
  for (const auto& [name, run] : std::vector<std::pair<std::string, std::function<void()>>>{
           {"land", [&] { (void)three.land(two); }}, {"lor", [&] { (void)three.lor(two); }}, {"lxor", [&] { (void)three.lxor(two); }},
           {"rand", [&] { (void)three.rand(two); }}, {"ror", [&] { (void)three.ror(two); }}, {"rxor", [&] { (void)three.rxor(two); }}}) {
    const auto message = failure_of(run);
    require_named(message, "Stream", name);
    REQUIRE(message.rfind("Stream::" + name, 0) == 0);
  }
}

TEST_CASE("Slot: logic methods on slots of different lengths name Slot", "[slot][errors]") {
  const Slot three(pluss::make_series({true, false, true}));
  const Slot two(pluss::make_series({true, false}));
  for (const auto& [name, run] : std::vector<std::pair<std::string, std::function<void()>>>{
           {"land", [&] { (void)three.land(two); }}, {"lor", [&] { (void)three.lor(two); }}, {"lxor", [&] { (void)three.lxor(two); }},
           {"rand", [&] { (void)three.rand(two); }}, {"ror", [&] { (void)three.ror(two); }}, {"rxor", [&] { (void)three.rxor(two); }}}) {
    const auto message = failure_of(run);
    require_named(message, "Slot", name);
    REQUIRE(message.rfind("Slot::" + name, 0) == 0);
  }
}

TEST_CASE("Stream and Slot: between and compare on different lengths name their own type", "[stream][slot][errors]") {
  const Stream s3 = numbers<Stream>({1.0, 2.0, 3.0});
  const Stream s2 = numbers<Stream>({1.0, 2.0});
  require_named(failure_of([&] { (void)s3.between(s2, s2); }), "Stream", "between");
  require_named(failure_of([&] { (void)s3.compare(s2, pluss::table::ShelfBinaryCompareOp::Eq); }), "Stream", "compare");
  const Slot t3 = numbers<Slot>({1.0, 2.0, 3.0});
  const Slot t2 = numbers<Slot>({1.0, 2.0});
  require_named(failure_of([&] { (void)t3.between(t2, t2); }), "Slot", "between");
  require_named(failure_of([&] { (void)t3.compare(t2, pluss::table::ShelfBinaryCompareOp::Eq); }), "Slot", "compare");
}

TEST_CASE("clip: a lower end above the upper end is refused by Stream and Slot, equal ends are allowed", "[stream][slot][errors]") {
  const auto stream_message = failure_of([] { (void)numbers<Stream>({1.0, 2.0}).clip(5.0, 1.0); });
  REQUIRE(stream_message == "Stream::clip: min_value must not be above max_value");
  const auto slot_message = failure_of([] { (void)numbers<Slot>({1.0, 2.0}).clip(5.0, 1.0); });
  REQUIRE(slot_message == "Slot::clip: min_value must not be above max_value");
  const auto kinds_message = failure_of([] { (void)numbers<Slot>({1.0, 2.0}).clip(5.0, 1.0, Policy::series_only); });
  REQUIRE(kinds_message == "Slot::clip: min_value must not be above max_value");

  const auto pinned = numbers<Stream>({-1.0, 0.5, 9.0}).clip(2.0, 2.0);
  REQUIRE(pinned.as_series().host<double>()[0] == 2.0);
  REQUIRE(pinned.as_series().host<double>()[1] == 2.0);
  REQUIRE(pinned.as_series().host<double>()[2] == 2.0);
  const auto slot_pinned = numbers<Slot>({-1.0, 0.5, 9.0}).clip(2.0, 2.0);
  REQUIRE(slot_pinned.as_series().host<double>()[2] == 2.0);
}

TEST_CASE("Errors that never went through another layer are unchanged", "[stream][slot][errors]") {
  const auto stream_undefined = failure_of([] { (void)Stream().abs(); });
  REQUIRE(stream_undefined.rfind("Stream: undefined handle", 0) == 0);
  const auto slot_mixed = failure_of([] { (void)Slot::mix({1.5, "text"}).abs(); });
  REQUIRE(slot_mixed.rfind("Slot::abs: every non-null cell must be numeric Series", 0) == 0);
}

TEST_CASE("Results of the wrapped methods are unchanged", "[stream][slot]") {
  const auto s = numbers<Stream>({6.0, 7.5, 9.0});
  const auto added = s.add(2.0).as_series().host<double>();
  REQUIRE(added[0] == 8.0);
  REQUIRE(added[1] == 9.5);
  REQUIRE(added[2] == 11.0);
  const auto both = s.sub(numbers<Stream>({1.0, 2.0, 3.0})).as_series().host<double>();
  REQUIRE(both[0] == 5.0);
  REQUIRE(both[2] == 6.0);
  const auto floor = numbers<Stream>({7.0, -7.0}).floordiv(2.0).as_series().host<double>();
  REQUIRE(floor[0] == 3.0);
  REQUIRE(floor[1] == -4.0);
  const auto operator_sum = (s + s).as_series().host<double>();
  REQUIRE(operator_sum[1] == 15.0);

  const auto t = numbers<Slot>({6.0, 7.5, 9.0});
  const auto slot_added = t.add(2.0).as_series().host<double>();
  REQUIRE(slot_added[0] == 8.0);
  REQUIRE(slot_added[2] == 11.0);
  const auto slot_mod = numbers<Slot>({7.0, -7.0}).mod(2.0).as_series().host<double>();
  REQUIRE(slot_mod[0] == 1.0);
  REQUIRE(slot_mod[1] == 1.0);
}
