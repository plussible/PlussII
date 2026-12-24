// Family "labels": the case labels of a Shelf (`label()`) and of a DataFrame (`labels()`), against the index of a pandas Series and DataFrame.
// Included inside main() of bench.cpp. The table has 200,000 rows. Its label takes 150,000 values, so 50,000 rows repeat a label; `ulab` is a
// second label with no repeat; `nlab` is `lab` with a missing label in one row of 31 (pandas has a NaN there). Calls that return labels are
// compared on the values they return; calls that return a table are compared on its features, row by row.
if (want("labels")) {
  const std::int64_t rows = std::min<std::int64_t>(n, 200000);
  std::vector<std::int64_t> lab(static_cast<std::size_t>(rows)), ulab(static_cast<std::size_t>(rows)), glab(static_cast<std::size_t>(rows)), hlab(static_cast<std::size_t>(rows));
  std::vector<double> nlab(static_cast<std::size_t>(rows)), av(static_cast<std::size_t>(rows)), bv(static_cast<std::size_t>(rows));
  std::vector<bool> nlab_ok(static_cast<std::size_t>(rows));
  for (std::int64_t i = 0; i < rows; ++i) {
    const auto u = static_cast<std::size_t>(i);
    lab[u] = (i * 7919) % 150000;
    ulab[u] = (i * 7919) % 200003;
    nlab[u] = static_cast<double>(lab[u]);
    nlab_ok[u] = (i % 31) != 9;
    glab[u] = i % 500;
    hlab[u] = (i / 500) % 400;
    av[u] = static_cast<double>((i * 37) % 1009) / 7.0;
    bv[u] = static_cast<double>((i * 91) % 1013) / 3.0;
  }
  const Shelf lab_s(pluss::make_series(lab)), ulab_s(pluss::make_series(ulab)), nlab_s(pluss::make_series(nlab), pluss::make_series(nlab_ok));
  const Shelf a_s(pluss::make_series(av)), b_s(pluss::make_series(bv));
  // the same label on a column (Shelf) and on a table of two columns (DataFrame)
  const Shelf col = b_s.label().set(lab_s);
  const Shelf ucol = b_s.label().set(ulab_s);
  const Shelf ncol = b_s.label().set(nlab_s);
  const DataFrame base({{"a", a_s}, {"b", b_s}});
  const DataFrame tab = base.labels().set(lab_s);
  const DataFrame utab = base.labels().set(ulab_s);
  const DataFrame gtab = DataFrame({{"g", Shelf(pluss::make_series(glab))}, {"h", Shelf(pluss::make_series(hlab))}, {"a", a_s}, {"b", b_s}}).labels().set({"g", "h"});
  // other label sets: 60,000 values of which half lie inside the labels, 3,000 targets to look up, 5,000 positions to take
  std::vector<std::int64_t> other_values, target_values, positions;
  for (std::int64_t j = 0; j < 60000; ++j) other_values.push_back(j < 30000 ? j * 5 : 150000 + j);
  for (std::int64_t j = 0; j < 3000; ++j) target_values.push_back(j % 2 == 0 ? j * 37 : 160000 + j);
  for (std::int64_t j = 0; j < 5000; ++j) positions.push_back((j * 7907) % rows);
  const Shelf other_s(pluss::make_series(other_values)), target_s(pluss::make_series(target_values));
  const std::int64_t slice_start = 1000, slice_stop = 151000;
  // new labels for align: 200,000 distinct values, 5% of which the table does not have
  std::vector<std::int64_t> new_values(static_cast<std::size_t>(rows));
  for (std::int64_t j = 0; j < rows; ++j) new_values[static_cast<std::size_t>(j)] = (j * 104729) % 210000;
  const Shelf new_s(pluss::make_series(new_values));
  std::vector<std::int64_t> sorted_values(lab.begin(), lab.end());
  std::sort(sorted_values.begin(), sorted_values.end());
  const Shelf sorted_labels(pluss::make_series(sorted_values));
  const Shelf sorted_col = b_s.label().set(sorted_labels);
#define LBS(name, expr) run_with("series", name, [&] { return expr; }, vec)
#define LBF(name, expr) run_with("frame", name, [&] { return expr; }, frame_cols)
  LBS("duplicated__first", col.label().duplicated());
  LBS("duplicated__last", col.label().duplicated(false, true));
  LBS("repeated__plain", col.label().repeated());
  LBS("distinct__plain", col.label().distinct());
  LBS("distinct__keep_null", ncol.label().distinct(false));
  LBS("isnull__plain", ncol.label().isnull());
  LBS("notnull__plain", ncol.label().notnull());
  LBS("fillnull__plain", ncol.label().fillnull(-1.0));
  LBS("has__values", col.label().has(other_s));
  LBS("find__targets", col.label().find(target_s));
  LBS("intersect__plain", col.label().intersect(other_s));
  LBS("diff__plain", col.label().diff(other_s));
  LBS("symdiff__plain", col.label().symdiff(other_s));
  LBS("unite__plain", col.label().unite(other_s));
  LBS("take__plain", col.label().take(positions));
  LBS("slice__position", col.label().slice(slice_start, slice_stop));
  LBS("values__plain", col.label().values());
  LBS("sort__ascending", col.label().sort());
  LBS("sort__descending", col.label().sort(false));
  LBS("freq__plain", col.label().freq());
  LBS("reset__plain", col.label().reset());
  run_with("series", "monotonic__unsorted", [&] { return col.label().monotonic(); }, [](bool v) { return scalar(v ? 1.0 : 0.0); });
  run_with("series", "monotonic__sorted", [&] { return sorted_col.label().monotonic(); }, [](bool v) { return scalar(v ? 1.0 : 0.0); });
  LBS("align__plain", ucol.label().align(new_s, pluss::table::AlignOptions{pluss::table::AlignBy::Caselbl, std::nullopt}));
  // the table: the accessor of a DataFrame
#define LBV(name, expr) run_with("frame", name, [&] { return expr; }, vec)
  LBV("duplicated__first", tab.labels().duplicated());
  LBV("duplicated__last", tab.labels().duplicated(false, true));
  LBV("repeated__plain", tab.labels().repeated());
  LBV("distinct__plain", tab.labels().distinct());
  LBV("has__values", tab.labels().has(other_s));
  LBV("find__targets", tab.labels().find(target_s));
  LBV("intersect__plain", tab.labels().intersect(other_s));
  LBV("diff__plain", tab.labels().diff(other_s));
  LBV("symdiff__plain", tab.labels().symdiff(other_s));
  LBV("unite__plain", tab.labels().unite(other_s));
  LBV("take__plain", tab.labels().take(positions));
  LBV("slice__position", tab.labels().slice(slice_start, slice_stop));
  LBV("values__plain", tab.labels().values());
  LBV("freq__plain", tab.labels().freq());
  LBV("part__level", gtab.labels().part("h"));
  LBF("sort__ascending", tab.labels().sort());
  LBF("sort__descending", tab.labels().sort(false));
  LBF("sort__two_levels", gtab.labels().sort());
  LBF("set__shelf", base.labels().set(lab_s));
  LBF("reset__plain", tab.labels().reset());
  LBF("align__plain", utab.labels().align(new_s));
  run_with("frame", "monotonic__unsorted", [&] { return tab.labels().monotonic(); }, [](bool v) { return scalar(v ? 1.0 : 0.0); });
#undef LBV
#undef LBS
#undef LBF
}
