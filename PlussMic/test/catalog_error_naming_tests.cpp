#include <catch2/catch_test_macros.hpp>
#include <pluss/pluss.h>

#include <string>
#include <string_view>
#include <vector>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

namespace {
Catalog sample() {
  return Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))},
                  {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}});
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

TEST_CASE("catalog errors name the catalog, not the frame it uses inside", "[catalog][errors]") {
  const auto data = sample();
  const std::vector<std::string_view> missing{"height"};
  for (const auto& text : {message_of([&] { (void)data.top("height", 1); }), message_of([&] { (void)data.bottom("height", 1); }),
                           message_of([&] { (void)data.arrange({"height"}); }), message_of([&] { (void)data.reorder({"height"}); }),
                           message_of([&] { (void)data.drop_duplicates(missing); })}) {
    INFO(text);
    CHECK(!text.empty());
    CHECK(text.find("DataFrame") == std::string::npos);
    CHECK(text.find("Shelf") == std::string::npos);
    CHECK(text.find("Catalog") != std::string::npos);
    CHECK(text.find("unknown key 'height'") != std::string::npos);
  }
}

TEST_CASE("a negative row count is refused by name", "[catalog][errors]") {
  const auto data = sample();
  CHECK(message_of([&] { (void)data.top("score", -1); }).find("Catalog::top: n must be >= 0") != std::string::npos);
  CHECK(message_of([&] { (void)data.bottom("score", -1); }).find("Catalog::bottom: n must be >= 0") != std::string::npos);
}

TEST_CASE("an undefined catalog is refused by every row method", "[catalog][errors]") {
  const Catalog none;
  CHECK(!message_of([&] { (void)none.top("score", 1); }).empty());
  CHECK(!message_of([&] { (void)none.shift(); }).empty());
  CHECK(!message_of([&] { (void)none.rank(); }).empty());
  CHECK(!message_of([&] { (void)none.duplicated(); }).empty());
  CHECK(!message_of([&] { (void)none.transpose(); }).empty());
}

TEST_CASE("top and bottom keep whole rows, and ignore a missing value", "[catalog][rows]") {
  const auto data = Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
                             {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))}});
  const auto best = data.top("score", 2);
  CHECK(best.keys("visits").as_series().host<double>() == std::vector<double>{30.0, 10.0});
  const auto worst = data.bottom("score", 2);
  CHECK(worst.keys("visits").as_series().host<double>() == std::vector<double>{40.0, 10.0});
}
