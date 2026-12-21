// lymph's metrics against scikit-learn.
//
// The arrays and expected values below were produced once with numpy 2 and scikit-learn (numpy.random.default_rng(7),
// 40 rows, binary labels and probabilities, three-class labels and probabilities, a regression pair) and are pasted
// here so the test needs no Python. Differences that are convention rather than error are checked against the
// convention and named in the comments.
//
//   - Binary Precision, Recall, F1, Sensitivity and Specificity are the positive class's numbers, as scikit-learn's
//     binary defaults. With more than two classes they are macro averages.
//   - Multiclass Precision, Recall and F1 are macro averages. Multiclass Brier is the summed squared error over the
//     class columns (scikit-learn's brier_score_loss is binary only).
//   - R2 is 0 for a constant truth that is predicted inexactly and 1 when predicted exactly (as scikit-learn), documented in classic::regression_metrics.

#include <pluss/ai/lymph/api.h>
#include <pluss/pluss.h>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace lymph = pluss::ai::lymph;
using lymph::MetricKind;
using pluss::Series;

static int failures = 0;

static void check(bool ok, const std::string& what) {
  if (ok) return;
  ++failures;
  std::cout << "FAIL " << what << '\n';
}

static void near(double got, double want, const std::string& what, double tol = 1e-12) {
  if (std::fabs(got - want) <= tol) return;
  ++failures;
  std::cout << "FAIL " << what << ": got " << got << ", scikit-learn " << want << '\n';
}

static const pluss::Config f64 = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

static Series vec(const std::vector<double>& v) {
  return pluss::make_series(v, {static_cast<std::int64_t>(v.size())}, f64);
}

static Series mat(const std::vector<double>& v, std::int64_t cols) {
  return pluss::make_series(v, {static_cast<std::int64_t>(v.size()) / cols, cols}, f64);
}

static std::vector<double> items(const Series& s) { return s.reshape({-1}).to(pluss::ScalarType::Float64).items<double>(); }

static const std::vector<double> kBinaryTruth = {
    1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 0.0,
    0.0, 0.0, 0.0, 1.0, 1.0, 0.0, 0.0, 1.0,
    0.0, 1.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0,
    1.0, 0.0, 1.0, 0.0, 0.0, 1.0, 1.0, 1.0,
    1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 0.0, 1.0,
};

static const std::vector<double> kBinaryScore = {
    0.2895662405520669, 0.6912272172313296, 0.4331383796390742, 0.8178160897054254, 0.7891877716560562, 0.7032672638425114, 0.12081007229487173, 0.11532677603834085,
    0.237874763649732, 0.2783272465008269, 0.02, 0.6305616809915173, 0.5053702304858401, 0.047790690143600184, 0.5152246558465197, 0.5481163311670258,
    0.24186957376361984, 0.9710974668457935, 0.1040998918141745, 0.2220745126039601, 0.7776160358123702, 0.2659454435637655, 0.02, 0.269035057594252,
    0.98, 0.02, 0.9648456720053995, 0.2798385064241453, 0.08963240147319465, 0.98, 0.940564928021178, 0.45017777447369417,
    0.7686290571928659, 0.8941723959175463, 0.7028044686623127, 0.9207275667988015, 0.7333706699626461, 0.916811890208582, 0.609630647914038, 0.5810844372485868,
};

static const std::vector<double> kBinaryLabel = {
    0.0, 1.0, 0.0, 1.0, 1.0, 1.0, 0.0, 0.0,
    0.0, 0.0, 0.0, 1.0, 1.0, 0.0, 1.0, 1.0,
    0.0, 1.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0,
    1.0, 0.0, 1.0, 0.0, 0.0, 1.0, 1.0, 0.0,
    1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0,
};

static const std::vector<double> kMultiTruth = {
    1.0, 1.0, 1.0, 2.0, 2.0, 0.0, 1.0, 1.0,
    1.0, 0.0, 0.0, 1.0, 2.0, 0.0, 1.0, 2.0,
    2.0, 0.0, 0.0, 2.0, 0.0, 0.0, 1.0, 2.0,
    0.0, 1.0, 1.0, 0.0, 2.0, 2.0, 1.0, 2.0,
    1.0, 2.0, 2.0, 1.0, 0.0, 0.0, 1.0, 0.0,
};

static const std::vector<double> kMultiScore = {
    0.14403965955706294, 0.541548825473416, 0.31441151496952097, 0.22492576348824078, 0.6917721406180278, 0.08330209589373135, 0.15619984052703678, 0.3366609906317853,
    0.5071391688411779, 0.20494737718290218, 0.10411761085656737, 0.6909350119605304, 0.10350105169681086, 0.41637141402818084, 0.48012753427500826, 0.7788565591437456,
    0.036001164847524775, 0.18514227600872965, 0.13631168730621296, 0.3198394830201284, 0.5438488296736587, 0.029556369773990954, 0.28437098846837794, 0.686072641757631,
    0.1264546791112448, 0.5168039372965146, 0.3567413835922406, 0.7669065219562701, 0.11826709242275403, 0.11482638562097594, 0.7668671903697678, 0.1924349767635441,
    0.04069783286668814, 0.19608425489649553, 0.7299766928720922, 0.07393905223141224, 0.12353077679153115, 0.04039454503484143, 0.8360746781736275, 0.7096500976056849,
    0.19273816339443497, 0.09761173899988017, 0.5346861296356458, 0.2711150940817164, 0.19419877628263782, 0.15459274593005787, 0.012799260201564359, 0.8326079938683777,
    0.046754869364381835, 0.5712079824903045, 0.38203714814531375, 0.8422691680454323, 0.13269586275375156, 0.025034969200816264, 0.6915540116462511, 0.2525223253329398,
    0.055923663020809124, 0.26542856535528087, 0.2974942965790568, 0.4370771380656624, 0.8667541064082248, 0.05056585927960655, 0.08268003431216873, 0.6486904033192987,
    0.23094483440009775, 0.1203647622806035, 0.39107529941579133, 0.3166329561984138, 0.29229174438579486, 0.25934283725897433, 0.1277944045026797, 0.6128627582383459,
    0.5279780251098776, 0.28068830348874957, 0.1913336714013729, 0.3661177005802236, 0.4133529794770313, 0.2205293199427452, 0.718794605983804, 0.23329059974046276,
    0.04791479427573339, 0.5186002566060075, 0.45535586534528794, 0.0260438780487046, 0.4241491327864291, 0.2777036161395145, 0.2981472510740563, 0.31461715038382565,
    0.14737581312254197, 0.5380070364936324, 0.07496772768414932, 0.8322670466307146, 0.0927652256851361, 0.3974503628072256, 0.1513677746346942, 0.45118186255808,
    0.5324813668464742, 0.2800340898703237, 0.18748454328320202, 0.2679634299981434, 0.1783050322506839, 0.5537315377511727, 0.34323857477079467, 0.13516220323718223,
    0.5215992219920231, 0.07428261067272963, 0.7822416008315483, 0.1434757884957221, 0.8557880342626654, 0.10006811067316457, 0.04414385506417017, 0.7104415915056985,
    0.217631646578544, 0.07192676191575749, 0.15257092082827156, 0.6436716622320896, 0.2037574169396388, 0.6167865926820477, 0.04687675676344455, 0.3363366505545077,
};

static const std::vector<double> kMultiLabel = {
    1.0, 1.0, 2.0, 2.0, 2.0, 0.0, 2.0, 2.0,
    1.0, 0.0, 0.0, 1.0, 2.0, 0.0, 0.0, 2.0,
    1.0, 0.0, 0.0, 2.0, 0.0, 0.0, 0.0, 2.0,
    0.0, 1.0, 0.0, 0.0, 0.0, 2.0, 1.0, 2.0,
    0.0, 2.0, 2.0, 1.0, 0.0, 0.0, 1.0, 0.0,
};

static const std::vector<double> kRegTruth = {
    -2.4931861165714166, 1.723446153987298, 0.987864158061517, 1.7472382270490048, 3.7580166141934743, 2.968890946757298, -2.29035381437865, -3.377343160535714,
    1.6337781181075932, -2.030024831751846, -0.0248107772950266, 1.679454954010388, -3.2875947023711722, -4.219960908618957, 0.518598040674454, 0.08877177922659409,
    -0.49160614276384507, 0.07706952754043632, -1.7210312147345594, -3.0269888145442136, -0.3333097017606434, -1.9434173820987835, -3.286962644822214, 1.0113621427865533,
    -0.12279725684435161, 0.8130570732656277, -1.9785898828518738, -1.3161175836733157, -1.9980860544403312, -1.7732837341160963, 0.3908158354988043, -1.5659492326698916,
    0.7121325776405492, 0.6795118508364324, 4.050321973760205, -2.785578091733619, 1.7758047556700909, -0.1789759237768366, -0.02805946026199388, -2.8997276438132222,
};

static const std::vector<double> kRegPrediction = {
    -2.8153217854786745, 2.2436842383980657, 0.9301292976494033, 1.8039762863368907, 3.5545149377730954, 3.7770897696476986, -2.3053846113090963, -4.917634131273157,
    1.1493273327754499, -3.4081824567080163, -2.3008176681426034, 1.3083742091697697, -2.354102807299266, -4.186976974327543, -0.30218395450903157, -0.5697181285151015,
    0.29982311841116094, 0.18740816391936166, -1.6874317456411196, -3.0644120667308536, -0.3064295186719008, -1.3796334292381247, -2.900165536672961, 1.1623554328036996,
    -0.852805107157359, 1.1708332087024367, -2.4575628374466194, -0.5504256105429807, -2.8878216296472203, -1.8696184175090083, 0.3856650350949146, -2.493201118120787,
    1.9175127283400843, 1.701796587918119, 3.725813340633847, -2.245373275838453, 2.0408780044392394, -2.0084675481185172, 0.14721915113231945, -2.942668499696496,
};

int main() {
  namespace mc = lymph::metrics::classification;
  namespace mr = lymph::metrics::regression;

  // ---- binary, hard labels ----
  {
    const auto report = mc::report(vec(kBinaryTruth), vec(kBinaryLabel),
                                   {MetricKind::Accuracy, MetricKind::BalancedAccuracy, MetricKind::Mcc,
                                    MetricKind::CohenKappa, MetricKind::GeometricMean});
    near(report.accuracy.item<double>(), 0.85, "binary accuracy");
    near(report.balanced_accuracy.item<double>(), 0.8541666666666667, "binary balanced accuracy");
    near(report.mcc.item<double>(), 0.6975184488828855, "binary mcc");
    near(report.cohen_kappa.item<double>(), 0.6938775510204083, "binary cohen kappa");
    near(report.geometric_mean.item<double>(), 0.8539125638299666, "binary geometric mean");

    // Two classes: Precision, Recall, F1 and Specificity are the positive class's numbers, as scikit-learn reports.
    const auto both = mc::report(vec(kBinaryTruth), vec(kBinaryLabel),
                                 {MetricKind::Precision, MetricKind::Recall, MetricKind::F1, MetricKind::Specificity});
    const auto summary = mc::summary(vec(kBinaryTruth), vec(kBinaryLabel));
    const auto p = items(summary.precision);
    const auto r = items(summary.recall);
    const auto f = items(summary.f1);
    // Class 1 is the positive class: its own numbers are scikit-learn's binary defaults, exactly.
    near(p[1], 0.9090909090909091, "binary positive-class precision from summary");
    near(r[1], 0.8333333333333334, "binary positive-class recall from summary");
    near(f[1], 0.8695652173913043, "binary positive-class f1 from summary");
    near(both.precision.item<double>(), p[1], "binary Precision is the positive class's");
    near(both.recall.item<double>(), r[1], "binary Recall is the positive class's");
    near(both.f1.item<double>(), f[1], "binary F1 is the positive class's");
    near(r[0], 0.875, "class-0 recall is scikit-learn's specificity");
    near(both.specificity.item<double>(), 0.875, "binary Specificity is the negative class's recall");
    const auto sens = mc::report(vec(kBinaryTruth), vec(kBinaryLabel), {MetricKind::Sensitivity, MetricKind::Specificity});
    check(std::fabs(sens.sensitivity.item<double>() - sens.specificity.item<double>()) > 1e-6, "Sensitivity and Specificity differ");
    near(sens.sensitivity.item<double>(), r[1], "binary Sensitivity is the positive class's recall");
  }

  // ---- binary, scores ----
  {
    const auto report = mc::score_report(vec(kBinaryScore), vec(kBinaryTruth),
                                         {MetricKind::RocAuc, MetricKind::AveragePrecision, MetricKind::LogLoss,
                                          MetricKind::Brier, MetricKind::Gini});
    near(report.roc_auc.item<double>(), 0.9505208333333334, "binary roc auc");
    near(report.average_precision.item<double>(), 0.9701434250976585, "binary average precision");
    near(report.logloss.item<double>(), 0.35593866610517844, "binary log loss");
    near(report.brier.item<double>(), 0.10881101605968983, "binary brier");
    near(report.gini.item<double>(), 0.9010416666666667, "binary gini");
  }

  // ---- multiclass, hard labels ----
  {
    const auto report = mc::report(vec(kMultiTruth), vec(kMultiLabel),
                                   {MetricKind::Accuracy, MetricKind::BalancedAccuracy, MetricKind::Precision,
                                    MetricKind::Recall, MetricKind::F1, MetricKind::Mcc, MetricKind::CohenKappa});
    near(report.accuracy.item<double>(), 0.775, "multiclass accuracy");
    near(report.balanced_accuracy.item<double>(), 0.7888888888888889, "multiclass balanced accuracy");
    near(report.precision.item<double>(), 0.7934472934472935, "multiclass precision (macro)");
    near(report.recall.item<double>(), 0.7888888888888889, "multiclass recall (macro)");
    near(report.f1.item<double>(), 0.7684587813620073, "multiclass f1 (macro)");
    near(report.mcc.item<double>(), 0.6849677164693927, "multiclass mcc");
    near(report.cohen_kappa.item<double>(), 0.6651162790697674, "multiclass cohen kappa");

    const auto summary = mc::summary(vec(kMultiTruth), vec(kMultiLabel));
    const std::vector<double> want_p = {0.7222222222222222, 0.8888888888888888, 0.7692307692307693};
    const std::vector<double> want_r = {1.0, 0.5333333333333333, 0.8333333333333334};
    const std::vector<double> want_f = {0.8387096774193549, 0.6666666666666666, 0.8};
    const std::vector<double> want_s = {13.0, 15.0, 12.0};
    for (std::size_t c = 0; c < 3; ++c) {
      near(items(summary.precision)[c], want_p[c], "per-class precision " + std::to_string(c));
      near(items(summary.recall)[c], want_r[c], "per-class recall " + std::to_string(c));
      near(items(summary.f1)[c], want_f[c], "per-class f1 " + std::to_string(c));
      near(items(summary.support)[c], want_s[c], "per-class support " + std::to_string(c));
      near(items(summary.labels)[c], static_cast<double>(c), "class order " + std::to_string(c));
    }
    const std::vector<double> macro = items(summary.macro_average);
    near(macro[0], 0.7934472934472935, "summary macro precision");
    near(macro[1], 0.7888888888888889, "summary macro recall");
    near(macro[2], 0.7684587813620073, "summary macro f1");
    const std::vector<double> micro = items(summary.micro_average);
    near(micro[0], 0.775, "summary micro precision");
    near(micro[2], 0.775, "summary micro f1");
    const std::vector<double> weighted = items(summary.weighted_average);
    near(weighted[0], 0.7988247863247864, "summary weighted precision");
    near(weighted[1], 0.775, "summary weighted recall");
    near(weighted[2], 0.7625806451612904, "summary weighted f1");

    // Confusion table: rows are the truth, columns the prediction, as scikit-learn lays it out.
    const auto table = mc::confusion_table(vec(kMultiTruth), vec(kMultiLabel));
    const std::vector<double> want_c = {13.0, 0.0, 0.0, 4.0, 8.0, 3.0, 1.0, 1.0, 10.0};
    const std::vector<double> got_c = items(table.counts);
    check(got_c == want_c, "multiclass confusion matrix layout");
  }

  // ---- multiclass, scores ----
  {
    const auto report = mc::score_report(mat(kMultiScore, 3), vec(kMultiTruth),
                                         {MetricKind::RocAuc, MetricKind::LogLoss, MetricKind::Brier});
    near(report.roc_auc.item<double>(), 0.933744132410799, "multiclass roc auc (one-vs-rest macro)");
    near(report.logloss.item<double>(), 0.6127168305414099, "multiclass log loss");
    near(report.brier.item<double>(), 0.354281862131788, "multiclass brier (summed over classes)");
  }

  // ---- regression ----
  {
    const auto report = mr::report(vec(kRegTruth), vec(kRegPrediction),
                                   {MetricKind::Mse, MetricKind::Rmse, MetricKind::Mae, MetricKind::R2});
    near(report.mse.item<double>(), 0.5873599977318618, "mse");
    near(report.rmse.item<double>(), 0.7663941529864785, "rmse");
    near(report.mae.item<double>(), 0.5559160601583041, "mae");
    near(report.r2.item<double>(), 0.8563730646031612, "r2");
    // Pinball loss, scikit-learn's mean_pinball_loss(alpha=0.8).
    const auto q = mr::report(vec(kRegTruth), vec(kRegPrediction), {MetricKind::QuantileLoss}, 0.8);
    near(q.quantile_loss.item<double>(), 0.31352541258980515, "quantile loss at 0.8");
    // A constant truth: R2 is 1 when predicted exactly, 0 otherwise (scikit-learn's convention).
    check(mr::report(vec({5.0, 5.0, 5.0}), vec({5.0, 5.0, 5.0}), {MetricKind::R2}).r2.item<double>() == 1.0, "constant truth, exact fit");
    check(mr::report(vec({5.0, 5.0, 5.0}), vec({4.0, 5.0, 6.0}), {MetricKind::R2}).r2.item<double>() == 0.0, "constant truth, inexact fit");
    // The same number through a model's assess(), with and without a target transform that leaves values alone.
    lymph::LabeledBatch batch{};
    batch.features.x = vec(kRegPrediction).reshape({40, 1});
    batch.y = vec(kRegTruth);
    auto model = lymph::models::linear_regression();
    model.learn_(batch);
    const Series got = model.assess_series(batch, {.metrics = {MetricKind::QuantileLoss}, .regression_quantile = 0.8});
    auto identity = lymph::models::linear_regression();
    identity.target_transform(lymph::transform::custom(
        "identity", [](const Series& y) { return y; }, [](const Series& y) { return y; }));
    identity.learn_(batch);
    const Series via = identity.assess_series(batch, {.metrics = {MetricKind::QuantileLoss}, .regression_quantile = 0.8});
    near(items(via)[0], items(got)[0], "assess with a target transform reports the same quantile loss", 1e-9);
  }

  std::cout << (failures == 0 ? "lymph metrics against scikit-learn: all checks passed"
                              : "lymph metrics against scikit-learn: failed")
            << '\n';
  return failures == 0 ? 0 : 1;
}
