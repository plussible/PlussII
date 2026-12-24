#include <catch2/catch_test_macros.hpp>
#include <pluss/pluss.h>

#include <cstdint>
#include <type_traits>
#include <vector>

static_assert(!std::is_default_constructible_v<pluss::Duration>);

TEST_CASE("Duration metadata distinguishes rank from cardinality",
          "[codeh][duration][metadata]") {
  const auto scalar = pluss::duration::seconds(90);
  const auto singleton = pluss::duration::seconds({90});
  const auto matrix = pluss::duration::hours({1, 2, 3, 4}, {2, 2});
  const auto cube = pluss::duration::nanos({1, 2, 3, 4}, {2, 1, 2});
  const auto empty = pluss::duration::zeros({2, 0, 3});

  REQUIRE(scalar.defined());
  REQUIRE(scalar.dim() == 0);
  REQUIRE(scalar.numel() == 1);
  REQUIRE(scalar.sizes().empty());

  REQUIRE(singleton.dim() == 1);
  REQUIRE(singleton.numel() == 1);
  REQUIRE(std::vector<std::int64_t>(singleton.sizes().begin(), singleton.sizes().end()) ==
          std::vector<std::int64_t>{1});

  REQUIRE(matrix.dim() == 2);
  REQUIRE(matrix.numel() == 4);
  REQUIRE(std::vector<std::int64_t>(matrix.sizes().begin(), matrix.sizes().end()) ==
          std::vector<std::int64_t>{2, 2});

  REQUIRE(cube.dim() == 3);
  REQUIRE(cube.numel() == 4);
  REQUIRE(std::vector<std::int64_t>(cube.sizes().begin(), cube.sizes().end()) ==
          std::vector<std::int64_t>{2, 1, 2});

  REQUIRE(empty.defined());
  REQUIRE(empty.dim() == 3);
  REQUIRE(empty.numel() == 0);
  REQUIRE(std::vector<std::int64_t>(empty.sizes().begin(), empty.sizes().end()) ==
          std::vector<std::int64_t>{2, 0, 3});
}

TEST_CASE("Duration host preserves exact nanoseconds and NaT",
          "[codeh][duration][metadata]") {
  const std::vector<std::int64_t> ticks{
      9'007'199'254'740'993LL, -1LL, pluss::Duration::kNaT};
  const auto value = pluss::duration::nanos(ticks);

  REQUIRE(value.host() == ticks);
}

TEST_CASE("flat Duration shortcut forwards to the canonical factory",
          "[codeh][duration][factory]") {
  const auto flat = pluss::make_duration(
      {1, 2, 3, 4}, {2, 2}, pluss::duration::Unit::Seconds);
  const auto canonical = pluss::duration::make(
      {1, 2, 3, 4}, {2, 2}, pluss::duration::Unit::Seconds);

  REQUIRE(flat.host() == canonical.host());
  REQUIRE(std::vector<std::int64_t>(flat.sizes().begin(), flat.sizes().end()) ==
          std::vector<std::int64_t>{2, 2});
}

TEST_CASE("Duration and Timeline slice give views of one axis that share the stored cells",
          "[codeh][duration][timeline][slice]") {
  const auto spans = pluss::duration::seconds({1, 2, 3, 4, 5, 6});
  const auto middle = spans.slice(0, 1, 4);
  REQUIRE(middle.numel() == 3);
  REQUIRE(middle.dim() == 1);
  REQUIRE(middle.host() == std::vector<std::int64_t>{2000000000, 3000000000, 4000000000});
  REQUIRE(spans.slice(0, -2, 6).host() == std::vector<std::int64_t>{5000000000, 6000000000});
  REQUIRE(spans.slice(0, 2, 2).numel() == 0);
  REQUIRE_THROWS_AS(spans.slice(1, 0, 1), pluss::Error);

  const auto grid = pluss::duration::seconds({1, 2, 3, 4, 5, 6}, {3, 2});
  const auto rows = grid.slice(0, 1, 3);
  REQUIRE(std::vector<std::int64_t>(rows.sizes().begin(), rows.sizes().end()) == std::vector<std::int64_t>{2, 2});
  REQUIRE(rows.host() == std::vector<std::int64_t>{3000000000, 4000000000, 5000000000, 6000000000});

  const auto when = pluss::timeline::from_epoch_seconds(pluss::make_series(std::vector<std::int64_t>{10, 20, 30, 40, 50}), "UTC");
  const auto part = when.slice(0, 1, 4);
  REQUIRE(part.numel() == 3);
  REQUIRE(part.ticks() == std::vector<std::int64_t>{20000000000, 30000000000, 40000000000});
  REQUIRE(part.tz() == when.tz());
  REQUIRE(when.slice(0, 0, 5).ticks() == when.ticks());
}
