#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace pluss::codeh {

// Time zones from the IANA database (compiled into TzData.inc by tools/gen_tzdata.py).
// - Timeline ticks are always UTC epoch nanos.
// - TimeZone gives the UTC offset for a given instant, in whole seconds because historical offsets such as local mean
//   time are not whole minutes, and turns a local wall time back into an instant.
// Every zone and link name in the database is known, matched without regard to letter case.
class TimeZone {
public:
  static TimeZone load(std::string_view name);

  std::string_view name() const noexcept { return name_; }

  // Offset in seconds east of UTC at a given UTC instant.
  // Example: -25200 for America/Edmonton standard time.
  int offset_seconds_at_utc(std::int64_t utc_epoch_nanos) const;

  // Offset in minutes east of UTC, truncated toward zero, for display.
  int offset_minutes_at_utc(std::int64_t utc_epoch_nanos) const { return offset_seconds_at_utc(utc_epoch_nanos) / 60; }

  // Convert a naive local wall time (epoch nanos interpreted in local clock)
  // into a UTC epoch nanos.
  //
  // fold: for ambiguous times (fall-back overlap):
  //   0 => earlier (DST side), 1 => later (standard side)
  // nonexistent: "raise" or "shift_forward" (spring-forward gap; the result is the instant the gap ends)
  std::int64_t local_to_utc(std::int64_t local_epoch_nanos, int fold, std::string_view nonexistent) const;

  // One rule of a POSIX TZ string such as "MST7MDT,M3.2.0,M11.1.0": the zone's offsets after its last listed transition.
  struct Rule {
    struct Day {
      char kind = 'M';        // 'M' month.week.weekday, 'J' day of year 1..365 without Feb 29, 'N' day of year 0..365
      int month = 1, week = 1, weekday = 0, day = 0;
      int seconds = 7200;     // local time of the change, may be negative or over a day
    };
    bool defined = false;
    bool has_dst = false;
    int std_offset = 0;       // seconds east of UTC
    int dst_offset = 0;
    Day start, end;
  };

  struct Zone; // one zone's compiled transitions (TzData.inc)

private:
  TimeZone(std::string name, const Zone *zone, Rule rule) : name_(std::move(name)), zone_(zone), rule_(rule) {}

  std::string name_;
  const Zone *zone_ = nullptr; // null for UTC
  Rule rule_;
};

} // namespace pluss::codeh
