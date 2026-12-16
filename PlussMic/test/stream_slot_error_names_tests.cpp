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

// ---- text arithmetic: Stream and Slot behave as the table layer does -------------------------------------------------------

namespace {

std::vector<std::string> texts_of(const Stream& s) {
  std::vector<std::string> out;
  const auto& note = s.as_note();
  for (std::int64_t i = 0; i < s.size(); ++i) out.emplace_back(note.at(i));
  return out;
}

// The cells of a slot as text, "NULL" for a null cell and the number for a number cell.
std::vector<std::string> cells_of(const Slot& s) {
  std::vector<std::string> out;
  for (std::int64_t i = 0; i < s.size(); ++i) {
    const auto cell = s.slice(i, i + 1).value();
    if (cell.is_null()) out.emplace_back("NULL");
    else if (cell.kind() == pluss::scribble::SlotKind::Series) out.emplace_back(std::to_string(cell.to_dbl()));
    else out.emplace_back(cell.to_str());
  }
  return out;
}

}  // namespace

TEST_CASE("Stream and Slot: text joins with add and radd and repeats with mul and rmul", "[stream][slot][text]") {
  const Stream sa = words<Stream>({"ab", "c"});
  const Stream sb = words<Stream>({"x", "y"});
  REQUIRE(texts_of(sa.add(sb)) == std::vector<std::string>{"abx", "cy"});
  REQUIRE(texts_of(sa.radd(sb)) == std::vector<std::string>{"xab", "yc"});
  REQUIRE(texts_of(sa.mul(2.0)) == std::vector<std::string>{"abab", "cc"});
  REQUIRE(texts_of(sa.rmul(2.0)) == std::vector<std::string>{"abab", "cc"});
  REQUIRE(texts_of(sa.mul(0.0)) == std::vector<std::string>{"", ""});

  const Slot ta = words<Slot>({"ab", "c"});
  const Slot tb = words<Slot>({"x", "y"});
  REQUIRE(cells_of(ta.add(tb)) == std::vector<std::string>{"abx", "cy"});
  REQUIRE(cells_of(ta.radd(tb)) == std::vector<std::string>{"xab", "yc"});
  REQUIRE(cells_of(ta.mul(2.0)) == std::vector<std::string>{"abab", "cc"});
  REQUIRE(cells_of(ta.rmul(2.0)) == std::vector<std::string>{"abab", "cc"});
  REQUIRE(cells_of(ta.mul(0.0)) == std::vector<std::string>{"", ""});
  REQUIRE(ta.add(tb).kind() == pluss::scribble::SlotKind::Note);
}

TEST_CASE("Slot: text arithmetic keeps nulls and refuses what Stream refuses", "[slot][text][errors]") {
  const Slot with_null(pluss::make_note({"ab", "c"}), pluss::make_series({true, false}));
  REQUIRE(cells_of(with_null.mul(2.0)) == std::vector<std::string>{"abab", "NULL"});
  REQUIRE(cells_of(with_null.add(words<Slot>({"x", "y"}))) == std::vector<std::string>{"abx", "NULL"});

  const Stream stream_with_null(pluss::make_note({"ab", "c"}), pluss::make_series({true, false}));
  REQUIRE(stream_with_null.mul(2.0).as_note().at(0) == "abab");
  REQUIRE(stream_with_null.mul(2.0).nnull() == 1);

  for (const double count : {-1.0, 1.5}) {
    const auto stream_message = failure_of([&] { (void)words<Stream>({"a"}).mul(count); });
    const auto slot_message = failure_of([&] { (void)words<Slot>({"a"}).mul(count); });
    REQUIRE(stream_message == "Stream::mul(double): Note repetition requires a non-negative integral scalar");
    REQUIRE(slot_message == "Slot::mul(double): Note repetition requires a non-negative integral scalar");
  }
  const auto stream_plus_number = failure_of([] { (void)words<Stream>({"a"}).add(1.0); });
  const auto slot_plus_number = failure_of([] { (void)words<Slot>({"a"}).add(1.0); });
  REQUIRE(stream_plus_number == "Stream::add(double): unsupported payload for operator '+' (Note with scalar)");
  REQUIRE(slot_plus_number == "Slot::add(double): unsupported payload for operator '+' (Note with scalar)");
  const auto slot_text_plus_number_slot = failure_of([] { (void)words<Slot>({"a"}).add(numbers<Slot>({1.0})); });
  REQUIRE(slot_text_plus_number_slot == "Slot::add(Slot): unsupported payload combination for operator '+' (Note vs Series)");
  const auto slot_text_minus = failure_of([] { (void)words<Slot>({"a"}).sub(words<Slot>({"b"})); });
  REQUIRE(slot_text_minus == "Slot::sub(Slot): unsupported payload combination for operator '-' (Note vs Note)");
}

TEST_CASE("Slot: text arithmetic works on the text cells of a mixed slot through Policy::note_only", "[slot][text]") {
  const auto mixed = Slot::mix({"ab", 1.5, "c"});
  const auto other = Slot::mix({"x", 2.5, "y"});
  REQUIRE(cells_of(mixed.add(other, Policy::note_only)) == std::vector<std::string>{"abx", "1.500000", "cy"});
  REQUIRE(cells_of(mixed.mul(2.0, Policy::note_only)) == std::vector<std::string>{"abab", "1.500000", "cc"});
  REQUIRE(cells_of(mixed.mul(2.0, Policy::series_only)) == std::vector<std::string>{"ab", "3.000000", "c"});
  const auto strict = failure_of([&] { (void)mixed.add(other); });
  REQUIRE(strict.rfind("Slot::add: every non-null cell must be numeric Series", 0) == 0);
}

// ---- comparing text with numbers, and values of different kinds -------------------------------------------------------------

namespace {

std::vector<bool> flags_of(const Stream& s) { return s.as_series().host<bool>(); }
std::vector<bool> flags_of(const Slot& s) { return s.tabelize().as_series().host<bool>(); }

}  // namespace

TEST_CASE("Stream and Slot: text that is not a number is never equal to a number, so ne is true", "[stream][slot][compare]") {
  using Op = pluss::table::ShelfBinaryCompareOp;
  const Stream text = words<Stream>({"apple", "3", "fig"});
  REQUIRE(flags_of(text.eq(3.0)) == std::vector<bool>{false, true, false});
  REQUIRE(flags_of(text.ne(3.0)) == std::vector<bool>{true, false, true});
  REQUIRE(flags_of(text.lt(5.0)) == std::vector<bool>{false, true, false});
  const Slot slot_text = words<Slot>({"apple", "3", "fig"});
  REQUIRE(flags_of(slot_text.eq(3.0)) == std::vector<bool>{false, true, false});
  REQUIRE(flags_of(slot_text.ne(3.0)) == std::vector<bool>{true, false, true});
  REQUIRE(flags_of(slot_text.compare(3.0, Op::Le)) == std::vector<bool>{false, true, false});
}

TEST_CASE("Stream and Slot: values of different kinds are not equal, and ordering them is refused", "[stream][slot][compare][errors]") {
  const Stream n = numbers<Stream>({1.0, 2.0});
  const Stream t = words<Stream>({"a", "b"});
  REQUIRE(flags_of(n.eq(t)) == std::vector<bool>{false, false});
  REQUIRE(flags_of(n.ne(t)) == std::vector<bool>{true, true});
  const Slot sn = numbers<Slot>({1.0, 2.0});
  const Slot st = words<Slot>({"a", "b"});
  REQUIRE(flags_of(sn.eq(st)) == std::vector<bool>{false, false});
  REQUIRE(flags_of(sn.ne(st)) == std::vector<bool>{true, true});

  REQUIRE(failure_of([&] { (void)n.lt(t); }) == "Stream::compare: unsupported payload combination for aligned compare");
  REQUIRE(failure_of([&] { (void)sn.lt(st); }) == "Slot::compare: operands must have the same payload kind");

  // A null on either side stays null, as for same-kind comparisons.
  const Stream with_null(pluss::make_series({1.0, 2.0}), pluss::make_series({true, false}));
  REQUIRE(with_null.eq(t).nnull() == 1);
  REQUIRE(failure_of([&] { (void)numbers<Stream>({1.0}).eq(t); }) == "Stream::compare: positional alignment requires identical lengths");
}

TEST_CASE("Slot: comparing a mixed slot with text points at the text cells", "[slot][compare][errors]") {
  const auto mixed = Slot::mix({1.5, "pear", 9.0});
  const auto message = failure_of([&] { (void)mixed.lt("pear"); });
  REQUIRE(message.rfind("Slot::compare: every non-null cell must be text", 0) == 0);
  REQUIRE(message.find("Policy::note_only") != std::string::npos);
  REQUIRE(flags_of(mixed.eq("pear")) == std::vector<bool>{false, true, false});
}
