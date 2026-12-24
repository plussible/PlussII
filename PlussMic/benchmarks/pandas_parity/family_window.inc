// Family "window": shifts, differences, returns, rolling and expanding windows, and exponentially weighted statistics of a column and of a
// table of numeric features, with missing cells. Included inside main() of bench.cpp. A window counts the observed cells in it and answers
// once one is seen (min_count 1), which is pandas' min_periods=1.
if (want("window")) {
  using pluss::table::WindowStatistic;
  using pluss::table::WindowOptions;
  using pluss::table::StatisticOptions;
  // a column and a table that stay above zero, for returns
  const Shelf above = b.abs().add(1.0);
  const DataFrame above2({{"a", above}, {"b", above.mul(2.0)}});
  const DataFrame ab2 = df.features({"a", "b"});
#define WOP(name, expr) run_with("series", name, [&] { return expr; }, vec)
#define WFR(name, expr) run_with("frame", name, [&] { return expr; }, frame_cols)

  // ---- Shelf
  WOP("lag__one", a.ts().lag(1));                  WOP("lag__five", a.ts().lag(5));
  WOP("lead__one", a.ts().lead(1));                WOP("lead__five", a.ts().lead(5));
  WOP("diff__three", a.ts().diff(3));
  WOP("returns__positive", above.ts().returns());  WOP("returns__five", above.ts().returns(5));
  WOP("log_returns__positive", above.ts().log_returns());
  WOP("rolling__sum", a.ts().rolling(10, WindowStatistic::Sum));
  WOP("rolling__min", a.ts().rolling(10, WindowStatistic::Minimum));
  WOP("rolling__max", a.ts().rolling(10, WindowStatistic::Maximum));
  WOP("rolling__std", a.ts().rolling(10, WindowStatistic::Std, WindowOptions{.min_count = 2}));
  WOP("rolling__var", a.ts().rolling(10, WindowStatistic::Var, WindowOptions{.min_count = 2}));
  WOP("rolling__mean_wide", a.ts().rolling(1000));
  WOP("rolling__sum_min_count", a.ts().rolling(10, WindowStatistic::Sum, WindowOptions{.min_count = 8}));
  WOP("expanding__mean", a.ts().expanding());
  WOP("expanding__sum", a.ts().expanding(WindowStatistic::Sum));
  WOP("expanding__max", a.ts().expanding(WindowStatistic::Maximum));
  WOP("ewm__std", b.ts().ewm(0.1, WindowStatistic::Std));
  WOP("ewm__var", b.ts().ewm(0.1, WindowStatistic::Var));
  WOP("ewm__not_adjusted", b.ts().ewm(0.1, WindowStatistic::Mean, false));
  WOP("ewm__ignore_nulls", a.ts().ewm(0.1, WindowStatistic::Mean, true, true, 1, true));
  WOP("ewm__alpha_large", a.ts().ewm(0.9));

  // ---- DataFrame
  WFR("lag__one", ab2.ts().lag(1));                WFR("lead__five", ab2.ts().lead(5));
  WFR("diff__one", ab2.ts().diff());
  WFR("returns__positive", above2.ts().returns()); WFR("log_returns__positive", above2.ts().log_returns());
  WFR("rolling__mean", ab2.ts().rolling(10));      WFR("rolling__sum", ab2.ts().rolling(10, WindowStatistic::Sum));
  WFR("rolling__min", ab2.ts().rolling(10, WindowStatistic::Minimum));
  WFR("rolling__max", ab2.ts().rolling(10, WindowStatistic::Maximum));
  WFR("expanding__mean", ab2.ts().expanding());
  WFR("ewm__mean", ab2.ts().ewm(0.1));
#undef WOP
#undef WFR
}
