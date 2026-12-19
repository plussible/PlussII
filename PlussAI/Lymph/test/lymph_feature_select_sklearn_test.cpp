// lymph's feature selection against scikit-learn.
//
// The arrays and expected values below were produced once with numpy 2 and scikit-learn (numpy.random.default_rng(11),
// 60 rows, 6 columns: columns 0, 1 and 5 carry signal, column 3 is constant, column 2 and 4 are noise;
// f_classif / f_regression / VarianceThreshold) and are pasted here so the test needs no Python. scikit-learn's scores
// were computed on columns {0, 1, 2, 4, 5}, so those five are compared one by one; the constant column is only
// required to rank last.

#include <pluss/ai/lymph/api.h>
#include <pluss/pluss.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>

namespace lymph = pluss::ai::lymph;
using pluss::Series;

static int failures = 0;

static void check(bool ok, const std::string& what) {
  if (ok) return;
  ++failures;
  std::cout << "FAIL " << what << '\n';
}

static void near(double got, double want, const std::string& what, double rel = 1e-9) {
  if (std::fabs(got - want) <= rel * std::max(1.0, std::fabs(want))) return;
  ++failures;
  std::cout << "FAIL " << what << ": got " << got << ", scikit-learn " << want << '\n';
}

static const pluss::Config f64 = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

static std::vector<double> items(const Series& s) {
  return s.reshape({-1}).to(pluss::ScalarType::Float64).items<double>();
}

static const std::vector<double> kX = {
    -0.2504213467099684, 0.7815226960616993, -0.4390621876376686, 2.0, 0.3428515173176555, 0.9237383112557923,
    0.5985966481803844, -0.10496318852366823, 0.49248262367924284, 2.0, 1.0862015432775176, 1.5052019784294743,
    1.3219749752806633, 1.23195715709361, 1.259755161358625, 2.0, -1.5735763704402195, 2.68313181162252,
    0.4650685085133813, -0.09386078018634399, -1.0066649349770713, 2.0, -1.2617379934445705, 0.5669454657347489,
    2.80186799620269, -0.9996692880514796, -0.30251784048326236, 2.0, 0.24405410803590055, 1.5143751306746547,
    3.5235560291721977, -1.178114442883515, -0.5749490057210601, 2.0, 1.5793726520932216, 0.4212106442782976,
    0.7538480024092906, 0.8971315096374385, -0.01661920098083325, 2.0, -0.7344710985474203, 2.1872597559430056,
    0.3078796263658112, -0.09298412757635025, -0.2216879397006701, 2.0, -0.48617566714143334, 3.006449671346642,
    -0.19055825686602823, -1.4396973168381253, 1.3344428069513163, 2.0, 2.1080870286253033, 0.06251216939171997,
    -0.46138457905169217, -1.4476446987755465, 1.3238383700638794, 2.0, -0.820934937223875, 0.2529123597758016,
    0.5961887986723416, -0.8303454354133867, -0.27055836699218927, 2.0, 0.19195888729205715, 1.09481844340068,
    1.5220675897139198, 1.518910095780139, -0.41988889600049356, 2.0, -2.138225589513189, -1.4499480667813884,
    2.295913412681774, 0.00985060095905399, 0.5799149234726574, 2.0, 1.3222788582368146, 2.6118590596762012,
    1.0169913501666112, -0.11167133066420938, -0.6982851765628781, 2.0, -0.4880439402887327, 0.6701708859868944,
    0.9525564178796418, 0.5074309484915258, 0.2516119571058145, 2.0, -1.923682866353282, -0.07228295450292373,
    0.22534578702721786, 1.084475594643844, 0.5778638956158266, 2.0, -0.7237765601247179, 2.0105975223757233,
    2.256637954017235, 2.431439822737841, 2.129444531219653, 2.0, 0.38526930227745887, 1.3581670048370469,
    2.059612224061886, 1.1419022252820672, 0.20205463691158088, 2.0, -1.5024999410944402, 1.6345988168157515,
    0.7523802989824669, 0.7260873056064288, -0.46754626006357575, 2.0, 0.8190757096799433, 2.1086923650085314,
    1.8161681443158861, 0.6929466849499665, -0.4477978929622047, 2.0, -0.49564606330714495, 0.3879871341457924,
    1.5141134118419726, 1.1812911986088501, -1.3286483115981003, 2.0, -0.7626962368507467, 0.1657178137297336,
    -0.19744298486173803, -0.5633845877352657, 0.2911251954982905, 2.0, -1.0694775505189256, -0.8458028083790133,
    1.3119833252675124, 0.044258328637274344, -1.1675302849446099, 2.0, -1.555946414705409, 1.7895665579723081,
    -0.024478160290977824, 1.0787527046455685, 0.5436256643142272, 2.0, 0.30027651841828845, 0.9971720401657596,
    0.46757528576185525, 0.261016274083352, 0.9490966814610048, 2.0, 0.3364252880770561, 0.7732884535160683,
    2.1318057260154757, -0.3413841472373661, 0.7917632588742233, 2.0, -1.090653373060846, 1.2652489557719693,
    3.1929555515236436, 1.5616782115907366, -0.5156498276026669, 2.0, -0.454209119721369, 1.6759805438636857,
    0.08952849321707658, -2.317218216900625, 0.19161476616248335, 2.0, -0.6973986134552436, -0.5743904107207184,
    -0.016558218146203618, -0.3432644007214415, 0.8255972952985817, 2.0, -0.025205103519519486, 1.991790933563312,
    -0.26398064687868195, -1.9119728247927603, 0.14991661602143025, 2.0, -0.42861655475758254, 2.102224234212923,
    0.5725562476093207, -0.8634075676336961, -1.4768340975643026, 2.0, -0.21106054027038276, 0.5473367861445839,
    2.487246752801366, 2.325588789409438, -0.4166470179838092, 2.0, 0.9409311129269357, 2.5131564204233814,
    1.0474862871297028, -0.38924397003268574, 0.7398063595133139, 2.0, 0.8036655593800595, 1.1801063310830398,
    2.107712493934544, 1.8623802917054944, 0.3689862863896283, 2.0, 1.5430805830215768, -0.3497670465629258,
    0.5034250466559266, -0.016175574467128036, -1.1936657251775022, 2.0, 0.3478875937013457, 0.6332018229009311,
    2.101728356561843, 0.16839957108866, -1.9027885021671262, 2.0, 0.2635514475016157, 0.6357028862761235,
    1.6655649051282726, 0.6451650112679904, 0.46999000714326233, 2.0, 1.176954603942294, 0.14864164821343293,
    1.793921552473725, 1.140798991545746, -1.0571688403044779, 2.0, 1.5285791140398155, 0.33530869036097966,
    1.2173839213848214, 0.9414835288114959, -0.48162223506155016, 2.0, -0.6658710549900579, 0.27601881733916134,
    -0.07770255231900935, 1.930919793665682, -0.5129578726969883, 2.0, -0.2238416945870532, 1.4290038052817897,
    1.6523984186004514, -0.545250608848122, 0.3974655997902583, 2.0, -1.2786677207432902, 0.3377155756992855,
    1.1892811463495752, 0.7926082948144137, -1.811809037837263, 2.0, 0.4596595352026752, 0.8615819806047774,
    1.6352381805909817, -0.7047973922713666, 0.17449952715639466, 2.0, -0.765561436417932, 0.8961665065240427,
    -0.035130084895088134, -0.04456267883565894, 0.8441672801225347, 2.0, -0.7567393122486353, 2.0114215520075764,
    2.6385967525787044, 1.2717736740410226, -2.7821691176232233, 2.0, -0.8750905219509657, 2.422262514405151,
    1.3267365193758998, 2.532695747995194, 0.9312355636189067, 2.0, 0.18657106002655185, -0.04029765330752769,
    1.8401799288745275, 1.895279791418775, 0.534389769872797, 2.0, 1.2750846584688966, 1.092110369056707,
    -0.0776150634716236, -0.7913768386620321, -0.5659922764661505, 2.0, -2.79235715975389, 1.0168462003981633,
    2.066477569427811, 0.38572940842090203, 1.045983738409203, 2.0, 0.37156747896960074, -2.4747635495786637,
    -0.23301591961061885, 0.5321891257672531, 1.6096868317882371, 2.0, 1.4258382457202734, 0.6383904814504984,
    -0.6976713670872021, 1.170469574706932, 0.027615835350643075, 2.0, -0.12588436360404337, 0.2197549635234998,
    1.0986943363100465e-05, 1.0480096551589744, -0.44489845287418683, 2.0, 0.4594059935421338, 0.7827778551191041,
    1.816801122113933, 0.5863929694666978, 0.759199501128509, 2.0, -0.5472163690372069, -0.5879018811026014,
    1.7437387779906113, -0.10159549531612938, 0.9918077625655023, 2.0, -0.5641124904961297, -0.7489737969543596,
    1.620125689494338, 0.8566544207133919, 0.6143637194600546, 2.0, -0.5946832824261059, 1.7051337965857447,
    3.1007494601475956, -1.7601785706261168, 0.43911164810792375, 2.0, 0.43137734284316537, -0.49197890628019864,
    1.8645510635693845, 2.1646380406865835, 0.3541965034570923, 2.0, 0.37285788843488454, -0.7503135205031676,
    2.0430178518609217, 0.39165343726901924, -0.8117136441585762, 2.0, -0.22728847344793018, 0.7534797953242457,
    1.457160775002476, 0.07055794250579606, 1.45597157572164, 2.0, 1.2697294379343214, 2.4076673620145934,
    -0.1096989944346554, -0.419093403898315, -0.2793399950521628, 2.0, 0.11190328024474155, -1.4828431443678827,
};
static const std::vector<double> kYBin = {
    0.0, 0.0, 1.0, 0.0, 1.0, 1.0,
    1.0, 0.0, 0.0, 0.0, 0.0, 1.0,
    1.0, 0.0, 1.0, 0.0, 1.0, 1.0,
    1.0, 1.0, 1.0, 0.0, 0.0, 1.0,
    0.0, 1.0, 1.0, 0.0, 1.0, 0.0,
    0.0, 1.0, 0.0, 1.0, 0.0, 1.0,
    1.0, 1.0, 1.0, 1.0, 1.0, 1.0,
    0.0, 0.0, 0.0, 1.0, 1.0, 0.0,
    1.0, 0.0, 1.0, 1.0, 1.0, 0.0,
    1.0, 1.0, 1.0, 1.0, 1.0, 0.0,
};
static const std::vector<double> kYMulti = {
    2.0, 1.0, 2.0, 0.0, 0.0, 0.0,
    2.0, 2.0, 0.0, 1.0, 0.0, 0.0,
    2.0, 2.0, 0.0, 0.0, 1.0, 2.0,
    2.0, 0.0, 1.0, 0.0, 0.0, 0.0,
    1.0, 1.0, 2.0, 1.0, 1.0, 2.0,
    1.0, 2.0, 2.0, 1.0, 2.0, 0.0,
    0.0, 0.0, 0.0, 2.0, 0.0, 1.0,
    2.0, 2.0, 2.0, 0.0, 1.0, 0.0,
    0.0, 2.0, 0.0, 1.0, 0.0, 0.0,
    2.0, 0.0, 0.0, 0.0, 2.0, 0.0,
};
static const std::vector<double> kYReg = {
    -1.5758410598255412, -0.8683159980655343, 0.42167760437757157, -0.5407177463068866, 3.3666374454786183, 6.512706439310627,
    -0.7236566743230314, -3.2880776504200253, 0.3308160179972973, 0.3030183373821048, -0.7242962282991853, 5.2780414367980315,
    1.8100475306150405, 0.9072809517950771, 1.9634357669250808, -2.1091853899692117, 4.4435058697824505, 2.791588836600162,
    -1.1199227459692547, 2.9714712092864697, 1.7057347974917265, 0.36437552721023897, 0.9522475827993224, -1.7406855475249674,
    0.22847095797033729, 3.3092873417451547, 5.079355283826761, 1.4855971033739033, -2.0058546591844846, -2.9553639814517787,
    0.3799253103610611, 2.154715583823377, 0.9817984643336177, 5.215979759820408, 0.8604174880253085, 3.12985106176458,
    3.227377776820564, 3.221014744983272, 1.0705044401973427, -1.7474208034044243, 2.5560325187114046, 2.1681515200632915,
    2.786759676543704, -1.7577466138867766, 1.9230979408372313, 1.715663340866091, 3.1049686817966946, -0.5271895362092617,
    6.557103861416224, -0.27981401569161335, -1.2455413688128323, -1.6902892501635542, 4.917134149260171, 5.211384219558969,
    1.8336667573967322, 6.793620323655085, 4.979656343876051, 2.318664827462718, 0.9900860121365329, 1.706814135590443,
};
static const std::vector<double> kFBin = {
    23.254404687632444, 20.57085275851082, 0.12108712669929084, 1.2365335837943479, 0.04918179395163838,
};
static const std::vector<double> kFMulti = {
    0.44329065858603983, 0.3392146825314707, 0.25763445388471656, 0.647670723508051, 19.886863822567346,
};
static const std::vector<double> kFReg = {
    121.67165968491908, 0.9573338048985958, 0.05416876862259123, 0.7938678744074728, 21.112997621712346,
};
static const std::vector<double> kVar = {
    1.0523875620803989, 1.1962111369311785, 0.8631717492723219, 0.0, 1.011636949305522, 1.2529381041448293,
};

static lymph::LabeledBatch batch_of(const std::vector<double>& y) {
  lymph::LabeledBatch b{};
  b.features.x = pluss::make_series(kX, {60, 6}, f64);
  b.y = pluss::make_series(y, {60}, f64);
  return b;
}

// The five columns scikit-learn scored, from the six lymph scored.
static const std::vector<std::size_t> kScored = {0, 1, 2, 4, 5};

static void scores_against(const std::string& what, const Series& got_all, const std::vector<double>& want) {
  const auto got = items(got_all);
  check(got.size() == 6, what + ": one score per column");
  if (got.size() != 6) return;
  for (std::size_t i = 0; i < kScored.size(); ++i) {
    near(got[kScored[i]], want[i], what + " column " + std::to_string(kScored[i]));
  }
}

int main() {
  namespace ft = lymph::features;

  // ---- ANOVA F for classification, binary and three classes ----
  for (int multi = 0; multi < 2; ++multi) {
    const auto batch = batch_of(multi ? kYMulti : kYBin);
    const auto& want = multi ? kFMulti : kFBin;
    const std::string tag = multi ? "f_classif three classes" : "f_classif binary";
    const auto report = ft::rank_features(batch, {.mode = ft::FeatureScoreMode::ClassF});
    scores_against(tag, report.scores, want);
    const auto order = items(report.ranked_feature_indices);
    // Highest score first; the constant column (3) never leads.
    std::vector<std::size_t> expect(kScored);
    std::stable_sort(expect.begin(), expect.end(), [&](std::size_t a, std::size_t b) {
      const auto ia = std::find(kScored.begin(), kScored.end(), a) - kScored.begin();
      const auto ib = std::find(kScored.begin(), kScored.end(), b) - kScored.begin();
      return want[ia] > want[ib];
    });
    check(order.size() == 6, tag + ": ranking lists every column");
    for (std::size_t i = 0; i < 3 && order.size() == 6; ++i) {
      check(static_cast<std::size_t>(order[i]) == expect[i], tag + ": ranking position " + std::to_string(i));
    }
    check(order.size() == 6 && static_cast<std::size_t>(order.back()) == 3, tag + ": the constant column ranks last");

    // SelectKBest(k=2) keeps the same two columns, in ranking order.
    const auto pick = ft::pick_features(batch, {.mode = ft::FeatureScoreMode::ClassF, .top_k = 2});
    const auto chosen = items(pick.selected_feature_indices);
    check(chosen.size() == 2 && static_cast<std::size_t>(chosen[0]) == expect[0] &&
              static_cast<std::size_t>(chosen[1]) == expect[1],
          tag + ": pick_features(top_k = 2) equals SelectKBest(k = 2)");
    check(pick.reduced.x.size(1) == 2 && pick.reduced.x.size(0) == 60, tag + ": reduced matrix is rows x k");
    // The reduced matrix holds exactly the chosen columns, row for row.
    const auto reduced = items(pick.reduced.x);
    bool columns_match = reduced.size() == 120;
    for (std::size_t r = 0; r < 60 && columns_match; ++r) {
      for (std::size_t c = 0; c < 2; ++c) {
        columns_match = columns_match && reduced[r * 2 + c] == kX[r * 6 + static_cast<std::size_t>(chosen[c])];
      }
    }
    check(columns_match, tag + ": reduced matrix carries the chosen columns");
    // The fraction form rounds the count up (ceil), where scikit-learn's SelectPercentile keeps the columns strictly
    // above the percentile and so rounds down: 0.34 of six columns is 2.04, kept as 3; 0.33 is 1.98, kept as 2.
    const auto frac = ft::pick_features(batch, {.mode = ft::FeatureScoreMode::ClassF, .fraction = 0.34});
    check(items(frac.selected_feature_indices).size() == 3, tag + ": fraction 0.34 of 6 keeps 3 (rounds up)");
    const auto frac2 = ft::pick_features(batch, {.mode = ft::FeatureScoreMode::ClassF, .fraction = 0.33});
    check(items(frac2.selected_feature_indices).size() == 2, tag + ": fraction 0.33 of 6 keeps 2");
    const auto pct = ft::pick_features(batch, {.mode = ft::FeatureScoreMode::ClassF, .fraction = 50});
    check(items(pct.selected_feature_indices).size() == 3, tag + ": fraction 50 means 50 percent: 3 of 6");
  }

  // ---- F for regression ----
  {
    const auto batch = batch_of(kYReg);
    const auto report = ft::rank_features(batch, {.mode = ft::FeatureScoreMode::RegressionF});
    scores_against("f_regression", report.scores, kFReg);
    const auto order = items(report.ranked_feature_indices);
    check(order.size() == 6 && order[0] == 0 && order[1] == 5, "f_regression: columns 0 then 5 lead");
    const auto only = ft::f_regression_rank(batch, {.top_k = 6});
    check(items(only).size() == 6, "f_regression_rank with top_k = 6 lists six columns");
  }

  // ---- variance threshold ----
  {
    const auto batch = batch_of(kYBin);
    const auto pruned = ft::variance_prune(batch.features, 1e-12);
    const auto kept = items(pruned.selected_feature_indices);
    check(kept == std::vector<double>({0, 1, 2, 4, 5}), "variance_prune drops only the constant column");
    const auto variances = items(pruned.feature_variances);
    check(variances.size() == 6, "variance_prune reports every column's variance");
    for (std::size_t j = 0; j < variances.size() && variances.size() == 6; ++j) {
      near(variances[j], kVar[j], "variance of column " + std::to_string(j), 1e-9);
    }
    // VarianceThreshold(threshold) keeps columns whose variance is strictly above the threshold.
    const auto high = ft::variance_prune(batch.features, 1.1);
    check(items(high.selected_feature_indices) == std::vector<double>({1, 5}), "variance_prune with a floor of 1.1");
    check(high.reduced.x.size(1) == 2, "variance_prune reduced width");
  }

  // ---- take_features keeps the order asked for ----
  {
    const auto batch = batch_of(kYBin);
    const auto sub = ft::take_features(batch.features, {5, 0});
    const auto v = items(sub.x);
    check(v.size() == 120 && v[0] == kX[5] && v[1] == kX[0] && v[2] == kX[6 + 5], "take_features({5, 0}) order");
  }

  std::cout << (failures == 0 ? "lymph feature selection against scikit-learn: all checks passed"
                              : "lymph feature selection against scikit-learn: failed")
            << '\n';
  return failures == 0 ? 0 : 1;
}
