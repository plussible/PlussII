#include <catch2/catch_test_macros.hpp>
#include <pluss/pluss.h>

#include <vector>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;
namespace P = pluss::mic::Policy;

namespace {
Catalog longer() { return Catalog({{"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))}}); }
Catalog shorter() { return Catalog({{"x", Stream(pluss::make_series({10.0, 20.0}))}}); }
std::vector<double> values(const Catalog& c) { return c.keys("x").as_series().host<double>(); }
}  // namespace

TEST_CASE("by default a row one side lacks is left out", "[catalog][ragged]") {
  CHECK(values(longer().add(shorter())) == std::vector<double>{11.0, 22.0});
}

TEST_CASE("tail alignment meets the last rows", "[catalog][ragged]") {
  P::Ragged policy;
  policy.alignment = P::Matching::Tail;
  CHECK(values(longer().add(shorter(), policy)) == std::vector<double>{13.0, 24.0});
}

TEST_CASE("tail alignment with Fill keeps the longer side whole", "[catalog][ragged]") {
  P::Ragged policy;
  policy.alignment = P::Matching::Tail;
  policy.absent = P::Absent::Fill;
  policy.fill = pluss::mic::FillValue(0.0);
  CHECK(values(longer().add(shorter(), policy)) == std::vector<double>{1.0, 2.0, 13.0, 24.0});
  CHECK(values(longer().sub(shorter(), policy)) == std::vector<double>{1.0, 2.0, -7.0, -16.0});
}

TEST_CASE("tail alignment with Null makes the earlier rows missing", "[catalog][ragged]") {
  P::Ragged policy;
  policy.alignment = P::Matching::Tail;
  policy.absent = P::Absent::Null;
  const auto out = longer().add(shorter(), policy).keys("x");
  CHECK(out.size() == 4);
  CHECK(out.nnull() == 2);
  const auto rows = out.as_series().host<double>();
  CHECK(rows[2] == 13.0);
  CHECK(rows[3] == 24.0);
}

TEST_CASE("head alignment pads at the end", "[catalog][ragged]") {
  P::Ragged policy;
  policy.absent = P::Absent::Fill;
  policy.fill = pluss::mic::FillValue(0.0);
  CHECK(values(longer().add(shorter(), policy)) == std::vector<double>{11.0, 22.0, 3.0, 4.0});
}
