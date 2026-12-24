// Family "reshape": pivot, pivot table, stack, lengthen, transpose and the contingency table, on DataFrame. Included inside main() of bench.cpp.
// The table has 200,000 rows: `r` takes 1,000 values and `c` ten, so each pair (r, c) holds 20 rows; the pairs of the first 10,000 rows are all different
// (that table feeds `pivot`, which refuses a pair that repeats). `v` has no missing cell and `w` has one in 31.
if (want("reshape")) {
  using pluss::table::GroupOp;
  const std::int64_t rows = std::min<std::int64_t>(n, 200000);
  std::vector<double> r_vals(static_cast<std::size_t>(rows)), c_vals(static_cast<std::size_t>(rows));
  std::vector<double> v_vals(static_cast<std::size_t>(rows)), w_vals(static_cast<std::size_t>(rows));
  std::vector<bool> w_ok(static_cast<std::size_t>(rows));
  for (std::int64_t i = 0; i < rows; ++i) {
    const auto u = static_cast<std::size_t>(i);
    r_vals[u] = static_cast<double>(i % 1000);
    c_vals[u] = static_cast<double>((i / 1000) % 10);
    v_vals[u] = static_cast<double>((i * 37) % 1009) / 7.0;
    w_vals[u] = static_cast<double>((i * 91) % 1013) / 3.0;
    w_ok[u] = (i % 31) != 5;
  }
  const DataFrame rf({{"r", Shelf(pluss::make_series(r_vals))},
                      {"c", Shelf(pluss::make_series(c_vals))},
                      {"v", Shelf(pluss::make_series(v_vals))},
                      {"w", Shelf(pluss::make_series(w_vals), pluss::make_series(w_ok))}});
  const DataFrame rf_unique = rf.head(10000);
  // a wide table for transpose: 2,000 rows by 50 columns
  std::vector<std::pair<std::string, Shelf>> wide_columns;
  for (int c = 0; c < 50; ++c) {
    std::vector<double> col(2000);
    for (int i = 0; i < 2000; ++i) col[static_cast<std::size_t>(i)] = static_cast<double>((i * (c + 3)) % 997) / 5.0;
    wide_columns.emplace_back("x" + std::to_string(c), Shelf(pluss::make_series(col)));
  }
  const DataFrame wide(std::move(wide_columns));
#define RFR(name, expr) run_with("frame", name, [&] { return expr; }, frame_cols)
  RFR("pivot_table__sum", rf.pivot_table("r", "c", "v", GroupOp::Sum));
  RFR("pivot_table__mean", rf.pivot_table("r", "c", "v", GroupOp::Mean));
  RFR("pivot_table__count", rf.pivot_table("r", "c", "w", GroupOp::Count));
  RFR("pivot_table__min", rf.pivot_table("r", "c", "v", GroupOp::Min));
  RFR("pivot_table__max", rf.pivot_table("r", "c", "v", GroupOp::Max));
  RFR("pivot_table__two_values", rf.pivot_table({"r"}, {"c"}, {"v", "w"}, GroupOp::Sum));
  RFR("pivot__plain", rf_unique.pivot("r", "c", "v"));
  RFR("stack__plain", rf.features({"v", "w"}).stack());
  RFR("lengthen__plain", rf.lengthen({"r", "c"}, {"v", "w"}));
  RFR("transpose__plain", wide.transpose());
  RFR("contingency__plain", rf.contingency("r", "c").to_frame());
#undef RFR
}
