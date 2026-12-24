// Family "calendar": the timeline accessor of Shelf and DataFrame on a column of instants.
// Included inside main() of bench.cpp. Timeline results are compared as seconds since the epoch, text results through a checksum.
if (want("calendar")) {
  using pluss::table::TimeUnit;
  const std::int64_t rows = std::min<std::int64_t>(n, 500000);
  std::vector<std::int64_t> ticks(static_cast<std::size_t>(rows));
  std::vector<std::int64_t> later(static_cast<std::size_t>(rows));
  std::vector<bool> valid(static_cast<std::size_t>(rows));
  for (std::int64_t i = 0; i < rows; ++i) {
    // 2020-09-13 12:26:40 UTC plus 2113 seconds per row, in nanoseconds
    ticks[static_cast<std::size_t>(i)] = (1600000000LL + i * 2113LL) * 1000000000LL;
    later[static_cast<std::size_t>(i)] = ticks[static_cast<std::size_t>(i)] + 129600LL * 1000000000LL;  // 1.5 days later
    valid[static_cast<std::size_t>(i)] = (i % 40) != 39;
  }
  const Shelf ev(pluss::timeline::from_epoch(ticks), pluss::make_series(valid));
  const Shelf ev2(pluss::timeline::from_epoch(later), pluss::make_series(valid));
  const DataFrame ef({{"first", ev}, {"second", ev2}});
  auto tl_vec = [](const Shelf& s) -> Columns {
    if (s.kind() == pluss::table::ShelfKind::Timeline) return {{"value", to_vec(s.tl().epoch(TimeUnit::Seconds))}};
    if (s.kind() == pluss::table::ShelfKind::Note) return {{"value", text_vec(s)}};
    return {{"value", to_vec(s)}};
  };
  auto tl_cols = [&](const DataFrame& d) -> Columns {
    Columns out;
    for (const auto& name : d.features()) {
      auto one = tl_vec(d.features(name));
      out.emplace_back(name, one[0].second);
    }
    return out;
  };
#define COP(name, expr) run_with("series", name, [&] { return expr; }, tl_vec)
#define CFR(name, expr) run_with("frame", name, [&] { return expr; }, tl_cols)

  COP("isnat__plain", ev.tl().isnat());           COP("valid__plain", ev.tl().valid());
  COP("year__plain", ev.tl().year());             COP("month__plain", ev.tl().month());
  COP("day__plain", ev.tl().day());               COP("hour__plain", ev.tl().hour());
  COP("minute__plain", ev.tl().minute());         COP("second__plain", ev.tl().second());
  COP("weekday__plain", ev.tl().weekday());       COP("yearday__plain", ev.tl().yearday());
  COP("quarter__plain", ev.tl().quarter());       COP("week__plain", ev.tl().week());
  COP("weekend__plain", ev.tl().weekend());       COP("month_start__plain", ev.tl().month_start());
  COP("month_end__plain", ev.tl().month_end());   COP("leap__plain", ev.tl().leap());
  COP("weekday_name__plain", ev.tl().weekday_name()); COP("month_name__plain", ev.tl().month_name());
  COP("fmt__plain", ev.tl().fmt("%Y-%m-%d %H:%M:%S"));
  COP("iso__plain", ev.tl().iso());
  COP("epoch__seconds", ev.tl().epoch(TimeUnit::Seconds));
  COP("epoch__millis", ev.tl().epoch(TimeUnit::Millis));
  COP("epoch__days", ev.tl().epoch(TimeUnit::Days));
  COP("span__days", ev.tl().span(ev2, TimeUnit::Days));
  COP("span__seconds", ev.tl().span(ev2, TimeUnit::Seconds));
  COP("floor__hour", ev.tl().floor("H"));         COP("floor__day", ev.tl().floor("D"));
  COP("ceil__hour", ev.tl().ceil("H"));           COP("ceil__day", ev.tl().ceil("D"));
  COP("round__hour", ev.tl().round("H"));         COP("round__day", ev.tl().round("D"));
  COP("date__plain", ev.tl().date());             COP("time__plain", ev.tl().time());
  COP("shift__days", ev.tl().shift(3, "days"));   COP("shift__months", ev.tl().shift(2, "months"));
  COP("shift__years", ev.tl().shift(1, "years")); COP("shift__hours", ev.tl().shift(-5, "hours"));
  COP("period__month", ev.tl().period("month"));  COP("period__year", ev.tl().period("year"));
  COP("tz__hour", ev.tl().tz("America/New_York").tl().hour());
  COP("tz__date", ev.tl().tz("Asia/Kolkata").tl().date());
  COP("utc__hour", ev.tl().tz("Europe/Paris").tl().utc().tl().hour());
  CFR("year__plain", ef.tl().year());             CFR("month__plain", ef.tl().month());
  CFR("weekday__plain", ef.tl().weekday());       CFR("floor__hour", ef.tl().floor("H"));
  CFR("fmt__plain", ef.tl().fmt("%Y-%m-%d"));     CFR("shift__days", ef.tl().shift(3, "days"));
  CFR("epoch__seconds", ef.tl().epoch(TimeUnit::Seconds));
  // the remaining accessor methods on a table, and `localize`, with the clock reading taken as New York time (the first of two repeated hours,
  // and the hour after a skipped one)
  const DataFrame ef2({{"first", ev2}, {"second", ev2}});
  pluss::table::TimelineLocalizeOptions in_new_york;
  in_new_york.tz = "America/New_York";
  in_new_york.fold = 0;
  in_new_york.nonexistent = "shift_forward";
  COP("localize__new_york", ev.tl().localize(in_new_york));
  // a span that runs backwards by one and a half days: PlussMic counts fully elapsed days (-1), pandas floors (-2)
  COP("span__days_reversed", ev2.tl().span(ev, TimeUnit::Days));
  CFR("isnat__plain", ef.tl().isnat());           CFR("valid__plain", ef.tl().valid());
  CFR("day__plain", ef.tl().day());               CFR("hour__plain", ef.tl().hour());
  CFR("minute__plain", ef.tl().minute());         CFR("second__plain", ef.tl().second());
  CFR("yearday__plain", ef.tl().yearday());       CFR("quarter__plain", ef.tl().quarter());
  CFR("week__plain", ef.tl().week());             CFR("weekend__plain", ef.tl().weekend());
  CFR("month_start__plain", ef.tl().month_start()); CFR("month_end__plain", ef.tl().month_end());
  CFR("leap__plain", ef.tl().leap());
  CFR("weekday_name__plain", ef.tl().weekday_name()); CFR("month_name__plain", ef.tl().month_name());
  CFR("iso__plain", ef.tl().iso());
  CFR("span__days", ef.tl().span(ef2, TimeUnit::Days));
  CFR("ceil__hour", ef.tl().ceil("H"));           CFR("round__hour", ef.tl().round("H"));
  CFR("date__plain", ef.tl().date());             CFR("time__plain", ef.tl().time());
  CFR("period__month", ef.tl().period("month"));
  CFR("tz__hour", ef.tl().tz("America/New_York").tl().hour());
  CFR("utc__hour", ef.tl().tz("Europe/Paris").tl().utc().tl().hour());
  CFR("localize__new_york", ef.tl().localize(in_new_york));
#undef COP
#undef CFR
}
