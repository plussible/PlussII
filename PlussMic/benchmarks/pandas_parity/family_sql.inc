// Family "sql": the SQL accessor of a DataFrame (`sql().execute`) against the same statements run by SQLite from pandas (`to_sql` into an in-memory database,
// then `read_sql_query`). Both sides load the table, run the statement and read the result back, so the whole call is timed on both. Included inside main() of
// bench.cpp. The left table has 200,000 rows (`id`, a key `k` with 25,000 values, `v` with a missing cell in one row of 11, `w`); the second source `r` holds
// the keys 5,000..29,999 once each. Every statement orders its result, so the rows are compared as they come.
if (want("sql")) {
  using pluss::table::DataFrame;
  const std::int64_t rows = std::min<std::int64_t>(n, 200000);
  std::vector<std::int64_t> l_id(static_cast<std::size_t>(rows)), l_k(static_cast<std::size_t>(rows));
  std::vector<double> l_v(static_cast<std::size_t>(rows)), l_w(static_cast<std::size_t>(rows));
  std::vector<bool> l_ok(static_cast<std::size_t>(rows));
  for (std::int64_t i = 0; i < rows; ++i) {
    const auto u = static_cast<std::size_t>(i);
    l_id[u] = i;
    l_k[u] = (i * 7919) % 25000;
    l_v[u] = static_cast<double>((i * 37) % 1009) / 7.0;
    l_w[u] = static_cast<double>((i * 91) % 1013) / 3.0;
    l_ok[u] = (i % 11) != 3;
  }
  const DataFrame table({{"id", Shelf(pluss::make_series(l_id))}, {"k", Shelf(pluss::make_series(l_k))},
                         {"v", Shelf(pluss::make_series(l_v), pluss::make_series(l_ok))}, {"w", Shelf(pluss::make_series(l_w))}});
  std::vector<std::int64_t> r_k;
  std::vector<double> r_x;
  for (std::int64_t key = 5000; key < 30000; ++key) {
    r_k.push_back(key);
    r_x.push_back(static_cast<double>(key) * 0.5 + 1.0);
  }
  const DataFrame other({{"k", Shelf(pluss::make_series(r_k))}, {"x", Shelf(pluss::make_series(r_x))}});
  DataFrame::SqlOptions with_other;
  with_other.sources.push_back({"r", &other});
#define SQLF(name, statement) run_with("frame", name, [&] { return table.sql().execute(statement); }, frame_cols)
  SQLF("select__filter", "SELECT id, v FROM df WHERE w > 500 ORDER BY id");
  SQLF("select__expression", "SELECT id, w * 2 + 1 AS y, CASE WHEN w > 500 THEN 1 ELSE 0 END AS f FROM df ORDER BY id");
  SQLF("select__order_limit", "SELECT id, w FROM df ORDER BY w DESC, id LIMIT 1000");
  SQLF("aggregate__whole", "SELECT AVG(w) AS a, MAX(v) AS m, COUNT(v) AS c, SUM(w) AS s FROM df");
  SQLF("aggregate__group", "SELECT k, SUM(v) AS s, COUNT(*) AS n FROM df GROUP BY k ORDER BY k");
  SQLF("aggregate__having", "SELECT k, AVG(w) AS a FROM df GROUP BY k HAVING COUNT(*) > 7 ORDER BY k");
  SQLF("select__distinct", "SELECT DISTINCT k FROM df ORDER BY k");
  run_with("frame", "join__second_source", [&] { return table.sql(with_other).execute("SELECT df.id AS id, r.x AS x FROM df JOIN r ON df.k = r.k ORDER BY df.id"); }, frame_cols);
  run_with("frame", "join__left", [&] { return table.sql(with_other).execute("SELECT df.id AS id, r.x AS x FROM df LEFT JOIN r ON df.k = r.k ORDER BY df.id"); }, frame_cols);
#undef SQLF
}
