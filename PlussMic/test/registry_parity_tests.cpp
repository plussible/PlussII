#include <catch2/catch_test_macros.hpp>
#include <pluss/pluss.h>

#include <string>
#include <vector>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

namespace {
Registry sample() {
  return Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))}});
}
std::string message_of(const auto& call) {
  try {
    call();
  } catch (const pluss::Error& e) {
    return e.message();
  }
  return {};
}
}  // namespace

TEST_CASE("sort takes a field and a direction in one call", "[registry][sort]") {
  const auto data = sample();
  const auto up = data.sort("score");
  CHECK(up.tracks("visits").as_series().host<double>() == std::vector<double>{20.0, 40.0, 10.0, 30.0});
  const auto down = data.sort("score", false);
  CHECK(down.tracks("visits").as_series().host<double>() == std::vector<double>{30.0, 10.0, 40.0, 20.0});
  CHECK(data.sort(std::string_view("score")).equals(up));
}

TEST_CASE("sort takes several fields with a direction each", "[registry][sort]") {
  const auto data = Registry({{"g", Slot(pluss::make_series({1.0, 2.0, 1.0, 2.0}))}, {"v", Slot(pluss::make_series({4.0, 3.0, 2.0, 1.0}))}});
  const auto out = data.sort({"g", "v"}, {true, false});
  CHECK(out.tracks("v").as_series().host<double>() == std::vector<double>{4.0, 2.0, 3.0, 1.0});
  CHECK(message_of([&] { (void)data.sort({"g", "v"}, {true}); }).find("one direction is needed for each track") != std::string::npos);
  CHECK(!message_of([&] { (void)data.sort("height"); }).empty());
  CHECK(!message_of([&] { (void)Registry().sort("g"); }).empty());
}

TEST_CASE("a reduction leaves a field that is not numbers out", "[registry][reduce]") {
  const auto data = Registry({{"city", Slot(pluss::make_note({"Accra", "Tema"}))}, {"score", Slot(pluss::make_series({1.0, 3.0}))}});
  const auto down = data.sum();
  REQUIRE(down.size() == 1);
  CHECK(down.as_series().host<double>() == std::vector<double>{4.0});
  const auto across = data.sum(pluss::scribble::Axis::Field);
  CHECK(across.as_series().host<double>() == std::vector<double>{1.0, 3.0});
  CHECK(data.mean().size() == 1);
  CHECK(data.max(pluss::scribble::Axis::Field).size() == 2);
}

TEST_CASE("errors through the catalog are in the registry's words", "[registry][errors]") {
  const auto data = sample();
  for (const auto& text : {message_of([&] { (void)data.top("height", 1); }), message_of([&] { (void)data.top("score", -1); }),
                           message_of([&] { (void)data.add(Registry({{"score", Slot(pluss::make_series({1.0}))}}), pluss::mic::Policy::Ragged{.domain = pluss::mic::Policy::Domain::Exact}); })}) {
    INFO(text);
    CHECK(!text.empty());
    CHECK(text.find("Catalog") == std::string::npos);
    CHECK(text.find("Stream") == std::string::npos);
  }
  CHECK(message_of([&] { (void)Registry().top("score", 1); }).find("undefined handle") != std::string::npos);
}

TEST_CASE("clean keeps the other fields", "[registry][text]") {
  const auto data = Registry({{"text", Slot(pluss::make_note({"Hello, World!", " fine  day "}))}, {"id", Slot(pluss::make_series({1.0, 2.0}))}});
  const auto cleaned = data.clean("text");
  CHECK(cleaned.nfields() == 2);
  CHECK(cleaned.contains("id"));
}

TEST_CASE("errors that pass through the catalog never name it", "[registry][errors]") {
  const auto data = Registry({{"score", Slot(pluss::make_series({1.0, 2.0, 3.0}))}, {"visits", Slot(pluss::make_series({4.0, 5.0, 6.0}))}});
  const std::vector<std::string> texts = {
      message_of([&] { (void)data.merge(data, "zzz", "inner"); }),
      message_of([&] { (void)data.merge(data, "score", "sideways"); }),
      message_of([&] { (void)data.factor("zzz"); }),
      message_of([&] { (void)data.tally({"zzz"}, 3, true); }),
      message_of([&] { (void)data.place("score", "zzz", true); }),
      message_of([&] { (void)data.reorder({"zzz"}); }),
      message_of([&] { (void)data.split(2.0); }),
      message_of([&] { (void)data.observe(9); }),
      message_of([&] { (void)data.reduce({"mode"}); }),
      message_of([&] { (void)data.drop("zzz"); }),
      message_of([&] { (void)data.rename("zzz", "x"); }),
      message_of([&] { (void)data.sql().execute("select * from nope"); }),
  };
  for (const auto& text : texts) {
    INFO(text);
    CHECK(!text.empty());
    for (const char* word : {"Catalog", "DataFrame", "Stream", "catalog", " key", "column"}) CHECK(text.find(word) == std::string::npos);
  }
}

TEST_CASE("copy and rename_ keep the title", "[registry][title]") {
  auto data = Registry({{"score", Slot(pluss::make_series({1.0, 2.0}))}});
  data.title_("Sales").rename_("score", "points");
  CHECK(data.title() == "Sales");
  CHECK(data.copy().title() == "Sales");
  CHECK(data.contains("points"));
}

TEST_CASE("the forms Catalog has that Registry lacked", "[registry][parity]") {
  const auto a = Registry({{"x", Slot(pluss::make_series({1.0, 2.0, 3.0}))}, {"y", Slot(pluss::make_series({4.0, 5.0, 6.0}))}});
  const auto b = Registry({{"x", Slot(pluss::make_series({1.0, 2.0, 3.0000001}))}, {"y", Slot(pluss::make_series({4.0, 5.0, 6.0}))}});
  CHECK(!a.equals(b));
  CHECK(a.equals(b, 1e-6, 1e-6));
  CHECK(!a.equals(b, 0.0, 0.0));

  const auto assigned = a.assign({{"z", Slot(pluss::make_series({7.0, 8.0, 9.0}))}, {"x", Slot(pluss::make_series({0.0, 0.0, 0.0}))}});
  CHECK(assigned.nfields() == 3);
  CHECK(assigned.get("x")->size() == 3);

  const auto derived = a.derive("x", "y", "add", "s");
  CHECK(derived.contains("s"));
  CHECK(derived.nfields() == 3);

  const auto ragged = Registry({{"x", Slot(pluss::make_series({1.0, 2.0, 3.0}))}, {"y", Slot(pluss::make_series({4.0}))}});
  const auto nulls = ragged.isnull(pluss::kindle::TabelizePolicy{.align = pluss::kindle::Align::Outer});
  CHECK(nulls.nfields() == 2);
  const auto notnulls = ragged.notnull(pluss::kindle::TabelizePolicy{.align = pluss::kindle::Align::Outer});
  CHECK(notnulls.nfields() == 2);
  CHECK(ragged.tabelize(0.0).ncases() == 3);
  CHECK(ragged.tabelize(pluss::kindle::TabelizePolicy{.align = pluss::kindle::Align::Outer}).ncases() == 3);

  const auto s = Slot(pluss::make_series({1.0, 2.0, 3.0}));
  CHECK((s + 1.0).as_series().host<double>() == std::vector<double>{2.0, 3.0, 4.0});
  CHECK((10.0 - s).as_series().host<double>() == std::vector<double>{9.0, 8.0, 7.0});
  CHECK((s * s).as_series().host<double>() == std::vector<double>{1.0, 4.0, 9.0});
  CHECK((2.0 < s).as_series().host<bool>() == std::vector<bool>{false, false, true});
}

TEST_CASE("text against a number: numbers in text compare as numbers, other text is never equal", "[registry][compare]") {
  const auto text = Slot(pluss::make_note({"Accra", "3", "Tema"}));
  CHECK(text.eq(3.0).as_series().host<bool>() == std::vector<bool>{false, true, false});
  CHECK(text.ne(3.0).as_series().host<bool>() == std::vector<bool>{true, false, true});
  const auto numbers = Slot(pluss::make_series({1.0, 2.0}));
  CHECK(numbers.gt(1.5).as_series().host<bool>() == std::vector<bool>{false, true});
}
