// Family "reductions": single-value statistics, options of those statistics, cumulative statistics, ranking, percentiles,
// correlation and covariance on Shelf and DataFrame. Included inside main() of bench.cpp.
if (want("reductions")) {
  using pluss::table::Axis;
  using pluss::table::ShelfCorrMethod;
  using pluss::table::RankTieRule;
  using pluss::table::RankNullRule;
  using pluss::table::StatisticOptions;
  const DataFrame ab2 = df.features({"a", "b"});
  const Shelf near_one = b.div(1000000.0).add(1.0);
  const DataFrame fnear = ab2.div(1000000.0).add(1.0);
  const Shelf rounded = b.round(0);
  const Shelf m_true = b.gt(-1000.0), m_false = b.lt(-1000.0), m_mixed = b.gt(0.0);
  const DataFrame bk = df.features({"b", "k"});
  const DataFrame fm_true = bk.gt(-1000.0), fm_mixed = bk.gt(0.0);
  const Shelf few_a = a.slice(0, 5000), few_b = b.slice(0, 5000);
  const DataFrame other({{"a", b}, {"b", a}});
  const DataFrame weights({{"x", Shelf(pluss::make_series(std::vector<double>{1.0, 2.0}))},
                           {"y", Shelf(pluss::make_series(std::vector<double>{3.0, 4.0}))}});
#define SSCAL(name, expr) run_with("series", name, [&] { return (expr); }, scalar)
#define FRED(name, expr) run_with("frame", name, [&] { return expr; }, vec)

  // ---- Shelf statistics
  SSCAL("prod__plain", near_one.prod().to_dbl());
  SSCAL("skew__plain", a.skew().to_dbl());
  SSCAL("kurtosis__plain", a.kurtosis().to_dbl());
  SSCAL("se__mean", a.se().to_dbl());
  SSCAL("std__population", a.std(false).to_dbl());
  SSCAL("var__population", a.var(false).to_dbl());
  SSCAL("std__ddof2", a.std(StatisticOptions{2, 1}).to_dbl());
  SSCAL("var__ddof2", a.var(StatisticOptions{2, 1}).to_dbl());
  SSCAL("count__values", a.count().to_dbl());
  SSCAL("count__bool", m_mixed.count().to_dbl());
  SSCAL("ndistinct__dropnull", a.ndistinct().to_dbl());
  SSCAL("ndistinct__keepnull", a.ndistinct(false).to_dbl());
  SSCAL("csmax__plain", b.csmax().to_dbl());
  SSCAL("csmin__plain", b.csmin().to_dbl());
  SSCAL("all__mixed", m_mixed.all().to_int());
  SSCAL("all__true", m_true.all().to_int());
  SSCAL("any__mixed", m_mixed.any().to_int());
  SSCAL("any__false", m_false.any().to_int());
  SSCAL("corr__spearman", a.corr(b, ShelfCorrMethod::Spearman));
  SSCAL("corr__kendall", few_a.corr(few_b, ShelfCorrMethod::KendallTau));
  SSCAL("corr_with__pearson", a.corr_with(b).to_dbl());
  SSCAL("covar__ddof1", a.covar(b).to_dbl());
  SSCAL("covar__ddof0", a.covar(b, StatisticOptions{0, 1}).to_dbl());
  SSCAL("matmul__plain", b.matmul(b).to_dbl());
  // ---- Shelf values that are vectors
  SOP("mode__tied", k.mode().arrange());
  SOP("mode__single", rounded.mode().arrange());
  SOP("percentiles__five", a.percentiles({0.1, 0.25, 0.5, 0.75, 0.9}));
  SOP("describe__plain", a.describe());
  SOP("cumprod__plain", near_one.cumprod());
  SOP("cummax__plain", a.cummax());
  SOP("cummin__plain", a.cummin());
  SOP("cumsum__keepnull", a.cumsum(false));
  SOP("cummax__keepnull", a.cummax(false));
  SOP("rank__lowest", k.rank(RankTieRule::Lowest));
  SOP("rank__highest", k.rank(RankTieRule::Highest));
  SOP("rank__first", k.rank(RankTieRule::First));
  SOP("rank__dense", k.rank(RankTieRule::Dense));
  SOP("rank__descending", k.rank(RankTieRule::Average, RankNullRule::Keep, false));
  SOP("rank__percentage", k.rank(RankTieRule::Average, RankNullRule::Keep, true, true));
  SOP("rank__nulls_top", a.rank(RankTieRule::Average, RankNullRule::Top));
  SOP("rank__nulls_bottom", a.rank(RankTieRule::Average, RankNullRule::Bottom));

  // ---- DataFrame statistics, down the cases and across the features
  FRED("sum__cases", ab2.sum());                  FRED("sum__features", ab2.sum(Axis::Feature));
  FRED("mean__cases", ab2.mean());                FRED("mean__features", ab2.mean(Axis::Feature));
  FRED("std__cases", ab2.std());                  FRED("std__features", ab2.std(Axis::Feature));
  FRED("var__cases", ab2.var());                  FRED("var__features", ab2.var(Axis::Feature));
  FRED("min__cases", ab2.min());                  FRED("min__features", ab2.min(Axis::Feature));
  FRED("max__cases", ab2.max());                  FRED("max__features", ab2.max(Axis::Feature));
  FRED("median__cases", ab2.median());            FRED("median__features", ab2.median(Axis::Feature));
  FRED("prod__cases", fnear.prod());              FRED("prod__features", fnear.prod(Axis::Feature));
  FRED("count__cases", ab2.count());              FRED("count__features", ab2.count(Axis::Feature));
  FRED("skew__cases", ab2.skew());                FRED("kurtosis__cases", ab2.kurtosis());
  FRED("se__cases", ab2.se());                    FRED("se__features", ab2.se(Axis::Feature));
  FRED("std__ddof0", ab2.std(Axis::Case, StatisticOptions{0, 1}));
  FRED("var__ddof0", ab2.var(Axis::Case, StatisticOptions{0, 1}));
  FRED("sum__keepnull", ab2.sum(Axis::Case, false));
  FRED("mean__keepnull", ab2.mean(Axis::Case, false));
  FRED("ndistinct__cases", df.ndistinct());
  FRED("csmax__cases", ab2.csmax());              FRED("csmin__cases", ab2.csmin());
  FRED("all__true", fm_true.all());               FRED("any__mixed", fm_mixed.any());
  FRED("corr_with__pearson", ab2.corr_with(other));
  run_with("frame", "covar__ddof1", [&] { return ab2.covar(); }, frame_cols);
  run_with("frame", "covar__complete", [&] { return bk.covar(StatisticOptions{0, 1}); }, frame_cols);
  run_with("frame", "percentiles__five", [&] { return ab2.percentiles({0.1, 0.25, 0.5, 0.75, 0.9}); }, frame_cols);
  run_with("frame", "describe__plain", [&] { return ab2.describe(); }, frame_cols);
  run_with("frame", "mode__single", [&] { return ab2.round(0).mode(); }, frame_cols);
  run_with("frame", "matmul__plain", [&] { return ab2.dropnull().matmul(weights); }, frame_cols);
  FOP("cumprod__plain", fnear.cumprod());         FOP("cummax__plain", ab2.cummax());
  FOP("cummin__plain", ab2.cummin());             FOP("cumsum__keepnull", ab2.cumsum(false));
  FOP("rank__lowest", df.features({"k", "b"}).rank(RankTieRule::Lowest));
  FOP("rank__dense", df.features({"k", "b"}).rank(RankTieRule::Dense));
  FOP("rank__descending", ab2.rank(RankTieRule::Average, RankNullRule::Keep, false));
  FOP("rank__percentage", ab2.rank(RankTieRule::Average, RankNullRule::Keep, true, true));
  FOP("rank__nulls_top", ab2.rank(RankTieRule::Average, RankNullRule::Top));
#undef SSCAL
#undef FRED
}
