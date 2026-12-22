// Differential executor for pluss::Timeline and pluss::Duration. timeline_diff.py writes cases (inputs generated once, in numpy,
// and given to the reference libraries and to this program alike); this program runs each case through the public API and writes
// the outputs back for comparison.
//
//   timeline_diff <cases file> <results file>
//
// Case line:    C <id> <op> <tz> <nin> {<T|D> <ndim> <dims...> <nvals> <vals...>}*nin <nparams> {<key> <value>}*nparams
// Result lines: R <id> OK <nout>, then per output <i|f> <ndim> <dims...> <nvals> <vals...>; or R <id> ERR <message>.
// T is a Timeline and D a Duration; both are written as signed nanosecond counts, and "nat" is the absent value. Outputs are exact
// nanosecond counts (i) for Timeline and Duration results, integers or booleans (i) for calendar fields and masks, and doubles (f)
// for the total_* conversions.
#include <pluss/pluss.h>

#include <cmath>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using pluss::Duration;
using pluss::ScalarType;
using pluss::Series;
using pluss::Timeline;
using Params = std::map<std::string, std::string>;

namespace {

struct Arg {
  bool is_timeline = true;
  std::vector<std::int64_t> sizes;
  std::vector<std::int64_t> ticks;
};

struct Out {
  bool real = false;
  std::vector<std::int64_t> sizes;
  std::vector<std::int64_t> ints;
  std::vector<double> reals;
};

struct Case {
  std::string op, tz;
  std::vector<Arg> in;
  Params p;
};

std::int64_t pi(const Params &p, const char *k, std::int64_t d) { auto it = p.find(k); return it == p.end() ? d : std::stoll(it->second); }
std::string ps(const Params &p, const char *k, const std::string &d = "") { auto it = p.find(k); return it == p.end() ? d : it->second; }

pluss::Config i64() { return pluss::Config{}.with_dtype(ScalarType::Int64).with_platform(pluss::pCPU); }

Timeline timeline_of(const Arg &a, const std::string &tz) {
  return pluss::timeline::from_epoch(pluss::make_series(a.ticks, a.sizes, i64()), tz);
}
Duration duration_of(const Arg &a) { return pluss::duration::nanos(a.ticks, a.sizes); }

Out of(const Series &s) {
  Out o;
  for (auto d : s.sizes()) o.sizes.push_back(d);
  if (s.scalar_type() == ScalarType::Float64 || s.scalar_type() == ScalarType::Float32) {
    o.real = true;
    o.reals = s.to(pluss::pCPU, ScalarType::Float64).contiguous().reshape({-1}).items<double>();
  } else {
    o.ints = s.to(pluss::pCPU, ScalarType::Int64).contiguous().reshape({-1}).items<std::int64_t>();
  }
  return o;
}
Out of(const Timeline &t) { return of(t.epoch_nanos()); }
Out of(const Duration &d) {
  Out o;
  for (auto n : d.sizes()) o.sizes.push_back(n);
  o.ints = d.host();
  return o;
}

using Fn = std::function<Out(const Case &)>;

Timeline T(const Case &c, std::size_t i = 0) { return timeline_of(c.in[i], c.tz); }
Duration D(const Case &c, std::size_t i = 0) { return duration_of(c.in[i]); }

const std::map<std::string, Fn> &table() {
  static const std::map<std::string, Fn> t = [] {
    std::map<std::string, Fn> m;
    // Timeline: calendar fields and masks, one Series per call.
#define TL_SERIES(name) m["t." #name] = [](const Case &c) { return of(T(c).name()); };
    TL_SERIES(year) TL_SERIES(month) TL_SERIES(day) TL_SERIES(hour) TL_SERIES(minute) TL_SERIES(second)
    TL_SERIES(millisecond) TL_SERIES(microsecond) TL_SERIES(nanosecond) TL_SERIES(weekday) TL_SERIES(dayofyear)
    TL_SERIES(week) TL_SERIES(quarter) TL_SERIES(is_leap_year) TL_SERIES(is_month_start) TL_SERIES(is_month_end)
    TL_SERIES(is_quarter_start) TL_SERIES(is_quarter_end) TL_SERIES(is_year_start) TL_SERIES(is_year_end)
    TL_SERIES(is_weekend) TL_SERIES(is_business_day) TL_SERIES(isnat)
#undef TL_SERIES
    // Timeline: whole-value calendar moves and rounding.
    m["t.add_days"] = [](const Case &c) { return of(T(c).add_days(static_cast<int>(pi(c.p, "n", 0)))); };
    m["t.add_hours"] = [](const Case &c) { return of(T(c).add_hours(static_cast<int>(pi(c.p, "n", 0)))); };
    m["t.add_minutes"] = [](const Case &c) { return of(T(c).add_minutes(static_cast<int>(pi(c.p, "n", 0)))); };
    m["t.add_seconds"] = [](const Case &c) { return of(T(c).add_seconds(static_cast<int>(pi(c.p, "n", 0)))); };
    m["t.add_months"] = [](const Case &c) { return of(T(c).add_months(static_cast<int>(pi(c.p, "n", 0)))); };
    m["t.add_years"] = [](const Case &c) { return of(T(c).add_years(static_cast<int>(pi(c.p, "n", 0)))); };
    m["t.add_nanos"] = [](const Case &c) { return of(T(c).add_nanos(pi(c.p, "n", 0))); };
    m["t.shift"] = [](const Case &c) { return of(T(c).shift(static_cast<int>(pi(c.p, "n", 0)), ps(c.p, "unit"))); };
    m["t.floor"] = [](const Case &c) { return of(T(c).floor(ps(c.p, "unit"))); };
    m["t.ceil"] = [](const Case &c) { return of(T(c).ceil(ps(c.p, "unit"))); };
    m["t.round"] = [](const Case &c) { return of(T(c).round(ps(c.p, "unit"))); };
    m["t.period_start"] = [](const Case &c) { return of(T(c).period_start(ps(c.p, "unit"))); };
    m["t.set_year"] = [](const Case &c) { return of(T(c).set_year(static_cast<int>(pi(c.p, "v", 0)))); };
    m["t.set_month"] = [](const Case &c) { return of(T(c).set_month(static_cast<int>(pi(c.p, "v", 0)))); };
    m["t.set_day"] = [](const Case &c) { return of(T(c).set_day(static_cast<int>(pi(c.p, "v", 0)))); };
    m["t.set_hour"] = [](const Case &c) { return of(T(c).set_hour(static_cast<int>(pi(c.p, "v", 0)))); };
    m["t.set_minute"] = [](const Case &c) { return of(T(c).set_minute(static_cast<int>(pi(c.p, "v", 0)))); };
    m["t.set_second"] = [](const Case &c) { return of(T(c).set_second(static_cast<int>(pi(c.p, "v", 0)))); };
    m["t.tz_convert"] = [](const Case &c) { return of(T(c).tz_convert(ps(c.p, "to"))); };
    m["t.tz_localize"] = [](const Case &c) {
      return of(T(c).tz_localize(ps(c.p, "to"), static_cast<int>(pi(c.p, "fold", 0)), ps(c.p, "nonexistent", "raise")));
    };
    m["t.fields_after_convert"] = [](const Case &c) { return of(T(c).tz_convert(ps(c.p, "to")).hour()); };
    // Timeline: reductions, ordering and search.
    m["t.min"] = [](const Case &c) { return of(T(c).min()); };
    m["t.max"] = [](const Case &c) { return of(T(c).max()); };
    m["t.min_keepna"] = [](const Case &c) { return of(T(c).min(false)); };
    m["t.sort"] = [](const Case &c) { return of(T(c).sort()); };
    m["t.argsort"] = [](const Case &c) { return of(T(c).argsort()); };
    m["t.unique"] = [](const Case &c) { return of(T(c).unique()); };
    m["t.searchsorted_left"] = [](const Case &c) { return of(T(c, 0).searchsorted_left(T(c, 1))); };
    m["t.searchsorted_right"] = [](const Case &c) { return of(T(c, 0).searchsorted_right(T(c, 1))); };
    // Timeline with Duration and Timeline with Timeline.
    m["t.add_duration"] = [](const Case &c) { return of(T(c, 0).add_duration(D(c, 1))); };
    m["t.sub_duration"] = [](const Case &c) { return of(T(c, 0).sub_duration(D(c, 1))); };
    m["t.diff"] = [](const Case &c) { return of(T(c, 0).diff(T(c, 1))); };
    m["t.eq"] = [](const Case &c) { return of(T(c, 0).eq(T(c, 1))); };
    m["t.ne"] = [](const Case &c) { return of(T(c, 0).ne(T(c, 1))); };
    m["t.lt"] = [](const Case &c) { return of(T(c, 0).lt(T(c, 1))); };
    m["t.le"] = [](const Case &c) { return of(T(c, 0).le(T(c, 1))); };
    m["t.gt"] = [](const Case &c) { return of(T(c, 0).gt(T(c, 1))); };
    m["t.ge"] = [](const Case &c) { return of(T(c, 0).ge(T(c, 1))); };
    // Duration.
    m["d.add"] = [](const Case &c) { return of(D(c, 0) + D(c, 1)); };
    m["d.sub"] = [](const Case &c) { return of(D(c, 0) - D(c, 1)); };
    m["d.neg"] = [](const Case &c) { return of(-D(c)); };
    m["d.abs"] = [](const Case &c) { return of(D(c).abs()); };
    m["d.sign"] = [](const Case &c) { return of(D(c).sign()); };
    m["d.mul"] = [](const Case &c) { return of(D(c).mul(pi(c.p, "k", 1))); };
    m["d.floordiv"] = [](const Case &c) { return of(D(c).floordiv(pi(c.p, "k", 1))); };
    m["d.mod"] = [](const Case &c) { return of(D(c).mod(pi(c.p, "k", 1))); };
    m["d.floor"] = [](const Case &c) { return of(D(c).floor(ps(c.p, "unit"))); };
    m["d.ceil"] = [](const Case &c) { return of(D(c).ceil(ps(c.p, "unit"))); };
    m["d.round"] = [](const Case &c) { return of(D(c).round(ps(c.p, "unit"))); };
    m["d.clip"] = [](const Case &c) {
      return of(D(c, 0).clip(pluss::duration::nanos(pi(c.p, "lo", 0)), pluss::duration::nanos(pi(c.p, "hi", 0))));
    };
    m["d.min"] = [](const Case &c) { return of(D(c).min()); };
    m["d.max"] = [](const Case &c) { return of(D(c).max()); };
    m["d.sort"] = [](const Case &c) { return of(D(c).sort()); };
    m["d.argsort"] = [](const Case &c) { return of(D(c).argsort()); };
    m["d.unique"] = [](const Case &c) { return of(D(c).unique()); };
    m["d.isnat"] = [](const Case &c) { return of(D(c).isnat()); };
    m["d.eq"] = [](const Case &c) { return of(D(c, 0).eq(D(c, 1))); };
    m["d.ne"] = [](const Case &c) { return of(D(c, 0).ne(D(c, 1))); };
    m["d.lt"] = [](const Case &c) { return of(D(c, 0).lt(D(c, 1))); };
    m["d.le"] = [](const Case &c) { return of(D(c, 0).le(D(c, 1))); };
    m["d.gt"] = [](const Case &c) { return of(D(c, 0).gt(D(c, 1))); };
    m["d.ge"] = [](const Case &c) { return of(D(c, 0).ge(D(c, 1))); };
    m["d.total_nanoseconds"] = [](const Case &c) { return of(D(c).total().nanoseconds()); };
    m["d.total_microseconds"] = [](const Case &c) { return of(D(c).total().microseconds()); };
    m["d.total_milliseconds"] = [](const Case &c) { return of(D(c).total().milliseconds()); };
    m["d.total_seconds"] = [](const Case &c) { return of(D(c).total().seconds()); };
    m["d.total_minutes"] = [](const Case &c) { return of(D(c).total().minutes()); };
    m["d.total_hours"] = [](const Case &c) { return of(D(c).total().hours()); };
    m["d.total_days"] = [](const Case &c) { return of(D(c).total().days()); };
    m["d.total_weeks"] = [](const Case &c) { return of(D(c).total().weeks()); };
    return m;
  }();
  return t;
}

std::int64_t value_of(const std::string &t) { return t == "nat" ? Timeline::kNaT : std::stoll(t); }

bool read_case(std::istream &in, Case &c, std::string &id) {
  std::string tag;
  if (!(in >> tag)) return false;
  std::size_t nin = 0;
  in >> id >> c.op >> c.tz >> nin;
  c.in.assign(nin, Arg{});
  for (auto &a : c.in) {
    std::string kind;
    std::size_t ndim = 0, n = 0;
    in >> kind >> ndim;
    a.is_timeline = kind == "T";
    a.sizes.resize(ndim);
    for (auto &d : a.sizes) in >> d;
    in >> n;
    a.ticks.resize(n);
    for (auto &v : a.ticks) { std::string t; in >> t; v = value_of(t); }
  }
  std::size_t np = 0;
  in >> np;
  c.p.clear();
  for (std::size_t i = 0; i < np; ++i) { std::string k, v; in >> k >> v; c.p[k] = v; }
  return true;
}

void write_out(std::ostream &os, const Out &o) {
  os << (o.real ? 'f' : 'i') << ' ' << o.sizes.size();
  for (auto d : o.sizes) os << ' ' << d;
  const std::size_t n = o.real ? o.reals.size() : o.ints.size();
  os << ' ' << n;
  for (std::size_t i = 0; i < n; ++i) {
    if (o.real) {
      const double v = o.reals[i];
      if (std::isnan(v)) os << " nan"; else if (std::isinf(v)) os << (v > 0 ? " inf" : " -inf"); else os << ' ' << std::setprecision(17) << v;
    } else {
      os << ' ' << (o.ints[i] == Timeline::kNaT ? std::string("nat") : std::to_string(o.ints[i]));
    }
  }
  os << '\n';
}

} // namespace

int main(int argc, char **argv) {
  if (argc < 3) { std::cerr << "usage: timeline_diff <cases> <results>\n"; return 2; }
  std::ifstream in(argv[1]);
  std::ofstream out(argv[2]);
  Case c;
  std::string id;
  while (read_case(in, c, id)) {
    const auto it = table().find(c.op);
    if (it == table().end()) { out << "R " << id << " ERR unknown op " << c.op << "\n"; continue; }
    try {
      const Out o = it->second(c);
      out << "R " << id << " OK 1\n";
      write_out(out, o);
    } catch (const pluss::Error &e) {
      std::string m = e.message();
      for (auto &ch : m) if (ch == '\n' || ch == '\r') ch = ' ';
      out << "R " << id << " ERR " << m << "\n";
    } catch (const std::exception &e) {
      out << "R " << id << " ERR " << e.what() << "\n";
    }
  }
  return 0;
}
