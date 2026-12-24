// Family "access": the Shelf and DataFrame methods that cast, select, reshape, edit or look up cells, and the accessors built on them (cast, column
// selection, case selection, contingency table, labels). Included inside main() of bench.cpp.
// The table has 200,000 rows: `id` (the row number), `city` (50 names), `amount` (a missing cell in one row of 17), `qty` (1 to 50), `grp` (1,000 values).
// Callbacks that run once per cell (`map`) use a table of 20,000 rows.
if (want("access")) {
  using pluss::table::AlignBy;
  using pluss::table::AlignOptions;
  using pluss::table::ShelfValue;
  using pluss::table::ShelfWindowOp;
  using pluss::table::WindowStatistic;
  const std::int64_t R = std::min<std::int64_t>(n, 200000);
  const auto U = [](std::int64_t i) { return static_cast<std::size_t>(i); };
  std::vector<std::int64_t> id_v(U(R)), qty_v(U(R)), grp_v(U(R)), tick_v(U(R)), dur_v(U(R));
  std::vector<double> amount_v(U(R)), price_v(U(R));
  std::vector<bool> amount_ok(U(R));
  std::vector<std::string> city_v(U(R)), num_text(U(R)), iso_text(U(R)), two_text(U(R));
  for (std::int64_t i = 0; i < R; ++i) {
    const auto u = U(i);
    id_v[u] = i;
    qty_v[u] = (i * 13) % 50 + 1;
    grp_v[u] = (i * 7) % 1000;
    amount_v[u] = static_cast<double>((i * 37) % 1009) / 7.0 + 0.5;
    price_v[u] = static_cast<double>((i * 91) % 1013) / 3.0;
    amount_ok[u] = (i % 17) != 3;
    char buf[48];
    std::snprintf(buf, sizeof buf, "c%02lld", static_cast<long long>(i % 50));
    city_v[u] = buf;
    std::snprintf(buf, sizeof buf, "%.3f", amount_v[u]);
    num_text[u] = buf;
    std::snprintf(buf, sizeof buf, "%.2f", price_v[u]);
    two_text[u] = buf;
    tick_v[u] = (1600000000LL + i * 61LL) * 1000000000LL;
    dur_v[u] = i * 1500000000LL;
    const std::time_t seconds = static_cast<std::time_t>(1600000000LL + i * 61LL);
    std::tm parts{};
    gmtime_r(&seconds, &parts);
    std::snprintf(buf, sizeof buf, "%04d-%02d-%02dT%02d:%02d:%02dZ", parts.tm_year + 1900, parts.tm_mon + 1, parts.tm_mday, parts.tm_hour, parts.tm_min, parts.tm_sec);
    iso_text[u] = buf;
  }
  const Shelf id_s(pluss::make_series(id_v)), qty_s(pluss::make_series(qty_v)), grp_s(pluss::make_series(grp_v));
  const Shelf amount_s(pluss::make_series(amount_v), pluss::make_series(amount_ok)), price_s(pluss::make_series(price_v));
  const Shelf city_s(pluss::make_note(city_v)), num_s(pluss::make_note(num_text)), two_s(pluss::make_note(two_text)), iso_s(pluss::make_note(iso_text));
  const Shelf tick_s(pluss::make_series(tick_v)), dur_s(pluss::make_series(dur_v));
  const DataFrame tf({{"id", id_s}, {"city", city_s}, {"amount", amount_s}, {"qty", qty_s}, {"grp", grp_s}});
  const DataFrame tn({{"id", id_s}, {"amount", amount_s}, {"qty", qty_s}});
  const DataFrame num_f({{"first", num_s}, {"second", two_s}});
  const DataFrame iso_f({{"first", iso_s}, {"second", iso_s}});
  const DataFrame tick_f({{"first", tick_s}, {"second", tick_s}});
  const DataFrame dur_f({{"first", dur_s}, {"second", dur_s}});
  const DataFrame id_f({{"first", id_s}, {"second", qty_s}});
  auto acc_vec = [](const Shelf& s) -> Columns {
    switch (s.kind()) {
      case pluss::table::ShelfKind::Note: return {{"value", text_vec(s)}};
      case pluss::table::ShelfKind::Timeline: return {{"value", to_vec(s.tl().epoch(pluss::table::TimeUnit::Seconds))}};
      case pluss::table::ShelfKind::Duration: return {{"value", to_vec(s.cast().series())}};
      default: return {{"value", to_vec(s)}};
    }
  };
  auto acc_cols_scalar = [](const Shelf& s) -> Columns { return {{"value", to_vec(s)}}; };
  auto acc_cols = [&](const DataFrame& d) -> Columns {
    Columns out;
    for (const auto& name : d.features()) out.emplace_back(name, acc_vec(d.features(name))[0].second);
    return out;
  };
#define AS(name, expr) run_with("series", name, [&] { return expr; }, acc_vec)
#define AF(name, expr) run_with("frame", name, [&] { return expr; }, acc_cols)

  // ---- casts
  AS("cast_series__text", num_s.cast().series());
  AS("cast_note__integers", id_s.cast().note());
  AS("cast_timeline__iso", iso_s.cast().timeline());
  AS("cast_duration__nanos", dur_s.cast().duration());
  AF("cast_series__text", num_f.cast().series());
  AF("cast_note__integers", id_f.cast().note());
  AF("cast_timeline__iso", iso_f.cast().timeline());
  AF("cast_duration__nanos", dur_f.cast().duration());

  // ---- Shelf methods
  const Shelf wide_bins_in = price_s;
  AS("bucketize__bins", price_s.bucketize({0.0, 50.0, 100.0, 200.0, 337.0}, {0, 1, 2, 3}));
  AS("select__conditions", Shelf::select({price_s.lt(100.0), price_s.lt(250.0)}, {price_s.mul(0.0), price_s.mul(0.0).add(1.0)}, 2.0));
  AS("weigh__trailing", price_s.weigh({1.0, 2.0, 3.0, 4.0}));
  AS("window__sum", price_s.window(10, ShelfWindowOp::RollingSum));
  AS("window__mean", price_s.window(10, ShelfWindowOp::RollingMean));
  AS("window__min", price_s.window(10, ShelfWindowOp::RollingMin));
  AS("window__max", price_s.window(10, ShelfWindowOp::RollingMax));
  AS("append__plain", amount_s.append(price_s));
  AS("astype__float32", price_s.astype(pluss::ScalarType::Float32));
  AS("astype__float64", id_s.astype(pluss::ScalarType::Float64));
  AS("framerize__plain", Shelf(price_s.framerize("price").features("price")));
  AS("has__value", qty_s.has(7.0));
  AS("has__values", qty_s.has(Shelf(pluss::make_series(std::vector<double>{3.0, 7.0, 11.0}))));
  AS("has__text", city_s.has("c07"));
  AS("length__text", city_s.length());
  AS("transform__column", price_s.transform([](const Shelf& whole) { return whole * 2.0; }));
  {
    // an in-place fill works on a copy made for each call, so that every call starts from the same cells
    AS("fillnull___zero", [&] { Shelf t(pluss::make_series(amount_v), pluss::make_series(amount_ok)); t.fillnull_(0.0); return t; }());
  }

  // ---- per-cell callbacks: 20,000 rows
  {
    const std::int64_t M = std::min<std::int64_t>(R, 20000);
    std::vector<double> mx(U(M)), my(U(M));
    for (std::int64_t i = 0; i < M; ++i) { mx[U(i)] = static_cast<double>((i * 37) % 1009) / 7.0; my[U(i)] = static_cast<double>((i * 91) % 1013) / 3.0; }
    const Shelf mx_s(pluss::make_series(mx));
    const DataFrame small({{"x", mx_s}, {"y", Shelf(pluss::make_series(my))}});
    const auto twice = [](const ShelfValue& v) { return ShelfValue(Shelf(pluss::make_series(std::vector<double>{v.to_dbl() * 2.0}))); };
    AS("map__cells", mx_s.map(twice));
    AS("transform__cells", mx_s.transform([](const ShelfValue& v) { return ShelfValue(v.shelf() * 2.0); }));
    AF("map__cells", small.map(twice));
  }

  // ---- DataFrame methods
  const Shelf mask_s = tf.features("qty") > 25.0;
  std::vector<std::int64_t> perm_a(U(R)), perm_b(U(R));
  for (std::int64_t i = 0; i < R; ++i) { perm_a[U(i)] = (i * 7919) % R; perm_b[U(i)] = (i * 104729 + 13) % R; }
  const Shelf lab_a(pluss::make_series(perm_a)), lab_b(pluss::make_series(perm_b));
  const DataFrame lf = tn.labels().set(lab_a);
  const DataFrame lf_b({{"id", id_s}, {"amount", amount_s}, {"qty", qty_s}}, lab_b);
  const DataFrame lf_ordered({{"qty", qty_s}, {"amount", amount_s}, {"id", id_s}}, lab_a);
  AF("aggregate__three", tn.aggregate({{"total", "amount", DataFrame::SummaryOp::Sum}, {"avg", "amount", DataFrame::SummaryOp::Mean}, {"n", "qty", DataFrame::SummaryOp::Count}}));
  AF("align__labels", lf.align(Shelf(pluss::make_series(std::vector<std::int64_t>(perm_b.begin(), perm_b.begin() + R / 2)))));
  AF("assign__column", tn.assign("total", tn.features("amount") * tn.features("qty")));
  AF("astype__float32", tn.astype(pluss::ScalarType::Float32));
  AF("bucketize__bins", tn.features({"amount", "qty"}).bucketize({0.0, 10.0, 50.0, 100.0, 150.0}, {0, 1, 2, 3}));
  AF("conform__reference", lf_ordered.conform(lf_b));
  AF("copy__plain", tf.copy());
  AF("drop__two", tf.drop({"city", "grp"}));
  AF("encode__onehot", tf.encode("city"));
  AF("encode__ordinal", tf.encode("city", pluss::table::EncodeMode::Ordinal, pluss::table::EncodeOptions{.sort_levels = true}));
  {
    DataFrame changed = tf.copy();
    changed.set_("qty", qty_s.add(1.0));
    const DataFrame same = tf.copy();
    run_with("frame", "equals__same", [&] { return Shelf(pluss::make_series(std::vector<double>{tf.equals(same) ? 1.0 : 0.0})); }, acc_cols_scalar);
    run_with("frame", "equals__different", [&] { return Shelf(pluss::make_series(std::vector<double>{tf.equals(changed) ? 1.0 : 0.0})); }, acc_cols_scalar);
  }
  run_with("frame", "factor__city", [&] { return tf.factor("city"); },
           [&](const pluss::table::CategoryEncoding& e) { return Columns{{"codes", to_vec(e.codes)}, {"levels", text_vec(e.levels)}}; });
  AF("fillnull___zero", [&] { DataFrame t({{"id", id_s}, {"amount", Shelf(pluss::make_series(amount_v), pluss::make_series(amount_ok))}, {"qty", qty_s}}); t.fillnull_(0.0); return t; }());
  AS("get__column", *tf.get("amount"));
  AF("has__number", tn.has(7.0));
  AF("has__text", tf.features({"city"}).has("c07"));
  AF("insert__column", tf.insert(1, "double", tf.features("amount") * 2.0));
  AF("put___mask", [&] { DataFrame t = tn.copy(); t.put_("amount", mask_s, 999.0); return t; }());
  AF("query__expression", tn.query("amount > 50 and qty < 20"));
  AF("rename__one", tf.rename("amount", "revenue"));
  AF("rename___one", [&] { DataFrame t = tf.copy(); t.rename_("amount", "revenue"); return t; }());
  AF("reorder__names", tf.reorder(std::vector<std::string_view>{"qty", "amount", "id", "city", "grp"}));
  AF("set__column", [&] { DataFrame t = tf.copy(); t.set("profit") = tf.features("amount") * 0.1; return t; }());
  AF("set___column", [&] { DataFrame t = tf.copy(); t.set_("amount", tf.features("qty") * 1.5); return t; }());
  AF("transform__clip", tn.transform([](const Shelf& column) { return column.clip(0.0, 100.0); }));
  AF("where__mask", tn.where(mask_s));
  AF("zoom__block", tf.zoom(1000, 101000, 1, 4));
  AF("tally__grp", tf.tally("grp"));
  AF("window__specs", tn.ts().window({DataFrame::WindowSpec{.output = "s", .feature = "amount", .op = ShelfWindowOp::RollingSum, .window = 10, .min_periods = 1}}));
  {
    const DataFrame upd = DataFrame({{"id", id_s}, {"amount", amount_s.mul(0.5)}, {"qty", qty_s.mul(2.0)}}, lab_b);
    AF("update__other", lf.update(upd));
    AF("match__unite", lf.match(lf_b).left);
  }
  {
    std::vector<double> cx(U(R)), cy(U(R));
    for (std::int64_t i = 0; i < R; ++i) { cx[U(i)] = static_cast<double>(i % 97); cy[U(i)] = static_cast<double>(i % 89); }
    const DataFrame pick_a({{"x", Shelf(pluss::make_series(cx))}, {"y", Shelf(pluss::make_series(cy))}});
    const DataFrame pick_b({{"x", Shelf(pluss::make_series(cx)).mul(10.0)}, {"y", Shelf(pluss::make_series(cy)).mul(10.0)}});
    const DataFrame pick_d({{"x", Shelf(pluss::make_series(cx)).mul(0.0).sub(1.0)}, {"y", Shelf(pluss::make_series(cx)).mul(0.0).sub(1.0)}});
    const Shelf c1 = tf.features("qty") < 10.0, c2 = tf.features("qty") < 30.0;
    AF("select__conditions", DataFrame::select({c1, c2}, {pick_a, pick_b}, pick_d));
    const DataFrame xy({{"x", Shelf(pluss::make_series(cx))}, {"y", Shelf(pluss::make_series(cy))}});
    run_with("frame", "matrix__floats", [&] { return xy.matrix(); },
             [](const DataFrame::MatrixValues& m) { auto block = m.as_series().contiguous(); return Columns{{"value", to_vec(Shelf(block.reshape({block.numel()})))}}; });
  }

  // ---- column selection, case selection, contingency tables, labels, sorting and grouping builders
  {
    std::vector<std::string> channel_v(U(R)), weekend_v(U(R)), region_v(U(R)), acct_v(U(R)), student_v(U(R)), term_v(U(R));
    static const char* const channels[4] = {"Cash", "Card", "Mobile", "Bank"};
    for (std::int64_t i = 0; i < R; ++i) {
      char buf[32];
      channel_v[U(i)] = channels[(i * 7 + i / 3) % 4];
      weekend_v[U(i)] = ((i / 7) % 3 == 0) ? "yes" : "no";
      std::snprintf(buf, sizeof buf, "r%lld", static_cast<long long>(i % 10));
      region_v[U(i)] = buf;
      std::snprintf(buf, sizeof buf, "a%06lld", static_cast<long long>(i));
      acct_v[U(i)] = buf;
      std::snprintf(buf, sizeof buf, "s%05lld", static_cast<long long>(i / 5));
      student_v[U(i)] = buf;
      std::snprintf(buf, sizeof buf, "t%lld", static_cast<long long>(i % 5));
      term_v[U(i)] = buf;
    }
    const Shelf channel_s(pluss::make_note(channel_v)), weekend_s(pluss::make_note(weekend_v)), region_s(pluss::make_note(region_v)), acct_s(pluss::make_note(acct_v));
    const Shelf student_s(pluss::make_note(student_v)), term_s(pluss::make_note(term_v));
    const Shelf when_s = iso_s.cast().timeline(), took_s = dur_s.cast().duration();
    const DataFrame sf({{"region", region_s}, {"channel", channel_s}, {"weekend", weekend_s}, {"city_name", city_s}, {"sales_qty", qty_s},
                        {"sales_amount", price_s}, {"price_unit", price_s.mul(0.5)}, {"when_at", when_s}, {"took_for", took_s}});
    auto lab_cols = [&](const DataFrame& d) -> Columns {
      Columns out = acc_cols(d);
      out.emplace_back("label", acc_vec(d.labels().values())[0].second);
      return out;
    };
#define AL(name, expr) run_with("frame", name, [&] { return expr; }, lab_cols)
    AF("feataxis_like__text", sf.feataxis().like("sales"));
    AF("feataxis_prefix__text", sf.feataxis().prefix("sales_"));
    AF("feataxis_suffix__text", sf.feataxis().suffix("_at"));
    AF("feataxis_match__text", sf.feataxis().match("^(sales|price)_"));
    AF("feataxis_series__text", sf.feataxis().series());
    AF("feataxis_note__text", sf.feataxis().note());
    AF("feataxis_timeline__text", sf.feataxis().timeline());
    AF("feataxis_duration__text", sf.feataxis().duration());

    // case selection
    const DataFrame rf = sf.labels().set("region", false);
    const DataFrame mf = sf.labels().set({"region", "channel"}, false);
    std::vector<std::int64_t> picks;
    for (std::int64_t j = 0; j < 5000; ++j) picks.push_back((j * 7907) % R);
    AF("case_at__row", sf.case_study().at(1234));
    AF("case_slice__range", sf.case_study().slice(1000, 101000));
    AF("case_take__rows", sf.case_study().take(picks));
    AF("case_where__mask", sf.case_study().where(sf.features("sales_qty") > 25.0));
    AF("case_labels__one", rf.case_study().labels("r3"));
    AF("case_pick__one", mf.case_study().pick(DataFrame::CasePick{.label = "region", .value = "r3"}));

    // contingency tables
    const auto ct2 = [&] { return sf.contingency("city_name", "channel"); };
    run_with("frame", "contingency_freq__plain", [&] { return ct2().share().freq().to_frame(); }, acc_cols);
    run_with("frame", "contingency_share__plain", [&] { return ct2().share().to_frame(); }, acc_cols);
    run_with("frame", "contingency_to_frame__rows", [&] { return sf.contingency({"city_name", "weekend", "channel"}).to_frame({"city_name", "weekend"}, {"channel"}); }, acc_cols);
    run_with("frame", "contingency_marginalize__one", [&] { return sf.contingency({"city_name", "channel", "weekend"}).marginalize({"weekend"}).to_frame({"city_name"}, {"channel"}); }, acc_cols);
    run_with("frame", "contingency_slice__one", [&] { return sf.contingency({"city_name", "channel", "weekend"}).slice({{"weekend", "yes"}}).to_frame({"city_name"}, {"channel"}); }, acc_cols);
    run_with("series", "contingency_to_array__plain", [&] { return Shelf(ct2().to_array().contiguous().reshape({ct2().to_array().numel()})); }, acc_vec);

    // labels of a column and of a table
    const Shelf lcol = price_s.label().set(region_s);
    run_with("series", "label_set__text", [&] { return price_s.label().set(region_s); }, [](const Shelf& s) { return Columns{{"value", text_vec(s.label().values())}}; });
    run_with("series", "label_pos__one", [&] { return lcol.label().pos("r3"); }, acc_vec);
    const DataFrame fl = tn.labels().set(acct_s);
    const DataFrame ml = sf.labels().set({"region", "channel"}, true, "/");
    run_with("series", "labels_isnull__plain", [&] { return fl.labels().isnull(); }, acc_vec);
    run_with("series", "labels_notnull__plain", [&] { return fl.labels().notnull(); }, acc_vec);
    run_with("series", "labels_fillnull__text", [&] { return fl.labels().fillnull("none"); }, acc_vec);
    run_with("series", "labels_pos__one", [&] { return fl.labels().pos("a004321"); }, acc_vec);
    AL("labels_codes__plain", ml.labels().codes());
    AL("labels_levels__plain", ml.labels().levels());
    AL("labels_drop__level", ml.labels().drop({"region"}));
    AL("labels_order__levels", ml.labels().order({"channel", "region"}));
    AL("labels_swap__levels", ml.labels().swap("region", "channel"));
    AL("labels_rename__level", ml.labels().rename({{"region", "area"}}));
    {
      const std::int64_t M = std::min<std::int64_t>(R, 20000);
      std::vector<std::string> small_labels(U(M));
      std::vector<double> small_values(U(M));
      for (std::int64_t i = 0; i < M; ++i) { small_labels[U(i)] = acct_v[U(i)]; small_values[U(i)] = price_v[U(i)]; }
      const Shelf small_label_s(pluss::make_note(small_labels));
      const auto tag = [](const ShelfValue& v) { return ShelfValue(Shelf(pluss::make_note(std::vector<std::string>{v.to_str() + "!"}))); };
      const Shelf small_col = Shelf(pluss::make_series(small_values)).label().set(small_label_s);
      const DataFrame small_frame = DataFrame({{"v", Shelf(pluss::make_series(small_values))}}).labels().set(small_label_s);
      run_with("series", "label_map__tag", [&] { return small_col.label().map(tag); }, [](const Shelf& s) { return Columns{{"value", text_vec(s.label().values())}}; });
      AL("labels_map__tag", small_frame.labels().map(tag));
    }

    // unstack: 40,000 students with five terms each
    {
      std::vector<double> score(U(R));
      for (std::int64_t i = 0; i < R; ++i) score[U(i)] = static_cast<double>((i * 53) % 101);
      const DataFrame grades = DataFrame({{"student", student_s}, {"term", term_s}, {"score", Shelf(pluss::make_series(score))}}).labels().set({"student", "term"}, true, "|");
      AL("unstack__term", grades.unstack("term"));
    }

    // builders: the sort of a column, the sort of a table within groups, and the group keys
    run_with("series", "sort_asc__plain", [&] { return price_s.sort().asc(); }, acc_vec);
    run_with("series", "sort_desc__plain", [&] { return price_s.sort().desc(); }, acc_vec);
    AF("sort_within__city", sf.sort().within({"city_name"}).by("sales_amount").desc().yield());

    // align a column to new labels
    {
      std::vector<std::int64_t> own(U(R)), want_values(U(R));
      for (std::int64_t i = 0; i < R; ++i) { own[U(i)] = (i * 7919) % 200003; want_values[U(i)] = (i * 104729) % 210000; }
      const Shelf aligned_col = price_s.label().set(Shelf(pluss::make_series(own)));
      const Shelf want_s(pluss::make_series(want_values));
      run_with("series", "align__labels", [&] { return aligned_col.align(want_s, AlignOptions{.align = AlignBy::Caselbl}); }, acc_vec);
    }
#undef AL
  }
#undef AS
#undef AF
}
