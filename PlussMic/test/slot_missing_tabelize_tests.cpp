#include <catch2/catch_test_macros.hpp>
#include <pluss/pluss.h>

#include <sstream>
#include <string>

using pluss::scribble::Slot;

TEST_CASE("a column with every value missing keeps its kind", "[slot][missing]") {
  const auto numbers = Slot(pluss::make_series({1.0, 2.0})).shift(10).tabelize();
  CHECK(numbers.kind() == pluss::table::ShelfKind::Series);
  CHECK(numbers.size() == 2);
  CHECK(numbers.nnull() == 2);

  const auto words = Slot(pluss::make_note({"fig", "pear"})).shift(10).tabelize();
  CHECK(words.kind() == pluss::table::ShelfKind::Note);
  CHECK(words.nnull() == 2);

  const auto days = Slot(pluss::make_timeline({"2025-01-01"})).shift(3).tabelize();
  CHECK(days.kind() == pluss::table::ShelfKind::Timeline);
  CHECK(days.nnull() == 1);

  const auto spans = Slot(pluss::duration::nanos({1, 2}, {2})).shift(5).tabelize();
  CHECK(spans.kind() == pluss::table::ShelfKind::Duration);
  CHECK(spans.nnull() == 2);
}

TEST_CASE("a mixed slot is refused by the method that was called", "[slot][mixed]") {
  const auto mixed = Slot::mix({1.0, "fig"});
  const auto message = [](auto&& call) -> std::string {
    try {
      call();
    } catch (const pluss::Error& e) {
      return e.message();
    }
    return "no error";
  };
  CHECK(message([&] { (void)mixed.distinct(); }).find("Slot::distinct: a mixed slot") != std::string::npos);
  CHECK(message([&] { (void)mixed.freq(); }).find("Slot::freq: a mixed slot") != std::string::npos);
  CHECK(message([&] { (void)mixed.tabelize(); }).find("Slot::tabelize: a mixed slot") != std::string::npos);
}

TEST_CASE("top and bottom refuse a negative count, as DataFrame does", "[top][bottom]") {
  const auto data = pluss::make_series({3.0, 1.0});
  CHECK_THROWS_AS(pluss::table::Shelf(data).top(-1), pluss::Error);
  CHECK_THROWS_AS(pluss::table::Shelf(data).bottom(-1), pluss::Error);
  CHECK_THROWS_AS(pluss::kindle::Stream(data).top(-1), pluss::Error);
  CHECK_THROWS_AS(Slot(data).bottom(-1), pluss::Error);
  CHECK(Slot(data).top(0).size() == 0);
}

TEST_CASE("naming calls refuse an undefined handle on Slot and Stream alike", "[slot][name]") {
  const Slot slot;
  const pluss::kindle::Stream stream;
  CHECK_THROWS_AS(slot.named(), pluss::Error);
  CHECK_THROWS_AS(slot.name(), pluss::Error);
  CHECK_THROWS_AS(slot.unname(), pluss::Error);
  CHECK_THROWS_AS(stream.named(), pluss::Error);
  CHECK_THROWS_AS(stream.unname(), pluss::Error);
}

TEST_CASE("a name travels between Slot and Shelf, and times print as dates", "[slot][name]") {
  const auto named = Slot(pluss::make_series({1.0})).name("price");
  CHECK(named.tabelize().name() == "price");
  CHECK(Slot::from_shelf(named.tabelize()).name() == "price");
  std::ostringstream out;
  out << Slot(pluss::make_timeline({"2025-06-15"}));
  CHECK(out.str().find("2025-06-15") != std::string::npos);
}

TEST_CASE("an accessor error names the class that was called", "[stream][slot][errors]") {
  const auto message = [](auto&& call) -> std::string {
    try {
      call();
    } catch (const pluss::Error& e) {
      return e.message();
    }
    return "no error";
  };
  const pluss::kindle::Stream stream(pluss::make_series({1.0}));
  const Slot slot(pluss::make_series({1.0}));
  CHECK(message([&] { (void)stream.nt().upper(); }).find("Shelf") == std::string::npos);
  CHECK(message([&] { (void)stream.tl().year(); }).find("Shelf") == std::string::npos);
  CHECK(message([&] { (void)slot.ts().rolling(0, pluss::table::WindowStatistic::Mean); }).find("Stream") == std::string::npos);
  CHECK(message([&] { (void)Slot::from_shelf(pluss::table::Shelf()); }).find("undefined Slot") == std::string::npos);
}
