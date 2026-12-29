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
#include <limits>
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

TEST_CASE("The element-wise maths of a Shelf is on Stream", "[stream][maths]") {
  const std::vector<double> values{0.25, 0.5, 0.75};
  const auto check = [&](const char* name, const auto& call, double (*reference)(double)) {
    const auto got = call(numbers<Stream>({values[0], values[1], values[2]})).as_series().template host<double>();
    for (std::size_t i = 0; i < values.size(); ++i) {
      const double want = reference(values[i]);
      INFO(name);
      REQUIRE(((std::isnan(want) && std::isnan(got[i])) || std::abs(got[i] - want) <= 1e-12 * std::max(1.0, std::abs(want))));
    }
  };
  check("sqrt", [](const Stream& s) { return s.sqrt(); }, [](double x) { return std::sqrt(x); });
  check("sin", [](const Stream& s) { return s.sin(); }, [](double x) { return std::sin(x); });
  check("cos", [](const Stream& s) { return s.cos(); }, [](double x) { return std::cos(x); });
  check("tan", [](const Stream& s) { return s.tan(); }, [](double x) { return std::tan(x); });
  check("asin", [](const Stream& s) { return s.asin(); }, [](double x) { return std::asin(x); });
  check("acos", [](const Stream& s) { return s.acos(); }, [](double x) { return std::acos(x); });
  check("atan", [](const Stream& s) { return s.atan(); }, [](double x) { return std::atan(x); });
  check("sinh", [](const Stream& s) { return s.sinh(); }, [](double x) { return std::sinh(x); });
  check("cosh", [](const Stream& s) { return s.cosh(); }, [](double x) { return std::cosh(x); });
  check("tanh", [](const Stream& s) { return s.tanh(); }, [](double x) { return std::tanh(x); });
  check("floor", [](const Stream& s) { return s.floor(); }, [](double x) { return std::floor(x); });
  check("ceil", [](const Stream& s) { return s.ceil(); }, [](double x) { return std::ceil(x); });
  check("trunc", [](const Stream& s) { return s.trunc(); }, [](double x) { return std::trunc(x); });
  check("sign", [](const Stream& s) { return s.sign(); }, [](double x) { return static_cast<double>((x > 0) - (x < 0)); });
  check("log10", [](const Stream& s) { return s.log10(); }, [](double x) { return std::log10(x); });
  check("log2", [](const Stream& s) { return s.log2(); }, [](double x) { return std::log2(x); });
  check("log1p", [](const Stream& s) { return s.log1p(); }, [](double x) { return std::log1p(x); });
  check("expm1", [](const Stream& s) { return s.expm1(); }, [](double x) { return std::expm1(x); });
  check("asinh", [](const Stream& s) { return s.asinh(); }, [](double x) { return std::asinh(x); });
  check("acosh", [](const Stream& s) { return s.acosh(); }, [](double x) { return std::acosh(x); });
  check("atanh", [](const Stream& s) { return s.atanh(); }, [](double x) { return std::atanh(x); });
  check("reciprocal", [](const Stream& s) { return s.reciprocal(); }, [](double x) { return 1.0 / x; });
  check("erf", [](const Stream& s) { return s.erf(); }, [](double x) { return std::erf(x); });
  check("erfc", [](const Stream& s) { return s.erfc(); }, [](double x) { return std::erfc(x); });
  check("lgamma", [](const Stream& s) { return s.lgamma(); }, [](double x) { return std::lgamma(x); });
  check("sigmoid", [](const Stream& s) { return s.sigmoid(); }, [](double x) { return 1.0 / (1.0 + std::exp(-x)); });
  check("cbrt", [](const Stream& s) { return s.cbrt(); }, [](double x) { return std::cbrt(x); });
  check("exp2", [](const Stream& s) { return s.exp2(); }, [](double x) { return std::exp2(x); });
  check("logit", [](const Stream& s) { return s.logit(); }, [](double x) { return std::log(x / (1.0 - x)); });
  check("frac", [](const Stream& s) { return s.frac(); }, [](double x) { return x - std::trunc(x); });
  // A null stays null, a whole-number stream is read as Float64, and text is refused with Stream's own name.
  const auto whole = Stream(pluss::make_series(std::vector<std::int64_t>{4, 9, 16}), pluss::make_series(std::vector<bool>{true, false, true}));
  const auto roots = whole.sqrt();
  REQUIRE(roots.as_series().host<double>()[0] == 2.0);
  REQUIRE(roots.as_series().host<double>()[2] == 4.0);
  REQUIRE(roots.nnull() == 1);
  const auto message = failure_of([] { (void)words<Stream>({"a", "b"}).sigmoid(); });
  REQUIRE(message == "Stream::sigmoid is only valid for Series payload");
  REQUIRE(failure_of([] { (void)Stream().cbrt(); }).rfind("Stream: undefined handle", 0) == 0);
  // mad: the median of the distances from the median.
  const auto spread = numbers<Stream>({1.0, 2.0, 3.0, 4.0, 100.0}).mad();
  REQUIRE(spread.as_series().host<double>()[0] == 1.0);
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

TEST_CASE("Stream and Slot: replace takes NaN as the value to replace", "[stream][slot][replace]") {
  const double nan = std::nan("");
  const Stream s(pluss::make_series({1.0, nan, 3.0, nan}));
  REQUIRE(s.replace(nan, 0.0).to_string() == Stream(pluss::make_series({1.0, 0.0, 3.0, 0.0})).to_string());
  REQUIRE(s.replace(nan, pluss::series::null).nnull() == 2);
  REQUIRE(s.replace(nan, pluss::series::null).nnan() == 0);
  const Slot t(pluss::make_series({1.0, nan, 3.0, nan}));
  REQUIRE(t.replace(nan, 0.0).nnan() == 0);
  REQUIRE(t.replace(nan, pluss::series::null).nnull() == 2);
  // A value that is not NaN leaves the NaN values alone.
  REQUIRE(s.replace(1.0, 7.0).nnan() == 2);
}

TEST_CASE("Slot: replace takes the same values as Stream (text, time, duration, one-number series)", "[slot][replace]") {
  const auto sn = pluss::make_note({"ab"});
  const auto zn = pluss::make_note({"zz"});
  const Slot text(pluss::make_note({"ab", "cd", "ab"}), pluss::make_series({true, true, false}));
  REQUIRE(cells_of(text.replace(sn, zn)) == std::vector<std::string>{"zz", "cd", "NULL"});
  REQUIRE(cells_of(text.replace(sn, pluss::series::null)) == std::vector<std::string>{"NULL", "cd", "NULL"});
  REQUIRE(cells_of(text.replace(pluss::series::null, zn)) == std::vector<std::string>{"ab", "cd", "zz"});
  const Stream stream_text(pluss::make_note({"ab", "cd", "ab"}), pluss::make_series({true, true, false}));
  REQUIRE(texts_of(stream_text.replace(sn, zn)).size() == 3);

  const Slot times(pluss::make_timeline({"2025-01-01", "2025-02-01", "2025-03-01"}));
  const auto from = pluss::make_timeline({"2025-02-01"});
  const auto to = pluss::make_timeline({"1999-01-01"});
  REQUIRE(flags_of(times.replace(from, to).eq("1999-01-01")) == std::vector<bool>{false, true, false});
  REQUIRE(times.replace(from, pluss::series::null).nnull() == 1);
  REQUIRE(Slot(pluss::make_timeline({"2025-01-01"}), pluss::make_series({false})).replace(pluss::series::null, to).nnull() == 0);

  const Slot spans(pluss::make_duration({"PT1H", "PT2H", "PT1H"}));
  const auto hour = pluss::make_duration({"PT1H"});
  REQUIRE(spans.replace(hour, pluss::series::null).nnull() == 2);
  REQUIRE(spans.replace(hour, pluss::make_duration({"PT5H"})).replace(pluss::make_duration({"PT5H"}), pluss::series::null).nnull() == 2);

  const Slot nums(pluss::make_series({1.0, 2.0, 1.0}));
  REQUIRE(flags_of(nums.replace(pluss::make_series({1.0}), pluss::make_series({9.0})).eq(9.0)) == std::vector<bool>{true, false, true});
  REQUIRE(nums.replace(pluss::make_series({1.0}), pluss::series::null).nnull() == 2);
  REQUIRE(failure_of([&] { (void)nums.replace(pluss::make_series({1.0, 2.0}), pluss::make_series({9.0})); })
              .find("Shelf") == std::string::npos);

  // A slot with no values has nothing to replace; replacing its nulls fills it.
  const Slot empty(pluss::make_series(std::vector<double>{}));
  REQUIRE(empty.replace(sn, zn).size() == 0);
  const Slot only_null = Slot::mix({pluss::series::null, pluss::series::null});
  REQUIRE(only_null.replace(sn, zn).nnull() == 2);
  REQUIRE(cells_of(only_null.replace(pluss::series::null, zn)) == std::vector<std::string>{"zz", "zz"});
}

TEST_CASE("Slot: replace on a mixed slot names the cells to use, and the policy forms replace those cells", "[slot][replace][errors]") {
  const auto mixed = Slot::mix({1.5, "ab", 9.0, "ab"});
  const auto sn = pluss::make_note({"ab"});
  const auto zn = pluss::make_note({"zz"});
  const auto message = failure_of([&] { (void)mixed.replace(sn, zn); });
  REQUIRE(message.rfind("Slot::replace: every non-null cell must be text", 0) == 0);
  REQUIRE(message.find("Policy::note_only") != std::string::npos);
  REQUIRE(failure_of([&] { (void)mixed.replace(1.5, 2.0); }).find("Policy::series_only") != std::string::npos);
  REQUIRE(cells_of(mixed.replace(sn, zn, Policy::note_only)) ==
          std::vector<std::string>{"1.500000", "zz", "9.000000", "zz"});
  REQUIRE(cells_of(mixed.replace(1.5, 2.0, Policy::series_only)) ==
          std::vector<std::string>{"2.000000", "ab", "9.000000", "ab"});
  REQUIRE(cells_of(mixed.replace(sn, pluss::series::null, Policy::note_only)) ==
          std::vector<std::string>{"1.500000", "NULL", "9.000000", "NULL"});
}

TEST_CASE("Slot: a mixed slot takes a fill of any kind in its missing cells, a slot of one kind keeps its kind", "[slot][fill]") {
  const auto mixed = Slot::mix({1.5, pluss::series::null, "ab", pluss::series::null});
  REQUIRE(cells_of(mixed.fillnull(0.0)) == std::vector<std::string>{"1.500000", "0.000000", "ab", "0.000000"});
  REQUIRE(cells_of(mixed.fillnull("zz")) == std::vector<std::string>{"1.500000", "zz", "ab", "zz"});
  REQUIRE(mixed.fillnull("zz").nnull() == 0);
  Slot in_place = mixed;
  in_place.fillnull_(7.0);
  REQUIRE(in_place.nnull() == 0);
  REQUIRE(cells_of(mixed.replace(pluss::series::null, pluss::make_series({3.0}))) ==
          std::vector<std::string>{"1.500000", "3.000000", "ab", "3.000000"});

  const double nan = std::nan("");
  const auto bad = Slot::mix({1.5, nan, "ab", pluss::series::null, std::numeric_limits<double>::infinity()});
  REQUIRE(cells_of(bad.fillinvalid(0.0)) == std::vector<std::string>{"1.500000", "0.000000", "ab", "0.000000", "0.000000"});

  // One kind: a fill of another kind is still refused, on both types.
  const Slot numbers_with_gap(pluss::make_series({1.0, 2.0}), pluss::make_series({true, false}));
  REQUIRE(failure_of([&] { (void)numbers_with_gap.fillnull("zz"); }).rfind("Slot::fillnull(string)", 0) == 0);
  const Stream stream_with_gap(pluss::make_series({1.0, 2.0}), pluss::make_series({true, false}));
  REQUIRE(failure_of([&] { (void)stream_with_gap.fillnull("zz"); }).rfind("Stream::fillnull(string)", 0) == 0);
}

TEST_CASE("Stream and Slot: fillinvalid on text, times or durations says it needs numbers, under its own name", "[stream][slot][fill][errors]") {
  const Stream text(pluss::make_note({"a", "b"}), pluss::make_series({true, false}));
  REQUIRE(failure_of([&] { (void)text.fillinvalid(0.0); }) == "Stream::fillinvalid is only valid for Series payload");
  const Slot slot_text(pluss::make_note({"a", "b"}), pluss::make_series({true, false}));
  REQUIRE(failure_of([&] { (void)slot_text.fillinvalid(0.0); }) == "Slot::fillinvalid is only valid for Series payload");
  const Slot times(pluss::make_timeline({"2025-01-01", "2025-02-01"}));
  REQUIRE(failure_of([&] { (void)times.fillinvalid(0.0); }) == "Slot::fillinvalid is only valid for Series payload");
  // A slot of numbers still fills every invalid value.
  const Slot numbers_with_gap(pluss::make_series({1.0, std::nan("")}), pluss::make_series({true, true}));
  REQUIRE(numbers_with_gap.fillinvalid(0.0).nnan() == 0);
}

TEST_CASE("Stream and Slot: fillnull_ takes a string literal", "[stream][slot][fill]") {
  Stream stream_text(pluss::make_note({"a", "b"}), pluss::make_series({true, false}));
  stream_text.fillnull_("zz");
  REQUIRE(stream_text.nnull() == 0);
  REQUIRE(stream_text.as_note().at(1) == "zz");
  Slot slot_text(pluss::make_note({"a", "b"}), pluss::make_series({true, false}));
  slot_text.fillnull_("zz");
  REQUIRE(slot_text.nnull() == 0);
  REQUIRE(cells_of(slot_text) == std::vector<std::string>{"a", "zz"});
}

TEST_CASE("Slot: the Policy hint appears only for a slot that mixes kinds", "[slot][errors]") {
  const Slot text = words<Slot>({"a", "b"});
  const auto plain = failure_of([&] { (void)text.replace(1.0, 2.0); });
  REQUIRE(plain == "Slot::replace: every non-null cell must be numeric Series");
  const Slot nums = numbers<Slot>({1.0, 2.0});
  REQUIRE(failure_of([&] { (void)nums.replace(pluss::make_note({"a"}), pluss::make_note({"b"})); }) ==
          "Slot::replace: every non-null cell must be text");
  const auto mixed = Slot::mix({1.0, "a"});
  REQUIRE(failure_of([&] { (void)mixed.replace(1.0, 2.0); }).find("Policy::series_only") != std::string::npos);
  REQUIRE(failure_of([&] { (void)text.isfinite(); }) == "Slot::isfinite: every non-null cell must be numeric Series");
}

TEST_CASE("Stream, Slot and Shelf: fillnull takes a literal zero and other integers", "[stream][slot][fill]") {
  const auto values = pluss::make_series({1.0, 2.0, 3.0});
  const auto valid = pluss::make_series({true, false, true});
  Stream stream(values, valid);
  Slot slot(values, valid);
  CHECK(stream.fillnull(0).nnull() == 0);
  CHECK(slot.fillnull(0).nnull() == 0);
  CHECK(pluss::table::Shelf(values, valid).fillnull(0).nnull() == 0);
  CHECK(stream.fillnull_(7).nnull() == 0);
  CHECK(slot.fillnull_(7).nnull() == 0);
}

TEST_CASE("Slot: a statistic with too few values is a null value, as on a Stream", "[slot][reduce]") {
  const auto one = pluss::make_series({2.0});
  const auto two = pluss::make_series({2.0, 3.0});
  const Stream stream(one);
  const Slot slot(one);
  const pluss::table::StatisticOptions two_wanted{1, 2};
  CHECK(stream.se(pluss::table::ErrorTarget::Mean, two_wanted).stream().nnull() == 1);
  CHECK(slot.se(pluss::table::ErrorTarget::Mean, two_wanted).is_null());
  CHECK(slot.var(two_wanted).is_null());
  CHECK(slot.std(two_wanted).is_null());
  CHECK(Slot(two).skew().is_null());
  CHECK(Slot(two).kurtosis().is_null());
  CHECK(slot.covar(slot, two_wanted).is_null());
  CHECK_FALSE(Slot(two).se().is_null());
}

TEST_CASE("Stream and Slot: cumulative methods and count(false) name themselves in errors", "[stream][slot][errors]") {
  const Stream stream = words<Stream>({"a", "b"});
  for (const auto& [name, call] : std::vector<std::pair<std::string, std::function<void()>>>{
           {"cumsum", [&] { (void)stream.cumsum(); }},
           {"cumprod", [&] { (void)stream.cumprod(); }},
           {"cummin", [&] { (void)stream.cummin(); }},
           {"cummax", [&] { (void)stream.cummax(); }}}) {
    CAPTURE(name);
    CHECK_THAT(failure_of(call), Catch::Matchers::ContainsSubstring("Stream::" + name));
  }
  const auto counted = failure_of([] { (void)numbers<Stream>({1.0, 2.0}).count(false); });
  CHECK_THAT(counted, Catch::Matchers::ContainsSubstring("Stream::count(false)"));
  CHECK_FALSE(has_word(counted, "Series::count"));
  CHECK_THAT(failure_of([] { (void)numbers<Slot>({1.0, 2.0}).count(false); }),
             Catch::Matchers::ContainsSubstring("Slot::count(false)"));
}

TEST_CASE("Slot: ordering methods say what is wrong on mixed and all-null slots", "[slot][reduce][errors]") {
  const Slot mixed = Slot::mix({1.5, "pear", 9.0});
  const Slot gaps = Slot::mix({pluss::series::null, pluss::series::null});
  for (const auto& [name, call] : std::vector<std::pair<std::string, std::function<void(const Slot&)>>>{
           {"min", [](const Slot& s) { (void)s.min(); }},
           {"max", [](const Slot& s) { (void)s.max(); }},
           {"csmin", [](const Slot& s) { (void)s.csmin(); }},
           {"csmax", [](const Slot& s) { (void)s.csmax(); }},
           {"mode", [](const Slot& s) { (void)s.mode(); }}}) {
    CAPTURE(name);
    const auto on_mixed = failure_of([&] { call(mixed); });
    CHECK_THAT(on_mixed, Catch::Matchers::ContainsSubstring("Slot::" + name));
    CHECK_THAT(on_mixed, Catch::Matchers::ContainsSubstring("Policy"));
    CHECK_THAT(failure_of([&] { call(gaps); }), Catch::Matchers::ContainsSubstring("Slot::" + name));
  }
  CHECK(mixed.min(Policy::series_only).to_dbl() == 1.5);
}

TEST_CASE("Slot: any and all answer on empty or all-null slots and take a Policy", "[slot][reduce]") {
  const Slot gaps = Slot::mix({pluss::series::null, pluss::series::null});
  CHECK(gaps.any().as_series().host<bool>().front() == false);
  CHECK(gaps.all().as_series().host<bool>().front() == true);
  const Slot mixed = Slot::mix({true, "pear", false});
  CHECK(mixed.any(true, Policy::series_only).as_series().host<bool>().front() == true);
  CHECK(mixed.all(true, Policy::series_only).as_series().host<bool>().front() == false);
  CHECK_THAT(failure_of([&] { (void)mixed.any(); }), Catch::Matchers::ContainsSubstring("Policy"));
}

TEST_CASE("Slot: any and all refuse text in Bool terms", "[slot][reduce][errors]") {
  const Slot mixed = Slot::mix({true, "pear"});
  const Slot text = Slot::mix({"fig", "pear"});
  for (const auto& [name, call] : std::vector<std::pair<std::string, std::function<void(const Slot&)>>>{
           {"Slot::any", [](const Slot& s) { (void)s.any(); }},
           {"Slot::all", [](const Slot& s) { (void)s.all(); }}}) {
    CAPTURE(name);
    CHECK(failure_of([&] { call(text); }) == name + ": every non-null cell must be true or false");
    CHECK_THAT(failure_of([&] { call(mixed); }),
               Catch::Matchers::ContainsSubstring(name + ": every non-null cell must be true or false") &&
                   Catch::Matchers::ContainsSubstring("Policy::series_only"));
  }
}
