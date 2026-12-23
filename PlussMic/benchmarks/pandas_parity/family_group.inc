// Family "group": group-by on DataFrame and Shelf, and the sort builders and arrange. Included inside main() of bench.cpp.
if (want("group")) {
  using pluss::table::GroupOp;
  using pluss::table::ShelfGroupSpec;
  std::vector<std::int64_t> j_vals(static_cast<std::size_t>(n)), mu_vals(static_cast<std::size_t>(n)), r3_vals(static_cast<std::size_t>(n));
  for (std::int64_t i = 0; i < n; ++i) {
    const auto u = static_cast<std::size_t>(i);
    const std::int64_t t = i / 1000;
    j_vals[u] = i % 3;
    mu_vals[u] = (t % 2 == 0) ? 7 : (t % 5) + 10;  // 7 is the only most common value inside every key
    r3_vals[u] = t % 2;                            // two values tie exactly inside every key
  }
  const Shelf kn(pluss::make_series(k_vals), pluss::make_series(a_valid));  // key with missing cells
  const Shelf kj = Shelf(pluss::make_series(j_vals));
  const Shelf mu = Shelf(pluss::make_series(mu_vals));
  const Shelf r3 = Shelf(pluss::make_series(r3_vals));
  const DataFrame gf({{"a", a}, {"b", b}, {"k", k}, {"j", kj}, {"mu", mu}, {"r3", r3}, {"kn", kn}});
  const DataFrame gf_a = gf.features({"a", "b", "k"});
  const Shelf kkey = k.name("k"), aval = a.name("a"), bval = b.name("b"), muval = mu.name("mu");
  std::vector<bool> keep_flags(1000);
  for (std::size_t i = 0; i < 1000; ++i) keep_flags[i] = (i % 3) != 0;
  const Shelf keep(pluss::make_series(keep_flags));
  pluss::table::DataFrame::GroupOptions sorted_options;  sorted_options.sort = true;
  pluss::table::DataFrame::GroupOptions keepnull_options;  keepnull_options.dropnull = false;
  pluss::table::DataFrame::GroupOptions dropnull_options;  dropnull_options.dropnull = true;
#define GFR(name, expr) run_with("frame", name, [&] { return expr; }, frame_cols)
#define GSH(name, expr) run_with("series", name, [&] { return expr; }, frame_cols)
  const std::vector<std::string_view> vals{"a", "b"};

  GFR("count__plain", gf.group().by({"k"}).count(vals));       GFR("ndistinct__plain", gf.group().by({"k"}).ndistinct(vals));
  GFR("sum__plain", gf.group().by({"k"}).sum(vals));           GFR("mean__plain", gf.group().by({"k"}).mean(vals));
  GFR("median__plain", gf.group().by({"k"}).median(vals));     GFR("min__plain", gf.group().by({"k"}).min(vals));
  GFR("max__plain", gf.group().by({"k"}).max(vals));           GFR("std__plain", gf.group().by({"k"}).std(vals));
  GFR("var__plain", gf.group().by({"k"}).var(vals));
  GFR("mode__plain", gf.group().by({"k"}).mode("mu"));
  GFR("mode_ties__plain", gf.group().by({"k"}).mode_ties("r3"));
  GFR("sum__two_keys", gf.group().by({"k", "j"}).sum(vals));
  GFR("mean__sorted", gf_a.group(sorted_options).by({"k"}).mean(vals));
  GFR("sum__keepnull", gf.features({"a", "kn"}).group(keepnull_options).by({"kn"}).sum());
  GFR("sum__dropnull", gf.features({"a", "kn"}).group(dropnull_options).by({"kn"}).sum());
  GFR("agg__specs", gf_a.group().by({"k"}).agg({{"total", "a", GroupOp::Sum}, {"avg", "b", GroupOp::Mean}, {"n", "a", GroupOp::Count}}));
  GFR("transform__specs", gf_a.group().by({"k"}).transform({{"a_mean", "a", GroupOp::Mean}, {"b_max", "b", GroupOp::Max}}));
  GFR("filter__groups", gf_a.group().by({"k"}).filter(keep));
  // ---- Shelf grouped by a key shelf
  GSH("count__plain", aval.group().by(kkey).count());          GSH("ndistinct__plain", aval.group().by(kkey).ndistinct());
  GSH("sum__plain", aval.group().by(kkey).sum());              GSH("mean__plain", aval.group().by(kkey).mean());
  GSH("median__plain", aval.group().by(kkey).median());        GSH("min__plain", aval.group().by(kkey).min());
  GSH("max__plain", aval.group().by(kkey).max());              GSH("std__plain", aval.group().by(kkey).std());
  GSH("var__plain", aval.group().by(kkey).var());              GSH("mode__plain", muval.group().by(kkey).mode());
  GSH("agg__specs", bval.group().by(kkey).agg({{"total", GroupOp::Sum}, {"avg", GroupOp::Mean}}));
  run_with("series", "transform__op", [&] { return bval.group().by(kkey).transform(GroupOp::Mean); }, vec);
  GSH("transform__specs", bval.group().by(kkey).transform({{"b_sum", GroupOp::Sum}, {"b_n", GroupOp::Count}}));
  run_with("series", "filter__groups", [&] { return bval.group().by(kkey).filter(keep); }, vec);
#undef GFR
#undef GSH
}
