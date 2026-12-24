// Family "ts": the time-series accessor (`ts()`) of Shelf and DataFrame: arithmetic and comparison across two time axes, reindexing onto another axis,
// filling gaps, sorting by time, rolling z-scores, weighted windows, and resampling. Included inside main() of bench.cpp.
// The left series has 200,000 observations about a minute apart (never a multiple of it), with a gap of fifty minutes after every thousand rows, so five-minute
// buckets include empty ones. The right series sits on every second left instant (exact matches) or 25 seconds after it (no match, for the as-of modes).
if (want("ts")) {
  using pluss::subsp::stats::ts::GapFillMode;
  using pluss::subsp::stats::ts::ResampleOp;
  using pluss::table::TsAlignMode;
  using pluss::table::WindowStatistic;
  const std::int64_t rows = std::min<std::int64_t>(n, 200000);
  const auto u = [](std::int64_t i) { return static_cast<std::size_t>(i); };
  std::vector<std::int64_t> left_ns(u(rows)), right_ns(u(rows / 2)), off_ns(u(rows / 2)), shuffled_ns(u(rows));
  std::vector<double> av(u(rows)), bv(u(rows)), wv(u(rows / 2)), sorted_a(u(rows));
  std::vector<bool> a_ok(u(rows));
  for (std::int64_t i = 0; i < rows; ++i) {
    left_ns[u(i)] = (1600000000LL + i * 60 + (i * 7) % 13 + (i / 1000) * 3000) * 1000000000LL;
    av[u(i)] = static_cast<double>((i * 37) % 1009) / 7.0 + 1.0;
    bv[u(i)] = static_cast<double>((i * 91) % 1013) / 3.0 + 1.0;
    a_ok[u(i)] = (i % 13) != 5;
  }
  for (std::int64_t j = 0; j < rows / 2; ++j) {
    right_ns[u(j)] = left_ns[u(2 * j)];
    off_ns[u(j)] = left_ns[u(2 * j)] + 25000000000LL;
    wv[u(j)] = static_cast<double>((j * 53) % 997) / 5.0 + 1.0;
  }
  // the same observations in a different order: row i holds the observation (i * 7919) mod rows
  std::vector<double> shuffled_a(u(rows));
  for (std::int64_t i = 0; i < rows; ++i) {
    const auto p = (i * 7919) % rows;
    shuffled_ns[u(i)] = left_ns[u(p)];
    shuffled_a[u(i)] = bv[u(p)];
  }
  const auto axis = [](const std::vector<std::int64_t>& ns) { return Shelf(pluss::timeline::from_epoch(ns)); };
  const Shelf ax_left = axis(left_ns), ax_right = axis(right_ns), ax_off = axis(off_ns), ax_shuffled = axis(shuffled_ns);
  const Shelf a_s(pluss::make_series(av), pluss::make_series(a_ok)), b_s(pluss::make_series(bv)), w_s(pluss::make_series(wv));
  const Shelf shuffled_s(pluss::make_series(shuffled_a));
  const DataFrame lf({{"a", a_s}, {"b", b_s}}, ax_left);
  const DataFrame rf({{"a", w_s}, {"b", w_s.mul(2.0)}}, ax_right);
  const DataFrame of({{"a", w_s}, {"b", w_s.mul(2.0)}}, ax_off);
  const DataFrame uf({{"v", shuffled_s}}, ax_shuffled);
  std::vector<std::int64_t> group_ids(u(rows));
  for (std::int64_t i = 0; i < rows; ++i) group_ids[u(i)] = i % 2000;
  const DataFrame gf({{"g", Shelf(pluss::make_series(group_ids))}, {"value", b_s}}, ax_left);
#define TSV(name, expr) run_with("series", name, [&] { return expr; }, vec)
#define TSF(name, expr) run_with("frame", name, [&] { return expr; }, frame_cols)
  // ---- Shelf: across two axes
  // the left values and their axis must have one length: take the first half of both
  const Shelf a_half = a_s.slice(0, rows / 2), ax_half = ax_left.slice(0, rows / 2);
  TSV("add__exact", a_half.ts().add(w_s, ax_half, ax_right));
  TSV("sub__exact", a_half.ts().sub(w_s, ax_half, ax_right));
  TSV("mul__exact", a_half.ts().mul(w_s, ax_half, ax_right));
  TSV("div__exact", a_half.ts().div(w_s, ax_half, ax_right));
  TSV("eq__exact", a_half.ts().eq(w_s, ax_half, ax_right));
  TSV("ne__exact", a_half.ts().ne(w_s, ax_half, ax_right));
  TSV("lt__exact", a_half.ts().lt(w_s, ax_half, ax_right));
  TSV("le__exact", a_half.ts().le(w_s, ax_half, ax_right));
  TSV("gt__exact", a_half.ts().gt(w_s, ax_half, ax_right));
  TSV("ge__exact", a_half.ts().ge(w_s, ax_half, ax_right));
  TSV("add__backward", a_half.ts().add(w_s, ax_half, ax_off, TsAlignMode::Backward));
  TSV("align_to__exact", w_s.ts().align_to(ax_right, ax_left, TsAlignMode::Exact));
  TSV("align_to__backward", w_s.ts().align_to(ax_off, ax_left, TsAlignMode::Backward));
  TSV("align_to__forward", w_s.ts().align_to(ax_off, ax_left, TsAlignMode::Forward));
  TSV("align_to__nearest", w_s.ts().align_to(ax_off, ax_left, TsAlignMode::Nearest));
  TSV("fill_gaps__forward", a_s.ts().fill_gaps());
  TSV("fill_gaps__backward", a_s.ts().fill_gaps(GapFillMode::Backward));
  TSV("fill_gaps__zero", a_s.ts().fill_gaps(GapFillMode::Zero));
  TSV("fill_gaps__constant", a_s.ts().fill_gaps(GapFillMode::Constant, 2.5));
  TSV("sort__ascending", shuffled_s.ts().sort(ax_shuffled));
  TSV("sort__descending", shuffled_s.ts().sort(ax_shuffled, false));
  TSV("zscore_rolling__plain", b_s.ts().zscore_rolling(20, 1));
  TSV("resample__sum", a_s.ts().resample(ax_left, "5min").sum());
  TSV("resample__mean", a_s.ts().resample(ax_left, "5min").mean());
  TSV("resample__count", a_s.ts().resample(ax_left, "5min").count());
  TSV("resample__first", a_s.ts().resample(ax_left, "5min").first());
  TSV("resample__max", a_s.ts().resample(ax_left, "1H").max());
  // ---- DataFrame: the case labels are the time axis
  TSF("add__exact", lf.ts().add(rf));            TSF("sub__exact", lf.ts().sub(rf));
  TSF("mul__exact", lf.ts().mul(rf));            TSF("div__exact", lf.ts().div(rf));
  TSF("eq__exact", lf.ts().eq(rf));              TSF("ne__exact", lf.ts().ne(rf));
  TSF("lt__exact", lf.ts().lt(rf));              TSF("le__exact", lf.ts().le(rf));
  TSF("gt__exact", lf.ts().gt(rf));              TSF("ge__exact", lf.ts().ge(rf));
  TSF("add__backward", lf.ts().add(of, TsAlignMode::Backward));
  TSF("align_to__exact", rf.ts().align_to(ax_left, TsAlignMode::Exact));
  TSF("align_to__backward", of.ts().align_to(ax_left, TsAlignMode::Backward));
  TSF("align_to__forward", of.ts().align_to(ax_left, TsAlignMode::Forward));
  TSF("align_to__nearest", of.ts().align_to(ax_left, TsAlignMode::Nearest));
  TSF("fill_gaps__forward", lf.ts().fill_gaps());
  TSF("fill_gaps__backward", lf.ts().fill_gaps(GapFillMode::Backward));
  TSF("fill_gaps__zero", lf.ts().fill_gaps(GapFillMode::Zero));
  TSF("sort__ascending", uf.ts().sort());
  TSF("sort__descending", uf.ts().sort(false));
  TSF("zscore_rolling__plain", lf.features({"b"}).ts().zscore_rolling(20, 1));
  TSF("weigh__mean", lf.features({"b"}).ts().weigh({1.0, 2.0, 3.0, 4.0, 5.0}));
  TSF("resample__sum", lf.ts().resample("5min", ResampleOp::Sum));
  TSF("resample__mean", lf.ts().resample("5min", ResampleOp::Mean));
  TSF("asfreq__last", lf.ts().asfreq("5min"));
  TSF("insert_gaps__plain", lf.ts().insert_gaps("5min"));
  TSF("window__mean", gf.features({"value"}).ts({.group = gf.features("g")}).window("2H").mean());
  TSF("window__sum", gf.features({"value"}).ts({.group = gf.features("g")}).window("2H").sum());
  TSF("window__min", gf.features({"value"}).ts({.group = gf.features("g")}).window("2H").min());
  TSF("window__max", gf.features({"value"}).ts({.group = gf.features("g")}).window("2H").max());
  TSF("window__count", gf.features({"value"}).ts({.group = gf.features("g")}).window("2H").count());
  // ---- DataFrame: the resampler
  TSF("resampler__sum", lf.ts().resample("5min").sum());
  TSF("resampler__mean", lf.ts().resample("5min").mean());
  TSF("resampler__min", lf.ts().resample("5min").min());
  TSF("resampler__max", lf.ts().resample("5min").max());
  TSF("resampler__first", lf.ts().resample("5min").first());
  TSF("resampler__last", lf.ts().resample("5min").last());
  TSF("resampler__count", lf.ts().resample("5min").count());
  TSF("resampler__asfreq", lf.ts().resample("5min").asfreq());
  TSF("resampler__ffill", lf.ts().resample("5min").ffill());
  TSF("resampler__bfill", lf.ts().resample("5min").bfill());
  TSF("resampler__nearest", lf.ts().resample("5min").nearest());
#undef TSV
#undef TSF
}
