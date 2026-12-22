#include <pluss/pluss.h>

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <vector>

namespace {

template <class T>
std::vector<T> values_of(const pluss::Series& values) {
  return values.host<T>().array().data;
}

} // namespace

TEST_CASE("Timeline calendar fields honor ranges missingness and ISO boundaries", "[timeline-calendar-fields]") {
  const auto values = pluss::timeline::make({
      "2020-12-31T23:59:59.123456789Z",
      "2021-01-01T00:00:00.987654321Z",
      "2024-02-29T06:07:08.009010011Z",
      "",
  });

  REQUIRE(values_of<std::int32_t>(values.year()) == std::vector<std::int32_t>{2020, 2021, 2024, -1});
  REQUIRE(values_of<std::int32_t>(values.month()) == std::vector<std::int32_t>{12, 1, 2, -1});
  REQUIRE(values_of<std::int32_t>(values.day()) == std::vector<std::int32_t>{31, 1, 29, -1});
  REQUIRE(values_of<std::int32_t>(values.hour()) == std::vector<std::int32_t>{23, 0, 6, -1});
  REQUIRE(values_of<std::int32_t>(values.minute()) == std::vector<std::int32_t>{59, 0, 7, -1});
  REQUIRE(values_of<std::int32_t>(values.second()) == std::vector<std::int32_t>{59, 0, 8, -1});
  REQUIRE(values_of<std::int64_t>(values.nanosecond()) == std::vector<std::int64_t>{123456789, 987654321, 9010011, -1});
  REQUIRE(values_of<std::int32_t>(values.microsecond()) == std::vector<std::int32_t>{123456, 987654, 9010, -1});
  REQUIRE(values_of<std::int32_t>(values.millisecond()) == std::vector<std::int32_t>{123, 987, 9, -1});
  REQUIRE(values_of<std::int32_t>(values.weekday()) == std::vector<std::int32_t>{3, 4, 3, -1});
  REQUIRE(values_of<std::int32_t>(values.dayofyear()) == std::vector<std::int32_t>{366, 1, 60, -1});
  REQUIRE(values_of<std::int32_t>(values.quarter()) == std::vector<std::int32_t>{4, 1, 1, -1});
  REQUIRE(values_of<std::int32_t>(values.week()) == std::vector<std::int32_t>{53, 53, 9, -1});
}

TEST_CASE("Timeline calendar fields use presentation timezone", "[timeline-calendar-fields]") {
  const auto utc = pluss::timeline::make("2024-03-01T00:30:00Z");
  const auto local = utc.tz_convert("America/New_York");

  REQUIRE(utc.ticks() == local.ticks());
  REQUIRE(utc.month().item<std::int32_t>() == 3);
  REQUIRE(utc.day().item<std::int32_t>() == 1);
  REQUIRE(utc.hour().item<std::int32_t>() == 0);
  REQUIRE(utc.dayofyear().item<std::int32_t>() == 61);
  REQUIRE(local.month().item<std::int32_t>() == 2);
  REQUIRE(local.day().item<std::int32_t>() == 29);
  REQUIRE(local.hour().item<std::int32_t>() == 19);
  REQUIRE(local.dayofyear().item<std::int32_t>() == 60);
}

TEST_CASE("Timeline calendar fields preserve shape", "[timeline-calendar-fields]") {
  const auto matrix = pluss::timeline::make({
      {"2024-01-01T00:00:00Z", "2024-04-01T00:00:00Z"},
      {"2024-07-01T00:00:00Z", "2024-10-01T00:00:00Z"},
  });

  REQUIRE(matrix.quarter().sizes().vec() == std::vector<std::int64_t>{2, 2});
  REQUIRE(values_of<std::int32_t>(matrix.quarter()) == std::vector<std::int32_t>{1, 2, 3, 4});
}

TEST_CASE("Timeline reads the clock of any IANA zone in any year", "[timeline-calendar-fields][timezone]") {
  const auto fields = [](const char *instant, const char *zone) {
    const auto local = pluss::timeline::make({instant}).tz_convert(zone);
    return std::vector<std::int32_t>{values_of<std::int32_t>(local.hour()).front(), values_of<std::int32_t>(local.minute()).front(),
                                     values_of<std::int32_t>(local.second()).front()};
  };
  using Fields = std::vector<std::int32_t>;
  // Half-hour and 45-minute zones.
  REQUIRE(fields("2024-01-01T00:00:00Z", "Asia/Kolkata") == Fields{5, 30, 0});
  REQUIRE(fields("2024-01-01T00:00:00Z", "Asia/Kathmandu") == Fields{5, 45, 0});
  // Daylight saving in both hemispheres, and a 30-minute step.
  REQUIRE(fields("2024-07-01T12:00:00Z", "Europe/Paris") == Fields{14, 0, 0});
  REQUIRE(fields("2024-01-01T00:00:00Z", "Australia/Lord_Howe") == Fields{11, 0, 0});
  REQUIRE(fields("2024-07-01T00:00:00Z", "Australia/Lord_Howe") == Fields{10, 30, 0});
  // Years before 2007: British Standard Time held all year in 1969, and local mean time in 1900 had seconds in its offset.
  REQUIRE(fields("1969-01-01T12:00:00Z", "Europe/London") == Fields{13, 0, 0});
  REQUIRE(fields("1900-01-01T12:00:00Z", "America/Edmonton") == Fields{4, 26, 8});
  // Rules that changed: the United States moved its change dates in 2007.
  REQUIRE(fields("2006-03-20T12:00:00Z", "America/New_York") == Fields{7, 0, 0});
  REQUIRE(fields("2007-03-20T12:00:00Z", "America/New_York") == Fields{8, 0, 0});
  // Names match without regard to letter case, and an unknown name is refused.
  REQUIRE(fields("2024-01-01T00:00:00Z", "asia/tokyo") == Fields{9, 0, 0});
  REQUIRE_THROWS(pluss::timeline::make({"2024-01-01T00:00:00Z"}).tz_convert("Mars/Olympus_Mons"));
}

TEST_CASE("Timeline localizes a wall time in any IANA zone", "[timeline-calendar-fields][timezone]") {
  const auto wall = pluss::timeline::make({"2024-03-31T02:30:00Z"});
  // 02:30 on the morning Paris moves its clocks forward does not exist.
  REQUIRE_THROWS(wall.tz_localize("Europe/Paris"));
  REQUIRE(values_of<std::int32_t>(wall.tz_localize("Europe/Paris", 0, "shift_forward").tz_convert("UTC").hour()).front() == 1);
  // 02:30 on the morning of the end of summer time in Paris happens twice.
  const auto twice = pluss::timeline::make({"2024-10-27T02:30:00Z"});
  const auto early = twice.tz_localize("Europe/Paris", 0).tz_convert("UTC");
  const auto late = twice.tz_localize("Europe/Paris", 1).tz_convert("UTC");
  REQUIRE(values_of<std::int32_t>(early.hour()).front() == 0);
  REQUIRE(values_of<std::int32_t>(late.hour()).front() == 1);
}
