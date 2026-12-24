// Family "merge": joining by key (unify), stacking rows (extend), and attaching features by case label (join, combine). Included inside main() of bench.cpp.
// The left table has 200,000 rows and keys 0..24,999 (eight rows per key); the right table holds the keys 5,000..29,999 once each, so a fifth of the left
// keys have no partner and a fifth of the right keys have none either. Both tables have a column `v`, so the join must rename one of them.
if (want("merge")) {
  using pluss::table::FrameMatchRule;
  const std::int64_t rows = std::min<std::int64_t>(n, 200000);
  std::vector<std::int64_t> l_id(static_cast<std::size_t>(rows)), l_k(static_cast<std::size_t>(rows)), l_j(static_cast<std::size_t>(rows));
  std::vector<double> l_v(static_cast<std::size_t>(rows)), l_w(static_cast<std::size_t>(rows));
  std::vector<bool> l_ok(static_cast<std::size_t>(rows));
  for (std::int64_t i = 0; i < rows; ++i) {
    const auto u = static_cast<std::size_t>(i);
    l_id[u] = i;
    l_k[u] = (i * 7919) % 25000;
    l_j[u] = i % 4;
    l_v[u] = static_cast<double>((i * 37) % 1009) / 7.0;
    l_w[u] = static_cast<double>((i * 91) % 1013) / 3.0;
    l_ok[u] = (i % 11) != 3;
  }
  const DataFrame left({{"id", Shelf(pluss::make_series(l_id))}, {"k", Shelf(pluss::make_series(l_k))}, {"j", Shelf(pluss::make_series(l_j))},
                        {"v", Shelf(pluss::make_series(l_v), pluss::make_series(l_ok))}, {"w", Shelf(pluss::make_series(l_w))}});
  std::vector<std::int64_t> r_k, r_rk, r_j;
  std::vector<double> r_v, r_x, r_v2;
  for (std::int64_t key = 5000; key < 30000; ++key) {
    r_k.push_back(key);
    r_v.push_back(static_cast<double>(key) * 0.25);
    r_x.push_back(static_cast<double>(key) * 0.5 + 1.0);
  }
  const DataFrame right({{"k", Shelf(pluss::make_series(r_k))}, {"v", Shelf(pluss::make_series(r_v))}, {"x", Shelf(pluss::make_series(r_x))}});
  // the same table with the key named differently
  const DataFrame right_named({{"rk", Shelf(pluss::make_series(r_k))}, {"rv", Shelf(pluss::make_series(r_v))}, {"x", Shelf(pluss::make_series(r_x))}});
  // two keys: every (k, j) pair of the right keys, 100,000 rows
  std::vector<std::int64_t> p_k, p_j;
  std::vector<double> p_y;
  for (std::int64_t key = 5000; key < 30000; ++key)
    for (std::int64_t j = 0; j < 4; ++j) {
      p_k.push_back(key);
      p_j.push_back(j);
      p_y.push_back(static_cast<double>(key * 4 + j));
    }
  const DataFrame right_pairs({{"k", Shelf(pluss::make_series(p_k))}, {"j", Shelf(pluss::make_series(p_j))}, {"y", Shelf(pluss::make_series(p_y))}});
  // repeated keys on the right: each key twice
  std::vector<std::int64_t> d_k;
  std::vector<double> d_z;
  for (std::int64_t key = 5000; key < 30000; ++key)
    for (int copy = 0; copy < 2; ++copy) {
      d_k.push_back(key);
      d_z.push_back(static_cast<double>(key) + copy * 0.5);
    }
  const DataFrame right_twice({{"k", Shelf(pluss::make_series(d_k))}, {"z", Shelf(pluss::make_series(d_z))}});
  const DataFrame small_left = left.head(300);
  const DataFrame small_right = right.head(300);
  // stacking rows: two tables of 100,000 rows with different feature sets
  const DataFrame top = left.head(100000).features({"id", "k", "v"});
  std::vector<std::int64_t> b_k(100000);
  std::vector<double> b_v(100000), b_z(100000);
  for (std::size_t i = 0; i < 100000; ++i) {
    b_k[i] = static_cast<std::int64_t>(i % 977);
    b_v[i] = static_cast<double>(i) * 0.125;
    b_z[i] = static_cast<double>(i % 13);
  }
  const DataFrame bottom({{"k", Shelf(pluss::make_series(b_k))}, {"v", Shelf(pluss::make_series(b_v))}, {"z", Shelf(pluss::make_series(b_z))}});
  // attaching by case label: two tables that line up row for row, with gaps in different places
  std::vector<double> q_v(static_cast<std::size_t>(rows)), q_x(static_cast<std::size_t>(rows));
  std::vector<bool> q_ok(static_cast<std::size_t>(rows));
  for (std::int64_t i = 0; i < rows; ++i) {
    const auto u = static_cast<std::size_t>(i);
    q_v[u] = static_cast<double>((i * 53) % 997) / 3.0;
    q_x[u] = static_cast<double>(i) * 0.5;
    q_ok[u] = (i % 13) != 6;
  }
  const DataFrame lpart = left.features({"id", "v"});
  const DataFrame qpart({{"v", Shelf(pluss::make_series(q_v), pluss::make_series(q_ok))}, {"x", Shelf(pluss::make_series(q_x))}});
  using pluss::table::DataFrame;
#define MFR(name, expr) run_with("frame", name, [&] { return expr; }, frame_cols)
  MFR("unify__inner", left.unify("k", right, "k", "common"));
  MFR("unify__left", left.unify("k", right, "k", "left"));
  MFR("unify__right", left.unify("k", right, "k", "right"));
  MFR("unify__outer", left.unify("k", right, "k", "unite"));
  MFR("unify__left_only", left.unify("k", right, "k", "left_only"));
  MFR("unify__right_only", left.unify("k", right, "k", "right_only"));
  MFR("unify__cross", small_left.unify({}, small_right, {}, "cross"));
  MFR("unify__two_keys", left.unify({"k", "j"}, right_pairs, {"k", "j"}, "left"));
  MFR("unify__renamed_keys", left.unify("k", right_named, "rk", "left"));
  MFR("unify__repeated_keys", left.unify("k", right_twice, "k", "common"));
  MFR("extend__unite", top.extend(bottom));
  MFR("extend__common", top.extend(bottom, FrameMatchRule::Common));
  MFR("extend__keep_left", top.extend(bottom, FrameMatchRule::KeepLeft));
  MFR("extend__keep_right", top.extend(bottom, FrameMatchRule::KeepRight));
  MFR("extend__fresh_cases", top.extend(bottom, FrameMatchRule::Unite, true));
  MFR("join__plain", lpart.join(qpart));
  MFR("combine__features", lpart.combine(qpart));
  MFR("combine__update", lpart.combine(qpart, DataFrame::CombineSpec{DataFrame::CombineOp::Update, "_right", true, FrameMatchRule::Unite}));
  MFR("combine__update_fill", lpart.combine(qpart, DataFrame::CombineSpec{DataFrame::CombineOp::Update, "_right", false, FrameMatchRule::Unite}));
#undef MFR
}
