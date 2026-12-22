#include "CodeH/core/TimeZone.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <string>

#include "CodeH/core/Errors.h"

namespace pluss::codeh {

using namespace std::chrono;

namespace {

constexpr std::int64_t kNanosPerSecond = 1'000'000'000LL;
constexpr std::int64_t kSecondsPerDay = 86'400LL;

std::int64_t floor_div(std::int64_t a, std::int64_t b) {
  std::int64_t q = a / b;
  if ((a % b != 0) && ((a < 0) != (b < 0))) --q;
  return q;
}

} // namespace

struct TzType {
  std::int32_t offset;
  std::uint8_t dst;
};

struct TimeZone::Zone {
  int count;                   // transitions
  const std::int64_t *trans;   // UTC seconds, ascending
  const std::uint8_t *idx;     // type after each transition
  int type_count;
  const TzType *types;
  const char *footer;          // POSIX rule for the time after the last transition
};

namespace {

struct TzName {
  const char *name;
  int zone;
};

using TzZone = TimeZone::Zone;

#include "CodeH/core/TzData.inc"

// --- POSIX TZ rule ----------------------------------------------------------------------------------------------------------

bool skip_name(const char *&p) {
  if (*p == '<') {
    while (*p && *p != '>') ++p;
    if (*p != '>') return false;
    ++p;
    return true;
  }
  const char *start = p;
  while (std::isalpha(static_cast<unsigned char>(*p))) ++p;
  return p - start >= 3;
}

// [+-]hh[:mm[:ss]] in seconds.
bool read_time(const char *&p, int &out) {
  int sign = 1;
  if (*p == '+') ++p; else if (*p == '-') { sign = -1; ++p; }
  if (!std::isdigit(static_cast<unsigned char>(*p))) return false;
  int parts[3] = {0, 0, 0};
  for (int i = 0; i < 3; ++i) {
    char *end = nullptr;
    parts[i] = static_cast<int>(std::strtol(p, &end, 10));
    p = end;
    if (*p == ':' && i < 2) ++p; else break;
  }
  out = sign * (parts[0] * 3600 + parts[1] * 60 + parts[2]);
  return true;
}

bool read_day(const char *&p, TimeZone::Rule::Day &d) {
  char *end = nullptr;
  if (*p == 'M') {
    d.kind = 'M';
    ++p;
    d.month = static_cast<int>(std::strtol(p, &end, 10)); p = end;
    if (*p++ != '.') return false;
    d.week = static_cast<int>(std::strtol(p, &end, 10)); p = end;
    if (*p++ != '.') return false;
    d.weekday = static_cast<int>(std::strtol(p, &end, 10)); p = end;
  } else if (*p == 'J') {
    d.kind = 'J';
    ++p;
    d.day = static_cast<int>(std::strtol(p, &end, 10)); p = end;
  } else {
    d.kind = 'N';
    d.day = static_cast<int>(std::strtol(p, &end, 10)); p = end;
  }
  d.seconds = 7200;
  if (*p == '/') {
    ++p;
    if (!read_time(p, d.seconds)) return false;
  }
  return true;
}

TimeZone::Rule parse_rule(const char *text) {
  TimeZone::Rule r;
  const char *p = text;
  if (!*p || !skip_name(p)) return r;
  int std_west = 0;
  if (!read_time(p, std_west)) return r;
  r.std_offset = -std_west;
  r.defined = true;
  if (!*p) return r;
  if (!skip_name(p)) return r;
  int dst_west = std_west - 3600;
  if (*p && *p != ',') {
    if (!read_time(p, dst_west)) return r;
  }
  r.dst_offset = -dst_west;
  if (*p++ != ',') return r;
  if (!read_day(p, r.start)) return r;
  if (*p++ != ',') return r;
  if (!read_day(p, r.end)) return r;
  r.has_dst = true;
  return r;
}

// Seconds from the start of `year` (UTC midnight of 1 January) to the local midnight of a rule's day, as days since the epoch.
std::int64_t rule_day_epoch(int year_v, const TimeZone::Rule::Day &d) {
  const auto jan1 = sys_days(year{year_v}/January/1);
  if (d.kind == 'M') {
    const auto first = sys_days(year{year_v}/month{static_cast<unsigned>(d.month)}/1);
    const int first_wd = static_cast<int>(weekday{first}.c_encoding());
    int dom = 1 + (d.weekday - first_wd + 7) % 7 + 7 * (d.week - 1);
    const auto last = (year{year_v}/month{static_cast<unsigned>(d.month)}/std::chrono::last).day();
    while (dom > static_cast<int>(unsigned(last))) dom -= 7;  // week 5 means the last one
    return (first + days{dom - 1}).time_since_epoch().count();
  }
  const bool leap = year{year_v}.is_leap();
  int n = d.day;
  if (d.kind == 'J') {  // 1..365, February 29 is never counted
    n -= 1;
    if (leap && d.day >= 60) n += 1;
  }
  return (jan1 + days{n}).time_since_epoch().count();
}

int rule_offset(const TimeZone::Rule &r, std::int64_t utc_seconds) {
  if (!r.has_dst) return r.std_offset;
  const auto days_since = floor_div(utc_seconds + r.std_offset, kSecondsPerDay);
  const int y = static_cast<int>(year_month_day(sys_days{days{days_since}}).year());
  const std::int64_t start = rule_day_epoch(y, r.start) * kSecondsPerDay + r.start.seconds - r.std_offset;
  const std::int64_t end = rule_day_epoch(y, r.end) * kSecondsPerDay + r.end.seconds - r.dst_offset;
  const bool dst = start < end ? (utc_seconds >= start && utc_seconds < end) : (utc_seconds >= start || utc_seconds < end);
  return dst ? r.dst_offset : r.std_offset;
}

} // namespace

namespace {

// Compare a database name with a requested one, ignoring letter case, without making copies.
int compare_names(const char *a, std::string_view b) {
  std::size_t i = 0;
  for (; a[i] && i < b.size(); ++i) {
    const int x = std::tolower(static_cast<unsigned char>(a[i])), y = std::tolower(static_cast<unsigned char>(b[i]));
    if (x != y) return x < y ? -1 : 1;
  }
  if (!a[i] && i == b.size()) return 0;
  return a[i] ? 1 : -1;
}

} // namespace

TimeZone TimeZone::load(std::string_view name) {
  if (name.empty() || compare_names("UTC", name) == 0) return TimeZone("UTC", nullptr, Rule{});
  const auto *first = std::begin(kTzNames);
  const auto *last = std::end(kTzNames);
  const auto *it = std::lower_bound(first, last, name, [](const TzName &a, std::string_view b) { return compare_names(a.name, b) < 0; });
  if (it == last || compare_names(it->name, name) != 0) {
    CODEM_FAIL("Unknown timezone: " + std::string(name) + " (use an IANA name such as Europe/Paris or America/Edmonton)");
  }
  const Zone *zone = &kTzZones[it->zone];
  return TimeZone(it->name, zone, parse_rule(zone->footer));
}

int TimeZone::offset_seconds_at_utc(std::int64_t utc_epoch_nanos) const {
  if (!zone_) return 0;
  const std::int64_t sec = floor_div(utc_epoch_nanos, kNanosPerSecond);
  const Zone &z = *zone_;
  if (z.count == 0 || sec < z.trans[0]) {
    if (z.count == 0 && rule_.defined) return rule_offset(rule_, sec);
    return z.types[0].offset;
  }
  if (sec >= z.trans[z.count - 1] && rule_.defined) return rule_offset(rule_, sec);
  const auto *at = std::upper_bound(z.trans, z.trans + z.count, sec);
  return z.types[z.idx[(at - z.trans) - 1]].offset;
}

std::int64_t TimeZone::local_to_utc(std::int64_t local_epoch_nanos, int fold, std::string_view nonexistent) const {
  if (!zone_) return local_epoch_nanos;
  const std::int64_t local_sec = floor_div(local_epoch_nanos, kNanosPerSecond);
  // A local time can belong to the offsets in force a day before or after it; keep each that maps back to itself.
  const int probes[3] = {offset_seconds_at_utc((local_sec - kSecondsPerDay) * kNanosPerSecond),
                         offset_seconds_at_utc(local_sec * kNanosPerSecond),
                         offset_seconds_at_utc((local_sec + kSecondsPerDay) * kNanosPerSecond)};
  int valid[3];
  int count = 0;
  for (int o : probes) {
    if (std::find(valid, valid + count, o) != valid + count) continue;
    if (offset_seconds_at_utc((local_sec - o) * kNanosPerSecond) == o) valid[count++] = o;
  }
  if (count == 1) return local_epoch_nanos - static_cast<std::int64_t>(valid[0]) * kNanosPerSecond;
  if (count >= 2) {  // an overlap: the earlier instant has the larger offset
    const int off = fold == 0 ? *std::max_element(valid, valid + count) : *std::min_element(valid, valid + count);
    return local_epoch_nanos - static_cast<std::int64_t>(off) * kNanosPerSecond;
  }
  // A gap: the local time never happens.
  if (nonexistent == "shift_forward") {
    const int before = *std::min_element(probes, probes + 3);
    const int after = *std::max_element(probes, probes + 3);
    std::int64_t lo = local_sec - after, hi = local_sec - before;  // the offset is `before` at lo and has changed by hi
    while (lo + 1 < hi) {
      const std::int64_t mid = lo + (hi - lo) / 2;
      if (offset_seconds_at_utc(mid * kNanosPerSecond) == before) lo = mid; else hi = mid;
    }
    return hi * kNanosPerSecond;
  }
  CODEM_FAIL("tz_localize: nonexistent local time (DST spring-forward gap)");
}

} // namespace pluss::codeh
