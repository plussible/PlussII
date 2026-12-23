// Family "missing": missing, NaN and infinite values (tests, counts, fills, drops, gap filling, replacement), duplicate handling,
// and the calls that pick rows (take, head, tail, slice, top, bottom, mask, put). Included inside main() of bench.cpp.
if (want("missing")) {
  using pluss::table::Axis;
  // cx: no missing cells, but NaN, +inf and -inf values; cy: the same with more NaN; mixed: cx with the missing cells of `a` on top.
  std::vector<double> cx_vals = a_vals, cy_vals = a_vals;
  for (std::int64_t i = 0; i < n; ++i) {
    const auto u = static_cast<std::size_t>(i);
    if (i % 53 == 3) cx_vals[u] = std::nan("");
    if (i % 59 == 5) cx_vals[u] = std::numeric_limits<double>::infinity();
    if (i % 61 == 11) cx_vals[u] = -std::numeric_limits<double>::infinity();
    cy_vals[u] = cx_vals[u];
    if (i % 53 != 3 && i % 11 == 0) cy_vals[u] = std::nan("");
  }
  std::vector<bool> run_valid(static_cast<std::size_t>(n));
  for (std::int64_t i = 0; i < n; ++i) run_valid[static_cast<std::size_t>(i)] = !(i % 101 >= 10 && i % 101 <= 14);
  const Shelf runs(pluss::make_series(a_vals), pluss::make_series(run_valid));  // gaps five cells long
  const Shelf cx(pluss::make_series(cx_vals));
  const Shelf cy(pluss::make_series(cy_vals));
  const Shelf mixed(pluss::make_series(cx_vals), pluss::make_series(a_valid));
  const DataFrame xf({{"x", cx}, {"y", cy}});
  const DataFrame mf({{"m", mixed}, {"b", b}});
  const DataFrame ab2 = df.features({"a", "b"});
  const DataFrame kf = df.features({"k"});
  const Shelf rounded = b.round(0);
  std::vector<std::int64_t> picks(100000);
  for (std::int64_t i = 0; i < 100000; ++i) picks[static_cast<std::size_t>(i)] = (i * 7919) % n;
  const Shelf m_big = b.gt(10.0);
  const Shelf pick_values = k.mul(1.0);
#define MOP(name, expr) run_with("series", name, [&] { return expr; }, vec)
#define MFR(name, expr) run_with("frame", name, [&] { return expr; }, frame_cols)

  // ---- Shelf tests and counts
  MOP("isnull__plain", a.isnull());       MOP("notnull__plain", a.notnull());
  MOP("isnan__plain", cx.isnan());        MOP("notnan__plain", cx.notnan());
  MOP("isinf__plain", cx.isinf());        MOP("notinf__plain", cx.notinf());
  MOP("isposinf__plain", cx.isposinf());  MOP("isneginf__plain", cx.isneginf());
  MOP("isfinite__plain", cx.isfinite());  MOP("invalid__plain", mixed.invalid());
  run_with("series", "nnull__plain", [&] { return static_cast<double>(a.nnull()); }, scalar);
  run_with("series", "nnan__plain", [&] { return static_cast<double>(cx.nnan()); }, scalar);
  run_with("series", "nposinf__plain", [&] { return static_cast<double>(cx.nposinf()); }, scalar);
  run_with("series", "nneginf__plain", [&] { return static_cast<double>(cx.nneginf()); }, scalar);
  // ---- Shelf fills and drops
  MOP("fillnan__plain", cx.fillnan(0.0));          MOP("fillinf__plain", cx.fillinf(0.0));
  MOP("fillposinf__plain", cx.fillposinf(1.0));    MOP("fillneginf__plain", cx.fillneginf(-1.0));
  MOP("fillinvalid__plain", mixed.fillinvalid(7.0));
  MOP("dropnan__plain", cx.dropnan());             MOP("dropinf__plain", cx.dropinf());
  MOP("dropposinf__plain", cx.dropposinf());       MOP("dropneginf__plain", cx.dropneginf());
  MOP("dropinvalid__plain", mixed.dropinvalid());
  MOP("ffill__plain", a.ffill());                  MOP("ffill__limit", a.ffill(2));
  MOP("bfill__plain", a.bfill());                  MOP("bfill__limit", a.bfill(2));
  MOP("interp__plain", a.interp());                MOP("interp__limit", a.interp(2));
  MOP("ffill__run", runs.ffill());                 MOP("ffill__run_limit", runs.ffill(2));
  MOP("bfill__run", runs.bfill());                 MOP("bfill__run_limit", runs.bfill(2));
  MOP("interp__run", runs.interp());               MOP("interp__run_limit", runs.interp(2));
  MOP("replace__number", k.replace(5.0, 500.0));
  MOP("put__shelf", b.put(m_big, pick_values));    MOP("put__scalar", b.put(m_big, -1.0));
  MOP("put__null", b.put(m_big, pluss::series::null));
  // ---- Shelf duplicates
  MOP("duplicated__first", rounded.duplicated());  MOP("duplicated__last", rounded.duplicated(false, true));
  MOP("repeated__plain", rounded.repeated());      MOP("distinct__plain", rounded.distinct());
  run_with("series", "freq__plain", [&] { auto f = rounded.freq().arrange(false); return f; }, vec);
  // ---- Shelf row picking
  MOP("take__plain", b.take(picks));               MOP("head__plain", b.head(100000));
  MOP("tail__plain", b.tail(100000));              MOP("slice__plain", b.slice(1000, 900000));
  MOP("view__plain", b.view(1000, 900000));
  MOP("top__plain", b.top(1000));                  MOP("bottom__plain", b.bottom(1000));

  // ---- DataFrame tests and fills
  MFR("isnull__plain", ab2.isnull());              MFR("notnull__plain", ab2.notnull());
  MFR("isnan__plain", xf.isnan());                 MFR("notnan__plain", xf.notnan());
  MFR("isinf__plain", xf.isinf());                 MFR("notinf__plain", xf.notinf());
  MFR("isposinf__plain", xf.isposinf());           MFR("isneginf__plain", xf.isneginf());
  MFR("invalid__plain", mf.invalid());
  MFR("fillnan__plain", xf.fillnan(0.0));          MFR("fillinf__plain", xf.fillinf(0.0));
  MFR("fillposinf__plain", xf.fillposinf(1.0));    MFR("fillneginf__plain", xf.fillneginf(-1.0));
  MFR("fillinvalid__plain", mf.fillinvalid(7.0));
  MFR("fillnull__features", ab2.fillnull(0.0, std::vector<std::string_view>{"a"}));
  MFR("dropnan__any", xf.dropnan());               MFR("dropnan__all", xf.dropnan({}, true));
  MFR("dropinf__any", xf.dropinf());               MFR("dropposinf__any", xf.dropposinf());
  MFR("dropneginf__any", xf.dropneginf());         MFR("dropinvalid__any", mf.dropinvalid());
  {
    DataFrame::DropOptions all_opts;  all_opts.all = true;
    DataFrame::DropOptions thresh_opts;  thresh_opts.threshold = 2;
    DataFrame::DropOptions subset_opts;  subset_opts.features = {"a"};
    MFR("dropnull__all", ab2.dropnull(all_opts));
    MFR("dropnull__threshold", ab2.dropnull(thresh_opts));
    MFR("dropnull__subset", ab2.dropnull(subset_opts));
  }
  MFR("ffill__plain", ab2.ffill());                MFR("ffill__limit", ab2.ffill(2));
  MFR("bfill__plain", ab2.bfill());                MFR("bfill__limit", ab2.bfill(2));
  MFR("interp__plain", ab2.interp());              MFR("interp__limit", ab2.interp({}, 2));
  MFR("replace__number", kf.replace(5.0, 500.0));
  MFR("mask__plain", ab2.mask(m_big));             MFR("put__shelf", ab2.put(m_big, pick_values));
  MFR("put__scalar", ab2.put(m_big, -1.0));
  // ---- DataFrame duplicates and row picking
  MFR("drop_duplicates__first", kf.drop_duplicates());       MFR("drop_duplicates__last", kf.drop_duplicates(false, true));
  run_with("frame", "duplicated__first", [&] { return kf.duplicated(); }, vec);
  run_with("frame", "duplicated__last", [&] { return kf.duplicated(false, true); }, vec);
  run_with("frame", "repeated__plain", [&] { return kf.repeated(); }, vec);
  run_with("frame", "freq__plain", [&] { return df.features({"k"}).freq().arrange(false); }, vec);
  MFR("take__plain", ab2.take(picks));             MFR("head__plain", ab2.head(100000));
  MFR("tail__plain", ab2.tail(100000));            MFR("slice__plain", ab2.slice(1000, 900000));
  MFR("view__plain", ab2.view(1000, 900000));
  MFR("top__plain", ab2.top("b", 1000));           MFR("bottom__plain", ab2.bottom("b", 1000));
#undef MOP
#undef MFR
}
