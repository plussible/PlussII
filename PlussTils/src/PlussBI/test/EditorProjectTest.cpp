#include <iostream>
#include <BI_tools/Formula.h>
#include <BI_tools/ChartFormat.h>
#include <BI_tools/Canvas.h>
#include <array>
#include <cmath>
#include <BI_tools/EditorOperations.h>
#include <set>
#include <BI_tools/EditorProject.h>
#include "loader/SqlDump.h"
#include <BI_tools/Json.h>
#include <BI_tools/PlotRequest.h>
#include <BI_tools/KpiCard.h>
#include "../runtime/ShareTemplate.h"

#include <filesystem>
#include <fstream>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <algorithm>
#include <chrono>
#include <vector>
#ifndef _WIN32
#include <sys/resource.h>
#endif
#include <zlib.h>
#include <zip.h>

#define REQUIRE(condition) do { if (!(condition)) throw std::runtime_error("PlussBI contract failed at line " + std::to_string(__LINE__)); } while (false)


// Measures what the Nexus layer costs the editor's replay path. Run with PLUSS_BI_BENCH=1; it prints CSV and exits.
// Each case copies the table set, applies steps through the operation registry and reads the frame back, exactly as
// Project::view does, and is compared with applying the same steps to a plain DataFrame.
namespace {
using Clock = std::chrono::steady_clock;
template <class F> double median_ms(int reps, F&& fn) {
  std::vector<double> t;
  for (int i = 0; i < reps; ++i) {
    const auto a = Clock::now();
    fn();
    t.push_back(std::chrono::duration<double, std::milli>(Clock::now() - a).count());
  }
  std::sort(t.begin(), t.end());
  return t[t.size() / 2];
}
pluss::table::DataFrame bench_table(std::size_t rows) {
  std::vector<std::string> key(rows);
  std::vector<double> value(rows), other(rows);
  for (std::size_t i = 0; i < rows; ++i) {
    key[i] = "k" + std::to_string((i * 2654435761u) % 1000);
    value[i] = std::fmod(static_cast<double>(i) * 0.37, 100.0);
    other[i] = static_cast<double>(i % 977);
  }
  using pluss::table::Shelf;
  return pluss::table::DataFrame(std::vector<std::pair<std::string, Shelf>>{
      {"key", Shelf(pluss::make_note(key))}, {"value", Shelf(pluss::make_series(value))},
      {"other", Shelf(pluss::make_series(other))}});
}
long peak_megabytes() {
#ifdef _WIN32
  return 0;   // the benchmark reports memory only where the system says it
#else
  rusage usage{};
  getrusage(RUSAGE_SELF, &usage);
  return usage.ru_maxrss / (1024 * 1024);  // bytes on macOS
#endif
}
int run_benchmark() {
  using namespace pluss::bi::editor;
  using pluss::table::DataFrame;
  std::cout << "rows,case,direct_ms,nexus_ms\n";
  for (const std::size_t rows : {10000u, 1000000u, 5000000u}) {
    const auto table = bench_table(rows);
    pluss::bundle::Nexus nexus({{"t", table}});
    const int reps = rows >= 5000000u ? 3 : 7;
    const auto print = [&](const char* name, double direct, double through) {
      std::cout << rows << "," << name << "," << direct << "," << through << "\n";
    };
    using Steps = std::vector<std::pair<std::string, operations::Args>>;
    const auto run_case = [&](const char* name, const Steps& steps) {
      const double direct = median_ms(reps, [&] {
        DataFrame f = table;
        for (const auto& [id, args] : steps) f = operations::apply(f, id, args);
      });
      const double through = median_ms(reps, [&] {
        auto copy = nexus;
        for (const auto& [id, args] : steps)
          copy.apply_("t", [&](const DataFrame& f) { return operations::apply(f, id, args); });
        auto f = copy.frame("t");
      });
      print(name, direct, through);
    };
    run_case("no steps", {});
    run_case("sort", {{"sort", {"value", "Ascending", "Last"}}});
    run_case("group_stats", {{"group_stats", {"key", "value", "Sum", "No", "Leave out"}}});
    run_case("sort+group_stats", {{"sort", {"value", "Ascending", "Last"}}, {"group_stats", {"key", "value", "Sum", "No", "Leave out"}}});
    Steps cheap;
    for (int i = 0; i < 6; ++i) cheap.push_back({"math", {"value", "m" + std::to_string(i), "Absolute value"}});
    run_case("six cheap column steps", cheap);
  }
  std::cout << "peak_resident_MB," << peak_megabytes() << "\n";
  return 0;
}
}  // namespace

static int run_tests() {
  if (std::getenv("PLUSS_BI_BENCH")) return run_benchmark();
  namespace fs = std::filesystem;
  const auto root = fs::temp_directory_path() / "plussbi_editor_project_contract";
  fs::remove_all(root);
  fs::create_directories(root);
  {
    // Regression models: a table of five points whose least-squares line is worked out by hand (slope 0.6, intercept 2.2, R squared 0.6).
    namespace ops = pluss::bi::editor::operations;
    namespace models = pluss::bi::editor::models;
    const auto near_to = [](double a, double b, double tolerance = 1e-9) { return std::abs(a - b) < tolerance; };
    const auto numbers = [](const ops::Frame& f, const char* column) { return f.features(column).as_series().items<double>(); };
    const ops::Frame five({{"x", pluss::table::Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
                           {"y", pluss::table::Shelf(pluss::make_series({2.0, 4.0, 5.0, 4.0, 5.0}))}});
    const auto expect_refused_classification = [&](const ops::Frame& f, const pluss::bi::editor::operations::Args& given) {
      bool refused = false;
      try { (void)ops::apply(f, "classify_score", given); } catch (const pluss::Error&) { refused = true; }
      return refused;
    };
    // Classification: eight rows that a logistic model cannot separate perfectly. The fitted probabilities of a logistic model with an
    // intercept add up to the number of ones, and the scores must agree with the confusion matrix and the ROC curve.
    const ops::Frame outcome({{"x", pluss::table::Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0}))},
                              {"y", pluss::table::Shelf(pluss::make_series({0.0, 0.0, 1.0, 0.0, 1.0, 0.0, 1.0, 1.0}))}});
    const auto probability = ops::apply(outcome, "classify_probability", {"y", "x", "p", "0.5"});
    double total = 0.0;
    for (const double v : numbers(probability, "p")) { REQUIRE(v > 0.0 && v < 1.0); total += v; }
    REQUIRE(near_to(total, 4.0, 1e-5));
    const auto classes = numbers(ops::apply(outcome, "classify_class", {"y", "x", "c", "0.5"}), "c");
    REQUIRE(classes.front() == 0.0 && classes.back() == 1.0);                // the low end of x is predicted 0 and the high end 1
    const auto matrix = ops::apply(outcome, "classify_matrix", {"y", "x", "0.5"});
    double cells = 0.0, predicted_one = 0.0;
    for (const char* column : {"Predicted 0", "Predicted 1"})
      for (const double v : numbers(matrix, column)) cells += v;
    for (const double v : numbers(matrix, "Predicted 1")) predicted_one += v;
    REQUIRE(near_to(cells, 8.0));
    double ones = 0.0;
    for (const double c : classes) ones += c;
    REQUIRE(near_to(predicted_one, ones));                                   // the matrix and the class column say the same thing
    const auto scoring = ops::apply(outcome, "classify_score", {"y", "x", "0.5"});
    const auto score_names = scoring.features("Statistic").as_note();
    const auto score_labels = score_names.vector();
    for (std::size_t i = 0; i < scoring.ncases(); ++i)
      if (score_labels[i] == "Accuracy") REQUIRE(near_to(numbers(scoring, "Value")[i], (numbers(matrix, "Predicted 0")[0] + numbers(matrix, "Predicted 1")[1]) / 8.0));
    const auto roc_curve = ops::apply(outcome, "classify_roc", {"y", "x", "0.5"});
    REQUIRE(near_to(numbers(roc_curve, "False positive rate").front(), 0.0) && near_to(numbers(roc_curve, "True positive rate").back(), 1.0));
    // A response with too many different values is a measurement, not classes.
    std::vector<double> wide(25);
    for (std::size_t i = 0; i < wide.size(); ++i) wide[i] = static_cast<double>(i) * 0.5;
    const ops::Frame measured({{"m", pluss::table::Shelf(pluss::make_series(wide))}, {"z", pluss::table::Shelf(pluss::make_series(wide))}});
    REQUIRE(expect_refused_classification(measured, {"m", "z", "0.5"}));
    REQUIRE(expect_refused_classification(outcome, {"x", "x", "0.5"}));      // the response is also a predictor
    // Three classes worked on twelve rows that overlap: the model is one logistic regression of each class against the rest.
    const std::vector<double> klass{0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2};
    const ops::Frame three({{"x", pluss::table::Shelf(pluss::make_series({1.0, 2.0, 3.0, 5.5, 4.0, 5.0, 6.0, 8.0, 7.5, 9.0, 10.0, 11.0}))},
                            {"g", pluss::table::Shelf(pluss::make_series(klass))}});
    const auto three_scores = ops::apply(three, "classify_score", {"g", "x", "0.5"});
    const auto three_names = three_scores.features("Statistic").as_note().vector();
    const auto three_values = numbers(three_scores, "Value");
    const auto score_of = [&](const char* name) {
      for (std::size_t i = 0; i < three_names.size(); ++i) if (three_names[i] == name) return three_values[i];
      throw pluss::Error(std::string("no score ") + name);
    };
    REQUIRE(near_to(score_of("Rows used"), 12.0) && near_to(score_of("Classes"), 3.0) && near_to(score_of("Rows left out"), 0.0));
    const auto three_matrix = ops::apply(three, "classify_matrix", {"g", "x", "0.5"});
    double diagonal = 0.0, three_cells = 0.0;
    const char* predicted_columns[] = {"Predicted 0", "Predicted 1", "Predicted 2"};
    for (std::size_t c = 0; c < 3; ++c) {
      const auto column = numbers(three_matrix, predicted_columns[c]);
      for (const double v : column) three_cells += v;
      diagonal += column[c];
    }
    REQUIRE(near_to(three_cells, 12.0));
    REQUIRE(near_to(score_of("Accuracy"), diagonal / 12.0));                 // the matrix and the accuracy say the same thing
    REQUIRE(near_to(score_of("Micro F1"), score_of("Accuracy")));
    REQUIRE(score_of("Macro ROC AUC") > 0.5 && score_of("Macro ROC AUC") <= 1.0);
    const auto three_classes = numbers(ops::apply(three, "classify_class", {"g", "x", "c", "0.5"}), "c");
    REQUIRE(three_classes.front() == 0.0 && three_classes.back() == 2.0);    // the low end of x is predicted 0 and the high end 2
    double predicted_total = 0.0;
    for (const double v : three_classes) predicted_total += (v == 0.0 ? 0.0 : 1.0);
    REQUIRE(predicted_total > 0.0);
    for (const double v : numbers(ops::apply(three, "classify_probability", {"g", "x", "p", "0.5"}), "p")) REQUIRE(v >= 1.0 / 3.0 - 1e-9 && v <= 1.0);
    const auto per_class = ops::apply(three, "classify_classes", {"g", "x", "0.5"});
    double per_class_rows = 0.0;
    for (const double v : numbers(per_class, "Rows")) per_class_rows += v;
    REQUIRE(near_to(per_class_rows, 12.0) && per_class.ncases() == 3);
    const auto three_coefficients = ops::apply(three, "classify_coefficients", {"g", "x", "0.5"});
    REQUIRE(three_coefficients.ncases() == 4);                                // classes 1 and 2, each with the constant and x
    const auto three_classes_text = three_coefficients.features("Class").as_note().vector();
    REQUIRE(three_classes_text[0] == "1" && three_classes_text[2] == "2");
    for (std::size_t i = 0; i < 4; ++i) {
      const auto estimate = numbers(three_coefficients, "Estimate")[i];
      REQUIRE(numbers(three_coefficients, "Lower")[i] < estimate && estimate < numbers(three_coefficients, "Upper")[i]);
      REQUIRE(numbers(three_coefficients, "P value")[i] >= 0.0 && numbers(three_coefficients, "P value")[i] <= 1.0);
    }
    REQUIRE(ops::apply(outcome, "classify_coefficients", {"y", "x", "0.5"}).ncases() == 2);   // yes or no: the constant and x
    bool roc_refused = false;
    try { (void)ops::apply(three, "classify_roc", {"g", "x", "0.5"}); } catch (const pluss::Error&) { roc_refused = true; }
    REQUIRE(roc_refused);                                                    // one curve belongs to a yes-or-no column
    // The class columns carry the values of the response: 10, 20 and 30 are named as such.
    std::vector<double> tens(klass.size());
    for (std::size_t i = 0; i < klass.size(); ++i) tens[i] = 10.0 + 10.0 * klass[i];
    const ops::Frame labelled({{"x", three.features("x")}, {"g", pluss::table::Shelf(pluss::make_series(tens))}});
    const auto labelled_matrix = ops::apply(labelled, "classify_matrix", {"g", "x", "0.5"});
    REQUIRE(labelled_matrix.features("Predicted 20").kind() == pluss::table::ShelfKind::Series);
    REQUIRE(ops::apply(labelled, "classify_class", {"g", "x", "c", "0.5"}).features("c").as_series().items<double>().back() == 30.0);
    // By class for a yes-or-no column: the two classes' rows add up and the AUC is the same for both.
    const auto yes_no = ops::apply(outcome, "classify_classes", {"y", "x", "0.5"});
    REQUIRE(yes_no.ncases() == 2 && near_to(numbers(yes_no, "Rows")[0] + numbers(yes_no, "Rows")[1], 8.0));
    REQUIRE(near_to(numbers(yes_no, "ROC AUC")[0], numbers(yes_no, "ROC AUC")[1]));
    // The full report: the same accuracy as the scores, tests whose p-values lie between 0 and 1, every rate of each class.
    const auto full = ops::apply(three, "classify_report", {"g", "x", "0.5"});
    const auto full_names = full.features("Statistic").as_note().vector();
    const auto full_values = numbers(full, "Value");
    const auto full_of = [&](const std::string& name) {
      for (std::size_t i = 0; i < full_names.size(); ++i) if (full_names[i] == name) return full_values[i];
      return std::numeric_limits<double>::quiet_NaN();
    };
    REQUIRE(near_to(full_of("Accuracy"), score_of("Accuracy")) && near_to(full_of("Rows used"), 12.0));
    REQUIRE(full_of("Cohen kappa") <= 1.0 && full_of("Matthews correlation") <= 1.0 && full_of("Accuracy, lower") < full_of("Accuracy") && full_of("Accuracy") < full_of("Accuracy, upper"));
    const auto tests = ops::apply(three, "classify_tests", {"g", "x", "0.5"});
    REQUIRE(tests.ncases() == 5);
    for (const double p : numbers(tests, "P value")) REQUIRE(p >= 0.0 && p <= 1.0);
    REQUIRE(tests.features("Test").as_note().vector()[3] == "Errors symmetric (Bowker)");
    const auto rates = ops::apply(three, "classify_rates", {"g", "x", "0.5"});
    REQUIRE(rates.ncases() == 3);
    double rate_rows = 0.0;
    for (const double v : numbers(rates, "Rows")) rate_rows += v;
    REQUIRE(near_to(rate_rows, 12.0));
    for (std::size_t i = 0; i < 3; ++i) {
      REQUIRE(near_to(numbers(rates, "Recall")[i], numbers(per_class, "Recall")[i]));              // the same recall as By class
      REQUIRE(numbers(rates, "Recall, lower")[i] <= numbers(rates, "Recall")[i] && numbers(rates, "Recall")[i] <= numbers(rates, "Recall, upper")[i]);
    }
    const auto calibration = ops::apply(three, "classify_calibration", {"g", "x", "0.5"});
    double calibrated_rows = 0.0;
    for (const double v : numbers(calibration, "Rows")) calibrated_rows += v;
    REQUIRE(near_to(calibrated_rows, 12.0));                                                           // every row falls in a bin
    const auto yes_no_tests = ops::apply(outcome, "classify_tests", {"y", "x", "0.5"});
    REQUIRE(yes_no_tests.features("Test").as_note().vector()[3] == "Errors symmetric (McNemar)");
    REQUIRE(ops::apply(outcome, "classify_rates", {"y", "x", "0.5"}).ncases() == 2);
    REQUIRE(expect_refused_classification(outcome, {"y", "x", "1.5"}));      // a threshold outside 0 and 1
    const auto expect_refused_early = [&](const ops::Frame& f, const pluss::bi::editor::operations::Args& given) {
      bool refused = false;
      try { (void)ops::apply(f, "regress", given); } catch (const pluss::Error&) { refused = true; }
      return refused;
    };
    const auto line = ops::apply(five, "regress", {"y", "x", "Linear", "2", "0.5", "0.95", "Classical"});
    REQUIRE(line.ncases() == 2);
    REQUIRE(near_to(numbers(line, "Estimate")[0], 2.2) && near_to(numbers(line, "Estimate")[1], 0.6));
    REQUIRE(near_to(numbers(line, "Std error")[1], std::sqrt(0.8) / std::sqrt(10.0)));   // residual error 0.894 over sqrt(sum of squares of x about its mean)
    REQUIRE(near_to(numbers(line, "t")[1], 0.6 / (std::sqrt(0.8) / std::sqrt(10.0)), 1e-7));
    REQUIRE(numbers(line, "Lower")[1] < 0.6 && numbers(line, "Upper")[1] > 0.6);
    const auto fit = ops::apply(five, "regress_fit", {"y", "x", "Linear", "2", "0.5", "0.95", "Classical"});
    bool found = false;
    for (std::size_t i = 0; i < fit.ncases(); ++i)
      if (fit.features("Statistic").as_note().vector()[i] == "R squared") { found = true; REQUIRE(near_to(numbers(fit, "Value")[i], 0.6)); }
    REQUIRE(found);
    const auto fitted = ops::apply(five, "regress_fitted", {"y", "x", "Linear", "f", "2", "0.5", "0.95", "Classical"});
    REQUIRE(near_to(numbers(fitted, "f")[0], 2.8) && near_to(numbers(fitted, "f")[4], 5.2));
    const auto residual = ops::apply(five, "regress_residual", {"y", "x", "Linear", "r", "2", "0.5", "0.95", "Classical"});
    REQUIRE(near_to(numbers(residual, "r")[0], -0.8) && near_to(numbers(residual, "r")[2], 1.0));

    const auto robust = ops::apply(five, "regress", {"y", "x", "Linear", "2", "0.5", "0.95", "HC0"});
    REQUIRE(near_to(numbers(robust, "Std error")[1], 0.18547237, 1e-4));        // worked out independently of the library
    REQUIRE(expect_refused_early(five, {"y", "x", "Poisson", "2", "0.5", "0.95", "HC3"}));
    // A row with a missing response stays out of the fit and has a missing fitted value; the line is the one of the five rows.
    const ops::Frame gappy({{"x", pluss::table::Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
                            {"y", pluss::table::Shelf(pluss::make_series({2.0, 4.0, 5.0, 4.0, 5.0, 0.0}), pluss::make_series({1.0, 1.0, 1.0, 1.0, 1.0, 0.0}).to(pluss::ScalarType::Bool))}});
    const auto gap = ops::apply(gappy, "regress", {"y", "x", "Linear", "2", "0.5", "0.95", "Classical"});
    REQUIRE(near_to(numbers(gap, "Estimate")[1], 0.6));
    const auto gap_fitted = ops::apply(gappy, "regress_fitted", {"y", "x", "Linear", "f", "2", "0.5", "0.95", "Classical"});
    REQUIRE(gap_fitted.features("f").nnull() == 1 && gap_fitted.features("f").notnull().as_series().items<double>()[5] < 0.5);

    // A quadratic with no noise is recovered by the polynomial model.
    const ops::Frame square({{"x", pluss::table::Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
                             {"y", pluss::table::Shelf(pluss::make_series({1.0, 4.0, 9.0, 16.0, 25.0, 36.0}))}});
    const auto curve = ops::apply(square, "regress", {"y", "x", "Polynomial", "2", "0.5", "0.95", "Classical"});
    REQUIRE(curve.ncases() == 3 && near_to(numbers(curve, "Estimate")[2], 1.0, 1e-4) && near_to(numbers(curve, "Estimate")[1], 0.0, 1e-4));

    // Counts with a Poisson model converge and report z statistics; a response that is not 0 or 1 is refused by the logistic model.
    const ops::Frame counts({{"x", pluss::table::Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
                             {"n", pluss::table::Shelf(pluss::make_series({1.0, 2.0, 2.0, 4.0, 6.0, 9.0}))}});
    const auto poisson = ops::apply(counts, "regress", {"n", "x", "Poisson", "2", "0.5", "0.95", "Classical"});
    REQUIRE(poisson.ncases() == 2 && poisson.features().back() != "t" && std::find(poisson.features().begin(), poisson.features().end(), "z") != poisson.features().end());
    REQUIRE(numbers(poisson, "Estimate")[1] > 0.0);
    const auto quantile = ops::apply(five, "regress", {"y", "x", "Quantile", "2", "0.5", "0.95", "Classical"});
    REQUIRE(quantile.ncases() == 2);

    // A text predictor is measured from its first value in sorted order: group means 2, 6 and 11 give an intercept of 2 and effects of 4 and 9.
    const ops::Frame groups({{"g", pluss::table::Shelf(pluss::make_note({"c", "a", "b", "a", "c", "b"}))},
                             {"y", pluss::table::Shelf(pluss::make_series({10.0, 1.0, 5.0, 3.0, 12.0, 7.0}))}});
    const auto by_group = ops::apply(groups, "regress", {"y", "g", "Linear", "2", "0.5", "0.95", "Classical"});
    const auto term_note = by_group.features("Term").as_note();
    const auto terms = term_note.vector();
    REQUIRE(by_group.ncases() == 3 && terms[0] == "const" && terms[1] == "g=b" && terms[2] == "g=c");
    REQUIRE(near_to(numbers(by_group, "Estimate")[0], 2.0, 1e-4) && near_to(numbers(by_group, "Estimate")[1], 4.0, 1e-4) && near_to(numbers(by_group, "Estimate")[2], 9.0, 1e-4));
    const auto by_group_fitted = ops::apply(groups, "regress_fitted", {"y", "g", "Linear", "f", "2", "0.5", "0.95", "Classical"});
    REQUIRE(near_to(numbers(by_group_fitted, "f")[0], 11.0, 1e-4) && near_to(numbers(by_group_fitted, "f")[1], 2.0, 1e-4));   // each row gets its group mean
    const auto expect_refused = [&](const ops::Frame& f, const pluss::bi::editor::operations::Args& given) {
      bool refused = false;
      try { (void)ops::apply(f, "regress", given); } catch (const pluss::Error&) { refused = true; }
      return refused;
    };
    REQUIRE(expect_refused(counts, {"n", "x", "Logistic", "2", "0.5", "0.95", "Classical"}));
    REQUIRE(expect_refused(five, {"y", "y", "Linear", "2", "0.5", "0.95", "Classical"}));         // the response is also a predictor
    REQUIRE(expect_refused(five, {"y", "x", "Linear", "2", "0.5", "1.5", "Classical"}));          // a confidence level outside 0 and 1
    REQUIRE(expect_refused(five, {"y", "x", "Quantile", "2", "1.0", "0.95", "Classical"}));       // a quantile outside 0 and 1
  }
  {
    namespace ops = pluss::bi::editor::operations;
    const ops::Frame dates({{"day", pluss::timeline::make({"2025-01-01", "2025-01-02", "2025-01-03"})}});
    REQUIRE(ops::date_filter(dates, "day", "2025-01-02/2025-01-03").ncases() == 2);
    REQUIRE(ops::date_filter(dates, "day", "2025-01-02/2025-01-02").ncases() == 1);
    REQUIRE(ops::date_filter(dates, "day", "/2025-01-02").ncases() == 2);   // on or before: an open start
    REQUIRE(ops::date_filter(dates, "day", "2025-01-02/").ncases() == 2);   // on or after: an open end
    for (const auto invalid : {"2025-02-30/2025-03-01", "2025-02-03/2025-02-01", "NaT/NaT"}) {
      bool rejected = false;
      try { (void)ops::date_filter(dates, "day", invalid); }
      catch (const pluss::Error&) { rejected = true; }
      REQUIRE(rejected);
    }
    const auto valid = pluss::series::make({true, false, true}, pluss::ScalarType::Bool);
    const ops::Frame missing({
      {"day", pluss::table::Shelf(dates.features("day").as_timeline(), valid)},
      {"flag", pluss::table::Shelf(pluss::series::make({true, false, false}, pluss::ScalarType::Bool), valid)}
    });
    REQUIRE(missing.features("flag").nnull() == 1);
    REQUIRE(missing.features("day").nnull() == 1);
    const auto filled = ops::apply(missing, "fill_null", {"day", "2025-01-04"});
    REQUIRE(filled.features("day").nnull() == 0);
    REQUIRE(ops::date_filter(filled, "day", "2025-01-04/2025-01-04").ncases() == 1);
    const auto flags = ops::apply(missing, "fill_null", {"flag", "1"});
    REQUIRE(flags.features("flag").nnull() == 0);
    REQUIRE(flags.filter(flags.features("flag").eq(1.0)).ncases() == 2);
    REQUIRE(flags.features("flag").as_series().scalar_type() == pluss::ScalarType::Bool);
  }
  {
    using namespace pluss::bi::editor;
    constexpr charts::Capabilities spatial{charts::Dimensions::Spatial};
    constexpr charts::Capabilities lit{charts::Dimensions::Spatial, true};
    static_assert(spatial.supports(charts::Requirement::Spatial));
    static_assert(!spatial.supports(charts::Requirement::Lighting));
    auto json = JsonReader(R"({"zLabel":"Altitude","zTickAngle":"30","cameraView":"isometric","lightingMode":"smooth"})").parse();
    REQUIRE(json);
    auto settings = charts::validate(*json, lit);
    pluss::pl::Studio studio;
    auto& pane = studio.pane3();
    const std::array<double, 3> values{1., 2., 3.};
    auto& trace = pluss::pl::flash::scatter3D(pane, values, values, values);
    charts::apply(pane, trace, settings, EditorPolicy::default_plot_colour, "Height", false);
    REQUIRE(studio.to_svg().find("Altitude") != std::string::npos);
    charts::retain_supported(settings, spatial);
    REQUIRE(settings.contains("cameraView") && !settings.contains("lightingMode"));
    charts::retain_supported(settings, {});
    REQUIRE(settings.empty());
  }
  {
    // Parameters stand in for values in filters and conditional formatting; bookmarks bring a view back.
    using namespace pluss::bi::editor;
    Project project(root / "views.pbw");
    project.import_csv("sales.csv", "Region,Sales\nEast,25\nWest,10\nEast,5\nNorth,7\n");
    project.page_command("bind", 0, {}, "Region", "Sales");
    const auto refused = [&](auto&& change) { try { change(); } catch (const pluss::Error&) { return true; } return false; };
    const auto total = [&] { return std::stod(JsonReader(project.report_json()).parse()->get("summary")->get("total")->scalar); };
    REQUIRE(refused([&] { project.parameter("set", "1bad", "3"); }));
    REQUIRE(refused([&] { project.filter_page(0, "Sales", "gt", "@floor"); }));            // no such parameter
    project.parameter("set", "floor", "8");
    project.filter_page(0, "Sales", "gt", "@floor");
    REQUIRE(total() == 35);
    project.parameter("set", "floor", "20");                                                // every plot follows the value
    REQUIRE(total() == 25);
    project.bookmark(0, "save", "big");
    project.filter_page(0, {}, {}, {});
    REQUIRE(total() == 47);
    project.bookmark(0, "apply", "big");
    REQUIRE(total() == 25);
    REQUIRE(refused([&] { project.bookmark(0, "apply", "nope"); }));
    project.save();
    Project reopened(root / "views.pbw");
    REQUIRE(reopened.report_json().find("\"bookmarks\":[{\"name\":\"big\"") != std::string::npos);
    REQUIRE(reopened.report_json().find("\"parameters\":{\"floor\":\"20\"}") != std::string::npos);
    reopened.bookmark(0, "remove", "big");
    reopened.parameter("remove", "floor", {});
    REQUIRE(reopened.report_json().find("\"bookmarks\":[]") != std::string::npos);
  }
  {
    // A hover page is another page of the same table, drawn for the rows of the mark the pointer rests on.
    using namespace pluss::bi::editor;
    Project project(root / "hover.pbw");
    project.import_csv("sales.csv", "Region,Product,Sales\nEast,A,25\nWest,B,10\nEast,B,5\nNorth,A,7\n");
    project.page_command("bind", 0, {}, "Region", "Sales");
    project.page_command("add", 0, {});                                              // the new page is the open one
    project.page_command("bind", 1, {}, "Product", "Sales");
    project.page_command("rename", 1, "Detail");
    project.page_command("select", 0);
    const auto refused = [&](auto&& change) { try { change(); } catch (const pluss::Error&) { return true; } return false; };
    REQUIRE(refused([&] { (void)project.tooltip_json(0, 0, "East"); }));            // no hover page yet
    REQUIRE(refused([&] { project.set_tooltip(0, 0, "Page 1"); }));                 // not itself
    REQUIRE(refused([&] { project.set_tooltip(0, 0, "Nowhere"); }));
    project.set_tooltip(0, 0, "Detail");
    REQUIRE(project.report_json().find("\"hover\":true") != std::string::npos);
    const auto hover = JsonReader(project.tooltip_json(0, 0, "East")).parse();
    REQUIRE(hover->get("title")->scalar == "Detail");
    REQUIRE(hover->get("plots")->array.size() == 1);
    REQUIRE(std::stod(hover->get("plots")->array[0].get("total")->scalar) == 30);   // the rows of East only
    project.save();
    Project reopened(root / "hover.pbw");
    REQUIRE(reopened.report_json().find("\"tooltip\":\"Detail\"") != std::string::npos);
    project.set_tooltip(0, 0, {});
    REQUIRE(project.report_json().find("\"hover\"") == std::string::npos);
  }
  {
    // A hover page can draw a number as its categories (a year), as the page of that plot does.
    using namespace pluss::bi::editor;
    Project project(root / "hover_year.pbw");
    project.import_csv("sales.csv", "Region,Year,Sales\nEast,2020,25\nWest,2021,10\nEast,2021,5\nNorth,2020,7\n");
    project.page_command("bind", 0, {}, "Region", "Sales");
    project.page_command("add", 0, {});
    project.page_command("bind", 1, {}, "Year", "Sales");
    project.page_command("rename", 1, "By year");
    project.page_command("select", 0);
    project.set_tooltip(0, 0, "By year");
    const auto hover = JsonReader(project.tooltip_json(0, 0, "East")).parse();
    REQUIRE(hover->get("plots")->array.size() == 1);
    REQUIRE(std::stod(hover->get("plots")->array[0].get("total")->scalar) == 30);
  }
  {
    // A date column makes a slicer too: its range is read as calendar dates, and either end may stay open.
    using namespace pluss::bi::editor;
    Project project(root / "dates.pbw");
    project.import_csv("d.csv", "when,amount\n2024-01-02,1\n2024-02-10,2\n2024-03-05,4\n");
    project.page_command("bind", 0, {}, {}, "amount", {}, "kpi");
    project.slicer("add", 0, "when", {});
    const auto shown = JsonReader(project.report_json()).parse();
    REQUIRE(shown->get("slicerOptions")->get("when")->get("min")->scalar == "2024-01-02");
    REQUIRE(shown->get("slicerOptions")->get("when")->get("max")->scalar == "2024-03-05");
    const auto total = [&] { return JsonReader(project.report_json()).parse()->get("summary")->get("total")->scalar; };
    project.slicer("set", 0, "when", "2024-02-01/");
    REQUIRE(total().substr(0, 1) == "6");                  // 2 + 4
    project.slicer("set", 0, "when", "/2024-02-10");
    REQUIRE(total().substr(0, 1) == "3");                  // 1 + 2
    bool refused_range = false;
    try { project.slicer("set", 0, "when", "2024-03-01/2024-01-01"); } catch (const pluss::Error&) { refused_range = true; }
    REQUIRE(refused_range);                                // the end cannot precede the start
    REQUIRE(total().substr(0, 1) == "3");                  // and the slicer keeps its last good range
  }
  {
    // A number column such as a year can be sliced from a list of its values, and picking one keeps those rows.
    using namespace pluss::bi::editor;
    Project project(root / "years.pbw");
    project.import_csv("y.csv", "year,amount\n2019,1\n2020,2\n2020,4\n2021,8\n");
    project.page_command("bind", 0, {}, {}, "amount", {}, "kpi");
    project.slicer("add", 0, "year", "list");
    const auto shown = JsonReader(project.report_json()).parse();
    REQUIRE(shown->get("slicerOptions")->get("year")->get("values")->array.size() == 3);
    project.slicer("set", 0, "year", "2020");
    REQUIRE(JsonReader(project.report_json()).parse()->get("summary")->get("total")->scalar.substr(0, 1) == "6");
    // A saved view of the page becomes a button on the shared page, and the numbers of the list keep their order.
    project.bookmark(0, "save", "Last year");
    project.share_html(root / "years.dashboard.html");
    std::ifstream shared(root / "years.dashboard.html");
    const std::string html((std::istreambuf_iterator<char>(shared)), std::istreambuf_iterator<char>());
    REQUIRE(html.find("\"views\":[{\"name\":\"Last year\"") != std::string::npos);
    REQUIRE(html.find("\"values\":[\"2019\",\"2020\",\"2021\"]") != std::string::npos);   // every year stays on offer
    REQUIRE(html.find("\"start\":\"2020\"") != std::string::npos);                             // and the page opens on the one picked
  }
  {
    // A ring wears the colours it is given, slice by slice, and a waterfall with a legend is keyed by Increase and Decrease.
    using namespace pluss::bi::editor;
    Project project(root / "slices.pbw");
    project.import_csv("parts.csv", "part,amount\nFirst,3\nSecond,5\n");
    project.page_command("bind", 0, {}, "part", "amount", {}, "pie");
    const auto svg = [&] { return JsonReader(project.report_json()).parse()->get("summary")->get("svg")->scalar; };
    project.format_chart(0, R"({"sliceColours":"#ff0000, #0000ff"})", {}, {});
    const auto coloured = svg();
    REQUIRE(coloured.find("fill=\"rgb(255,0,0)\"") != std::string::npos);
    REQUIRE(coloured.find("fill=\"rgb(0,0,255)\"") != std::string::npos);
    project.format_chart(0, R"({"sliceColours":"red"})", {}, {});
    REQUIRE(JsonReader(project.report_json()).parse()->get("error") != nullptr);
  }
  {
    // A plot can ask for the height of its picture as a share of its width, so it fills a tall tile; the width, and so the text, stays.
    using namespace pluss::bi::editor;
    Project project(root / "aspect.pbw");
    project.import_csv("days.csv", "day,amount\nMon,1\nTue,3\n");
    project.page_command("bind", 0, {}, "day", "amount", {}, "line");
    const auto svg = [&] { return JsonReader(project.report_json()).parse()->get("summary")->get("svg")->scalar; };
    const auto plain = svg();
    REQUIRE(plain.find("viewBox=\"0 0 840.0000 336.0000\"") != std::string::npos);
    project.format_chart(0, R"({"aspect":"100"})", {}, {});
    REQUIRE(svg().find("viewBox=\"0 0 840.0000 840.0000\"") != std::string::npos);
  }
  {
    // Any plotted chart can carry a line at a value on either axis, such as zero between gain and loss.
    using namespace pluss::bi::editor;
    Project project(root / "rules.pbw");
    project.import_csv("days.csv", "day,amount\nMon,-1\nTue,3\nWed,-2\nThu,5\n");
    project.page_command("bind", 0, {}, "day", "amount", {}, "line");
    const auto svg = [&] { return JsonReader(project.report_json()).parse()->get("summary")->get("svg")->scalar; };
    const auto plain = svg();
    project.format_chart(0, R"({"ruleY":"0","ruleYLabel":"break-even"})", {}, {});
    const auto ruled = svg();
    REQUIRE(ruled.find("break-even") != std::string::npos);
    REQUIRE(plain.find("break-even") == std::string::npos);
    project.format_chart(0, R"({"ruleLines":"horizontal = 0 : floor\nvertical = 1 : edge\ninclined = 0.5, 1 : goal"})", {}, {});
    REQUIRE(JsonReader(project.report_json()).parse()->get("error") == nullptr);
    REQUIRE(svg().find("goal") != std::string::npos);
    REQUIRE(svg().find("edge") != std::string::npos);
    project.format_chart(0, R"({"ruleLines":"diagonal = 3"})", {}, {});
    REQUIRE(JsonReader(project.report_json()).parse()->get("error") != nullptr);
    project.format_chart(0, R"({"ruleY":"zero"})", {}, {});
    REQUIRE(JsonReader(project.report_json()).parse()->get("error") != nullptr);
    project.format_chart(0, R"({"ruleY":""})", {}, {});
    REQUIRE(svg().find("break-even") == std::string::npos);
    project.format_chart(0, R"({"ruleSlope":"0.5","ruleIntercept":"1","ruleSlopeLabel":"goal"})", {}, {});
    REQUIRE(svg().find("goal") != std::string::npos);
    // The lines can wear a chosen colour, width and dashes; a dashed line is drawn as several short strokes.
    project.format_chart(0, R"({"ruleY":"0","ruleYLabel":"break-even"})", {}, {});
    const auto solid = svg();
    project.format_chart(0, R"({"ruleY":"0","ruleYLabel":"break-even","ruleStyled":"true","ruleColour":"#0a8f3c","ruleWidth":"3","ruleDash":"6"})", {}, {});
    const auto dashed = svg();
    REQUIRE(dashed != solid);
    REQUIRE(dashed.size() > solid.size() + 200);
    try { project.format_chart(0, R"({"ruleY":"0","ruleStyled":"true","ruleColour":"red"})", {}, {}); REQUIRE(false); } catch (const pluss::Error&) {}
    project.format_chart(0, R"({})", {}, {});
  }
  {
    // A date column can be sliced: added with nothing chosen it keeps every row, and a range keeps the days inside it.
    using namespace pluss::bi::editor;
    Project project(root / "dateslice.pbw");
    project.import_csv("days.csv", "day,amount\n2024-01-01,1\n2024-02-01,2\n2024-03-01,4\n");
    project.page_command("bind", 0, {}, {}, "amount", {}, "kpi");
    const auto total = [&] { return JsonReader(project.report_json()).parse(); };
    project.slicer("add", 0, "day", {});
    REQUIRE(total()->get("error") == nullptr);
    REQUIRE(project.report_json().find(">7<") != std::string::npos);   // 1 + 2 + 4
    project.slicer("set", 0, "day", "2024-02-01/2024-03-31");
    REQUIRE(total()->get("error") == nullptr);
    REQUIRE(project.report_json().find(">6<") != std::string::npos);   // 2 + 4
  }
  {
    // A text card shows written words and reads no column: a heading, a bullet and a paragraph, escaped, with the text size set.
    using namespace pluss::bi::editor;
    Project project(root / "words.pbw");
    project.import_csv("days.csv", "day,amount\nMon,-1\nTue,3\n");
    project.page_command("bind", 0, {}, {}, {}, {}, "text");
    project.format_chart(0, R"({"textBody":"# Cut discounts\n- Orders over 40% lose money & margin\nReview <Tables> pricing","textSize":"20"})", {}, {});
    const auto report = JsonReader(project.report_json()).parse();
    REQUIRE(report->get("error") == nullptr);
    const auto svg = report->get("summary")->get("svg")->scalar;
    REQUIRE(svg.find("Cut discounts") != std::string::npos);
    REQUIRE(svg.find("font-weight:700") != std::string::npos);
    REQUIRE(svg.find("&#8226;") != std::string::npos);   // numeric references: the card is read as XML, which has no named bullet
    REQUIRE(svg.find("&bull;") == std::string::npos);
    REQUIRE(svg.find("&nbsp;") == std::string::npos);
    REQUIRE(svg.find("margin") != std::string::npos);
    REQUIRE(svg.find("&amp; margin") != std::string::npos);
    REQUIRE(svg.find("&lt;Tables&gt;") != std::string::npos);
    REQUIRE(svg.find("20px") != std::string::npos);
    // Markers: each level has its own character, size and colour; a line set in by a space is a sub bullet.
    project.format_chart(0, R"({"textBody":"- Main\n  - Sub\n- Next","bulletMarker":"square","bulletSize":"150","bulletColour":"#aa0000","subMarker":"filled arrow","subSize":"80","subColour":"#00aa00"})", {}, {});
    const auto marked = JsonReader(project.report_json()).parse()->get("summary")->get("svg")->scalar;
    REQUIRE(marked.find("&#9632;") != std::string::npos);                       // the main marker
    REQUIRE(marked.find("&#9654;") != std::string::npos);                       // the sub marker
    REQUIRE(marked.find("&#8226;") == std::string::npos);                       // the default is replaced
    REQUIRE(marked.find("font-size:150%") != std::string::npos && marked.find("font-size:80%") != std::string::npos);
    REQUIRE(marked.find("color:#aa0000") != std::string::npos && marked.find("color:#00aa00") != std::string::npos);
    REQUIRE(marked.find("padding-left:1.55em") != std::string::npos);           // the main bullet: 0.9 * 1.5 + 0.2
    REQUIRE(marked.find("padding-left:2.47em") != std::string::npos);           // the sub bullet: set in by that, plus 0.9 * 0.8 + 0.2 = 2.47
    // A marker that is not in the list, or a size of nothing, is refused rather than drawn wrongly.
    for (const auto* bad : {R"({"textBody":"- a","bulletMarker":"smiley"})", R"({"textBody":"- a","bulletSize":"0"})"}) {
      bool refused = false;
      try { project.format_chart(0, bad, {}, {}); (void)project.report_json(); } catch (const pluss::Error&) { refused = true; }
      const auto again = JsonReader(project.report_json()).parse();
      REQUIRE((refused || again->get("error") != nullptr));
    }
  }
  {
    // A citation names one source on the page; a bibliography lists every cited source of the project, numbered in the order of citing,
    // and one source cited twice is listed once.
    using namespace pluss::bi::editor;
    Project project(root / "sources.pbw");
    project.import_csv("days.csv", "day,amount\nMon,-1\nTue,3\n");
    project.page_command("bind", 0, {}, {}, {}, {}, "citation");
    project.format_chart(0, R"({"citeAuthor":"Lovelace","citeYear":"1843","citeTitle":"Notes","citePublisher":"Taylor"})", {}, {});
    const auto short_form = JsonReader(project.report_json()).parse()->get("summary")->get("svg")->scalar;
    REQUIRE(short_form.find("(Lovelace, 1843)") != std::string::npos);
    project.format_chart(0, R"({"citeAuthor":"Lovelace","citeYear":"1843","citeTitle":"Notes","citePublisher":"Taylor","citeShow":"number"})", {}, {});
    REQUIRE(JsonReader(project.report_json()).parse()->get("summary")->get("svg")->scalar.find("[1]") != std::string::npos);
    project.card_command("addCard", 0, {}, 2, 1);
    project.page_command("insert", 0, "Card 1", {}, {}, {}, "citation", 1, {});
    project.format_chart(0, R"({"citeAuthor":"Lovelace","citeYear":"1843","citeTitle":"Notes","citePublisher":"Taylor"})", {}, {});
    project.page_command("insert", 0, "Card 1", {}, {}, {}, "bibliography", 2, {});
    const auto listed = JsonReader(project.report_json()).parse();
    REQUIRE(listed->get("error") == nullptr);
    const auto text = listed->get("summary")->get("svg")->scalar;
    REQUIRE(text.find("Sources") != std::string::npos);
    REQUIRE(text.find("[1] Lovelace (1843). Notes. Taylor") != std::string::npos);
    REQUIRE(text.find("[2]") == std::string::npos);
  }
  {
    // A picture is kept in its setting and must really be a PNG, GIF, JPEG or WebP picture; the card takes the picture's shape.
    using namespace pluss::bi::editor;
    const std::string dot = "data:image/gif;base64,R0lGODlhAgABAIAAAAAAAP///yH5BAEAAAAALAAAAAACAAEAAAIERA4EBQA7";   // a 2 by 1 GIF
    const auto image = picture_file::read(dot);
    REQUIRE(image.width == 2);
    REQUIRE(image.height == 1);
    for (const auto* bad : {"data:image/png;base64,R0lGODlhAgABAIAAAAAAAP///yH5BAEAAAAALAAAAAACAAEAAAIERA4EBQA7",   // the bytes are a GIF, not a PNG
                            "data:text/html;base64,PGI+"}) {
      bool no = false;
      try { (void)picture_file::read(bad); } catch (const pluss::Error&) { no = true; }
      REQUIRE(no);
    }
    Project project(root / "picture.pbw");
    project.import_csv("days.csv", "day,amount\nMon,-1\nTue,3\n");
    project.page_command("bind", 0, {}, {}, {}, {}, "picture");
    project.format_chart(0, "{\"pictureData\":\"" + dot + "\",\"pictureDescription\":\"A dot\"}", {}, {});
    const auto svg = JsonReader(project.report_json()).parse()->get("summary")->get("svg")->scalar;
    REQUIRE(svg.find("viewBox=\"0 0 600 300\"") != std::string::npos);
    REQUIRE(svg.find(dot) != std::string::npos);
    REQUIRE(svg.find("A dot") != std::string::npos);
    bool refused = false;
    try { project.format_chart(0, R"({"pictureData":"data:image/png;base64,AAAA"})", {}, {}); } catch (const pluss::Error&) { refused = true; }
    REQUIRE(refused);
  }
  {
    // A waterfall floats each bar from the running total; the last bar is the total unless the setting says otherwise.
    using namespace pluss::bi::editor;
    Project project(root / "waterfall.pbw");
    project.import_csv("steps.csv", "line,amount\nGross margin,99.42\nOperating expense,-101.71\nNet profit,-2.29\n");
    project.page_command("bind", 0, {}, "line", "amount", {}, "waterfall");
    const auto report = JsonReader(project.report_json()).parse();
    REQUIRE(report->get("error") == nullptr);
    const auto svg = report->get("summary")->get("svg")->scalar;
    REQUIRE(svg.find("rgb(31,170,66)") != std::string::npos);    // the rise
    REQUIRE(svg.find("rgb(214,69,80)") != std::string::npos);    // the fall
    project.format_chart(0, R"({"riseColour":"#0000ff","fallColour":"#ff00ff"})", {}, {});
    const auto recoloured = JsonReader(project.report_json()).parse()->get("summary")->get("svg")->scalar;
    REQUIRE(recoloured.find("rgb(0,0,255)") != std::string::npos);
    REQUIRE(recoloured.find("rgb(255,0,255)") != std::string::npos);
  }
  {
    // A line chart can carry a trend line: the straight line that fits its values.
    using namespace pluss::bi::editor;
    Project project(root / "trend.pbw");
    project.import_csv("days.csv", "day,amount\nMon,1\nTue,3\nWed,2\nThu,5\n");
    project.page_command("bind", 0, {}, "day", "amount", {}, "line");
    const auto plain = JsonReader(project.report_json()).parse()->get("summary")->get("svg")->scalar;
    project.format_chart(0, R"({"trendline":"true"})", {}, {});
    const auto fitted = JsonReader(project.report_json()).parse()->get("summary")->get("svg")->scalar;
    const auto strokes = [](const std::string& svg) { std::size_t n = 0; for (auto at = svg.find("<path"); at != std::string::npos; at = svg.find("<path", at + 1)) ++n; return n; };
    REQUIRE(strokes(fitted) > strokes(plain));
  }
  {
    // A line over a date column: the categories read as months, and a month with no value leaves a gap.
    using namespace pluss::bi::editor;
    Project project(root / "months.pbw");
    project.import_csv("months.csv", "month,amount\n2024-01-01,1\n2024-02-01,3\n2024-03-01,2\n2024-04-01,5\n");
    project.page_command("bind", 0, {}, "month", "amount", {}, "line");
    const auto svg = JsonReader(project.report_json()).parse()->get("summary")->get("svg")->scalar;
    REQUIRE(svg.find("2024-02") != std::string::npos);
    REQUIRE(svg.find("T00:00:00") == std::string::npos);
  }
  {
    // An area over a date column that also draws the period before: each year's months line up, and the date labels read as dates.
    using namespace pluss::bi::editor;
    Project project(root / "dated.pbw");
    project.import_csv("dated.csv", "year,month,amount\n2023,2023-01-01,1\n2023,2023-02-01,3\n2024,2024-01-01,2\n2024,2024-02-01,5\n");
    project.page_command("bind", 0, {}, "month", "amount", {}, "area");
    project.format_chart(0, R"({"comparePeriod":"year","compareName":"Earlier","showLegend":"true"})", {}, {});
    const auto shown = JsonReader(project.report_json()).parse();
    REQUIRE(shown->get("error") == nullptr);
    REQUIRE(shown->get("summary")->get("svg")->scalar.find("Earlier") != std::string::npos);
    const auto boxed = shown->get("summary")->get("svg")->scalar;
    project.format_chart(0, R"({"areaKeyLine":"true"})", {}, {});
    REQUIRE(JsonReader(project.report_json()).parse()->get("summary")->get("svg")->scalar != boxed);   // the legend samples are lines
    project.format_chart(0, R"({"areaKeyLine":"false"})", {}, {});
    // The month labels can read as a month name and year.
    project.format_chart(0, R"({"dateLabels":"month and short year"})", {}, {});
    const auto named = JsonReader(project.report_json()).parse()->get("summary")->get("svg")->scalar;
    REQUIRE(named.find("Jan 24") != std::string::npos);
    REQUIRE(named.find("2024-01") == std::string::npos);
  }
  {
    // Conditional formatting: a rule rides with the table and matrix, and its threshold must be a number.
    using namespace pluss::bi::editor;
    Project project(root / "cells.pbw");
    project.import_csv("sales.csv", "Region,Product,Sales\nEast,A,25\nWest,B,10\nEast,B,5\nNorth,A,7\n");
    project.page_command("bind", 0, {}, "Region", "Sales", {}, "table");
    project.format_chart(0, R"({"cfRule":"greater than","cfValue":"8","cfColour":"#d64545"})", {}, {});
    auto text = project.report_json();
    REQUIRE(text.find("\"cf\":{\"rule\":\"greater than\",\"value\":8,\"colour\":\"#d64545\"") != std::string::npos);
    REQUIRE(text.find("\"raw\":[[") != std::string::npos);
    project.format_chart(0, R"({"cfRule":"greater than","cfValue":"lots"})", {}, {});
    REQUIRE(JsonReader(project.report_json()).parse()->get("error") != nullptr);
    // A data bar reads each cell against its column's range, so it needs no threshold.
    project.format_chart(0, R"({"cfRule":"data bar","cfColour":"#2e9e6b"})", {}, {});
    REQUIRE(project.report_json().find("\"cf\":{\"rule\":\"data bar\",\"value\":null,\"colour\":\"#2e9e6b\"") != std::string::npos);
    project.format_chart(0, R"({"cfRule":"bar beside value","cfColour":"#a02b7d"})", {}, {});   // the bar stands to the right of the number
    REQUIRE(project.report_json().find("\"cf\":{\"rule\":\"bar beside value\"") != std::string::npos);
    REQUIRE(project.report_json().find("\"side\":\"left\"") != std::string::npos);   // bars start at the left of their lane unless told otherwise
    project.format_chart(0, R"({"cfRule":"bar beside value","cfColour":"#a02b7d","cfBarSide":"right"})", {}, {});
    REQUIRE(project.report_json().find("\"side\":\"right\"") != std::string::npos);
    project.format_chart(0, R"({"cfRule":"none"})", {}, {});
    REQUIRE(project.report_json().find("\"cf\":null") != std::string::npos);
  }
  {
    // A plot may use columns of a linked table, named table.column; the tables themselves do not change.
    using namespace pluss::bi::editor;
    Project project(root / "linked.pbw");
    project.import_csv("shops.csv", "shop_id,city\n1,Accra\n2,Kumasi\n3,Tema\n");
    project.import_csv("sales.csv", "sale_id,shop_id,amount\n1,1,10\n2,1,5\n3,2,7\n4,3,20\n5,3,1\n");
    project.select_table("sales");
    const auto refused = [&](auto&& change) { try { change(); } catch (const pluss::Error&) { return true; } return false; };
    REQUIRE(refused([&] { project.page_command("bind", 0, {}, "shops.city", "amount"); }));   // no link yet
    project.relate("sales", "shop_id", "shops", "shop_id");
    project.page_command("bind", 0, {}, "shops.city", "amount");
    const auto report = JsonReader(project.report_json()).parse();
    REQUIRE(!report->get("error"));
    REQUIRE(std::stod(report->get("summary")->get("total")->scalar) == 43);
    REQUIRE(report->get("summary")->get("rows")->scalar == "5");
    REQUIRE(project.report_json().find("\"keys\":[\"Accra\",\"Kumasi\",\"Tema\"]") != std::string::npos);
    REQUIRE(project.state_json().find("\"linkedText\":[\"shops.city\"]") != std::string::npos);
    // A column another table gets from a step is offered and linked like a loaded one.
    project.select_table("shops");
    project.operation("join_text", {"city", "shop_id", "label", "-"});
    project.select_table("sales");
    REQUIRE(project.state_json().find("\"linkedText\":[\"shops.city\",\"shops.label\"]") != std::string::npos);
    project.page_command("bind", 0, {}, "shops.label", "amount");
    REQUIRE(project.report_json().find("\"keys\":[\"Accra-1\",\"Kumasi-2\",\"Tema-3\"]") != std::string::npos);
    project.page_command("bind", 0, {}, "shops.city", "amount");
    // A hover page that a plot on a linked column shows is shared with that column, which it does not draw itself.
    project.page_command("add", 0, {});
    project.page_command("bind", 1, {}, "sale_id", "amount");
    project.page_command("rename", 1, "Sale tip");
    project.page_command("select", 0);
    project.set_tooltip(0, 0, "Sale tip");
    project.share_html(root / "linked.dashboard.html");
    REQUIRE(std::filesystem::file_size(root / "linked.dashboard.html") > 0);
    {
      // A ranked plot with no limit of its own is shared as the editor draws it: the twenty largest categories, not every one.
      Project many(root / "many.pbw");
      std::string csv = "Customer,Revenue\n";
      for (int i = 1; i <= 40; ++i) csv += "C" + std::to_string(i) + "," + std::to_string(i) + "\n";
      many.import_csv("revenue.csv", csv);
      many.page_command("bind", 0, {}, "Customer", "Revenue");
      many.share_html(root / "many.dashboard.html");
      std::ifstream in(root / "many.dashboard.html", std::ios::binary);
      const std::string file((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
      REQUIRE(file.find("\"limit\":20") != std::string::npos);
      REQUIRE(file.find("\"order\":\"data\"") != std::string::npos);   // the editor ranks only past the limit; the page does the same
    }
    {
      // A table shared with a statement of periods keeps the comparison with the previous period; a plain table keeps its column names.
      Project periods(root / "periods.pbw");
      periods.import_csv("trade.csv", "period,sales\n2021,100\n2022,150\n2023,120\n");
      periods.page_command("bind", 0, {}, {}, "sales", {}, "table");
      periods.format_chart(0, R"({"tableGroup":"period","tableLines":"Sales = data[sales]","tableCompare":"previous","tableBenchmark":"Year before"})", {}, {});
      periods.share_html(root / "periods.dashboard.html");
      std::ifstream in(root / "periods.dashboard.html", std::ios::binary);
      const std::string file((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
      REQUIRE(file.find("\"previous\":true") != std::string::npos);
      REQUIRE(file.find("\"benchmark\":\"Year before\"") != std::string::npos);
      periods.format_chart(0, R"({"tableGroup":"","tableLines":"","tableCompare":"off","tableColumns":"period\u001fsales","tableLabels":"sales = Sales booked"})", {}, {});
      periods.share_html(root / "named.dashboard.html");
      std::ifstream named_in(root / "named.dashboard.html", std::ios::binary);
      const std::string named((std::istreambuf_iterator<char>(named_in)), std::istreambuf_iterator<char>());
      REQUIRE(named.find("Sales booked") != std::string::npos);
    }
    {
      // A file made for one audience holds that audience's rows alone: the other shops are not hidden, they are not in the file.
      const auto read = [&](const char* name) {
        std::ifstream in(root / name, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(in), {});
      };
      const auto everyone = read("linked.dashboard.html");
      REQUIRE(everyone.find("Accra") != std::string::npos);
      REQUIRE(everyone.find("Kumasi") != std::string::npos);
      REQUIRE(project.audience_values("shops.city") == std::vector<std::string>({"Accra", "Kumasi", "Tema"}));
      project.share_html(root / "tema.dashboard.html", "shops.city", "Tema");
      const auto tema = read("tema.dashboard.html");
      REQUIRE(tema.find("Tema") != std::string::npos);
      REQUIRE(tema.find("Accra") == std::string::npos);
      REQUIRE(tema.find("Kumasi") == std::string::npos);
      REQUIRE(refused([&] { project.share_html(root / "x.dashboard.html", "shops.nope", "Tema"); }));   // no such column
      REQUIRE(refused([&] { project.share_html(root / "x.dashboard.html", "shops.city", {}); }));        // a column needs its value
      REQUIRE(refused([&] { project.share_html(root / "x.dashboard.html", "shops.city", "Nowhere"); }));  // no rows for that audience
    }
    project.set_tooltip(0, 0, {});
    project.page_command("remove", 1);
    // The bars, lines and points can wear a named colour from a menu; the palette comes from the policy, not the page.
    {
      const auto state = JsonReader(project.state_json()).parse();
      const auto* swatches = state->get("seriesSwatches");
      REQUIRE(swatches != nullptr);
      REQUIRE(swatches->object.size() == EditorPolicy::series_swatches.size());
      REQUIRE(swatches->get("Blue")->text() == EditorPolicy::default_plot_colour);
    }
    project.filter_page(0, "shops.city", "text_eq", "Tema");                                    // a page filter reads linked columns too
    REQUIRE(std::stod(JsonReader(project.report_json()).parse()->get("summary")->get("total")->scalar) == 21);
    REQUIRE(refused([&] { project.page_command("bind", 0, {}, "shops.nope", "amount"); }));
    // A card can name the leader among the values of a linked table's column (here the page is narrowed to Tema).
    project.page_command("bind", 0, {}, {}, "amount", {}, "kpi");
    project.format_chart(0, R"({"kpiTop":"shops.city"})", {}, {});
    const auto named = JsonReader(project.report_json()).parse();
    REQUIRE(!named->get("error"));
    REQUIRE(named->get("summary")->get("svg")->scalar.find(">Tema<") != std::string::npos);
    // A table can give one row to each value of a linked table's column (here the page is narrowed to Tema).
    project.format_chart(0, R"({"kpiTop":""})", {}, {});
    project.page_command("bind", 0, {}, {}, "amount", {}, "table");
    project.format_chart(0, R"({"tableGroup":"shops.city","tableColumns":"amount"})", {}, {});
    {
      const auto shown = JsonReader(project.report_json()).parse();
      REQUIRE(!shown->get("error"));
      const auto* rows = shown->get("summary")->get("table")->get("rows");
      REQUIRE(rows->array.size() == 1);
      REQUIRE(rows->array.at(0).array.at(0).scalar == "Tema");
    }
    project.format_chart(0, R"({"tableGroup":"","tableColumns":""})", {}, {});
    project.save();
    Project reopened(root / "linked.pbw");
    REQUIRE(reopened.report_json().find("shops.city") != std::string::npos);
  }
  {
    // Report settings, saved themes and column defaults are saved with the project and switch the interactions.
    using namespace pluss::bi::editor;
    const auto file = root / "settings.pbw";
    const auto refused = [&](auto&& change) { try { change(); } catch (const pluss::Error&) { return true; } return false; };
    {
      Project project(file);
      project.import_csv("t.csv", "g,v\na,1\nb,2\na,3\n");
      project.page_command("bind", 0, {}, "g", "v");
      REQUIRE(project.report_flag("crossFilter"));
      project.report_setting("crossFilter", "false");
      project.report_setting("fiscalStart", "April");
      REQUIRE(refused([&] { project.pick(0, 0, "a", "set"); }));
      REQUIRE(refused([&] { project.report_setting("crossFilter", "maybe"); }));
      REQUIRE(refused([&] { project.report_setting("nothing", "true"); }));
      project.report_setting("layout", "sidenav");
      project.report_setting("theme", "Plum");
      REQUIRE(refused([&] { project.report_setting("layout", "diagonal"); }));
      REQUIRE(refused([&] { project.report_setting("theme", "Pink"); }));
      project.report_setting("layout", "navbar");
      project.report_setting("headerColour", "#8e2a6b");
      REQUIRE(refused([&] { project.report_setting("panelColour", "pink"); }));
      project.report_setting("headerColour", "");
      project.report_setting("layout", "top");
      project.report_setting("theme", "Navy");
      project.theme("save", "Night", "{\"background\":\"#101820\"}");
      REQUIRE(refused([&] { project.theme("save", "Bad", "{\"nothing\":\"x\"}"); }));
      project.column_default("set", "v", "mean", "");
      project.column_default("set", "g", "", "name");
      REQUIRE(refused([&] { project.column_default("set", "v", "average", ""); }));
      REQUIRE(project.report_json().find("\"unit\":\"categories\"") != std::string::npos);
      project.save();
    }
    Project reopened(file);
    REQUIRE(!reopened.report_flag("crossFilter"));
    const auto json = reopened.report_json();
    REQUIRE(json.find("\"fiscalStart\":\"April\"") != std::string::npos);
    REQUIRE(json.find("\"Night\"") != std::string::npos);
    REQUIRE(json.find("\"columnDefaults\":{\"g\":{\"aggregate\":\"\",\"order\":\"name\"},\"v\":{\"aggregate\":\"mean\"") != std::string::npos);
    reopened.report_setting("crossFilter", "true");
    reopened.theme("remove", "Night", "");
    reopened.column_default("remove", "v", "", "");
    REQUIRE(reopened.report_json().find("Night") == std::string::npos);
  }
  {
    // Append: another table's rows after this table's; a formula can then use the whole.
    using namespace pluss::bi::editor;
    Project project(root / "combine.pbw");
    const auto refused = [&](auto&& change) { try { change(); } catch (const pluss::Error&) { return true; } return false; };
    project.import_csv("part_a.csv", "id,k,v\n1,a,10\n2,b,20\n");
    project.import_csv("part_b.csv", "id,k,v\n3,a,5\n");
    project.import_csv("odd.csv", "id,k\n9,z\n");
    project.import_csv("prices.csv", "k,price\na,2\nb,3\n");
    const auto total = [&] { return std::stod(JsonReader(project.report_json()).parse()->get("summary")->get("total")->scalar); };
    project.select_table("part_a");
    REQUIRE(refused([&] { project.append_table("odd"); }));        // it lacks a column
    REQUIRE(refused([&] { project.append_table("part_a"); }));     // itself
    project.append_table("part_b");
    project.page_command("bind", 0, {}, "k", "v");
    REQUIRE(total() == 35);
    project.page_command("bind", 0, {}, "k", "v");
    project.formula_column("worth", "data[v] * 2");
    project.page_command("bind", 0, {}, "k", "worth");
    REQUIRE(total() == 70);
    project.keep_table("kept");
    REQUIRE(refused([&] { project.keep_table("kept"); }));
    REQUIRE(refused([&] { project.remove_table("nobody"); }));
    project.remove_table("odd");                                  // a table nothing uses goes, with its stored copy
    REQUIRE(!std::filesystem::exists(root / "combine.pbw.assets" / "tables" / "odd.csv"));
    REQUIRE(refused([&] { project.remove_table("part_b"); }));    // a step of part_a appends it
    project.page_command("bind", 0, {}, "k", "worth");
    REQUIRE(total() == 70);   // the kept table starts from the rows as they were, with the new column
    project.select_table("part_a");
    project.save();
    Project reopened(root / "combine.pbw");
    reopened.select_table("part_a");
    reopened.page_command("bind", 0, {}, "k", "worth");
    REQUIRE(std::stod(JsonReader(reopened.report_json()).parse()->get("summary")->get("total")->scalar) == 70);
  }
  {
    // A ranked plot shows twenty categories unless asked for more; a line over ordered categories shows them all.
    using namespace pluss::bi::editor;
    Project project(root / "many.pbw");
    std::string many = "id,amount\n";
    for (int i = 10; i < 40; ++i) many += "m" + std::to_string(i) + "," + std::to_string(i) + "\n";
    project.import_csv("many.csv", many);
    const auto report = [&] { return JsonReader(project.report_json()).parse(); };
    project.page_command("bind", 0, {}, "id", "amount", {}, "column");
    REQUIRE(report()->get("summary")->get("shown")->scalar == "20");
    project.format_chart(0, R"({"limit":"25"})", {}, {});
    REQUIRE(report()->get("summary")->get("shown")->scalar == "25");
    project.format_chart(0, R"({})", {}, {});
    project.page_command("bind", 0, {}, "id", "amount", {}, "line");
    REQUIRE(report()->get("summary")->get("shown")->scalar == "30");
  }
  {
    // Counting text: a KPI and a plot count the distinct values of a text column, a plot can show its first categories,
    // a formula joins texts, and a text that is not a number can be read as missing.
    using namespace pluss::bi::editor;
    Project project(root / "counting.pbw");
    project.import_csv("orders.csv", "order,region,first,last,code\nA1,East,Ann,Lee,7\nA1,East,Bo,Ray,x\nA2,West,Cy,Wu,9\nA3,West,Di,Xu,3\n");
    const auto report = [&] { return JsonReader(project.report_json()).parse(); };
    project.page_command("bind", 0, {}, {}, "order", {}, "kpi");
    REQUIRE(report()->get("summary")->get("card")->scalar == "true");   // text is counted by distinct values
    project.format_chart(0, R"({"kpiAggregate":"count"})", {}, {});
    project.page_command("bind", 0, {}, "region", "order", {}, "column");
    REQUIRE(report()->get("summary")->get("rows")->scalar == "4");
    project.format_chart(0, R"({"order":"largest","limit":"1"})", {}, {});
    REQUIRE(report()->get("summary")->get("shown")->scalar == "1");   // of the 2 categories
    project.formula_column("who", "CONCAT(CONCAT(data[first], ' '), data[last])");
    project.page_command("bind", 0, {}, "who", "order", {}, "column");
    REQUIRE(report()->get("summary")->get("rows")->scalar == "4");
    const auto refused = [&](auto&& change) { try { change(); } catch (const pluss::Error&) { return true; } return false; };
    REQUIRE(refused([&] { project.formula_column("bad", "CONCAT(LEN(data[first]), 'x')"); }));   // numbers are not text
    REQUIRE(refused([&] { project.operation("to_number", {"code", "n"}); }));
    project.operation("to_number", {"code", "n", "Make missing"});
    // A file that is not UTF-8 is read as Windows-1252, so its accents survive.
    project.import_csv("latin.csv", std::string("name,n\nMU\xd1OZ,1\nJos\xe9,2\n"));
    project.select_table("latin");
    REQUIRE(project.grid_json(0, 4).find("MU\xc3\x91OZ") != std::string::npos);
    REQUIRE(project.grid_json(0, 4).find("Jos\xc3\xa9") != std::string::npos);
    // A web address must be https, public, and name a csv or xlsx file: nothing is fetched otherwise.
    for (const auto* address : {"http://example.com/a.csv", "https://localhost/a.csv", "https://192.168.1.5/a.csv", "https://user@example.com/a.csv",
                                "https://example.com/a.txt", "https://intranet/a.csv"})
      REQUIRE(refused([&] { (void)Project::fetch_web(address, 1000); }));
  }
  {
    // A SQL dump, plain or compressed: its tables are listed, each chosen one becomes a table, and what the dump escapes is undone.
    using namespace pluss::bi::editor;
    const std::string dump =
        "-- a dump\n/*!40101 SET NAMES utf8 */;\nCREATE TABLE `people` (\n  `id` int NOT NULL,\n  `name` varchar(40) DEFAULT NULL,\n  `score` decimal(8,2) DEFAULT NULL,\n  PRIMARY KEY (`id`),\n  KEY `by_name` (`name`)\n) ENGINE=InnoDB;\n"
        "CREATE TABLE `empty` (`x` int);\nLOCK TABLES `people` WRITE;\n"
        "INSERT INTO `people` VALUES (1,'O\\'Brien',-2.5),(2,'a,b',NULL),(3,'say \"hi\"',7);\n"
        "INSERT INTO `people` VALUES (4,'it''s',1.25),(5,'two\\nlines',0);\nUNLOCK TABLES;\n";
    const auto listing = JsonReader(Project::sql_tables_json(dump)).parse();
    REQUIRE(listing->get("tables")->array.size() == 2);
    REQUIRE(listing->get("tables")->array.at(0).get("name")->scalar == "people");
    REQUIRE(listing->get("tables")->array.at(0).get("rows")->scalar == "5");
    REQUIRE(listing->get("tables")->array.at(0).get("columns")->scalar == "3");
    REQUIRE(listing->get("tables")->array.at(1).get("rows")->scalar == "0");
    const auto csv = pluss::loader::sql_dump_csv(dump, "people");
    REQUIRE(csv == "id,name,score\n1,O'Brien,-2.5\n2,\"a,b\",\n3,\"say \"\"hi\"\"\",7\n4,it's,1.25\n5,\"two\nlines\",0\n");
    for (const std::size_t threads : {std::size_t{1}, std::size_t{4}})
      REQUIRE(pluss::loader::sql_dump_csv(dump, "people", {.threads = threads}) == csv);   // the same text however many threads read it
    Project project(root / "dump.pbw");
    project.import_sql(dump, "people", Project::CsvImport{});
    REQUIRE(JsonReader(project.state_json()).parse()->get("tables")->array.size() == 1);
    REQUIRE(std::stoi(JsonReader(project.grid_json(0, 8)).parse()->get("totalRows")->scalar) == 5);
    {
      // NA is a value in a dump (North America); only NULL is missing, so the text stays and the NULL is the one gap.
      const std::string zones =
          "CREATE TABLE `zones` (`market` varchar(20),`region` varchar(10));\nINSERT INTO `zones` VALUES ('USA','NA'),('Japan',NULL),('India','APAC');\n";
      project.import_sql(zones, "zones", Project::CsvImport{});
      const auto grid = project.grid_json(0, 8);
      REQUIRE(grid.find("\"NA\"") != std::string::npos);
      const auto quality = JsonReader(project.quality_json(true)).parse();
      std::size_t gaps = 0;
      for (const auto& column : quality->get("columns")->array) gaps += std::stoull(column.get("null")->scalar);
      REQUIRE(gaps == 1);
    }
    const auto refused = [&](auto&& change) { try { change(); } catch (const pluss::Error&) { return true; } return false; };
    REQUIRE(refused([&] { (void)pluss::loader::sql_dump_csv(dump, "nothing"); }));
    REQUIRE(refused([&] { (void)pluss::loader::sql_dump_csv("CREATE TABLE `t` (`a` int,`b` int);\nINSERT INTO `t` VALUES (1,2),(3);\n", "t"); }));
    REQUIRE(refused([&] { (void)pluss::loader::sql_dump_tables("SELECT 1;"); }));
    {
      // A bad row among many statements read side by side is reported as the dump's own error, not as a pool failure.
      std::string big = "CREATE TABLE `t` (`a` int,`b` int);\n";
      for (int statement = 0; statement < 40; ++statement) {
        big += "INSERT INTO `t` VALUES ";
        for (int row = 0; row < 60000; ++row) big += std::string(row ? "," : "") + "(" + std::to_string(row) + ",1)";
        big += ";\n";
      }
      big += "INSERT INTO `t` VALUES (1,2,3);\n";
      try { (void)pluss::loader::sql_dump_csv(big, "t"); REQUIRE(false); }
      catch (const pluss::Error& e) { REQUIRE(e.message().rfind("A row of t has 3 values for 2 columns", 0) == 0); }
    }
    // A compressed file is read as what it holds, and keeps no .gz in its name; damaged or oversized ones are refused.
    std::string packed;
    {
      z_stream stream{};
      REQUIRE(deflateInit2(&stream, Z_DEFAULT_COMPRESSION, Z_DEFLATED, 15 + 16, 8, Z_DEFAULT_STRATEGY) == Z_OK);
      std::string block(dump.size() + 64, '\0');
      stream.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(dump.data()));
      stream.avail_in = static_cast<uInt>(dump.size());
      stream.next_out = reinterpret_cast<Bytef*>(block.data());
      stream.avail_out = static_cast<uInt>(block.size());
      REQUIRE(deflate(&stream, Z_FINISH) == Z_STREAM_END);
      packed.assign(block.data(), stream.total_out);
      deflateEnd(&stream);
    }
    const auto plain = Project::unpack("backup.sql.gz", packed, dump.size());
    REQUIRE(plain.name == "backup.sql");
    REQUIRE(plain.bytes == dump);
    REQUIRE(Project::unpack("backup.sql", dump, 10).bytes == dump);   // not compressed: passed on as it is, whatever the limit
    REQUIRE(refused([&] { (void)Project::unpack("backup.sql.gz", packed, dump.size() - 1); }));
    REQUIRE(refused([&] { (void)Project::unpack("backup.sql.gz", packed.substr(0, packed.size() / 2), 1 << 20); }));
    REQUIRE(EditorPolicy::import_kind("A.CSV.gz") == EditorPolicy::ImportKind::Csv);
    REQUIRE(EditorPolicy::import_kind("book.xlsx") == EditorPolicy::ImportKind::Excel);
    REQUIRE(EditorPolicy::import_kind("x.sql.gz") == EditorPolicy::ImportKind::SqlDump);
    REQUIRE(EditorPolicy::import_kind("x.txt") == EditorPolicy::ImportKind::Unknown);
    REQUIRE(EditorPolicy::import_kind("x.gz") == EditorPolicy::ImportKind::Unknown);
  }
  {
    // Grouping by a date column costs the rows, not their square: 300,000 rows over nine days finish at once.
    using namespace pluss::bi::editor;
    Project project(root / "bydate.pbw");
    std::string csv = "day,units\n";
    for (int i = 0; i < 300000; ++i) csv += "2024-01-0" + std::string(1, static_cast<char>('1' + i % 9)) + "," + std::to_string(i % 7) + "\n";
    project.import_csv("big.csv", csv);
    project.operation("group_share", {"day", "units", "share"});
    REQUIRE(std::stoi(JsonReader(project.grid_json(0, 4)).parse()->get("totalRows")->scalar) == 300000);
  }
  {
    // A join on two columns matches a row only where both agree.
    using namespace pluss::bi::editor;
    Project project(root / "pairs.pbw");
    project.import_csv("prices.csv", "item,year,price\nbolt,2022,1\nbolt,2023,2\nnut,2022,3\n");
    project.import_csv("sales.csv", "item,year,units\nbolt,2022,10\nbolt,2023,20\nnut,2023,30\n");
    project.select_table("sales");
    const auto audit = JsonReader(project.inspect_join_json("prices", {{"item", "item"}, {"year", "year"}})).parse();
    REQUIRE(audit->get("leftOrphans")->scalar == "1");   // nut in 2023 has no price
    project.join_table("priced", "prices", {{"item", "item"}, {"year", "year"}}, "left");
    REQUIRE(std::stoi(JsonReader(project.grid_json(0, 8)).parse()->get("totalRows")->scalar) == 3);   // one row each: no row is repeated
    const auto grid = project.grid_json(0, 8);
    REQUIRE(grid.find("\"1\"") != std::string::npos);
    REQUIRE(grid.find("\"2\"") != std::string::npos);
    const auto refused = [&](auto&& change) { try { change(); } catch (const pluss::Error&) { return true; } return false; };
    REQUIRE(refused([&] { project.join_table("none", "prices", Project::KeyPairs{}, "left"); }));
  }
  {
    // Convert to text takes any column: a date becomes ISO text, text stays as it is, numbers are written out.
    using namespace pluss::bi::editor;
    Project project(root / "totext.pbw");
    project.import_csv("days.csv", "day,name,n\n2024-01-05,ann,7\n2024-02-09,bob,8\n");
    project.operation("to_text", {"day", "day_iso"});
    project.operation("to_text", {"name", "name_copy"});
    project.operation("to_text", {"n", "n_text"});
    const auto grid = project.grid_json(0, 4);
    REQUIRE(grid.find("2024-01-05") != std::string::npos);
    REQUIRE(grid.find("2024-02-09") != std::string::npos);
    REQUIRE(grid.find("\"bob\"") != std::string::npos);
    REQUIRE(grid.find("\"8\"") != std::string::npos);
  }
  {
    // Join two columns as text: a first and a last name become a full name; a number is written out; an empty separator joins them tight.
    using namespace pluss::bi::editor;
    Project project(root / "jointext.pbw");
    project.import_csv("people.csv", "first,last,age\nAda,Lovelace,36\nAlan,Turing,41\nGrace,,85\n");
    project.operation("join_text", {"first", "last", "full", " "});
    project.operation("join_text", {"last", "age", "tag", ""});
    const auto grid = project.grid_json(0, 4);
    REQUIRE(grid.find("Ada Lovelace") != std::string::npos);
    REQUIRE(grid.find("Alan Turing") != std::string::npos);
    REQUIRE(grid.find("Turing41") != std::string::npos);
    REQUIRE(grid.find("Grace ") == std::string::npos);   // a missing last name leaves the whole row missing
    const auto refused = [&](auto&& change) { try { change(); } catch (const pluss::Error&) { return true; } return false; };
    REQUIRE(refused([&] { project.operation("join_text", {"first", "last", "full", "-"}); }));   // the name is taken
  }
  {
    // Breakdowns: a tree opens a number into its parts by the plot's levels, key influencers rank the column values that move it,
    // and a question that names columns becomes the plot that answers it.
    using namespace pluss::bi::editor;
    Project project(root / "breakdown.pbw");
    std::string csv = "region,segment,amount,year\n";
    for (int row = 0; row < 240; ++row)
      csv += std::string(row % 2 ? "East" : "West") + "," + (row % 3 ? "Retail" : "Online") + "," + std::to_string((row % 2 ? 100 : 10) + row % 5) + "," + std::to_string(2020 + row % 3) + "\n";
    project.import_csv("shop.csv", csv);
    const auto refused = [&](auto&& change) { try { change(); } catch (const pluss::Error&) { return true; } return false; };
    project.page_command("bind", 0, {}, "region", "amount", {}, "tree");
    project.set_levels(0, 0, {"region", "segment"});
    auto text = project.report_json();
    REQUIRE(text.find("\"tree\":{") != std::string::npos);
    REQUIRE(text.find("\"label\":\"East\"") != std::string::npos);
    REQUIRE(text.find("\"label\":\"Retail\"") != std::string::npos);   // the second level opens under each region
    REQUIRE(text.find("\"levels\":[\"region\",\"segment\"]") != std::string::npos);
    REQUIRE(text.find("\"error\"") == std::string::npos);
    // The shared file draws the same tree, second level included.
    project.share_html(root / "breakdown.dashboard.html");
    {
      std::ifstream shared(root / "breakdown.dashboard.html");
      const std::string file((std::istreambuf_iterator<char>(shared)), std::istreambuf_iterator<char>());
      REQUIRE(file.find("\"levels\":[\"region\",\"segment\"]") != std::string::npos);
      REQUIRE(file.find("\"label\":\"Retail\"") != std::string::npos);
    }
    project.page_command("bind", 0, {}, "region", "amount", {}, "influencers");
    text = project.report_json();
    REQUIRE(text.find("\"influencers\":{") != std::string::npos);
    const auto region_at = text.find("\"column\":\"region\""), segment_at = text.find("\"column\":\"segment\"");
    REQUIRE(region_at != std::string::npos);
    REQUIRE((segment_at == std::string::npos || region_at < segment_at));   // the region moves the amount far more than the segment does
    REQUIRE(text.find("\"higher\":true") != std::string::npos);
    REQUIRE(refused([&] { project.ask(0, "hello there"); }));   // no column is named
    REQUIRE(refused([&] { project.ask(0, "total by region"); }));   // no number is named
    project.ask(0, "top 1 region by amount");
    text = project.report_json();
    REQUIRE(text.find("Top 1: Sum of amount by region") != std::string::npos);
    project.slicer("add", 0, "year");   // a range slicer on the column a plot reads as categories
    project.ask(0, "total amount by year");   // a numeric column can be the groups
    text = project.report_json();
    REQUIRE(text.find("Sum of amount by year") != std::string::npos);
    REQUIRE(text.find("\"year\":{\"min\":\"2020\",\"max\":\"2022\"}") != std::string::npos);   // the slicer still reads the numbers
    project.slicer("set", 0, "year", "2021/2021");
    REQUIRE(project.report_json().find("\"error\"") == std::string::npos);
    project.ask(0, "how many rows by segment as a pie");
    REQUIRE(project.report_json().find("Count of segment by segment") != std::string::npos);
  }
  {
    // Reading options: a semicolon file with decimal commas and its own missing-value text.
    using namespace pluss::bi::editor;
    Project project(root / "reading.pbw");
    Project::CsvImport options;
    options.delimiter = ';';
    options.decimal = ',';
    options.missing = {"n/a"};
    project.import_csv("eu.csv", "city;amount\nAccra;1,5\nTema;n/a\nTamale;2,5\n", options);
    REQUIRE(project.relations_json().find("\"name\":\"eu\",\"rows\":3") != std::string::npos);
    const auto refused = [&](auto&& change) { try { change(); } catch (const pluss::Error&) { return true; } return false; };
    options.decimal = ';';
    REQUIRE(refused([&] { project.import_csv("bad.csv", "a,b\n1,2\n", options); }));
  }
  {
    // Parameters a reader can move, numbers that follow them, a gauge, the period before, a ratio, named ranges, a heading and buttons.
    using namespace pluss::bi::editor;
    Project project(root / "moving.pbw");
    project.import_csv("shop.csv", "region,month,amount,cost,units\nEast,1,100,40,10\nEast,2,150,60,12\nWest,1,80,30,8\nWest,2,120,50,6\n");
    const auto report = [&] { return JsonReader(project.report_json()).parse(); };
    const auto refused = [&](auto&& change) { try { change(); } catch (const pluss::Error&) { return true; } return false; };
    project.page_command("bind", 0, {}, "region", "amount", {}, "column");
    // A choice parameter sets the value of the plot; a number is kept inside its range.
    project.define_parameter("Metric", "choice", "amount, cost", {}, {}, {}, {});
    project.define_parameter("Uplift", "number", {}, "0.5", "2", "0.1", "1");
    REQUIRE(refused([&] { project.define_parameter("Bad", "choice", "only", {}, {}, {}, {}); }));
    REQUIRE(refused([&] { project.parameter("set", "Uplift", "3"); }));
    REQUIRE(refused([&] { project.parameter("set", "Metric", "units2"); }));
    project.bind_parameter(0, "Metric", "measure");
    project.parameter("set", "Metric", "cost");
    REQUIRE(report()->get("report")->get("pages")->array.at(0).get("visuals")->array.at(0).get("measure")->scalar == "cost");
    REQUIRE(report()->get("summary")->get("total")->scalar.substr(0, 3) == "180");   // 40+60+30+50
    // A multiplier may name a parameter, and a divisor turns the plot into a ratio.
    project.page_command("bind", 0, {}, "region", "amount", {}, "column");
    project.format_chart(0, R"({"scale":"@Uplift"})", {}, {});
    project.parameter("set", "Uplift", "2");
    REQUIRE(report()->get("summary")->get("total")->scalar.substr(0, 3) == "900");   // 450 doubled
    project.format_chart(0, R"({"divideBy":"units"})", {}, {});
    project.format_chart(0, R"({"scale":"@Missing"})", {}, {});
    REQUIRE(report()->get("error") != nullptr);   // a parameter that does not exist is named in the error
    project.format_chart(0, R"({"scale":"@Uplift","divideBy":""})", {}, {});
    // A plot can draw the same number for the period before as a line, named in the legend (month 2 against month 1).
    project.page_command("bind", 0, {}, "region", "amount", {}, "line");
    project.format_chart(0, R"({"comparePeriod":"month","compareName":"Earlier","showLegend":"true"})", {}, {});
    REQUIRE(report()->get("error") == nullptr);
    REQUIRE(report()->get("summary")->get("svg")->scalar.find("Earlier") != std::string::npos);
    // Beside an area the earlier period is an area in its own colour, and the value labels reach it too.
    project.page_command("bind", 0, {}, "region", "amount", {}, "area");
    project.format_chart(0, R"({"comparePeriod":"month","compareName":"Earlier","compareColour":"#c0509a","markLabels":"outside","showLegend":"true"})", {}, {});
    REQUIRE(report()->get("error") == nullptr);
    REQUIRE(report()->get("summary")->get("svg")->scalar.find("Earlier") != std::string::npos);
    const auto sloped = report()->get("summary")->get("svg")->scalar;
    project.format_chart(0, R"({"areaSteps":"true","areaDots":"true"})", {}, {});
    REQUIRE(report()->get("error") == nullptr);
    REQUIRE(report()->get("summary")->get("svg")->scalar != sloped);   // steps and dots change the picture
    project.format_chart(0, R"({"markLabels":"none","areaSteps":"false","areaDots":"false"})", {}, {});
    project.page_command("bind", 0, {}, "region", "amount", {}, "line");
    project.format_chart(0, R"({"comparePeriod":""})", {}, {});
    REQUIRE(report()->get("summary")->get("svg")->scalar.find("Earlier") == std::string::npos);
    // A card shows a gauge, and compares the latest period with the one before.
    project.page_command("bind", 0, {}, {}, "amount", {}, "kpi");
    project.format_chart(0, R"({"kpiDisplay":"gauge","gaugeMax":"1000","kpiTarget":"300"})", {}, {});
    REQUIRE(report()->get("summary")->get("svg")->scalar.find("<path") != std::string::npos);
    project.format_chart(0, R"({"kpiDisplay":"number","kpiTarget":"","kpiCompare":"previous","kpiPeriod":"month"})", {}, {});
    const auto card = report()->get("summary")->get("svg")->scalar;
    REQUIRE(card.find("in 1") != std::string::npos);   // the month before the latest
    // The headline takes a colour, and a trend of the periods can sit behind it.
    project.format_chart(0, R"({"kpiCompare":"previous","kpiPeriod":"month","kpiInk":"#c00000","kpiTrend":"true"})", {}, {});
    const auto trended = report()->get("summary")->get("svg")->scalar;
    REQUIRE(trended.find("fill=\"#c00000\"") != std::string::npos);
    REQUIRE(trended.find("fill-opacity") != std::string::npos);   // the area under the two months
    REQUIRE(card.find("fill-opacity") == std::string::npos);
    // A unit is written after the headline and after the change under it.
    project.format_chart(0, R"({"kpiCompare":"previous","kpiPeriod":"month","kpiUnit":" pcs"})", {}, {});
    const auto united = report()->get("summary")->get("svg")->scalar;
    REQUIRE(united.find(" pcs") != std::string::npos);
    // A card's coloured edge can sit on its left side instead of its top.
    project.format_chart(0, R"({"cardEdge":"true","cardEdgeColour":"#d63b3b","cardEdgeSide":"left"})", {}, {});
    project.share_html(root / "edge-side.html");
    {
      std::ifstream shared(root / "edge-side.html");
      const std::string html((std::istreambuf_iterator<char>(shared)), std::istreambuf_iterator<char>());
      REQUIRE(html.find("\"edgeSide\":\"left\"") != std::string::npos);
    }
    // The edge can sit on any of the four sides; a card keeps a margin and can drop the line above its content.
    for (const char* side : {"right", "bottom"}) {
      project.format_chart(0, std::string(R"({"cardEdge":"true","cardEdgeSide":")") + side + R"(","cardMargin":"8","cardRule":"false"})", {}, {});
      project.share_html(root / "edge-side.html");
      std::ifstream shared(root / "edge-side.html");
      const std::string html((std::istreambuf_iterator<char>(shared)), std::istreambuf_iterator<char>());
      REQUIRE(html.find(std::string("\"edgeSide\":\"") + side + "\"") != std::string::npos);
    }
    REQUIRE(refused([&] { project.format_chart(0, R"({"cardEdge":"true","cardEdgeSide":"middle"})", {}, {}); }));
    project.format_chart(0, R"({"cardEdge":"false","cardEdgeSide":"top","cardMargin":"4","cardRule":"true"})", {}, {});
    // The trend follows any comparison, and can be drawn as bars with the last period solid.
    project.format_chart(0, R"({"kpiCompare":"target","kpiTarget":"1","kpiPeriod":"month","kpiTrend":"true"})", {}, {});
    REQUIRE(report()->get("summary")->get("svg")->scalar.find("data-content=\"trend\"") != std::string::npos);
    project.format_chart(0, R"({"kpiCompare":"target","kpiTarget":"1","kpiPeriod":"month","kpiTrend":"true","kpiTrendStyle":"bars"})", {}, {});
    REQUIRE(report()->get("summary")->get("svg")->scalar.find("fill-opacity=\"0.45\"") != std::string::npos);
    project.format_chart(0, R"({"kpiCompare":"previous","kpiPeriod":"month","kpiTrend":"false","kpiTrendStyle":"line"})", {}, {});
    // A unit before the number stands in front of the headline.
    project.format_chart(0, R"({"kpiCompare":"previous","kpiPeriod":"month","kpiUnit":"","kpiPrefix":"$$"})", {}, {});
    REQUIRE(report()->get("summary")->get("svg")->scalar.find("$$") != std::string::npos);
    project.format_chart(0, R"({"kpiCompare":"previous","kpiPeriod":"month","kpiPrefix":""})", {}, {});
    // The comparison of a card can follow a choice parameter, so one switch moves it between the target and the period before.
    project.define_parameter("Basis", "choice", "target, previous", {}, {}, {}, "previous");
    project.format_chart(0, R"({"kpiCompare":"@Basis","kpiPeriod":"month","kpiUnit":""})", {}, {});
    REQUIRE(report()->get("summary")->get("svg")->scalar.find("in 1") != std::string::npos);   // read as the period before
    project.parameter("set", "Basis", "target");
    REQUIRE(report()->get("summary")->get("svg")->scalar.find("in 1") == std::string::npos);   // read as the target
    project.format_chart(0, R"({"kpiCompare":"target","kpiPeriod":"","kpiUnit":""})", {}, {});
    // The benchmark of a card can be a column's total over the rows the page shows, so it follows the filters like the headline.
    project.format_chart(0, R"({"kpiCompare":"column","kpiBenchmarkColumn":"amount","kpiBenchmark":"BM","kpiTarget":""})", {}, {});
    REQUIRE(report()->get("error") == nullptr);
    {
      const auto benchmarked = report()->get("summary")->get("svg")->scalar;
      REQUIRE(benchmarked.find("BM:") != std::string::npos);
      REQUIRE(benchmarked.find("0.00%") != std::string::npos);   // the same column: no change from its own benchmark
    }
    project.format_chart(0, R"({"kpiCompare":"column","kpiBenchmarkColumn":""})", {}, {});
    REQUIRE(report()->get("error") != nullptr);   // a benchmark column must be named
    project.format_chart(0, R"({"kpiCompare":"target","kpiBenchmarkColumn":"","kpiBenchmark":""})", {}, {});
    // A card can read as a percent with the decimals chosen, whatever the column's own format is.
    project.format_chart(0, R"({"kpiStyle":"percent","kpiPlaces":"2","kpiScale":"1"})", {}, {});
    {
      const auto shown = report()->get("summary")->get("svg")->scalar;
      REQUIRE(shown.find("%") != std::string::npos);
    }
    {
      // The shared file keeps the card's own style, so a ratio reads as a percent there too.
      project.share_html(root / "ratio.dashboard.html");
      std::ifstream in(root / "ratio.dashboard.html");
      const std::string file((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
      REQUIRE(file.find("\"style\":\"percent\"") != std::string::npos);
      // The file carries the editor's own canvas (its layout, styles and each page's view), so a reader sees the page as the editor drew it.
      REQUIRE(file.find("\"canvas\":{") != std::string::npos);
      REQUIRE(file.find("id=\"viewer-css\"") != std::string::npos);
      REQUIRE(file.find("\"view\":{") != std::string::npos);
      // A card for the reader's choices is drawn by the same code as the editor's card.
      const auto card = pluss::bi::editor::engine::draw_card_request(R"({"value":"0.4","target":"0.3","better":"higher","benchmark":"BM","label":"Margin","format":{"style":"percent","decimals":"2"}})");
      REQUIRE(card.find("<svg") == 0);
      REQUIRE(card.find("BM: 30.00%") != std::string::npos);
      REQUIRE(card.find(">Margin<") != std::string::npos);
      REQUIRE(pluss::bi::editor::engine::draw_card_request("[1]").front() == '\x01');
    }
    project.format_chart(0, R"({"kpiStyle":"column","kpiPlaces":""})", {}, {});
    // A card can write its comparison as "BM: target | change %", the name chosen.
    project.format_chart(0, R"({"kpiTarget":"300","kpiBenchmark":"BM"})", {}, {});
    REQUIRE(report()->get("error") == nullptr);
    REQUIRE(report()->get("summary")->get("svg")->scalar.find("BM: ") != std::string::npos);
    project.format_chart(0, R"({"kpiTarget":"","kpiBenchmark":""})", {}, {});
    // A card can carry its own name and a badge, with its lines starting at the left edge.
    project.format_chart(0, R"({"kpiLabel":"Sales","kpiIcon":"currency","kpiAlign":"left"})", {}, {});
    {
      const auto named = report()->get("summary")->get("svg")->scalar;
      REQUIRE(named.find(">Sales<") != std::string::npos);
      REQUIRE(named.find("<circle") != std::string::npos);
      REQUIRE(named.find("text-anchor=\"start\"") != std::string::npos);
    }
    project.format_chart(0, R"({"kpiLabel":"","kpiIcon":"none","kpiAlign":"centre"})", {}, {});
    // A card can name the leader: the region with the largest amount (East, 250 against 200).
    project.format_chart(0, R"({"kpiTop":"region"})", {}, {});
    const auto leader = report()->get("summary")->get("svg")->scalar;
    REQUIRE(leader.find(">East<") != std::string::npos && leader.find(">West<") == std::string::npos);
    project.format_chart(0, R"({})", {}, {});
    // Named ranges for a column of numbers; an uneven list is refused.
    project.operation("bucketize", {"amount", "size", "0,100,200", "Small, Large"});
    REQUIRE(refused([&] { project.operation("bucketize", {"amount", "size2", "0,100,200", "Only"}); }));
    // A heading and buttons.
    project.page_command("add", 0, {}, {}, {}, {}, {});
    project.page_heading(0, "Region {region}");
    project.page_link(0, "add", "Next", "Page 2", "region");
    REQUIRE(refused([&] { project.page_link(0, "add", "Next", "Page 2", {}); }));
    REQUIRE(refused([&] { project.page_link(0, "add", "Nowhere", "Nope", {}); }));
    // A button may wear an icon from the list; an unknown icon, or an icon with no name, is refused.
    REQUIRE(refused([&] { project.page_link(0, "add", "Look", "Page 2", {}, "sparkle"); }));
    REQUIRE(refused([&] { project.page_link(0, "add", "", "Page 2", "region", "globe"); }));
    project.page_link(0, "add", "World", "Page 2", {}, "globe");
    REQUIRE(report()->get("report")->get("pages")->array.at(0).get("links")->array.at(1).get("icon")->scalar == "globe");
    project.page_link(0, "remove", "World", "Page 2", {});
    project.page_command("rename", 1, "Detail", {}, {}, {}, {}, 0);
    REQUIRE(report()->get("report")->get("pages")->array.at(0).get("links")->array.at(0).get("target")->scalar == "Detail");
    project.save();
    Project reopened(root / "moving.pbw");
    const auto kept = JsonReader(reopened.report_json()).parse();
    REQUIRE(kept->get("report")->get("parameters")->get("Uplift")->scalar == "2");
    REQUIRE(kept->get("report")->get("parameterSpecs")->get("Metric")->get("kind")->scalar == "choice");
    REQUIRE(kept->get("report")->get("pages")->array.at(0).get("heading")->scalar == "Region {region}");
    REQUIRE(kept->get("report")->get("pages")->array.at(0).get("links")->array.size() == 1);
    reopened.page_command("remove", 1, {}, {}, {}, {}, {});
    REQUIRE(JsonReader(reopened.report_json()).parse()->get("report")->get("pages")->array.at(0).get("links")->array.empty());   // the button went with its page
  }
  {
    // A summary table, a map, a button that carries a column and a card that compares text periods.
    using namespace pluss::bi::editor;
    Project project(root / "summary.pbw");
    project.import_csv("trade.csv", "country,period,sales,returns,units\nCanada,2022-01,100,5,10\nCanada,2022-02,150,3,12\nFrance,2022-01,80,8,8\nFrance,2022-02,120,6,6\n");
    const auto report = [&] { return JsonReader(project.report_json()).parse(); };
    const auto refused = [&](auto&& change) { try { change(); } catch (const pluss::Error&) { return true; } return false; };
    project.page_command("bind", 0, {}, {}, "sales", {}, "table");
    project.format_chart(0, R"({"tableGroup":"country","tableColumns":"sales\u001fperiod","tableRatioOf":"returns","tableRatioBy":"units","tableRatioName":"Return %","tableRatioPercent":"true"})", {}, {});
    const auto shown = report();
    const auto table = shown->get("summary")->get("table");
    REQUIRE(table->get("rows")->array.size() == 2);                       // one row for each country
    REQUIRE(table->get("columns")->array.size() == 4);                    // the country, a total, a count of periods, the ratio
    REQUIRE(table->get("rows")->array.at(0).array.at(1).scalar.substr(0, 3) == "250");   // Canada's sales
    // A ratio can divide by the total of every group (a share), and a table holds up to six ratios.
    project.format_chart(0, R"({"tableGroup":"country","tableColumns":"sales","tableRatioOf":"sales","tableRatioShare":"true","tableRatioName":"Share","tableRatioPercent":"true","tableRatioOf6":"returns","tableRatioBy6":"units","tableRatioName6":"Sixth","tableTotals":"sum"})", {}, {});
    {
      const auto answer = report();
      const auto share = answer->get("summary")->get("table");
      REQUIRE(share->get("columns")->array.size() == 4);                  // the country, sales, the share, the sixth ratio
      REQUIRE(share->get("totals")->array.at(2).scalar.find("100") != std::string::npos);   // the shares of all groups make the whole
    }
    // The totals row can cover only the groups listed: with the top group alone, its share is the whole listed, not all of the data.
    project.format_chart(0, R"({"tableGroup":"country","tableColumns":"sales","tableRatioOf":"sales","tableRatioShare":"true","tableRatioName":"Share","tableRatioPercent":"true","tableTotals":"sum","tableSort":"sales","tableDescending":"true","tableLimit":"1","tableTotalShown":"true","cfRule3":"data bar","cfColumn3":"Share","cfRule4":"up and down arrows","cfColumn4":"sales"})", {}, {});
    {
      const auto answer = report();
      const auto top = answer->get("summary")->get("table");
      REQUIRE(top->get("rows")->array.size() == 1);
      const auto listed = top->get("totals")->array;
      REQUIRE(listed.at(1).scalar == top->get("rows")->array.at(0).array.at(1).scalar);   // the total of the listed rows is the row itself
      REQUIRE(listed.at(2).scalar == top->get("rows")->array.at(0).array.at(2).scalar);   // and so is its share
      REQUIRE(top->get("cf3") != nullptr);
      REQUIRE(top->get("cf4") != nullptr);
      REQUIRE(answer->get("summary")->get("fill")->scalar == "false");   // a table fills its card only when asked to
    }
    {
      // A shared file knows the totals row covers only the listed groups, so it still does after a slicer changes the rows.
      project.share_html(root / "shown.dashboard.html");
      std::ifstream file(root / "shown.dashboard.html", std::ios::binary);
      const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
      REQUIRE(text.find("\"totalShown\":true") != std::string::npos);
    }
    project.format_chart(0, R"({"tableGroup":"country","tableColumns":"sales","tableFill":"true"})", {}, {});
    {
      const auto answer = report();
      REQUIRE(answer->get("summary")->get("fill")->scalar == "true");
    }
    // Each row can open into the rows of a second column, counted in the same columns: Canada has two periods, France two.
    project.format_chart(0, R"({"tableGroup":"country","tableColumns":"sales\u001fperiod","tableRatioOf":"returns","tableRatioBy":"units","tableRatioName":"Return %","tableRatioPercent":"true","tableGroup2":"period"})", {}, {});
    {
      const auto document = report();
      const auto opened = document->get("summary")->get("table");
      const auto& children = opened->get("children")->array;
      REQUIRE(children.size() == 2);
      REQUIRE(children.at(0).array.size() == 2);                                       // Canada: 2022-01 and 2022-02
      REQUIRE(children.at(0).array.at(0).array.at(0).scalar == "2022-01");
      REQUIRE(children.at(0).array.at(0).array.at(1).scalar.substr(0, 3) == "100");   // its sales that period
    }
    project.format_chart(0, R"({"tableGroup":"country","tableColumns":"sales\u001fperiod","tableRatioOf":"returns","tableRatioBy":"units","tableRatioName":"Return %","tableRatioPercent":"true","tableGroup2":"country"})", {}, {});   // the detail column must differ from the rows
    REQUIRE(report()->get("error") != nullptr);
    project.format_chart(0, R"({"tableGroup":"country","tableColumns":"sales\u001fperiod","tableRatioOf":"returns","tableRatioBy":"units","tableRatioName":"Return %","tableRatioPercent":"true","tableGroup2":""})", {}, {});
    // The table can show its totals in thousands with no letter: Canada's 250 reads 0.250.
    project.format_chart(0, R"({"tableGroup":"country","tableColumns":"sales\u001fperiod","tableRatioOf":"returns","tableRatioBy":"units","tableRatioName":"Return %","tableRatioPercent":"true","tableUnit":"thousands"})", {}, {});
    {
      const auto document = report();
      REQUIRE(document->get("summary")->get("table")->get("rows")->array.at(0).array.at(1).scalar == "0.250");   // three decimals, as for a ratio
    }
    project.format_chart(0, R"({"tableGroup":"country","tableColumns":"sales\u001fperiod","tableRatioOf":"returns","tableRatioBy":"units","tableRatioName":"Return %","tableRatioPercent":"true","tableUnit":"none"})", {}, {});
    // A table that reads the change of each total since the earlier period is shown as it is, and sharing the project works.
    project.format_chart(0, R"({"tableGroup":"country","tableColumns":"sales\u001fperiod","tableRatioOf":"returns","tableRatioBy":"units","tableRatioName":"Return %","tableRatioPercent":"true","tablePercent":"true","tablePeriod":"period","tableBenchmark":"Before"})", {}, {});
    project.share_html(root / "change.dashboard.html");
    REQUIRE(std::filesystem::exists(root / "change.dashboard.html"));
    {
      // The file keeps the period column and the look of the table, so a reader's filters rebuild the changes in the browser.
      std::ifstream in(root / "change.dashboard.html");
      const std::string file((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
      REQUIRE(file.find("\"period\":\"period\"") != std::string::npos);
      REQUIRE(file.find("\"kind\":\"percent\"") != std::string::npos);
    }
    project.format_chart(0, R"({"tableGroup":"country","tableColumns":"sales\u001fperiod","tableRatioOf":"returns","tableRatioBy":"units","tableRatioName":"Return %","tableRatioPercent":"true","tablePercent":"false"})", {}, {});
    // A bubble chart with one bubble for each country: its X is a ratio of two totals, its size a total.
    project.page_command("bind", 0, {}, "returns", "sales", {}, "bubble", 0, "units");
    project.format_chart(0, R"({"pointGroup":"country","pointXBy":"units","pointYBy":"units"})", {}, {});
    {
      const auto bubbles = report();
      if (const auto failure = bubbles->get("error")) throw std::runtime_error(failure->scalar);
      REQUIRE(bubbles->get("summary")->get("categories")->scalar == "2");   // Canada and France
    }
    project.page_command("bind", 0, {}, {}, "sales", {}, "table");
    // A pie whose slices are columns: one slice for each.
    project.page_command("bind", 0, {}, "country", "sales", {}, "pie");
    project.format_chart(0, R"({"sliceColumns":"returns\u001funits"})", {}, {});
    {
      const auto slices = report();
      if (const auto failure = slices->get("error")) throw std::runtime_error(failure->scalar);
      REQUIRE(slices->get("summary")->get("categories")->scalar == "2");
    }
    project.page_command("bind", 0, {}, {}, "sales", {}, "table");
    // A change column for each ratio: the ratio of the latest period less the ratio of the period before it, group by group.
    project.format_chart(0, R"({"tableGroup":"country","tableColumns":"sales","tableRatioOf":"returns","tableRatioBy":"units","tableRatioName":"Return %","tableRatioPercent":"true","tableDelta":"true","tablePeriod":"period"})", {}, {});
    {
      const auto changed = report();
      if (const auto failure = changed->get("error")) throw std::runtime_error(failure->scalar);
      const auto shown_table = changed->get("summary")->get("table");
      const auto columns = shown_table->get("columns");
      REQUIRE(columns->array.size() == 4);                                // the country, a total, the ratio and its change
      REQUIRE(columns->array.at(3).get("label")->scalar.find("Return %") != std::string::npos);
      const auto rows = shown_table->get("rows");
      REQUIRE(rows->array.at(0).array.at(2).scalar == "25.0%");           // Canada's latest period: 3 over 12
      REQUIRE(rows->array.at(0).array.at(3).scalar == "-25.0%");          // against 5 over 10 before it
      REQUIRE(rows->array.at(1).array.at(3).scalar == "0.0%");            // France returned the same share both periods
    }
    // A summed column can have its own percent change since the earlier period, with no ratio at all.
    project.format_chart(0, R"({"tableGroup":"country","tableColumns":"sales","tablePercent":"true","tablePeriod":"period","tableTotals":"sum"})", {}, {});
    {
      const auto percent = report();
      if (const auto failure = percent->get("error")) throw std::runtime_error(failure->scalar);
      const auto shown_table = percent->get("summary")->get("table");
      const auto columns = shown_table->get("columns");
      REQUIRE(columns->array.size() == 3);                                // the country, its total and the percent change
      REQUIRE(columns->array.at(2).get("label")->scalar.find("Chg %") != std::string::npos);
      const auto rows = shown_table->get("rows");
      REQUIRE(!rows->array.at(0).array.at(2).scalar.empty());
      REQUIRE(rows->array.at(0).array.at(2).scalar.find('%') == std::string::npos);   // a plain number, read as a percent by its name
      REQUIRE(shown_table->get("totals")->array.size() == 3);
    }
    // A table can show chosen columns in an order of its own.
    project.format_chart(0, R"({"tableGroup":"country","tableColumns":"sales","tableRatioOf":"returns","tableRatioBy":"units","tableRatioName":"Return %","tableDelta":"true","tablePeriod":"period","tableOrder":"country, Return %, sales"})", {}, {});
    {
      const auto ordered = report();
      if (const auto failure = ordered->get("error")) throw std::runtime_error(failure->scalar);
      const auto columns = ordered->get("summary")->get("table")->get("columns");
      REQUIRE(columns->array.size() == 3);
      REQUIRE(columns->array.at(1).get("name")->scalar == "Return %");
      REQUIRE(columns->array.at(2).get("name")->scalar == "sales");
    }
    project.format_chart(0, R"({"tableGroup":"country","tableColumns":"sales","tableRatioOf":"returns","tableRatioBy":"units","tableRatioName":"Return %","tableRatioPercent":"true","tableRatioPlaces":"3"})", {}, {});
    {
      const auto places = report();
      if (const auto failure = places->get("error")) throw std::runtime_error(failure->scalar);
      const auto got = places->get("summary")->get("table")->get("rows")->array.at(0).array.at(2).scalar;
      REQUIRE(got.back() == '%' && got.size() - got.find('.') == 5);   // three decimals and the percent sign
    }
    project.format_chart(0, R"({"tableGroup":"country","tableColumns":"sales","tableOrder":"nothing"})", {}, {});
    REQUIRE(report()->get("error") != nullptr);
    {
      project.format_chart(0, R"({"tableGroup":"country","tableColumns":"sales","tableRatioOf":"returns","tableRatioBy":"units","tableDelta":"true","tablePeriod":""})", {}, {});
      REQUIRE(report()->get("error") != nullptr);
      // The totals row gives the ratio of the totals, and the change of those, not a sum of the column.
      project.format_chart(0, R"({"tableGroup":"country","tableColumns":"sales","tableRatioOf":"returns","tableRatioBy":"units","tableRatioName":"Return %","tableRatioPercent":"true","tableDelta":"true","tablePeriod":"period","tableTotals":"sum"})", {}, {});
      const auto footed = report();
      if (const auto failure = footed->get("error")) throw std::runtime_error(failure->scalar);
      const auto footing = footed->get("summary")->get("table")->get("totals");
      REQUIRE(footing->array.at(2).scalar == "50.0%");     // 9 returns over 18 units in the latest period
      REQUIRE(footing->array.at(3).scalar == "-22.2%");    // against 13 over 18 before it   // a change needs its period column
    }
    project.format_chart(0, R"({"tableDelta":"false","tablePeriod":""})", {}, {});
    // A second and a third ratio each add a column of their own, with the numbers of their own two totals.
    project.format_chart(0, R"({"tableGroup":"country","tableColumns":"sales","tableRatioOf":"returns","tableRatioBy":"units","tableRatioName":"Return %","tableRatioPercent":"true","tableRatioOf2":"sales","tableRatioBy2":"units","tableRatioName2":"Per unit"})", {}, {});
    {
      const auto two = report();
      if (const auto failure = two->get("error")) throw std::runtime_error(failure->scalar);
      const auto columns = two->get("summary")->get("table")->get("columns");
      REQUIRE(columns->array.size() == 4);                                // the country, a total and two ratios
      REQUIRE(columns->array.at(3).get("name")->scalar == "Per unit");
      const auto rows = two->get("summary")->get("table")->get("rows");
      REQUIRE(rows->array.at(0).array.at(2).scalar == "36.4%");           // returns over units, as a percent
      REQUIRE(rows->array.at(0).array.at(3).scalar.substr(0, 5) == "11.36");   // sales over units
    }
    // Calculated columns are formulas over each group's totals; SUM of a column's total reads the total over every group.
    project.format_chart(0, R"({"tableGroup":"country","tableColumns":"sales","tableCalcs":"Net = data[sales] - data[returns]\nShare = data[sales] / SUM(data[sales]) : percent","tableTotals":"sum"})", {}, {});
    {
      const auto made = report();
      if (const auto failure = made->get("error")) throw std::runtime_error(failure->scalar);
      const auto table = made->get("summary")->get("table");
      REQUIRE(table->get("columns")->array.size() == 4);   // the country, the sales total and the two calculated columns
      REQUIRE(table->get("columns")->array.at(2).get("name")->scalar == "Net");
      REQUIRE(table->get("columns")->array.at(3).get("name")->scalar == "Share");
      REQUIRE(table->get("totals")->array.at(3).scalar == "100.0%");   // the groups together are the whole
    }
    // The totals of the rows shown: a ratio of those rows' totals, and a share as the part of the whole they hold.
    project.format_chart(0, R"({"tableGroup":"country","tableCalcs":"Per unit = data[sales] / data[units]\nShare = data[sales] / SUM(data[sales]) : percent","tableSort":"Share","tableDescending":"true","tableLimit":"2","tableTotals":"sum","tableTotalShown":"true"})", {}, {});
    {
      const auto made = report();
      if (const auto failure = made->get("error")) throw std::runtime_error(failure->scalar);
      REQUIRE(made->get("summary")->get("table")->get("totals")->array.size() == 3);
    }
    project.format_chart(0, R"({"tableGroup":"country","tableCalcs":"Bad = data[sales] ^ 2"})", {}, {});
    REQUIRE(report()->get("error") != nullptr);   // only totals, SUM, numbers and + - * / ( )
    project.format_chart(0, R"({"tableGroup":"country","tableCalcs":"Nothing = 2 + 2"})", {}, {});
    REQUIRE(report()->get("error") != nullptr);   // a formula must read a column
    project.format_chart(0, R"({"tableGroup":"country","tableColumns":"","tableRatioOf":"returns"})", {}, {});
    REQUIRE(report()->get("error") != nullptr);   // half a ratio is refused
    // A statement: lines are rows, the values of the group are columns, and the change compares the last two.
    project.format_chart(0, R"({"tableGroup":"period","tableLines":"Sales = data[sales]\nReturn % = data[returns] / data[units] : percent\nPer unit = data[sales] / data[units] : rate","tableChange":"true"})", {}, {});
    {
      if (const auto failure = report()->get("error")) throw std::runtime_error(failure->scalar);
      const auto shown_statement = report();   // the report owns what its parts point to
      const auto statement = shown_statement->get("summary")->get("table");
      REQUIRE(statement->get("columns")->array.size() == 5);              // the line, two periods, the change and its percent
      REQUIRE(statement->get("rows")->array.size() == 3);
      REQUIRE(statement->get("rows")->array.at(2).array.at(1).scalar == "10.000");              // a rate reads in plain decimals
      REQUIRE(statement->get("rows")->array.at(0).array.at(1).scalar.substr(0, 3) == "180");   // January: 100 + 80
      REQUIRE(statement->get("rows")->array.at(0).array.at(2).scalar.substr(0, 3) == "270");   // February: 150 + 120
      REQUIRE(statement->get("rows")->array.at(0).array.at(3).scalar.substr(0, 2) == "90");    // the change
      REQUIRE(statement->get("rows")->array.at(1).array.at(1).scalar == "72.2%");              // (5 + 8) / (10 + 8) as a percent
      REQUIRE(statement->get("rows")->array.at(1).array.at(4).scalar == "null");               // a percent has no percent change
    }
    // A line can add two totals and count the sum as a cost.
    project.format_chart(0, R"J({"tableGroup":"period","tableLines":"Cost = 0 - (data[sales] + data[units])","tableChange":"false","tableRatioPlaces":"1"})J", {}, {});
    {
      if (const auto failure = report()->get("error")) throw std::runtime_error(failure->scalar);
      const auto shown_cost = report();
      const auto& cost = shown_cost->get("summary")->get("table")->get("rows")->array;
      REQUIRE(cost.at(0).array.at(1).scalar.front() == '-');   // January: minus (180 + units)
    }
    // A statement can write amounts in millions, percents as plain numbers, and rename its fixed headers.
    project.format_chart(0, R"({"tableGroup":"period","tableLines":"Thousands = data[sales] * 1000000\nReturn % = data[returns] / data[units] : percent","tableChange":"true","tableUnit":"millions","tableChangeStyle":"number","tableRatioPlaces":"2","tableLabels":"Line = Line Item\nChange % = Chg %"})", {}, {});
    {
      if (const auto failure = report()->get("error")) throw std::runtime_error(failure->scalar);
      const auto shown_plain = report();
      const auto statement = shown_plain->get("summary")->get("table");
      REQUIRE(statement->get("columns")->array.at(0).get("label")->scalar == "Line Item");
      REQUIRE(statement->get("columns")->array.at(4).get("label")->scalar == "Chg %");
      REQUIRE(statement->get("columns")->array.at(4).get("name")->scalar == "Change %");   // the key stays, so the change arrows and cell rules still find it
      REQUIRE(statement->get("rows")->array.at(0).array.at(1).scalar == "180.00");   // January in millions
      REQUIRE(statement->get("rows")->array.at(1).array.at(1).scalar == "72.22");    // a percent as a plain number
    }
    // A table can fill the height of its card; the choice is kept in the page's settings.
    project.format_chart(0, R"({"tableFill":"true"})", {}, {});
    REQUIRE(project.report_json().find("\"tableFill\":\"true\"") != std::string::npos);
    // A General amount reads as the shared file writes it: grouped, rounded to three decimals, no trailing zeros.
    project.format_chart(0, R"({"tableGroup":"period","tableLines":"Thousands = data[sales] * 1000\nThird = data[sales] / 3","tableChange":"true"})", {}, {});
    {
      if (const auto failure = report()->get("error")) throw std::runtime_error(failure->scalar);
      const auto shown_grouped = report();
      const auto& grouped = shown_grouped->get("summary")->get("table")->get("rows")->array;
      REQUIRE(grouped.at(0).array.at(1).scalar == "180,000");   // January
      REQUIRE(grouped.at(0).array.at(2).scalar == "270,000");   // February
      REQUIRE(grouped.at(0).array.at(3).scalar == "90,000");    // the change
      REQUIRE(grouped.at(1).array.at(1).scalar == "60");        // an exact number loses its trailing zeros
      REQUIRE(grouped.at(1).array.at(3).scalar == "30");
    }
    project.format_chart(0, R"J({"tableGroup":"period","tableLines":"Bad = data[sales] + max(data[units])"})J", {}, {});
    REQUIRE(report()->get("error") != nullptr);                           // only totals, numbers and + - * / ( )
    project.format_chart(0, R"({"tableGroup":"","tableLines":"","tableChange":"false"})", {}, {});
    // A column shows the name it is given and keeps its own for sorting; a line that names no column is refused.
    project.format_chart(0, R"({"tableColumns":"country\u001fsales","tableLabels":"sales = Sales booked\ncountry = Home market"})", {}, {});
    {
      if (const auto failure = report()->get("error")) throw std::runtime_error(failure->scalar);
      const auto shown_names = report();
      const auto& named = shown_names->get("summary")->get("table")->get("columns")->array;
      REQUIRE(named.at(0).get("name")->scalar == "country");
      REQUIRE(named.at(0).get("label")->scalar == "Home market");
      REQUIRE(named.at(1).get("name")->scalar == "sales");
      REQUIRE(named.at(1).get("label")->scalar == "Sales booked");
    }
    project.format_chart(0, R"({"tableLabels":"sales"})", {}, {});
    REQUIRE(report()->get("error") != nullptr);
    project.format_chart(0, R"({"tableLabels":""})", {}, {});
    // A map names countries; a name that is not one is refused.
    project.format_chart(0, R"({"tableGroup":""})", {}, {});
    project.page_command("bind", 0, {}, "country", "sales", {}, "map");
    REQUIRE(report()->get("error") == nullptr);
    project.import_csv("places.csv", "place,sales\nAtlantis,5\n");
    project.select_table("places");
    project.page_command("add", 0, {}, {}, {}, {}, {});
    project.page_command("bind", 1, {}, "place", "sales", {}, "map");
    REQUIRE(report()->get("error") != nullptr);   // Atlantis is not a country
    // A button carries a column to a page that has it; a column the page lacks is refused.
    project.page_link(0, "add", "Open", "Page 2", "place");
    REQUIRE(refused([&] { project.page_link(0, "add", "Bad", "Page 2", "nothing"); }));
    REQUIRE(refused([&] { project.page_link(0, "add", "", "Page 2", {}); }));   // a rule without a button must carry something
    project.page_link(0, "add", "", "Page 2", "place");                        // carried when the page opens from its tab
    project.page_link(0, "remove", "", "Page 2", {});
    project.page_command("select", 0, {}, {}, {}, {}, {});
    // A card that compares text periods reads the period the page picks against the one before.
    project.page_command("bind", 0, {}, {}, "sales", {}, "kpi");
    project.format_chart(0, R"({"kpiCompare":"previous","kpiPeriod":"period"})", {}, {});
    REQUIRE(report()->get("summary")->get("svg")->scalar.find("in 2022-01") != std::string::npos);
  }
  {
    // A plot can draw the rows of a table the page does not link to: its columns are written table.column, and the page's choices narrow it
    // where it has the column they name.
    using namespace pluss::bi::editor;
    Project project(root / "apart-plot.pbw");
    project.import_csv("sales.csv", "year,amount\n2020,10\n2021,30\n");
    project.import_csv("brands.csv", "year,brand,value\nY2020,alpha,1\nY2020,beta,3\nY2021,alpha,2\nY2021,beta,2\n");
    project.select_table("sales");
    project.page_command("bind", 0, {}, "year", "amount", {}, "column");
    project.page_command("insert", 0, {}, "brands.year", "brands.value", {}, "ribbonpct", 0, "brands.brand");
    const auto parsed = JsonReader(project.report_json()).parse();
    REQUIRE(parsed->get("error") == nullptr);
    REQUIRE(parsed->get("summary")->get("svg")->scalar.find(">Y2020<") != std::string::npos);   // the years of the other table, not the page's
    // A number used as a category is read as its text.
    project.import_csv("years.csv", "year,brand,value\n2020,alpha,1\n2020,beta,3\n2021,alpha,2\n2021,beta,2\n");
    project.select_table("sales");
    project.page_command("insert", 0, {}, "years.year", "years.value", {}, "ribbonpct", 0, "years.brand");
    REQUIRE(JsonReader(project.report_json()).parse()->get("error") == nullptr);
    bool refused_column = false;
    try { project.page_command("insert", 0, {}, "brands.year", "brands.nothing", {}, "ribbonpct", 0, "brands.brand"); } catch (const pluss::Error&) { refused_column = true; }
    REQUIRE(refused_column);
  }
  {
    // A year slicer says which year a card shows; the year before it is still read, and the end of a range is the year shown.
    using namespace pluss::bi::editor;
    Project project(root / "period-slicer.pbw");
    project.import_csv("sales.csv", "year,amount\n2020,10\n2021,30\n2021,10\n2022,100\n");
    project.page_command("bind", 0, {}, {}, "amount", {}, "kpi");
    project.format_chart(0, R"({"kpiCompare":"previous","kpiPeriod":"year"})", {}, {});
    project.slicer("add", 0, "year");
    const auto card = [&] {
      const auto text = project.report_json();
      const auto parsed = JsonReader(text).parse();
      if (!parsed->get("summary")) throw std::runtime_error(text.substr(text.find("\"error\"") == std::string::npos ? 0 : text.find("\"error\""), 300));
      return parsed->get("summary")->get("svg")->scalar;
    };
    project.slicer("set", 0, "year", "2021/2021");
    REQUIRE(card().find("in 2020") != std::string::npos);                  // 2021 against 2020, though the slicer hides 2020
    project.slicer("set", 0, "year", "2021/2022");
    REQUIRE(card().find("in 2021") != std::string::npos);                  // the range ends at 2022, so 2022 is the year shown
  }
  {
    // A card divides by a column of another table, such as returned over sold. A choice on a shared dimension narrows both tables:
    // Nexus carries the choice along the links to the divisor's table.
    using namespace pluss::bi::editor;
    Project project(root / "cross-table.pbw");
    project.import_csv("region.csv", "rid,zone\n1,N\n2,S\n");
    project.import_csv("sales.csv", "rid,amount\n1,10\n1,20\n2,30\n");
    project.import_csv("returns.csv", "rid,qty\n1,1\n2,3\n2,1\n");
    project.relate("sales", "rid", "region", "rid");
    project.relate("returns", "rid", "region", "rid");
    project.page_command("bind", 0, {}, {}, "qty", {}, "kpi");
    project.format_chart(0, R"({"kpiDivideBy":"sales.amount","kpiScale":"100"})", {}, {});
    const auto card = [&] {
      const auto text = project.report_json();
      const auto parsed = JsonReader(text).parse();
      if (!parsed->get("summary")) throw std::runtime_error(text.substr(text.find("\"error\"") == std::string::npos ? 0 : text.find("\"error\""), 300));
      return parsed->get("summary")->get("svg")->scalar;
    };
    REQUIRE(card().find("8.33") != std::string::npos);                    // 5 returned of 60 sold, as a percent
    project.slicer("add", 0, "region.zone");
    project.slicer("set", 0, "region.zone", "N");
    REQUIRE(card().find("3.33") != std::string::npos);                    // zone N: 1 returned of 30 sold
    project.slicer("set", 0, "region.zone", "S");
    REQUIRE(card().find("13.3") != std::string::npos);                    // zone S: 4 returned of 30 sold
  }
  {
    // The same rate from the sales side: the page is on sales, its value is the returns' column and its divisor is its own column.
    using namespace pluss::bi::editor;
    Project project(root / "cross-table-value.pbw");
    project.import_csv("region.csv", "rid,zone\n1,N\n2,S\n");
    project.import_csv("returns.csv", "rid,qty\n1,1\n2,3\n2,1\n");
    project.import_csv("sales.csv", "rid,amount\n1,10\n1,20\n2,30\n");
    project.relate("sales", "rid", "region", "rid");
    project.relate("returns", "rid", "region", "rid");
    project.page_command("bind", 0, {}, {}, "returns.qty", {}, "kpi");
    project.format_chart(0, R"({"kpiDivideBy":"sales.amount","kpiScale":"100"})", {}, {});
    const auto card = [&] {
      const auto text = project.report_json();
      const auto parsed = JsonReader(text).parse();
      if (!parsed->get("summary")) throw std::runtime_error(text.substr(text.find("\"error\"") == std::string::npos ? 0 : text.find("\"error\""), 300));
      return parsed->get("summary")->get("svg")->scalar;
    };
    REQUIRE(card().find("8.33") != std::string::npos);                    // 5 returned of 60 sold
    project.slicer("add", 0, "region.zone");
    project.slicer("set", 0, "region.zone", "S");
    REQUIRE(card().find("13.3") != std::string::npos);                    // zone S: 4 returned of 30 sold
  }
  {
    // A statement can show the period the slicer picks beside the one before it, named as the project likes, with the change.
    using namespace pluss::bi::editor;
    Project project(root / "statement-periods.pbw");
    project.import_csv("sales.csv", "year,amount\n2020,10\n2021,30\n2021,10\n2022,100\n");
    project.page_command("bind", 0, {}, {}, "amount", {}, "table");
    project.format_chart(0, R"J({"tableGroup":"year","tableLines":"Sales = data[amount]","tableCompare":"previous","tableBenchmark":"BM"})J", {}, {});
    project.slicer("add", 0, "year");
    project.slicer("set", 0, "year", "2021/2021");
    const auto parsed = JsonReader(project.report_json()).parse();
    const auto table = parsed->get("summary")->get("table");
    const auto& columns = table->get("columns")->array;
    REQUIRE(columns.size() == 5);                                                       // Line, 2021, BM, Change, Change %
    REQUIRE(columns[1].get("name")->scalar == "2021" && columns[2].get("name")->scalar == "BM");
    const auto& row = table->get("rows")->array[0].array;
    REQUIRE(row[1].scalar == "40" && row[2].scalar == "10" && row[3].scalar == "30" && row[4].scalar == "300.0%");
  }
  {
    // A chain of links works, and a number, flag or date is a category once it is read as text.
    using namespace pluss::bi::editor;
    Project project(root / "chain.pbw");
    project.import_csv("regions.csv", "region_id,zone\n10,North\n20,South\n");
    project.import_csv("shops.csv", "shop_id,region_id,size\n1,10,5\n2,20,7\n3,10,9\n");
    project.import_csv("sales.csv", "sale_id,shop_id,amount,year\n1,1,10,2023\n2,2,5,2024\n3,3,7,2023\n4,1,20,2024\n");
    project.select_table("sales");
    project.relate("sales", "shop_id", "shops", "shop_id");
    project.relate("shops", "region_id", "regions", "region_id");
    project.page_command("bind", 0, {}, "regions.zone", "amount");                       // two links away
    REQUIRE(project.report_json().find("\"keys\":[\"North\",\"South\"]") != std::string::npos);
    REQUIRE(project.state_json().find("regions.zone") != std::string::npos);
    project.page_command("bind", 0, {}, "year", "amount");                               // a number as a category
    REQUIRE(project.report_json().find("\"keys\":[\"2023\",\"2024\"]") != std::string::npos);
    project.set_levels(0, 0, {"year", "shops.size"});
    project.drill(0, 0, "2023", "down");
    REQUIRE(std::stod(JsonReader(project.report_json()).parse()->get("summary")->get("total")->scalar) == 17);
  }
  {
    // Drill-down: levels broadest first; a click opens a value at the next level and filters the plot to it.
    using namespace pluss::bi::editor;
    Project project(root / "drill.pbw");
    project.import_csv("sales.csv", "Year,Region,City,Sales\nY2023,East,Accra,5\nY2023,East,Kumasi,7\nY2023,West,Tema,11\nY2024,East,Accra,13\nY2024,West,Tema,17\n");
    project.page_command("bind", 0, {}, "Year", "Sales");
    const auto refused = [&](auto&& change) { try { change(); } catch (const pluss::Error&) { return true; } return false; };
    REQUIRE(refused([&] { project.drill(0, 0, "Y2023", "down"); }));                   // no levels yet
    REQUIRE(refused([&] { project.set_levels(0, 0, {"Year"}); }));                     // one level is not a drill-down
    REQUIRE(refused([&] { project.set_levels(0, 0, {"Year", "Year"}); }));
    REQUIRE(refused([&] { project.set_levels(0, 0, {"Year", "Nope"}); }));
    project.set_levels(0, 0, {"Year", "Region", "City"});
    auto text = [&] { return project.report_json(); };
    REQUIRE(text().find("\"levels\":[\"Year\",\"Region\",\"City\"]") != std::string::npos);
    REQUIRE(text().find("\"drillDown\":true") != std::string::npos);
    REQUIRE(text().find("\"keys\":[\"Y2023\",\"Y2024\"]") != std::string::npos);
    project.drill(0, 0, "Y2023", "down");
    REQUIRE(text().find("\"path\":[\"Y2023\"]") != std::string::npos);
    REQUIRE(text().find("\"keys\":[\"East\",\"West\"]") != std::string::npos);   // regions of 2023
    REQUIRE(std::stod(JsonReader(text()).parse()->get("summary")->get("total")->scalar) == 23);
    project.drill(0, 0, "East", "down");
    REQUIRE(text().find("\"drillDown\":false") != std::string::npos);                // the last level
    REQUIRE(text().find("\"keys\":[\"Accra\",\"Kumasi\"]") != std::string::npos);
    REQUIRE(refused([&] { project.drill(0, 0, "Accra", "down"); }));
    project.drill(0, 0, {}, "up");
    REQUIRE(text().find("\"path\":[\"Y2023\"]") != std::string::npos);
    project.drill(0, 0, {}, "reset");
    REQUIRE(text().find("\"path\"") == std::string::npos);
    project.save();
    Project reopened(root / "drill.pbw");
    REQUIRE(reopened.report_json().find("\"levels\":[\"Year\",\"Region\",\"City\"]") != std::string::npos);
    project.set_levels(0, 0, {});
    REQUIRE(text().find("\"levels\"") == std::string::npos);
  }
  {
    // A partial read keeps the first rows only, and reopening the project shows the same rows.
    using namespace pluss::bi::editor;
    const auto file = root / "partial.pbw";
    {
      Project project(file);
      project.import_csv("big.csv", "A,B\n1,x\n2,y\n3,z\n4,w\n5,v\n", 3);
      REQUIRE(project.relations_json().find("\"name\":\"big\",\"rows\":3") != std::string::npos);
      project.import_csv("small.csv", "A\n1\n2\n", 10);                       // asking for more rows than the file has reads them all
      REQUIRE(project.relations_json().find("\"name\":\"small\",\"rows\":2") != std::string::npos);
      bool refused = false;
      try { project.import_csv("zero.csv", "A\n1\n", 0); } catch (const pluss::Error&) { refused = true; }
      REQUIRE(refused);
      project.save();
    }
    Project reopened(file);
    REQUIRE(reopened.relations_json().find("\"name\":\"big\",\"rows\":3") != std::string::npos);
  }
  {
    // Cross-filtering: a picked category narrows the other plots, not the plot it came from.
    using namespace pluss::bi::editor;
    Project project(root / "pick.pbw");
    project.import_csv("sales.csv", "Region,Product,Sales\nEast,A,25\nWest,B,10\nEast,B,5\nNorth,A,7\n");
    project.page_command("bind", 0, {}, "Region", "Sales");
    project.page_command("insert", 0, {}, "Product", "Sales");
    // Inserting a plot selects it, so the second plot is the report's own summary and the first sits among the others.
    const auto total = [&](const char* where) {
      const auto report = JsonReader(project.report_json()).parse();
      return std::stod((std::string(where) == "other" ? report->get("summary") : report->get("others")->get("0")->get("summary"))->get("total")->scalar);
    };
    const auto keys = [&] { return JsonReader(project.report_json()).parse()->get("summary")->get("keys"); };
    REQUIRE(project.report_json().find("\"pick\"") == std::string::npos);
    REQUIRE(project.report_json().find("data-mark") != std::string::npos);   // every bar names the row it draws
    REQUIRE(keys() != nullptr);
    project.pick(0, 0, "East", "set");
    {
      const auto report = JsonReader(project.report_json()).parse();
      REQUIRE(report->get("pick")->get("values")->array.size() == 1);
      REQUIRE(total("clicked") == 47);   // the clicked plot is not narrowed
      REQUIRE(total("other") == 30);     // East only
    }
    project.pick(0, 0, "West", "toggle");
    REQUIRE(total("other") == 40);
    project.pick(0, 0, "West", "toggle");
    REQUIRE(total("other") == 30);
    project.pick(0, 0, "East", "set");                                                 // the only picked category again lets go
    REQUIRE(project.report_json().find("\"pick\"") == std::string::npos);
    project.pick(0, 0, "North", "set");
    project.pick(0, 0, {}, "clear");
    REQUIRE(project.report_json().find("\"pick\"") == std::string::npos);
    const auto refused = [&](auto&& change) { try { change(); } catch (const pluss::Error&) { return true; } return false; };
    REQUIRE(refused([&] { project.pick(0, 7, "East", "set"); }));
    REQUIRE(refused([&] { project.pick(0, 0, {}, "set"); }));
    REQUIRE(refused([&] { project.pick(0, 0, "East", "swap"); }));
    project.pick(0, 0, "North", "set");
    project.page_command("insert", 0, {}, "Product", "Sales");                         // moving plots about drops the selection
    REQUIRE(project.report_json().find("\"pick\"") == std::string::npos);
  }
  {
    using namespace pluss::bi::editor;
    const auto file = root / "pages.pbw";
    Project project(file);
    project.import_csv("sales.csv", "Region,Product,Sales,Cost\nEast,A,25,5\nWest,B,10,4\nEast,B,5,1\n");
    project.page_command("rename", 0, "Overview");
    project.page_command("bind", 0, {}, "Region", "Sales");
    project.format_chart(0, R"({"xLabel":"Sales region","xTickAngle":"30","yLabel":"Amount","yLabelAngle":"-65"})", {}, {});
    project.filter_page(0, "Product", "text_eq", "B");
    project.save();
    {
      Project filtered(file);
      auto result = JsonReader(filtered.report_json()).parse();
      const auto& svg = result->get("summary")->get("svg")->scalar;
      REQUIRE(svg.find("Sales region") != std::string::npos);
      REQUIRE(svg.find("Amount") != std::string::npos);
      REQUIRE(svg.find("rotate(30.") != std::string::npos);
      REQUIRE(svg.find("rotate(-65.") != std::string::npos);
      REQUIRE(std::stod(result->get("summary")->get("total")->scalar) == 15);
      REQUIRE(result->get("summary")->get("rows")->scalar == "2");
      REQUIRE(JsonReader(filtered.state_json()).parse()->get("steps")->array.empty());
      filtered.filter_page(0, "Sales", "gt", "100");
      REQUIRE(JsonReader(filtered.report_json()).parse()->get("error"));
      filtered.filter_page(0, {}, {}, {});
      REQUIRE(std::stod(JsonReader(filtered.report_json()).parse()->get("summary")->get("total")->scalar) == 40);
    }
    project.filter_page(0, {}, {}, {});
    project.format_chart(0, "{}", {}, {});
    project.page_command("duplicate", 0);
    project.page_command("rename", 1, "Costs");
    project.page_command("colour", 1, {}, {}, {}, "#b64235");
    bool invalid_colour = false;
    try { project.page_command("colour", 1, {}, {}, {}, "#12345z"); }
    catch (const pluss::Error&) { invalid_colour = true; }
    REQUIRE(invalid_colour);
    project.page_command("bind", 1, {}, "Product", "Cost");
    project.page_command("add", 1);
    for (const auto* plot : {"scatter", "xy-line", "xy-area", "step", "regression", "box", "strip", "violin"}) {
      const bool grouped = std::string_view(plot) == "box" || std::string_view(plot) == "strip" || std::string_view(plot) == "violin";
      project.page_command("bind", 2, {}, grouped ? "Region" : "Cost", "Sales", {}, plot);
      const auto result = JsonReader(project.report_json()).parse();
      if (result->get("error")) throw std::runtime_error(result->get("error")->scalar);
      REQUIRE(result->get("summary")->get("shown")->scalar == "3");
      REQUIRE(result->get("summary")->get("svg")->scalar.find("<svg") != std::string::npos);
    }
    for (const auto* plot : {"horizontal", "line", "area"}) {
      project.page_command("bind", 2, {}, "Region", "Sales", {}, plot);
      const auto result = JsonReader(project.report_json()).parse();
      if (result->get("error")) throw std::runtime_error(result->get("error")->scalar);
      const auto& svg = result->get("summary")->get("svg")->scalar;
      REQUIRE(svg.find("East") != std::string::npos && svg.find("West") != std::string::npos);
      REQUIRE(svg.find("rgb(57,127,196)") != std::string::npos);
    }
    for (const auto* plot : {"pie", "histogram", "density"}) {
      const bool single = std::string_view(plot) != "pie";
      project.page_command("bind", 2, {}, single ? "" : "Region", "Sales", {}, plot);
      const auto result = JsonReader(project.report_json()).parse();
      if (result->get("error")) throw std::runtime_error(result->get("error")->scalar);
      REQUIRE(result->get("summary")->get("svg")->scalar.find("<svg") != std::string::npos);
      if (single) REQUIRE(result->get("summary")->get("shown")->scalar == "3");
    }
    for (const auto* plot : {"ecdf", "rug"}) {
      project.page_command("bind", 2, {}, "", "Sales", {}, plot);
      const auto result = JsonReader(project.report_json()).parse();
      if (result->get("error")) throw std::runtime_error(std::string(plot) + ": " + result->get("error")->scalar);
      REQUIRE(result->get("summary")->get("svg")->scalar.find("<svg") != std::string::npos);
    }
    {
      // Heat maps cross two text columns; a pair no row reaches stays empty, and the cluster map keeps every name.
      Project heat(root / "heat.pbw");
      heat.import_csv("heat.csv", "Row,Col,V\nA,X,1\nA,Y,2\nB,X,3\nC,Y,5\nC,X,4\nB,Y,9\nD,X,7\n");
      for (const auto* plot : {"heatmap", "clustermap"}) {
        heat.page_command("bind", 0, {}, "Row", "V", {}, plot, 0, "Col");
        const auto result = JsonReader(heat.report_json()).parse();
        if (result->get("error")) throw std::runtime_error(std::string(plot) + ": " + result->get("error")->scalar);
        const auto& svg = result->get("summary")->get("svg")->scalar;
        REQUIRE(svg.find("<svg") != std::string::npos);
        for (const auto* name : {">A<", ">B<", ">C<", ">D<", ">X<", ">Y<"}) REQUIRE(svg.find(name) != std::string::npos);
      }
      // Layers: columns split by a second category, read as values or as shares, and ribbons joining the layers from one column to the next.
      for (const auto* plot : {"stacked", "stackedpct", "stackedpcth", "ribbon", "ribbonpct"}) {
        heat.page_command("bind", 0, {}, "Row", "V", {}, plot, 0, "Col");
        const auto result = JsonReader(heat.report_json()).parse();
        if (result->get("error")) throw std::runtime_error(std::string(plot) + ": " + result->get("error")->scalar);
        const auto& svg = result->get("summary")->get("svg")->scalar;
        REQUIRE(svg.find("<svg") != std::string::npos);
        for (const auto* name : {">A<", ">B<", ">C<", ">D<"}) REQUIRE(svg.find(name) != std::string::npos);
      }
      // Choosing another card, or looking at the page again, draws nothing: the parts drawn for the page are kept until an edit.
      {
        const auto first = JsonReader(heat.report_json()).parse();
        REQUIRE(first->get("summary") != nullptr);
        const auto drawn = heat.pages_drawn();
        (void)heat.report_json();
        REQUIRE(heat.pages_drawn() == drawn);
        heat.visual_command("selectVisual", 0, 0, 0, 0, 0);
        (void)heat.report_json();
        REQUIRE(heat.pages_drawn() == drawn);
        heat.parameter("set", "edit", "1");   // an edit the page depends on: it is drawn again
        (void)heat.report_json();
        REQUIRE(heat.pages_drawn() == drawn + 1);
      }
      // A line plot can carry more measures, drawn as smooth lines named at their ends, with the value at each point.
      {
        using namespace pluss::bi::editor;
        Project lines(root / "lines.pbw");
        lines.import_csv("m.csv", "Year,Gm,Ms,Np\n2018,37,120,4\n2019,41,130,2\n2020,37,124,0\n2021,36,135,1\n2022,38,140,-5\n");
        lines.page_command("bind", 0, {}, "Year", "Gm", {}, "line");
        lines.format_chart(0, "{\"lineMeasures\":\"Ms\\u001fNp\",\"smooth\":\"true\",\"endTags\":\"true\",\"markLabels\":\"outside\"}", "", "");
        const auto svg = JsonReader(lines.report_json()).parse()->get("summary")->get("svg")->scalar;
        for (const auto* name : {">Gm<", ">Ms<", ">Np<"}) REQUIRE(svg.find(name) != std::string::npos);
        REQUIRE(svg.find(">140<") != std::string::npos);                       // a value at a point
        lines.format_chart(0, "{\"lineMeasures\":\"Np\",\"lineBy\":\"Ms\",\"markLabels\":\"outside\"}", "", "");
        const auto shares = JsonReader(lines.report_json()).parse()->get("summary")->get("svg")->scalar;
        REQUIRE(shares.find(">30.8") != std::string::npos);                    // 37 of 120, in percent
        REQUIRE(shares.find("%<") != std::string::npos);                       // written with its percent sign
        // A tint under the lines and a legend below the plot with round dots.
        lines.format_chart(0, "{\"lineMeasures\":\"Ms\",\"showLegend\":\"true\",\"legendPosition\":\"below\",\"legendMarker\":\"dot\"}", "", "");
        const auto plain = JsonReader(lines.report_json()).parse()->get("summary")->get("svg")->scalar;
        REQUIRE(plain.find(">Gm<") != std::string::npos);
        REQUIRE(plain.find(">Ms<") != std::string::npos);
        lines.format_chart(0, "{\"lineMeasures\":\"Ms\",\"lineTint\":\"true\",\"showLegend\":\"true\",\"legendPosition\":\"below\",\"legendMarker\":\"dot\"}", "", "");
        const auto tinted = JsonReader(lines.report_json()).parse()->get("summary")->get("svg")->scalar;
        REQUIRE(tinted.size() > plain.size());                                 // the tint is one more filled shape for each line
        bool refused = false;
        try { lines.format_chart(0, "{\"lineMeasures\":\"Nope\"}", "", ""); (void)lines.report_json(); } catch (const pluss::Error&) { refused = true; }
        const auto again = JsonReader(lines.report_json()).parse();
        REQUIRE((refused || again->get("error") != nullptr || again->get("summary")->get("error") != nullptr));
      }
      // A stack can draw one bar of all the categories, its layers as shares of the whole.
      {
        using namespace pluss::bi::editor;
        Project one(root / "one.pbw");
        one.import_csv("o.csv", "Year,Channel,Sales\n2018,Direct,20\n2018,Retail,60\n2019,Direct,20\n2019,Retail,40\n");
        one.page_command("bind", 0, {}, "Year", "Sales", {}, "stackedpcth", 0, "Channel");
        one.format_chart(0, "{\"oneBar\":\"true\",\"markLabels\":\"inside\"}", "", "");
        const auto svg = JsonReader(one.report_json()).parse()->get("summary")->get("svg")->scalar;
        REQUIRE(svg.find(">2018<") == std::string::npos);      // no bar for a year
        REQUIRE(svg.find(">Sales<") != std::string::npos);     // one bar, named for the measure
        REQUIRE(svg.find(">100<") != std::string::npos);       // the bar is read on a scale of 0 to 100
        REQUIRE(svg.find(">28.571<") != std::string::npos);    // 40 of 140, as a share
        REQUIRE(svg.find(">71.429<") != std::string::npos);
        // The titles of the axes can be left off; a title that is typed stays.
        one.format_chart(0, "{}", "", "");
        REQUIRE(JsonReader(one.report_json()).parse()->get("summary")->get("svg")->scalar.find(">Year<") != std::string::npos);
        one.format_chart(0, "{\"axisTitles\":\"false\"}", "", "");
        REQUIRE(JsonReader(one.report_json()).parse()->get("summary")->get("svg")->scalar.find(">Year<") == std::string::npos);
        one.format_chart(0, "{\"axisTitles\":\"false\",\"yLabel\":\"Share\"}", "", "");
        REQUIRE(JsonReader(one.report_json()).parse()->get("summary")->get("svg")->scalar.find(">Share<") != std::string::npos);
      }
      // A ribbon shows each band's value and can draw its edges as curves.
      {
        using namespace pluss::bi::editor;
        Project bands(root / "bands.pbw");
        bands.import_csv("r.csv", "Year,Channel,Sales\n2018,A,10\n2018,B,30\n2019,A,20\n2019,B,25\n2020,A,15\n2020,B,35\n");
        bands.page_command("bind", 0, {}, "Year", "Sales", {}, "ribbon", 0, "Channel");
        bands.format_chart(0, "{\"markLabels\":\"inside\"}", "", "");
        const auto straight = JsonReader(bands.report_json()).parse()->get("summary")->get("svg")->scalar;
        REQUIRE(straight.find(">35<") != std::string::npos);
        bands.format_chart(0, "{\"markLabels\":\"inside\",\"smooth\":\"true\"}", "", "");
        const auto curved = JsonReader(bands.report_json()).parse()->get("summary")->get("svg")->scalar;
        REQUIRE(curved != straight);
      }
      // A large report: many pages, each with several plots over a big table. Looking at a page draws it once; choosing a page or a card
      // again draws nothing; an edit redraws only the page it was made on, and what a request sends does not grow with the pages that
      // are not open.
      {
        using namespace pluss::bi::editor;
        Project big(root / "scale.pbw");
        std::string csv = "City,Year,Seg,Sales\n";
        constexpr std::size_t rows = 250000, cities = 50, years = 10, segments = 20, pages = 200;
        csv.reserve(rows * 24);
        for (std::size_t i = 0; i < rows; ++i)
          csv += "C" + std::to_string(i % cities) + ",Y" + std::to_string(i % years) + ",S" + std::to_string((i / 7) % segments) + "," + std::to_string((i * 37) % 1000) + "\n";
        big.import_csv("big.csv", csv);
        big.page_command("bind", 0, {}, "City", "Sales");
        for (const auto* plot : {"horizontal", "line", "area", "pie"}) big.page_command("insert", 0, {}, "Year", "Sales", {}, plot);
        const auto single = big.report_json(true).size();
        for (std::size_t page = 1; page < pages; ++page) big.page_command("duplicate", page - 1);
        const auto visit = [&](std::size_t page) { big.page_command("select", page, {}, {}, {}, {}, {}, 0, {}); return big.report_json(true).size(); };
        const auto before = big.pages_drawn();
        std::size_t largest = 0;
        for (std::size_t page = 0; page < pages; ++page) largest = std::max(largest, visit(page));
        REQUIRE(big.pages_drawn() - before == pages);                      // each page is drawn once
        const auto drawn = big.pages_drawn();
        for (std::size_t page = 0; page < pages; ++page) (void)visit(page);
        big.page_command("select", 100, {}, {}, {}, {}, {}, 0, {});
        for (std::size_t card = 0; card < 5; ++card) big.visual_command("selectVisual", 100, card, 0, 0, 0);
        (void)visit(100);
        REQUIRE(big.pages_drawn() == drawn);                               // a return visit and a choice of card draw nothing
        big.page_command("select", 100, {}, {}, {}, {}, {}, 0, {});
        big.filter_page(100, "Year", "text_in", "Y1");
        for (std::size_t page = 0; page < pages; ++page) (void)visit(page);
        REQUIRE(big.pages_drawn() == drawn + 1);                           // only the edited page is drawn again
        // A request sends the page in view in full and each other page as its name, table, colour and two flags, not its definition or a drawing.
        constexpr std::size_t stub_bytes = 256;
        REQUIRE(largest <= single + pages * stub_bytes);
        REQUIRE(big.report_json().size() > big.report_json(true).size());
      }
      heat.page_command("bind", 0, {}, "Row", "V", {}, "point");
      const auto point = JsonReader(heat.report_json()).parse();
      if (point->get("error")) throw std::runtime_error("point: " + point->get("error")->scalar);
      REQUIRE(point->get("summary")->get("svg")->scalar.find("<svg") != std::string::npos);
    }
    {
      // The gallery: one sample drawing for every kind drawn as a picture, none for the browser-drawn ones.
      const auto parsed = JsonReader(Project::plot_previews_json()).parse();
      const auto* previews = parsed->get("previews");
      for (const auto* id : {"column", "scatter", "box", "histogram", "ecdf", "heatmap", "clustermap", "stacked", "ribbon", "point", "scatter3d", "bar3d", "kpi"})
        if (!previews->get(id) || previews->get(id)->scalar.find("<svg") == std::string::npos)
          throw std::runtime_error(std::string("no preview for ") + id);
      for (const auto* id : {"race", "table", "matrix"}) REQUIRE(previews->get(id) == nullptr);
    }
    bool text_distribution = false;
    try { project.page_command("bind", 2, {}, {}, "Region", {}, "histogram"); }
    catch (const pluss::Error&) { text_distribution = true; }
    REQUIRE(text_distribution);
    {
      // A KPI card is drawn as text in the plot's box, named from its aggregate, and compared with a target.
      project.page_command("bind", 2, {}, {}, "Sales", {}, "kpi");
      auto result = JsonReader(project.report_json()).parse();
      if (result->get("error")) throw std::runtime_error(result->get("error")->scalar);
      const auto* summary = result->get("summary");
      REQUIRE(summary->get("card")->scalar == "true");
      REQUIRE(summary->get("caption")->scalar == "Sum of Sales");
      REQUIRE(summary->get("svg")->scalar.find("<text") != std::string::npos);
      REQUIRE(summary->get("svg")->scalar.find(" vs ") == std::string::npos);
      project.format_chart(2, R"({"kpiAggregate":"max","kpiTarget":"1","kpiBetter":"lower"})", {}, {});
      result = JsonReader(project.report_json()).parse();
      summary = result->get("summary");
      REQUIRE(summary->get("caption")->scalar == "Max of Sales");
      REQUIRE(summary->get("svg")->scalar.find(" vs 1") != std::string::npos);
      {
        // In a shared file the largest, smallest and average value follow the filters: the file keeps what they are rebuilt from.
        const auto kept = [&](const char* settings) {
          project.format_chart(2, settings, {}, {});
          project.share_html(root / "kpis.dashboard.html");
          std::ifstream in(root / "kpis.dashboard.html", std::ios::binary);
          return std::string(std::istreambuf_iterator<char>(in), {});
        };
        const auto largest = kept(R"({"kpiAggregate":"max"})");
        REQUIRE(largest.find("\"mode\":\"max\"") != std::string::npos);
        REQUIRE(largest.find("\"kind\":\"max\",\"column\":\"Sales\"") != std::string::npos);
        REQUIRE(kept(R"({"kpiAggregate":"min"})").find("\"kind\":\"min\"") != std::string::npos);
        const auto average = kept(R"({"kpiAggregate":"mean"})");
        REQUIRE(average.find("\"mode\":\"mean\"") != std::string::npos);
        REQUIRE(average.find("\"kind\":\"present\"") != std::string::npos);
        REQUIRE(kept(R"({"kpiAggregate":"median"})").find("\"mode\":\"median\"") == std::string::npos);   // the middle value is shown as it is now
        REQUIRE(kept(R"({"kpiAggregate":"sum","kpiTop":"Region"})").find("\"leader\":\"Region\"") != std::string::npos);
        project.format_chart(2, R"({"kpiAggregate":"max","kpiTarget":"1","kpiBetter":"lower"})", {}, {});
      }
      // Above the target while lower is better: the unfavourable colour.
      REQUIRE(summary->get("svg")->scalar.find(pluss::bi::editor::EditorPolicy::kpi_bad) != std::string::npos);
      project.format_chart(2, R"({"kpiTarget":"not a number"})", {}, {});
      result = JsonReader(project.report_json()).parse();
      REQUIRE(result->get("error") != nullptr);
      REQUIRE(result->get("error")->scalar.find("must be a number") != std::string::npos);
      bool axis_refused = false;
      try { project.format_chart(2, R"({"xLabel":"Axis"})", {}, {}); }
      catch (const pluss::Error&) { axis_refused = true; }
      REQUIRE(axis_refused);
      project.format_chart(2, "{}", {}, {});
    }
    {
      // A race sends its steps in time order, each category's summed value at each step, and refuses a time that is not numeric.
      Project race_project(root / "race.pbw");
      race_project.import_csv("gdp.csv", "Country,Year,Gdp\nA,1950,10\nB,1950,20\nA,1951,30\nB,1951,25\nA,1951,5\nC,1951,1\n");
      race_project.page_command("bind", 0, {}, "Country", "Gdp", {}, "race", 0, "Year");
      auto result = JsonReader(race_project.report_json()).parse();
      if (result->get("error")) throw std::runtime_error(result->get("error")->scalar);
      const auto* summary = result->get("summary");
      REQUIRE(summary->get("animated")->scalar == "true");
      const auto* data = summary->get("race");
      REQUIRE(data->get("times")->array.size() == 2);
      REQUIRE(data->get("names")->array.size() == 3);
      REQUIRE(data->get("values")->array.size() == 2);
      REQUIRE(data->get("values")->array.at(0).array.size() == 3);
      REQUIRE(std::stod(data->get("values")->array.at(1).array.at(0).scalar) == 35);  // A in 1951 sums its two rows
      REQUIRE(data->get("values")->array.at(0).array.at(2).scalar == "null");        // C has no value in 1950
      REQUIRE(summary->get("svg") == nullptr);
      race_project.format_chart(0, R"({"raceTop":"3","raceSpeed":"150","raceLoop":"true"})", {}, {});
      bool axis_refused = false;
      try { race_project.format_chart(0, R"({"showLegend":"true"})", {}, {}); }
      catch (const pluss::Error&) { axis_refused = true; }
      race_project.format_chart(0, R"({"xLabel":"Axis","xGrid":"true"})", {}, {});  // a race has axes and a grid
      REQUIRE(axis_refused);
      bool text_time = false;
      try { race_project.page_command("bind", 0, {}, "Country", "Gdp", {}, "race", 0, "Country"); }
      catch (const pluss::Error&) { text_time = true; }
      REQUIRE(text_time);
    }
    {
      // Save as carries the managed data with the copy; the original keeps what it last saved.
      Project original(root / "origin.pbw");
      original.import_csv("o.csv", "A,B\n1,2\n3,4\n");
      original.save();
      original.save_as(root / "copy.pbw");
      REQUIRE(original.file() == (root / "copy.pbw").lexically_normal());
      REQUIRE(fs::exists(root / "copy.pbw"));
      REQUIRE(fs::exists(root / "origin.pbw"));
      Project again(root / "copy.pbw");
      REQUIRE(again.state_json().find("\"B\"") != std::string::npos);
      Project old(root / "origin.pbw");
      REQUIRE(old.state_json().find("\"B\"") != std::string::npos);
      bool taken = false;
      try { original.save_as(root / "origin.pbw"); } catch (const pluss::Error&) { taken = true; }
      REQUIRE(taken);                                   // never overwrites an existing project
    }
    {
      // Dates, numbers, text, reshaping and statistics tables: results read from a table small enough to check by hand.
      Project lab(root / "lab.pbw");
      lab.import_csv("p.csv", "day,team,value,score,label\n2024-02-29,a,1,10,anna smith\n2024-03-04,b,2,8,bob lee\n"
                              "2024-03-09,a,4,4,carl x\n2024-03-10,b,8,-4,anna smith\n");
      const auto cell = [&](int row, int column) {
        const auto grid = JsonReader(lab.grid_json(0, 8)).parse();
        return grid->get("rows")->array.at(static_cast<std::size_t>(row)).array.at(static_cast<std::size_t>(column)).scalar;
      };
      const auto rows = [&] { return std::stoi(JsonReader(lab.grid_json(0, 8)).parse()->get("totalRows")->scalar); };
      const auto expect = [&](const std::string& id, std::vector<std::string> args, int row, int column, const std::string& want) {
        lab.operation(id, args);
        const auto got = cell(row, column);
        lab.undo();
        if (got != want) throw std::runtime_error(id + " expected " + want + ", got " + got);
      };
      const auto approx = [&](const std::string& id, std::vector<std::string> args, int row, int column, double want) {
        lab.operation(id, args);
        const double got = std::stod(cell(row, column));
        lab.undo();
        if (std::abs(got - want) > 1e-6) throw std::runtime_error(id + " expected " + std::to_string(want) + ", got " + std::to_string(got));
      };
      const auto refuses = [&](const std::string& id, std::vector<std::string> args) {
        bool refused = false;
        try { lab.operation(id, args); } catch (const pluss::Error&) { refused = true; }
        if (!refused) throw std::runtime_error(id + " should have been refused");
      };
      expect("date_part", {"day", "p", "Month name"}, 0, 5, "February");
      expect("date_part", {"day", "p", "Year and month"}, 0, 5, "2024-02");
      expect("date_part", {"day", "p", "Year and month"}, 1, 5, "2024-03");
      expect("date_part", {"day", "p", "Month name"}, 1, 5, "March");
      expect("date_part", {"day", "p", "Is leap year"}, 0, 5, "true");
      expect("date_part", {"day", "p", "Year"}, 0, 5, "2024");
      expect("fiscal_part", {"day", "p", "Fiscal year"}, 0, 5, "2024");                 // a January year is the calendar year
      expect("fiscal_part", {"day", "p", "Fiscal year", "March"}, 1, 5, "2025");        // March starts the year that ends the next February
      expect("fiscal_part", {"day", "p", "Fiscal year", "March"}, 0, 5, "2024");
      expect("fiscal_part", {"day", "p", "Fiscal month", "April"}, 0, 5, "11");
      expect("fiscal_part", {"day", "p", "Fiscal quarter", "April"}, 0, 5, "4");
      refuses("date_part", {"value", "p", "Year"});
      refuses("to_date", {"day", "p"});
      lab.operation("duplicates_by", {"team", "First"});
      REQUIRE(rows() == 2);
      REQUIRE(cell(1, 2) == "2");
      lab.undo();
      expect("duplicates_by", {"team", "Last"}, 0, 2, "4");
      refuses("duplicates_by", {"nobody", "First"});
      expect("round_number", {"score", "r", "0"}, 0, 5, "10");
      refuses("round_number", {"value", "r", "1.5"});
      expect("clip_number", {"value", "c", "2", "5"}, 3, 5, "5");
      refuses("clip_number", {"value", "c", "5", "2"});
      approx("math", {"value", "c", "Natural log"}, 1, 5, std::log(2.0));
      approx("zscore", {"value", "z"}, 0, 5, (1 - 3.75) / 3.0956959368344);
      expect("min_max", {"value", "m"}, 3, 5, "1");
      expect("min_max", {"value", "m"}, 0, 5, "0");
      expect("text_case", {"label", "t"}, 0, 5, "Anna Smith");
      expect("text_length", {"label", "t"}, 0, 5, "10");
      expect("text_matches", {"label", "t", "^anna"}, 0, 5, "true");
      expect("text_matches", {"label", "t", "^anna"}, 1, 5, "false");
      expect("returns", {"value", "r", "1"}, 3, 5, "1");
      expect("expanding", {"value", "r", "Sum"}, 3, 5, "15");
      approx("ewm", {"value", "r", "0.5"}, 1, 5, 5.0 / 3.0);
      refuses("ewm", {"value", "r", "0"});
      lab.operation("stack", {"value", "k", "v"});     // the other columns stay beside each stacked value
      lab.undo();
      lab.operation("stack", {"value\x1fscore", "k", "v"});
      REQUIRE(rows() == 8);
      lab.undo();
      lab.operation("describe", {});
      REQUIRE(rows() == 8);
      REQUIRE(cell(0, 0) == "count");
      lab.undo();
      lab.operation("correlation", {"Pearson"});
      REQUIRE(rows() == 2);
      REQUIRE(cell(0, 0) == "value");
      REQUIRE(std::abs(std::stod(cell(0, 1)) - 1.0) < 1e-9);   // value with itself
      REQUIRE(std::abs(std::stod(cell(1, 1)) + 1.0) < 1e-9);   // score is exactly 12 - 2 * value
      lab.undo();
      approx("covariance", {}, 0, 1, 9.5833333333333);
      expect("percentiles", {"0.25, 0.5"}, 0, 1, "1.75");
      refuses("percentiles", {"1.5"});
      lab.operation("frequency", {"team"});
      REQUIRE(rows() == 2);
      REQUIRE(cell(0, 1) == "2");
      lab.undo();
      lab.operation("shape", {"value"});
      REQUIRE(std::stod(cell(0, 1)) > 0.6 && std::stod(cell(0, 1)) < 1.2);
      lab.undo();
      REQUIRE(true);
      {
        lab.operation("resample", {"day", "Month", "Sum"});
        REQUIRE(rows() == 2);
        REQUIRE(cell(0, 0) == "2024-02-01");   // 2024-02-01, the period label stays as the first column
        REQUIRE(cell(1, 1) == "14");
        lab.undo();
        refuses("resample", {"value", "Month", "Sum"});
      }
      expect("pad_text", {"team", "p", "3", "Right", "0"}, 0, 5, "00a");
      expect("pad_text", {"team", "p", "3", "Left", "."}, 1, 5, "b..");
      refuses("pad_text", {"team", "p", "3", "Left", ".."});
      refuses("to_duration", {"label", "d"});
      lab.operation("to_text", {"value", "vt"});
      lab.operation("to_duration", {"vt", "d"});
      REQUIRE(cell(1, 6) != "null");
      lab.undo();
      lab.undo();
      {
        Project wide(root / "wide.pbw");
        wide.import_csv("w.csv", "year,measure,amount\n2020,a,1\n2020,b,2\n2021,a,3\n2021,b,4\n");
        wide.operation("unstack", {"year", "measure", "amount"});
        const auto grid = JsonReader(wide.grid_json(0, 4)).parse();
        REQUIRE(grid->get("totalRows")->scalar == "2");
        REQUIRE(grid->get("columns")->array.at(0).get("name")->scalar == "year");
        REQUIRE(grid->get("rows")->array.at(1).array.at(2).scalar == "4");
        bool refused = false;
        try { wide.operation("unstack", {"year", "year", "amount"}); } catch (const pluss::Error&) { refused = true; }
        REQUIRE(refused);
      }
      lab.operation("group_stats", {"team", "value\x1fscore", "Mean"});
      REQUIRE(rows() == 2);
      REQUIRE(cell(0, 1) == "2.5" && cell(1, 2) == "2");
      lab.undo();
      refuses("group_stats", {"team", "team", "Mean"});
      // One statistic for each measure: a column may carry several, and each result is named for both.
      lab.operation("group_table", {"team", "value\x1eSum\x1fvalue\x1eMean\x1fscore\x1eMean"});
      REQUIRE(rows() == 2);
      REQUIRE(cell(0, 1) == "5" && cell(0, 2) == "2.5" && cell(1, 3) == "2");
      lab.undo();
      refuses("group_table", {"team", "value\x1eSum\x1fvalue\x1eSum"});   // the same calculation twice
      refuses("group_table", {"team", "team\x1eSum"});                        // a group column is not a measure
      refuses("group_table", {"team", "value"});                               // no statistic chosen
      refuses("group_table", {"team", "value\x1eMedley"});                    // not a statistic
      refuses("group_table", {"team", "nothing\x1eSum"});                     // not a column
      expect("group_column", {"team", "value", "Sum", "tsum"}, 0, 5, "5");
      expect("group_share", {"team", "value", "share"}, 2, 5, "0.8");
      refuses("group_share", {"team", "team", "share"});
      expect("rolling_stat", {"value", "r", "2", "Max"}, 2, 5, "4");
      expect("rolling_stat", {"value", "r", "2", "Sum"}, 3, 5, "12");
      // Options: every one has a default, so a step saved without it still replays, and a bad choice is refused.
      expect("rolling_stat", {"value", "r", "3", "Sum", "1", "Centered"}, 1, 5, "7");
      expect("rolling_stat", {"value", "r", "3", "Sum"}, 1, 5, "3");   // the default window trails
      refuses("rolling_stat", {"value", "r", "3", "Sum", "1", "Sideways"});
      lab.operation("group_stats", {"team", "value", "Sum", "Yes", "Keep"});
      REQUIRE(rows() == 2);
      lab.undo();
      refuses("group_stats", {"team", "value", "Sum", "Maybe", "Keep"});
      lab.operation("rank", {"value", "rk", "Lowest first", "Last"});
      lab.undo();
      refuses("rank", {"value", "rk", "Lowest first", "Never"});
      lab.operation("frequency", {"team", "Count", "Least frequent first", "Top 10"});
      REQUIRE(rows() == 2);
      lab.undo();
      refuses("frequency", {"team", "Leave out", "Sideways", "All"});
      lab.operation("sample_rows", {"2", "7"});
      REQUIRE(rows() == 2);
      lab.undo();
      refuses("sample_rows", {"2", "-1"});
      refuses("sample_rows", {"9", "1"});
      expect("split_text", {"label", " ", "w"}, 0, 6, "smith");
      expect("extract_text", {"label", "(\\w+) (\\w+)", "n"}, 1, 5, "bob");
      expect("bucketize", {"value", "b", "0, 2, 5, 10"}, 3, 5, "2");
      {
        // A cell in a date format is read as a date: the serial 44440 is 1 September 2021, and a plain number stays a number.
        std::vector<std::string> kept;   // the archive reads each entry when it is closed, so the text lives until then
        kept.reserve(8);
        const auto entry = [&kept](zip_t* archive, const char* name, const std::string& text) {
          kept.push_back(text);
          auto* source = zip_source_buffer(archive, kept.back().data(), kept.back().size(), 0);
          REQUIRE(zip_file_add(archive, name, source, ZIP_FL_OVERWRITE) >= 0);
        };
        const std::string sheet =
            R"(<worksheet xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main"><sheetData>)"
            R"(<row r="1"><c r="A1" t="inlineStr"><is><t>month</t></is></c><c r="B1" t="inlineStr"><is><t>amount</t></is></c></row>)"
            R"(<row r="2"><c r="A2" s="1"><v>44440</v></c><c r="B2"><v>44440</v></c></row>)"
            R"(<row r="3"><c r="A3" s="2"><v>44470.5</v></c><c r="B3"><v>7</v></c></row>)"
            R"(</sheetData></worksheet>)";
        const std::string styles =
            R"(<styleSheet xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main"><numFmts count="1">)"
            R"(<numFmt numFmtId="164" formatCode="dd\-mmm\-yy hh:mm"/></numFmts>)"
            R"(<cellXfs count="3"><xf numFmtId="0"/><xf numFmtId="14"/><xf numFmtId="164"/></cellXfs></styleSheet>)";
        const auto path = (root / "dates.xlsx").string();
        int error = 0;
        zip_t* archive = zip_open(path.c_str(), ZIP_CREATE | ZIP_TRUNCATE, &error);
        REQUIRE(archive != nullptr);
        entry(archive, "[Content_Types].xml", R"(<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"/>)");
        entry(archive, "xl/workbook.xml", R"(<workbook xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main" xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships"><sheets><sheet name="Sheet1" sheetId="1" r:id="rId1"/></sheets></workbook>)");
        entry(archive, "xl/_rels/workbook.xml.rels", R"(<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="rId1" Target="worksheets/sheet1.xml"/></Relationships>)");
        entry(archive, "xl/worksheets/sheet1.xml", sheet);
        entry(archive, "xl/styles.xml", styles);
        REQUIRE(zip_close(archive) == 0);
        std::ifstream in(path, std::ios::binary);
        const std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        Project plain(root / "plain.pbw");
        plain.import_excel("dates.xlsx", bytes);   // the default keeps the serial numbers the file stores
        REQUIRE(plain.grid_json(0, 4).find("2021-09-01") == std::string::npos);
        Project dates(root / "dates.pbw");
        Project::ExcelImport asked;
        asked.dates = true;
        dates.import_excel("dates.xlsx", bytes, asked);
        const auto grid = dates.grid_json(0, 4);
        REQUIRE(grid.find("2021-09-01") != std::string::npos);
        REQUIRE(grid.find("2021-10-01") != std::string::npos);   // 44470.5 is 1 October 2021 at noon
        REQUIRE(grid.find("\"44440\"") != std::string::npos);     // the same serial in a plain cell is still a number
      }
      {
        // An Excel workbook: every sheet becomes a table, kept as CSV like any other source.
        { std::ofstream csv(root / "sheet.csv"); csv << "k,v\na,1\nb,2\nc,3\nd,4\n"; }
        const auto sheet_one = pluss::table::DataFrame::load_csv((root / "sheet.csv").string());
        const auto book = (root / "book.xlsx").string();
        pluss::loader::save_excel(pluss::loader::Workbook{{"Sales", sheet_one}, {"Other", sheet_one}}, book);
        std::ifstream in(book, std::ios::binary);
        const std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        Project excel(root / "excel.pbw");
        excel.import_excel("book.xlsx", bytes);
        const auto listed = JsonReader(excel.state_json()).parse();
        REQUIRE(listed->get("tables")->array.size() == 2);
        REQUIRE(std::stoi(JsonReader(excel.grid_json(0, 8)).parse()->get("totalRows")->scalar) == 4);
        const auto listing = JsonReader(Project::excel_sheets_json(bytes)).parse();
        REQUIRE(listing->get("sheets")->array.size() == 2);
        REQUIRE(listing->get("sheets")->array.at(0).get("name")->scalar == "Sales");
        {
          Project chosen(root / "chosen.pbw");
          Project::ExcelImport only;
          only.sheets = {"Other"};
          chosen.import_excel("book.xlsx", bytes, only);
          REQUIRE(JsonReader(chosen.state_json()).parse()->get("tables")->array.size() == 1);
          Project headless(root / "headless.pbw");
          Project::ExcelImport raw;
          raw.sheets = {"Sales"};
          raw.header = false;
          headless.import_excel("book.xlsx", bytes, raw);
          REQUIRE(std::stoi(JsonReader(headless.grid_json(0, 8)).parse()->get("totalRows")->scalar) == 5);
          Project::ExcelImport bad;
          bad.header_row = 0;
          bool zero = false;
          try { headless.import_excel("again.xlsx", bytes, bad); } catch (const pluss::Error&) { zero = true; }
          REQUIRE(zero);
        }
        bool refused = false;
        try { excel.import_excel("book.xlsx", bytes); } catch (const pluss::Error&) { refused = true; }
        REQUIRE(refused);
        {
          // A sheet with no rows is passed over when the whole workbook is read, and refused only when asked for by name.
          // The fixture is a workbook of a sheet with rows and a sheet with none.
          const auto gapped = (std::filesystem::path(__FILE__).parent_path() / "fixtures" / "blank_sheet.xlsx").string();
          std::ifstream again(gapped, std::ios::binary);
          const std::string gapped_bytes((std::istreambuf_iterator<char>(again)), std::istreambuf_iterator<char>());
          REQUIRE(!gapped_bytes.empty());
          REQUIRE(JsonReader(Project::excel_sheets_json(gapped_bytes)).parse()->get("sheets")->array.size() == 1);
          Project skipped(root / "skipped.pbw");
          skipped.import_excel("gapped.xlsx", gapped_bytes);
          REQUIRE(JsonReader(skipped.state_json()).parse()->get("tables")->array.size() == 1);
          Project asked(root / "asked.pbw");
          Project::ExcelImport blank;
          blank.sheets = {"Blank"};
          bool refused_blank = false;
          try { asked.import_excel("gapped.xlsx", gapped_bytes, blank); } catch (const pluss::Error&) { refused_blank = true; }
          REQUIRE(refused_blank);
        }
      }
      {
        // Forecasting: the seasonal parts of a column, and its next periods with a band that widens with the horizon.
        namespace ops = pluss::bi::editor::operations;
        std::string csv = "month,sales\n";
        for (int i = 0; i < 48; ++i) {
          char row[64];
          std::snprintf(row, sizeof row, "%d-%02d-01,%.3f\n", 2020 + i / 12, i % 12 + 1,
                        100.0 + 2.0 * i + 15.0 * std::sin(2.0 * 3.14159265358979 * (i % 12) / 12.0) + 3.0 * std::sin(i * 1.7));
          csv += row;
        }
        std::ofstream(root / "monthly.csv") << csv;
        const auto raw = pluss::table::DataFrame::load_csv((root / "monthly.csv").string());
        const auto monthly = raw.features("month").kind() == pluss::table::ShelfKind::Timeline ? raw.rename("month", "day") : ops::apply(raw, "to_date", {"month", "day"});
        const auto parts = ops::apply(monthly, "seasonal_parts", {"sales", "12", "Additive", "Sales"});
        REQUIRE(parts.nfeatures() == monthly.nfeatures() + 3 && parts.ncases() == 48);
        const auto seasonal = parts.features("Sales seasonal").as_series().items<double>();
        double cycle = 0.0;
        for (int i = 0; i < 12; ++i) cycle += seasonal[static_cast<std::size_t>(i)];
        REQUIRE(std::abs(cycle) < 1e-9);                                       // a season adds up to nothing
        REQUIRE(parts.features("Sales trend").nnull() == 12);                  // the ends have no trend: missing, not NaN
        REQUIRE(seasonal[0] == seasonal[12] && seasonal[5] == seasonal[41]);   // and repeats
        const auto ahead = ops::apply(monthly, "forecast", {"day", "sales", "Month", "3", "12", "0.95", "1", "1", "1", "1", "1"});
        REQUIRE(ahead.ncases() == 51);
        const auto lower = ahead.features("Lower").as_series().items<double>();
        const auto upper = ahead.features("Upper").as_series().items<double>();
        const auto forecast_values = ahead.features("Forecast").as_series().items<double>();
        REQUIRE(forecast_values[47] == lower[47] && lower[47] == upper[47]);   // the band starts at the last actual value
        for (int h = 48; h < 51; ++h)
          REQUIRE(lower[static_cast<std::size_t>(h)] < forecast_values[static_cast<std::size_t>(h)] &&
                  forecast_values[static_cast<std::size_t>(h)] < upper[static_cast<std::size_t>(h)]);
        REQUIRE(upper[50] - lower[50] > upper[48] - lower[48]);                // wider the further ahead
        REQUIRE(ahead.features("sales").nnull() == 3 && ahead.features("Forecast").nnull() == 47);   // missing, not NaN
        REQUIRE(ahead.features("day").tl().month().as_series().items<double>()[48] == 1.0);   // January 2024 follows December 2023
        // Resampling reads the periods in date order, whatever order the rows come in.
        const auto reversed = monthly.arrange(std::array<std::string_view, 1>{"day"}, false, true);
        const auto per_year = ops::apply(reversed, "resample", {"day", "Year", "Sum"});
        REQUIRE(per_year.ncases() == 4);
        const auto year_values = per_year.features("sales").as_series().items<double>();
        double all_sales = 0.0, year_total = 0.0;
        for (const double v : monthly.features("sales").as_series().items<double>()) all_sales += v;
        for (const double v : year_values) year_total += v;
        REQUIRE(std::abs(all_sales - year_total) < 1e-6);
        const auto refused = [&](auto&& change) { try { change(); } catch (const pluss::Error&) { return true; } return false; };
        REQUIRE(refused([&] { (void)ops::apply(monthly.head(10), "forecast", {"day", "sales", "Month", "3", "12", "0.95", "1", "1", "1", "1", "1"}); }));
        REQUIRE(refused([&] { (void)ops::apply(monthly, "forecast", {"day", "sales", "Fortnight", "3", "12", "0.95", "1", "1", "1", "1", "1"}); }));
      }
      {
        // A title is shown instead of the name; the name stays what everything else uses. It saves with the project.
        Project titled(root / "titled.pbw");
        titled.import_csv("sales.csv", "k,v\na,1\nb,2\n");
        titled.import_csv("other.csv", "k,w\na,3\nb,4\n");
        const auto title_of = [](const Project& project, const std::string& table_name) {
          const auto parsed = JsonReader(project.state_json()).parse();
          for (const auto& table : parsed->get("tables")->array)
            if (table.get("name")->scalar == table_name) return table.get("title")->scalar;
          return std::string("missing");
        };
        titled.retitle_table("sales", "  Monthly sales  ");
        REQUIRE(title_of(titled, "sales") == "Monthly sales");
        REQUIRE(title_of(titled, "other").empty());
        titled.save();
        Project reopened(root / "titled.pbw");
        REQUIRE(title_of(reopened, "sales") == "Monthly sales");
        titled.retitle_table("sales", "");
        REQUIRE(title_of(titled, "sales").empty());
        bool refused_unknown = false, refused_long = false, refused_break = false;
        try { titled.retitle_table("nothing", "x"); } catch (const pluss::Error&) { refused_unknown = true; }
        try { titled.retitle_table("sales", std::string(500, 'x')); } catch (const pluss::Error&) { refused_long = true; }
        try { titled.retitle_table("sales", "a\nb"); } catch (const pluss::Error&) { refused_break = true; }
        REQUIRE(refused_unknown && refused_long && refused_break);
      }
      {
        Project dirty(root / "dirty.pbw");
        dirty.import_csv("d.csv", "a,b,when\n1,x,2024-01-02\n1,x,2024-01-02\n2,y,2024-01-03\n");
        const auto quality = JsonReader(dirty.quality_json()).parse();
        REQUIRE(quality->get("suggestions")->array.size() == 1);
        REQUIRE(quality->get("suggestions")->array.at(0).get("operation")->scalar == "duplicates");
        REQUIRE(quality->get("columns")->array.size() == 3);
      }
      {
        // Duplicates are found across dates and missing text, and the brief report leaves out what scans the whole table.
        Project gaps(root / "gaps.pbw");
        gaps.import_csv("g.csv", "a,note,when\n1,,2024-01-02\n1,,2024-01-02\n2,y,2024-01-03\n3,,\n3,,\n");
        const auto full = JsonReader(gaps.quality_json()).parse();
        REQUIRE(full->get("duplicateRows")->scalar == "2");
        const auto brief = JsonReader(gaps.quality_json(true)).parse();
        REQUIRE(brief->get("duplicateRows")->scalar == "0" && brief->get("suggestions")->array.empty());
        REQUIRE(brief->get("rows")->scalar == "5" && brief->get("columns")->array.size() == 3);
        REQUIRE(brief->get("columns")->array.at(1).get("null")->scalar == "4");
        gaps.operation("duplicates", {});
        REQUIRE(JsonReader(gaps.grid_json(0, 8)).parse()->get("totalRows")->scalar == "3");
      }
      {
        // A whole-number key beside a decimal key (as after "Convert to number") links, and the list still opens.
        Project mixed(root / "mixed-keys.pbw");
        mixed.import_csv("orders.csv", "order,customer\n1,100\n2,101\n3,100\n");
        mixed.import_csv("people.csv", "id,name\n100.0,Ann\n101.0,Bo\n102.0,Cy\n");
        mixed.relate("orders", "customer", "people", "id");
        const auto overview = JsonReader(mixed.relations_json()).parse();
        const auto& link = overview->get("relations")->array.at(0);
        REQUIRE(link.get("cardinality")->scalar == "many-to-one" && link.get("leftOrphans")->scalar == "0");
        REQUIRE(link.get("rightOrphans")->scalar == "1");
      }
      {
        // A formula reads a column of a linked table as [table.column]; the column is joined on for the formula only.
        Project priced(root / "priced.pbw");
        priced.import_csv("items.csv", "id,price\n1,2.5\n2,4\n");
        priced.import_csv("lines.csv", "item,qty\n1,2\n2,3\n1,4\n9,1\n");
        priced.relate("lines", "item", "items", "id");
        const auto refused = [&](auto&& change) { try { change(); } catch (const pluss::Error&) { return true; } return false; };
        priced.select_table("lines");
        priced.formula_column("amount", "[qty] * [items.price]");
        const auto grid = priced.grid_json(0, 10);
        REQUIRE(grid.find("amount") != std::string::npos && grid.find("12") != std::string::npos && grid.find("10") != std::string::npos);
        REQUIRE(grid.find("items.price") == std::string::npos && grid.find("price") == std::string::npos);   // nothing of the joined table stays
        REQUIRE(refused([&] { priced.formula_column("bad", "[qty] * [items.cost]"); }));
      }
      {
        // Columns written with a short table prefix are matched by what follows it: the many side points at the one side.
        Project shop(root / "prefixed.pbw");
        shop.import_csv("orders.csv", "o_orderkey,o_custkey\n1,7\n2,7\n3,8\n");
        shop.import_csv("lineitem.csv", "l_orderkey,l_qty\n1,5\n1,6\n2,1\n3,2\n3,4\n");
        shop.import_csv("customer.csv", "c_custkey,c_name\n7,Ada\n8,Bo\n");
        const auto overview = JsonReader(shop.relations_json()).parse();
        std::set<std::string> suggested;
        for (const auto& item : overview->get("suggestions")->array)
          suggested.insert(item.get("left")->scalar + "." + item.get("leftKey")->scalar + ">" + item.get("right")->scalar + "." + item.get("rightKey")->scalar +
                           ":" + item.get("cardinality")->scalar);
        REQUIRE(suggested.contains("lineitem.l_orderkey>orders.o_orderkey:many-to-one"));
        REQUIRE(suggested.contains("orders.o_custkey>customer.c_custkey:many-to-one"));
        REQUIRE(suggested.size() == 2);   // l_qty and c_name are not keys
        // A view that cannot wait gets the links at once and counts them one at a time.
        shop.relate("lineitem", "l_orderkey", "orders", "o_orderkey");
        const auto quick = JsonReader(shop.relations_json(false)).parse();
        REQUIRE(quick->get("counted")->scalar == "false" && quick->get("suggestions")->array.empty());
        REQUIRE(quick->get("relations")->array.at(0).get("pending")->scalar == "true");
        REQUIRE(quick->get("relations")->array.at(0).get("cardinality") == nullptr);
        const auto one = JsonReader(shop.relation_audit_json(0)).parse();
        REQUIRE(one->get("cardinality")->scalar == "many-to-one" && one->get("leftOrphans")->scalar == "0");
        const auto full = JsonReader(shop.relations_json()).parse();
        REQUIRE(full->get("counted")->scalar == "true" && full->get("relations")->array.at(0).get("cardinality")->scalar == "many-to-one");
        bool refused_link = false;
        try { (void)shop.relation_audit_json(5); } catch (const pluss::Error&) { refused_link = true; }
        REQUIRE(refused_link);
      }
      {
        // Relations: suggested from shared column names, validated, audited, saved and reloaded.
        Project bank(root / "bank.pbw");
        bank.import_csv("account.csv", "account_id,district_id\n1,10\n2,10\n3,20\n");
        bank.import_csv("disp.csv", "disp_id,account_id,kind\n1,1,OWNER\n2,1,USER\n3,2,OWNER\n4,9,OWNER\n");
        bank.import_csv("district.csv", "district_id,name\n10,Prague\n20,Brno\n");
        auto overview = JsonReader(bank.relations_json()).parse();
        REQUIRE(overview->get("tables")->array.size() == 3 && overview->get("relations")->array.empty());
        std::set<std::string> suggested;
        for (const auto& item : overview->get("suggestions")->array)
          suggested.insert(item.get("left")->scalar + "." + item.get("leftKey")->scalar + ">" + item.get("right")->scalar + "." + item.get("rightKey")->scalar +
                           ":" + item.get("cardinality")->scalar);
        REQUIRE(suggested.contains("disp.account_id>account.account_id:many-to-one"));
        REQUIRE(suggested.contains("account.district_id>district.district_id:many-to-one"));
        REQUIRE(suggested.size() == 2);   // `kind` and `name` are shared by no table, and neither side of anything else is unique
        bank.relate("disp", "account_id", "account", "account_id");
        overview = JsonReader(bank.relations_json()).parse();
        const auto& link = overview->get("relations")->array.at(0);
        REQUIRE(link.get("cardinality")->scalar == "many-to-one");
        REQUIRE(link.get("leftOrphans")->scalar == "1");     // disp row 4 points at an account that does not exist
        REQUIRE(link.get("rightOrphans")->scalar == "1");    // account 3 has no disp row
        REQUIRE(overview->get("suggestions")->array.size() == 1);
        const auto refused = [&](auto&& change) { try { change(); } catch (const pluss::Error&) { return true; } return false; };
        REQUIRE(refused([&] { bank.relate("account", "account_id", "disp", "account_id"); }));     // the same link, other way round
        REQUIRE(refused([&] { bank.relate("disp", "account_id", "disp", "disp_id"); }));            // one table
        REQUIRE(refused([&] { bank.relate("disp", "account_id", "district", "name"); }));           // different kinds of values
        REQUIRE(refused([&] { bank.relate("disp", "nobody", "account", "account_id"); }));
        REQUIRE(refused([&] { bank.relate("disp", "account_id", "ghost", "account_id"); }));
        REQUIRE(refused([&] { bank.unrelate(5); }));
        REQUIRE(JsonReader(bank.state_json()).parse()->get("relations")->array.size() == 1);
        bank.save();
        Project again(root / "bank.pbw");
        const auto kept = JsonReader(again.relations_json()).parse();
        REQUIRE(kept->get("relations")->array.size() == 1 && kept->get("relations")->array.at(0).get("leftKey")->scalar == "account_id");
        again.unrelate(0);
        REQUIRE(JsonReader(again.relations_json()).parse()->get("relations")->array.empty());
      }
      // A list argument survives saving and reopening.
      lab.operation("duplicates_by", {"team\x1flabel", "First"});
      lab.save();
      Project reopened(root / "lab.pbw");
      REQUIRE(std::stoi(JsonReader(reopened.grid_json(0, 8)).parse()->get("totalRows")->scalar) == 4);
    }
    {
      // Steps can be reordered; a move that breaks a later step is refused and changes nothing. Page defaults sit between
      // the project's and a visual's own, and a portable project can be saved under a new name too.
      Project ordered(root / "ordered.pbw");
      ordered.import_csv("s.csv", "group,value\na,1\nb,5\nc,9\n");
      ordered.filter("value", "gt", "2");
      ordered.sort("value", false, true);
      auto steps = [&] { return JsonReader(ordered.state_json()).parse()->get("steps")->array; };
      const auto first = std::stoull(steps().at(0).get("id")->scalar), second = std::stoull(steps().at(1).get("id")->scalar);
      ordered.move_step(first, 1);
      REQUIRE(std::stoull(steps().at(0).get("id")->scalar) == second);
      REQUIRE(std::stoull(steps().at(1).get("id")->scalar) == first);
      bool bad = false;
      try { ordered.move_step(first, 9); } catch (const pluss::Error&) { bad = true; }
      REQUIRE(bad);
      ordered.page_command("bind", 0, {}, "group", "value", {}, "column", 0, {});
      ordered.set_defaults(R"({"showLegend":"true"})");
      ordered.set_page_defaults(0, R"({"showLegend":"false","titleSize":"150"})");
      ordered.save();
      Project pages(root / "ordered.pbw");
      auto page = JsonReader(pages.report_json()).parse()->get("report")->get("pages")->array.at(0);
      REQUIRE(page.get("defaults")->get("titleSize")->scalar == "150");
      ordered.save_as(root / "ordered.pbi");
      REQUIRE(fs::exists(root / "ordered.pbi"));
      Project portable(root / "ordered.pbi");
      REQUIRE(portable.report_json().find("\"titleSize\":\"150\"") != std::string::npos);
    }
    {
      // A card is a grid of cells on a flowing page; plots go into its cells, and the grid saves and loads with the page.
      {
        // A container is a line of items, horizontal or vertical. It holds cards, plots and other containers; a card holds plots only.
        Project nested(root / "nested.pbw");
        nested.import_csv("c.csv", "Region,Sales\nA,1\nB,2\n");
        nested.page_command("bind", 0, {}, "Region", "Sales", {}, "column", 0, {});
        const auto page_of = [&] { return JsonReader(nested.report_json()).parse()->get("report")->get("pages")->array.at(0); };
        const auto refused = [&](auto&& act) { try { act(); } catch (const pluss::Error&) { return true; } return false; };
        REQUIRE(refused([&] { nested.card_command("addContainer", 0, "diagonal", 2, 0); }));   // a direction is horizontal or vertical
        REQUIRE(refused([&] { nested.card_command("addContainer", 0, "horizontal", 0, 0); }));
        nested.card_command("addContainer", 0, "vertical", 2, 0);
        {
          const auto first = page_of().get("cards")->array.at(0);
          REQUIRE(first.get("name")->scalar == "Container 1");
          REQUIRE(first.get("direction")->scalar == "vertical");
          REQUIRE(first.get("columns")->scalar == "1");   // items one above the next: one column, a row each
          REQUIRE(first.get("rows")->scalar == "2");
        }
        nested.card_command("nestCard", 0, "Container 1", 2, 1, 1);   // a card of two cells in the first item
        REQUIRE(refused([&] { nested.card_command("nestCard", 0, "Container 1", 1, 1, 1); }));   // the item is taken
        nested.card_command("nestCard", 0, "Container 1", 2, 0, 2, 0, "horizontal");   // a container of two items in the second
        nested.page_command("insert", 0, "Card 1", "Region", "Sales", {}, "column", 1, {});
        REQUIRE(refused([&] { nested.card_command("nestCard", 0, "Card 1", 1, 1, 2); }));   // a card holds no card
        nested.page_command("insert", 0, "Container 2", "Region", "Sales", {}, "column", 2, {});
        nested.save_as(root / "nested.pbi");
        Project reopened(root / "nested.pbi");
        const auto again = JsonReader(reopened.report_json()).parse()->get("report")->get("pages")->array.at(0);
        REQUIRE(again.get("cards")->array.size() == 3);
        REQUIRE(again.get("cards")->array.at(0).get("direction")->scalar == "vertical");
        REQUIRE(again.get("cards")->array.at(1).get("direction") == nullptr);   // a card has no direction
        REQUIRE(again.get("cards")->array.at(2).get("direction")->scalar == "horizontal");
        REQUIRE(again.get("visuals")->array.size() == 3);
      }
      {
        // On a layout of rows and columns, a container takes a cell or a merged block like a card does, and the file reopens.
        Project shared(root / "shared.pbw");
        shared.import_csv("c.csv", "Region,Sales\nA,1\nB,2\n");
        shared.page_command("bind", 0, {}, "Region", "Sales", {}, "column", 0, {});
        shared.plot_layout(0, 2, 1);
        shared.card_command("addContainer", 0, "vertical", 2, 0);
        shared.card_command("nestCard", 0, "Container 1", 2, 1, 1);
        shared.page_command("insert", 0, "Card 1", "Region", "Sales", {}, "column", 1, {});
        shared.page_command("insert", 0, "Container 1", "Region", "Sales", {}, "column", 2, {});
        shared.save();
        Project reopened(root / "shared.pbw");
        const auto again = JsonReader(reopened.report_json()).parse()->get("report")->get("pages")->array.at(0);
        REQUIRE(again.get("cards")->array.size() == 2);
        REQUIRE(again.get("visuals")->array.size() == 3);
      }
      {
        // Containers nest to the policy's depth, then one more is refused.
        Project deep(root / "deep.pbw");
        deep.import_csv("c.csv", "Region,Sales\nA,1\nB,2\n");
        deep.page_command("bind", 0, {}, "Region", "Sales", {}, "column", 0, {});
        deep.card_command("addContainer", 0, "horizontal", 1, 0);
        for (std::size_t level = 2; level <= EditorPolicy::max_card_depth; ++level)
          deep.card_command("nestCard", 0, "Container " + std::to_string(level - 1), 1, 0, 1, 0, "vertical");
        bool refused_deeper = false;
        try { deep.card_command("nestCard", 0, "Container " + std::to_string(EditorPolicy::max_card_depth), 1, 0, 1, 0, "vertical"); } catch (const pluss::Error&) { refused_deeper = true; }
        REQUIRE(refused_deeper);
      }
      {
        {   // A card's total and mean skip the cells that are missing: 1, a gap and 2 add to 3, and their mean is 1.5.
          Project gaps(root / "gaps.pbw");
          gaps.import_csv("g.csv", "Region,Sales,Units\nA,1,2\nB,,2\nC,2,2\n");
          gaps.page_command("bind", 0, {}, {}, "Sales", {}, "kpi");
          const auto card = [&] { return JsonReader(gaps.report_json()).parse()->get("summary")->get("svg")->scalar; };
          gaps.format_chart(0, R"({"kpiStyle":"decimal","kpiPlaces":"1"})", {}, {});
          REQUIRE(card().find("3.0") != std::string::npos);
          gaps.format_chart(0, R"({"kpiAggregate":"mean"})", {}, {});
          REQUIRE(card().find("1.5") != std::string::npos);
          // A formula over column totals gives the value: 3 of sales over 6 of units is 0.5, and a benchmark formula gives the comparison.
          gaps.format_chart(0, R"j({"kpiFormula":"SUM(data[Sales]) / SUM(data[Units])","kpiCompare":"column","kpiBenchmarkFormula":"SUM(data[Units]) / 12"})j", {}, {});
          const auto formulated = card();
          REQUIRE(formulated.find(">0.5<") != std::string::npos);
          REQUIRE(formulated.find("vs 0.5") != std::string::npos);   // 6 / 12
          gaps.format_chart(0, R"j({"kpiDivideBy":"Units"})j", {}, {});   // a formula holds its own division: a divisor set beside it is not applied again
          REQUIRE(card().find(">0.5<") != std::string::npos);
          gaps.format_chart(0, R"j({"kpiFormula":"SUM(data[Region])"})j", {}, {});
          REQUIRE(JsonReader(gaps.report_json()).parse()->get("error") != nullptr);   // a text column cannot be totalled
          gaps.format_chart(0, R"j({"kpiFormula":"SUM(data[Sales])"})j", {}, {});
          gaps.share_html(root / "formula.html");
          {
            std::ifstream shared(root / "formula.html");
            const std::string html((std::istreambuf_iterator<char>(shared)), std::istreambuf_iterator<char>());
            REQUIRE(html.find("\"formula\":\"SUM(data[Sales])\"") != std::string::npos);   // the shared file carries the formula for the reader's filters
          }
        }
        // A canvas page: sections that never overlap, and cards that stay inside them. It saves and reopens, and no move reads the data.
        Project sheet(root / "canvas.pbw");
        sheet.import_csv("c.csv", "Region,Sales\nA,1\nB,2\n");
        sheet.page_command("bind", 0, {}, "Region", "Sales", {}, "column", 0, {});
        sheet.page_command("addCanvas", 0);
        sheet.page_command("select", 1);
        const auto page_of = [&] { return JsonReader(sheet.report_json()).parse()->get("report")->get("pages")->array.at(1); };
        const auto refused = [&](auto&& act) { try { act(); } catch (const pluss::Error&) { return true; } return false; };
        REQUIRE(page_of().get("canvas")->scalar == "true");
        REQUIRE(refused([&] { sheet.canvas_command("addPanel", 0, {}, 10, 10); }));   // the active page is the grid page until the canvas page is picked: refused
        sheet.canvas_command("addPanel", 1, {}, 0, 0, 1000, 200);                      // a band across the top
        sheet.canvas_command("addPanel", 1, {}, 0, 210, 300, 790);                     // a block on the left, snapped under the band
        {   // a geometry command is answered with the boxes alone
          const auto light = sheet.canvas_json(1);
          REQUIRE(light.find("\"canvasOnly\":true") != std::string::npos);
          REQUIRE(light.find("\"panels\":[{\"name\":") != std::string::npos);
          REQUIRE(light.find("\"pages\"") == std::string::npos);
          REQUIRE(refused([&] { (void)sheet.canvas_json(99); }));
        }
        REQUIRE(refused([&] { sheet.canvas_command("addPanel", 1, {}, 100, 100, 300, 300); }));   // that point is on the band
        sheet.canvas_command("dragEdge", 1, "Section 2", 600, 0, 0, 0, "right");     // widening the block makes room first
        const auto panels = page_of().get("panels")->array;
        REQUIRE(panels.size() == 2);
        REQUIRE(panels.at(1).get("w")->scalar == "600");
        REQUIRE(page_of().get("stageAspect")->scalar == "1.250000");   // every canvas page has one fixed shape, so a card can be drawn for its own
        sheet.report_setting("canvasShape", "16:9");                                   // the canvas shape is a report setting
        REQUIRE(page_of().get("stageAspect")->scalar.substr(0, 5) == "1.777");
        REQUIRE(refused([&] { sheet.report_setting("canvasShape", "wide"); }));
        sheet.report_setting("canvasShape", "5:4");
        sheet.report_setting("cardPadding", "compact");                                // the padding of a card is a report setting, for the editor and the shared report
        REQUIRE(refused([&] { sheet.report_setting("cardPadding", "huge"); }));
        sheet.report_setting("cardPadding", "normal");
        sheet.canvas_command("addPanel", 1, {}, 610, 210, 390, 790);                   // the gap to its right
        REQUIRE(refused([&] { sheet.canvas_command("removePanel", 1, "Section 9"); }));
        // A card goes into a section at the first free box, and moves only inside it.
        sheet.page_command("insert", 1, "Section 2", "Region", "Sales", {}, "column", 0, {});
        sheet.page_command("insert", 1, "Section 2", "Region", "Sales", {}, "column", 0, {});
        REQUIRE(page_of().get("visuals")->array.size() == 2);
        REQUIRE(page_of().get("visuals")->array.at(0).get("panel")->scalar == "Section 2");
        // A section takes any name its owner types; its cards follow the new name, and two sections never share one.
        sheet.canvas_command("renameSection", 1, "Section 2", 0, 0, 0, 0, "  Revenue  ", 0);
        REQUIRE(page_of().get("visuals")->array.at(0).get("panel")->scalar == "Revenue");
        REQUIRE(refused([&] { sheet.canvas_command("renameSection", 1, "Revenue", 0, 0, 0, 0, "Section 1", 0); }));
        REQUIRE(refused([&] { sheet.canvas_command("renameSection", 1, "Revenue", 0, 0, 0, 0, "   ", 0); }));
        REQUIRE(refused([&] { sheet.canvas_command("renameSection", 1, "Nowhere", 0, 0, 0, 0, "Costs", 0); }));
        sheet.canvas_command("renameSection", 1, "Revenue", 0, 0, 0, 0, "Section 2", 0);
        REQUIRE(page_of().get("visuals")->array.at(0).get("settings")->get("showCards")->scalar == "false");
        REQUIRE(page_of().get("visuals")->array.at(0).get("settings")->get("cardAlign")->scalar == "left");   // and starts at the left   // no summary tiles on a canvas card
        sheet.ask(1, "top 1 Region by Sales", "Section 2");   // an answer to a question goes into the section asked for
        REQUIRE(page_of().get("visuals")->array.size() == 3);
        REQUIRE(page_of().get("visuals")->array.at(2).get("panel")->scalar == "Section 2");
        REQUIRE(page_of().get("visuals")->array.at(2).get("settings")->get("showCards")->scalar == "false");   // the answer keeps the canvas defaults
        sheet.visual_command("removeVisual", 1, 2);   // take the answer off again
        REQUIRE(refused([&] { sheet.canvas_command("putCard", 1, "Section 2", 100, 100, 0, 0, {}, 1); }));   // on the first card
        sheet.canvas_command("putCard", 1, "Section 2", 600, 0, 0, 0, {}, 1);
        REQUIRE(refused([&] { sheet.canvas_command("removePanel", 1, "Section 2"); }));                      // it holds cards
        sheet.canvas_command("evenPanel", 1, "Section 2", 0, 0, 0, 0, {}, 0);                                 // equal shares of the section
        {
          const auto cards = page_of().get("visuals")->array;
          REQUIRE(cards.at(0).get("bw")->scalar == "1000");   // a tall section stacks its two cards
          REQUIRE(cards.at(1).get("bw")->scalar == "1000");
          REQUIRE(cards.at(0).get("bh")->scalar == "500");
          REQUIRE(cards.at(1).get("by")->scalar == "500");
        }
        REQUIRE(refused([&] { sheet.canvas_command("evenPanel", 1, "Section 9", 0, 0, 0, 0, {}, 0); }));
        sheet.canvas_command("evenPanel", 1, "Section 2", 0, 0, 900, 300, {}, 0);   // drawn wide and short, the two cards sit side by side
        REQUIRE(page_of().get("visuals")->array.at(0).get("bw")->scalar == "500");
        REQUIRE(page_of().get("visuals")->array.at(1).get("bx")->scalar == "500");
        sheet.canvas_command("evenPanel", 1, "Section 2", 0, 0, 300, 900, {}, 0);   // drawn tall and narrow, they stack
        REQUIRE(page_of().get("visuals")->array.at(1).get("by")->scalar == "500");
        {   // a card holds pockets: the main one fills it until a text pocket takes the lower third
          sheet.canvas_command("addPocket", 1, {}, 0, 0, 0, 0, "BM: 3.81 bn", 0);
          const auto card = page_of().get("visuals")->array.at(0);
          REQUIRE(card.get("pockets")->array.size() == 1);
          REQUIRE(card.get("main")->get("h")->scalar == "667");
          REQUIRE(card.get("pockets")->array.at(0).get("text")->scalar == "BM: 3.81 bn");
          REQUIRE(card.get("pockets")->array.at(0).get("box")->get("y")->scalar == "667");
          sheet.canvas_command("textPocket", 1, "Pocket 1", 0, 0, 0, 0, "BM: 4.00 bn", 0);
          sheet.canvas_command("stylePocket", 1, "Pocket 1", 0, 0, 0, 0, "{\"size\":\"140\",\"margin\":\"20\"}", 0);
          sheet.canvas_command("stylePocket", 1, "main", 0, 0, 0, 0, "{\"align\":\"left\"}", 0);
          sheet.canvas_command("dragPocketEdge", 1, "Pocket 1", 0, 600, 0, 0, "top", 0);
          sheet.canvas_command("styleSection", 1, "Section 2", 0, 0, 0, 0, "{\"background\":\"#ffeef8\",\"border\":\"thin\"}", 0);
          sheet.canvas_command("styleCard", 1, {}, 0, 0, 0, 0, "{\"padding\":\"10\"}", 0);
          REQUIRE(refused([&] { sheet.canvas_command("stylePocket", 1, "Pocket 1", 0, 0, 0, 0, "{\"colour\":\"red\"}", 0); }));   // not a style setting
          REQUIRE(refused([&] { sheet.canvas_command("removePocket", 1, "main", 0, 0, 0, 0, {}, 0); }));
          REQUIRE(refused([&] { sheet.canvas_command("textPocket", 1, "Pocket 9", 0, 0, 0, 0, "x", 0); }));
          sheet.canvas_command("evenPocket", 1, {}, 0, 0, 300, 600, {}, 0);   // drawn tall, the two pockets stack
          REQUIRE(page_of().get("visuals")->array.at(0).get("main")->get("h")->scalar == "500");
          REQUIRE(page_of().get("visuals")->array.at(0).get("pockets")->array.at(0).get("box")->get("h")->scalar == "500");
          // a pocket that is removed gives its room back, so the card keeps no empty strip
          sheet.canvas_command("addPocket", 1, {}, 0, 0, 0, 0, "note", 0);
          REQUIRE(page_of().get("visuals")->array.at(0).get("main")->get("h")->scalar != "500");
          sheet.canvas_command("removePocket", 1, "Pocket 2", 0, 0, 0, 0, {}, 0);
          REQUIRE(page_of().get("visuals")->array.at(0).get("main")->get("h")->scalar == "500");
        }
        REQUIRE(refused([&] { sheet.page_command("insert", 1, "Section 7", "Region", "Sales", {}, "column", 0, {}); }));
        REQUIRE(sheet.canvas_preview(1, "Section 2", 5, 215, 0, 0, "").find("\"x\"") != std::string::npos);   // a section may land there
        REQUIRE(sheet.canvas_preview(1, "Section 2", 100, 100, 0, 0, "") == "null");                          // that point is on the band
        sheet.save();
        Project reopened(root / "canvas.pbw");
        const auto again = JsonReader(reopened.report_json()).parse()->get("report")->get("pages")->array.at(1);
        REQUIRE(again.get("canvas")->scalar == "true");
        REQUIRE(again.get("panels")->array.size() == 3);
        REQUIRE(again.get("visuals")->array.size() == 2);
        REQUIRE(again.get("visuals")->array.at(1).get("by")->scalar == "500");   // kept by the equal layout
        REQUIRE(again.get("visuals")->array.at(0).get("pockets")->array.at(0).get("text")->scalar == "BM: 4.00 bn");
        REQUIRE(again.get("visuals")->array.at(0).get("pockets")->array.at(0).get("style")->get("size")->scalar == "140");
        REQUIRE(again.get("panels")->array.at(1).get("style")->get("background")->scalar == "#ffeef8");
      }
      {
        // A smaller layout keeps each plot and card at its row and column; it only drops the empty rows.
        Project trimmed(root / "trimmed.pbw");
        trimmed.import_csv("c.csv", "Region,Sales\nA,1\nB,2\n");
        trimmed.page_command("bind", 0, {}, "Region", "Sales", {}, "column", 0, {});
        trimmed.plot_layout(0, 2, 4);
        trimmed.page_command("insert", 0, {}, "Region", "Sales", {}, "column", 4, {});
        trimmed.plot_layout(0, 2, 2);
        const auto kept = JsonReader(trimmed.report_json()).parse()->get("report")->get("pages")->array.at(0);
        REQUIRE(kept.get("rows")->scalar == "2");
        REQUIRE(kept.get("visuals")->array.at(1).get("cell")->scalar == "4");   // the second row, second column, where it stood
      }
      Project carded(root / "card.pbw");
      carded.import_csv("c.csv", "Region,Sales\nA,1\nB,2\n");
      carded.page_command("bind", 0, {}, "Region", "Sales", {}, "column", 0, {});
      REQUIRE(carded.report_json().find("\"card\"") == std::string::npos);
      carded.card_command("addCard", 0, {}, 2, 1);                                   // an empty card of one row, two cells
      const auto cards_of = [&] { return JsonReader(carded.report_json()).parse()->get("report")->get("pages")->array.at(0); };
      REQUIRE(cards_of().get("cards")->array.at(0).get("name")->scalar == "Card 1");
      REQUIRE(cards_of().get("cards")->array.at(0).get("columns")->scalar == "2");
      carded.page_command("insert", 0, "Card 1", "Region", "Sales", {}, "horizontal", 2, {});   // the second cell first
      carded.page_command("insert", 0, "Card 1", "Region", "Sales", {}, "column", 1, {});
      const auto page_now = cards_of();
      const auto& shown = page_now.get("visuals")->array;
      REQUIRE(shown.size() == 3);
      REQUIRE(shown.at(1).get("card")->scalar == "Card 1");
      REQUIRE(shown.at(1).get("slot")->scalar == "2");
      REQUIRE(shown.at(2).get("slot")->scalar == "1");
      bool taken = false, outside = false, shrunk = false;
      try { carded.page_command("insert", 0, "Card 1", "Region", "Sales", {}, "column", 1, {}); } catch (const pluss::Error&) { taken = true; }
      try { carded.page_command("insert", 0, "Card 1", "Region", "Sales", {}, "column", 3, {}); } catch (const pluss::Error&) { outside = true; }
      try { carded.card_command("resizeCard", 0, "Card 1", 1, 1); } catch (const pluss::Error&) { shrunk = true; }
      REQUIRE(taken);
      REQUIRE(outside);
      REQUIRE(shrunk);   // two plots would not fit one cell
      carded.card_command("resizeCard", 0, "Card 1", 2, 2);                           // a taller card keeps each plot in its row and column
      REQUIRE(cards_of().get("visuals")->array.at(2).get("slot")->scalar == "1");
      // The rows of a card can have unequal heights: one positive number for each row, kept in the file.
      const auto refused_heights = [&](const std::string& text) { try { carded.card_command("heightCard", 0, "Card 1", 0, 0, 0, 0, text); } catch (const pluss::Error&) { return true; } return false; };
      REQUIRE(refused_heights("1"));       // one number short
      REQUIRE(refused_heights("1,0"));     // a row needs height
      REQUIRE(refused_heights("1,tall"));
      carded.card_command("heightCard", 0, "Card 1", 0, 0, 0, 0, "1,3");
      REQUIRE(cards_of().get("cards")->array.at(0).get("heights")->scalar == "1,3");
      // The columns of a card have widths the same way: one positive number for each column.
      const auto refused_widths = [&](const std::string& text) { try { carded.card_command("weightCard", 0, "Card 1", 0, 0, 0, 0, text); } catch (const pluss::Error&) { return true; } return false; };
      REQUIRE(refused_widths("1"));
      REQUIRE(refused_widths("1,0"));
      carded.card_command("weightCard", 0, "Card 1", 0, 0, 0, 0, "1,2");
      REQUIRE(cards_of().get("cards")->array.at(0).get("weights")->scalar == "1,2");
      // The room inside a card: padding then gap, in rem.
      const auto refused_space = [&](const std::string& text) { try { carded.card_command("spaceCard", 0, "Card 1", 0, 0, 0, 0, text); } catch (const pluss::Error&) { return true; } return false; };
      REQUIRE(refused_space("1"));
      REQUIRE(refused_space("-1,1"));
      REQUIRE(refused_space("1,100"));
      carded.card_command("spaceCard", 0, "Card 1", 0, 0, 0, 0, "1,0.5");
      REQUIRE(cards_of().get("cards")->array.at(0).get("space")->scalar == "1,0.5");
      carded.save_as(root / "card.pbi");
      Project reopened(root / "card.pbi");
      auto reread = JsonReader(reopened.report_json()).parse()->get("report")->get("pages")->array.at(0);
      REQUIRE(reread.get("cards")->array.at(0).get("heights")->scalar == "1,3");
      REQUIRE(reread.get("cards")->array.at(0).get("weights")->scalar == "1,2");
      REQUIRE(reread.get("cards")->array.at(0).get("space")->scalar == "1,0.5");
      REQUIRE(reread.get("cards")->array.at(0).get("rows")->scalar == "2");
      REQUIRE(reread.get("visuals")->array.at(1).get("slot")->scalar == "2");
      carded.card_command("removeCard", 0, "Card 1", 0, 0);                            // its plots stand on their own again
      REQUIRE(carded.report_json().find("\"card\"") == std::string::npos);
    }
    {
      // A plot that stands on its own can be taken into a free cell of a card; a taken cell is refused.
      Project taken(root / "take.pbw");
      taken.import_csv("t.csv", "Region,Sales\nA,1\nB,2\n");
      taken.page_command("bind", 0, {}, "Region", "Sales", {}, "column", 0, {});
      taken.page_command("insert", 0, {}, "Region", "Sales", {}, "horizontal", 0, {});
      taken.card_command("addCard", 0, {}, 2, 1);
      const auto shown = [&] { return JsonReader(taken.report_json()).parse()->get("report")->get("pages")->array.at(0); };
      REQUIRE(shown().get("visuals")->array.size() == 2);
      taken.card_command("takePlot", 0, "Card 1", 0, 0, 2, 1);                         // the second plot goes to the card's second cell
      REQUIRE(shown().get("visuals")->array.size() == 2);
      REQUIRE(shown().get("visuals")->array.at(1).get("card")->scalar == "Card 1");
      REQUIRE(shown().get("visuals")->array.at(1).get("slot")->scalar == "2");
      const auto first = shown().get("visuals")->array.at(0);
      REQUIRE((!first.get("card") || first.get("card")->scalar.empty()));
      bool busy = false, twice = false;
      try { taken.card_command("takePlot", 0, "Card 1", 0, 0, 2, 0); } catch (const pluss::Error&) { busy = true; }
      try { taken.card_command("takePlot", 0, "Card 1", 0, 0, 1, 1); } catch (const pluss::Error&) { twice = true; }
      REQUIRE(busy);                                                                     // that cell holds a plot
      REQUIRE(twice);                                                                    // the plot is already in the card
    }
    {
    // A change to the report is one step of the history: undo puts the report back, redo brings the change again, and a change that alters
    // nothing is not a step.
    using namespace pluss::bi::editor;
    Project project(root / "report_history.pbw");
    project.import_csv("sales.csv", "region,amount\nEast,1\nWest,2\n");
    const auto first = project.report_state();
    project.page_command("add", 0, {});
    const auto second = project.report_state();
    REQUIRE(second != first);
    project.note_report(first);
    project.note_report(second);   // nothing changed since: not a step
    project.undo();
    REQUIRE(project.report_state() == first);
    project.redo();
    REQUIRE(project.report_state() == second);
    project.undo();
    project.undo();   // nothing left to undo: the report stays as it was
    REQUIRE(project.report_state() == first);
  }
  {
    // A recovery copy exists only for work that is not saved: looking around writes none, an edit writes one, a save removes it.
    using namespace pluss::bi::editor;
    Project project(root / "recovery.pbw");
    project.import_csv("trade.csv", "a,b\n1,2\n");
    project.save();
    const auto copy = Project::recovery_path(root / "recovery.pbw");
    project.checkpoint();
    REQUIRE(!std::filesystem::exists(copy));   // nothing changed since the save
    project.mark_edited();
    project.checkpoint();
    REQUIRE(std::filesystem::exists(copy));    // an edit is kept until it is saved
    project.save();
    REQUIRE(!std::filesystem::exists(copy));
    project.checkpoint();
    REQUIRE(!std::filesystem::exists(copy));   // a checkpoint after a save, with no edit since, leaves nothing to recover
  }
  {
      // The layout of one number card (its lines, text boxes and trend box) is copied to the others; each keeps its own value.
      Project cards(root / "layout.pbw");
      cards.import_csv("l.csv", "Region,Sales,Profit\nA,1,5\nB,2,6\n");
      cards.page_command("bind", 0, {}, {}, "Sales", {}, "kpi");
      cards.page_command("insert", 0, {}, {}, "Profit", {}, "kpi", 0, {});
      cards.visual_command("selectVisual", 0, 0, 0, 0, 0);
      cards.format_chart(0, R"({"kpiParts":"false","kpiTexts":"[{\"x\":0.1,\"y\":0.1,\"w\":0.8,\"h\":0.3,\"text\":\"{value}\"}]"})", {}, {});
      cards.visual_command("copyLayout", 0, 0, 0, 0, 0);
      cards.visual_command("selectVisual", 0, 1, 0, 0, 0);
      const auto second = cards.report_json();
      REQUIRE(second.find("\"kpiParts\":\"false\"") != std::string::npos);
      REQUIRE(second.find("Profit") != std::string::npos);
      {
        namespace kpi = pluss::bi::editor::kpi;
        const pluss::bi::editor::NumberFormat plain;
        kpi::Card tall;
        tall.format = &plain;
        tall.value = 1;
        tall.texts.push_back({0.1, 0.1, 0.8, 0.6, "x", "centre", 0.1, 500, -1, {}, "top"});
        const auto top = kpi::svg(tall);
        tall.texts[0].valign = "bottom";
        const auto bottom = kpi::svg(tall);
        const auto at = [](const std::string& svg) { const auto from = svg.find("<text x=", svg.find("text-0")); const auto y = svg.find(" y=\"", from) + 4; return std::stod(svg.substr(y, 8)); };
        REQUIRE(at(top) < at(bottom));   // the text sits higher when placed at the top of its frame
        // A long bold name in a narrow frame shrinks to the frame instead of running past it.
        kpi::Card narrow;
        narrow.format = &plain;
        narrow.value = 1;
        narrow.height = 200;
        narrow.texts.push_back({0.1, 0.1, 0.3, 0.3, "Forecast Accuracy %", "left", 0.3, 700, -1, {}, "top"});
        const auto drawn = kpi::svg(narrow);
        // A chosen name size is used for the name of a standard card, and is the same on every card that takes it.
        kpi::Card named;
        named.format = &plain;
        named.value = 1;
        named.label = "Net";
        const auto standard = kpi::svg(named);
        named.label_size = 0.05;
        const auto chosen_small = kpi::svg(named);
        const auto name_size = [](const std::string& svg) { const auto at = svg.find(">Net<"); const auto from = svg.rfind("font-size=\"", at) + 11; return std::stod(svg.substr(from, 8)); };
        REQUIRE(name_size(chosen_small) < name_size(standard));
        const auto from = drawn.find("font-size=\"", drawn.find("text-0")) + 11;
        const double chosen = std::stod(drawn.substr(from, 8));
        REQUIRE(chosen * 19 * pluss::bi::editor::EditorPolicy::kpi_bold_glyph_width <= pluss::bi::editor::EditorPolicy::report_width * 0.3 + 1);
      }   // the copy keeps the second card's own column
  }
  {
      // A card of parameter choices lists the parameters it shows; the browser draws their options and a press sets the value.
      Project asked(root / "choices.pbw");
      asked.import_csv("c.csv", "Region,Sales\nA,1\nB,2\n");
      asked.page_command("bind", 0, {}, "Region", "Sales", {}, "column", 0, {});
      asked.define_parameter("Primary_Variables", "choice", "region, category", {}, {}, {}, {});
      asked.page_command("insert", 0, {}, {}, {}, {}, "choices", 0, {});
      asked.visual_command("selectVisual", 0, 1, 0, 0, 0);
      asked.format_chart(0, R"({"choiceNames":"Primary_Variables","cardSolo":"true"})", {}, {});
      const auto shown = asked.report_json();
      REQUIRE(shown.find("\"choices\":{\"names\":[\"Primary_Variables\"]") != std::string::npos);
      REQUIRE(shown.find("\"cardSolo\":\"true\"") != std::string::npos);   // the plot keeps its own card inside a card
  }
  {
      // Cells of a layout merge: a plot or a card covers a block of them, and nothing else may enter the block.
      Project merged(root / "merge.pbw");
      merged.import_csv("m.csv", "Region,Sales\nA,1\nB,2\n");
      merged.page_command("bind", 0, {}, "Region", "Sales", {}, "column", 0, {});
      merged.plot_layout(0, 4, 2);
      const auto page_of = [&] { return JsonReader(merged.report_json()).parse()->get("report")->get("pages")->array.at(0); };
      merged.card_command("addCard", 0, {}, 1, 1);                       // the card takes the first free cell, after the plot
      merged.card_command("placeCard", 0, "Card 1", 0, 0, 4);
      merged.visual_command("spanVisual", 0, 0, 0, 3, 1);                // the plot covers three cells of the first row
      REQUIRE(page_of().get("visuals")->array.at(0).get("mergeAcross")->scalar == "3");
      bool entered = false, outside = false, overlap = false, moved = false;
      try { merged.page_command("insert", 0, {}, "Region", "Sales", {}, "column", 2, {}); } catch (const pluss::Error&) { entered = true; }
      try { merged.visual_command("spanVisual", 0, 0, 0, 5, 1); } catch (const pluss::Error&) { outside = true; }
      REQUIRE(entered);   // cell 2 lies under the merged plot
      REQUIRE(outside);   // a block may not leave the layout
      merged.card_command("mergeCard", 0, "Card 1", 1, 2);               // the card covers the last column, both rows
      REQUIRE(page_of().get("cards")->array.at(0).get("mergeDown")->scalar == "2");
      try { merged.visual_command("spanVisual", 0, 0, 0, 4, 1); } catch (const pluss::Error&) { overlap = true; }
      try { merged.card_command("placeCard", 0, "Card 1", 0, 0, 5); } catch (const pluss::Error&) { moved = true; }
      REQUIRE(overlap);   // the plot would run into the card's block
      REQUIRE(moved);     // a merged card is set back to one cell before it moves
      merged.card_command("weightColumns", 0, {}, 0, 0, 0, 0, "1,1,1,2");   // columns of unequal width
      REQUIRE(page_of().get("weightColumns")->scalar == "1,1,1,2");
      bool few = false;
      try { merged.card_command("heightRows", 0, {}, 0, 0, 0, 0, "1,2,3"); } catch (const pluss::Error&) { few = true; }
      REQUIRE(few);       // one height for each row of the layout
      bool negative = false;
      try { merged.card_command("heightRows", 0, {}, 0, 0, 0, 0, "10,-1"); } catch (const pluss::Error&) { negative = true; }
      REQUIRE(negative);  // a height is zero or more
      merged.card_command("heightRows", 0, {}, 0, 0, 0, 0, "0,24.5");   // the first row fits its content, the second is 24.5 rem tall
      REQUIRE(page_of().get("rowHeights")->scalar == "0,24.5");
      merged.save_as(root / "merge.pbi");
      Project reread(root / "merge.pbi");
      const auto again = JsonReader(reread.report_json()).parse()->get("report")->get("pages")->array.at(0);
      REQUIRE(again.get("visuals")->array.at(0).get("mergeAcross")->scalar == "3");
      REQUIRE(again.get("cards")->array.at(0).get("mergeAcross")->scalar == "1");
  }
  {
      // A plot covers several cells of its card, and a card sits in one cell of a layout of rows and columns.
      Project spanned(root / "span.pbw");
      spanned.import_csv("s.csv", "Region,Sales\nA,1\nB,2\n");
      spanned.page_command("bind", 0, {}, "Region", "Sales", {}, "column", 0, {});
      spanned.card_command("addCard", 0, {}, 2, 2);
      spanned.page_command("insert", 0, "Card 1", "Region", "Sales", {}, "column", 1, {});
      const auto page_of = [&] { return JsonReader(spanned.report_json()).parse()->get("report")->get("pages")->array.at(0); };
      spanned.visual_command("spanVisual", 0, 1, 0, 2, 1);                             // across both cells of the first row
      REQUIRE(page_of().get("visuals")->array.at(1).get("across")->scalar == "2");
      bool covered = false, overlap = false, narrow = false, loose = false;
      try { spanned.page_command("insert", 0, "Card 1", "Region", "Sales", {}, "column", 2, {}); } catch (const pluss::Error&) { covered = true; }
      REQUIRE(covered);                                                                  // that cell lies under the wide plot
      spanned.page_command("insert", 0, "Card 1", "Region", "Sales", {}, "column", 3, {});
      try { spanned.visual_command("spanVisual", 0, 1, 0, 2, 2); } catch (const pluss::Error&) { overlap = true; }
      try { spanned.card_command("resizeCard", 0, "Card 1", 1, 2); } catch (const pluss::Error&) { narrow = true; }
      try { spanned.visual_command("spanVisual", 0, 0, 0, 2, 1); } catch (const pluss::Error&) { loose = true; }
      REQUIRE(overlap);   // the second row is taken
      REQUIRE(narrow);    // a one-column card has no room for the wide plot
      REQUIRE(loose);     // a plot on its own has no card to span in
      // The card moves into a layout of rows and columns: it takes one cell, and its plots share it.
      spanned.plot_layout(0, 2, 2);
      REQUIRE(page_of().get("cards")->array.at(0).get("cell")->scalar == "2");
      REQUIRE(page_of().get("visuals")->array.at(1).get("cell")->scalar == "2");
      REQUIRE(page_of().get("visuals")->array.at(2).get("cell")->scalar == "2");
      spanned.card_command("placeCard", 0, "Card 1", 0, 0, 4);
      REQUIRE(page_of().get("cards")->array.at(0).get("cell")->scalar == "4");
      spanned.page_command("insert", 0, {}, "Region", "Sales", {}, "column", 2, {});     // a plot on its own in a free cell
      bool taken = false;
      try { spanned.page_command("insert", 0, {}, "Region", "Sales", {}, "column", 4, {}); } catch (const pluss::Error&) { taken = true; }
      REQUIRE(taken);                                                                    // the card holds that cell
      bool stays = false;
      try { spanned.visual_command("placeVisual", 0, 3, 3); } catch (const pluss::Error&) { stays = true; }
      REQUIRE(stays);                                                                    // a plot in a card moves with the card
      spanned.save_as(root / "span.pbi");
      Project again(root / "span.pbi");
      auto reread = JsonReader(again.report_json()).parse()->get("report")->get("pages")->array.at(0);
      REQUIRE(reread.get("cards")->array.at(0).get("cell")->scalar == "4");
      REQUIRE(reread.get("visuals")->array.at(2).get("across")->scalar == "2");
      spanned.card_command("removeCard", 0, "Card 1", 0, 0);                             // the plots find cells of their own
      const auto freed = page_of();
      REQUIRE(freed.get("visuals")->array.size() == 4);
      std::set<std::string> cells;
      for (const auto& item : freed.get("visuals")->array) cells.insert(item.get("cell")->scalar);
      REQUIRE(cells.size() == 4);
      REQUIRE(spanned.report_json().find("\"card\"") == std::string::npos);
      (void)loose;
    }
    {
      // Project defaults sit under each visual's own settings. An override equal to the field's initial value is kept when
      // the default says otherwise, and dropped from what a renderer reads.
      Project defaulted(root / "defaults.pbw");
      defaulted.import_csv("d.csv", "Region,Sales\nA,1\nB,2\n");
      defaulted.page_command("bind", 0, {}, "Region", "Sales", {}, "column", 0, {});
      defaulted.set_defaults(R"({"showLegend":"true","gridDivisions":"4","titleSize":"150"})");
      auto base = JsonReader(defaulted.report_json()).parse();
      REQUIRE(base->get("defaults")->get("showLegend")->scalar == "true");
      REQUIRE(base->get("report")->get("pages")->array.at(0).get("visuals")->array.at(0).get("settings")->object.empty());
      defaulted.format_chart(0, R"({"showLegend":"false"})", {}, {});          // off again, though the default is on
      auto again = JsonReader(defaulted.report_json()).parse();
      REQUIRE(again->get("report")->get("pages")->array.at(0).get("visuals")->array.at(0).get("settings")->get("showLegend")->scalar == "false");
      defaulted.format_chart(0, R"({"showLegend":"true"})", {}, {});           // equal to the default: inherited, not stored
      auto inherit = JsonReader(defaulted.report_json()).parse();
      REQUIRE(inherit->get("report")->get("pages")->array.at(0).get("visuals")->array.at(0).get("settings")->object.empty());
      bool refused = false;
      try { defaulted.set_defaults(R"({"title":"Mine"})"); } catch (const pluss::Error&) { refused = true; }
      REQUIRE(refused);                                                        // a title belongs to one visual
      defaulted.save();
      Project reopened(root / "defaults.pbw");
      REQUIRE(JsonReader(reopened.report_json()).parse()->get("defaults")->get("titleSize")->scalar == "150");
    }
    {
      // Animate turns a still chart into one picture per value of a numeric column, drawn on shared axes.
      Project still(root / "animate.pbw");
      still.import_csv("gdp.csv", "Country,Year,Gdp\nA,1950,10\nB,1950,20\nA,1951,30\nB,1951,25\nA,1952,5\nB,1952,1\n");
      still.page_command("bind", 0, {}, "Country", "Gdp", {}, "column", 0, {});
      still.format_chart(0, R"({"animateBy":"Year","animateSpeed":"150","animateLoop":"true"})", {}, {});
      auto result = JsonReader(still.report_json()).parse();
      if (result->get("error")) throw std::runtime_error(result->get("error")->scalar);
      const auto* summary = result->get("summary");
      REQUIRE(summary->get("frames")->array.size() == 3);
      REQUIRE(summary->get("times")->array.at(2).scalar == "1952");
      REQUIRE(summary->get("svg") != nullptr);
      // 3D bars animate too, on a height axis that holds the tallest bar of any frame.
      Project cube_project(root / "cube.pbw");
      cube_project.import_csv("cube.csv", "Row,Col,Year,V\nA,X,1,1\nA,Y,1,2\nA,X,2,6\nA,Y,2,3\n");
      cube_project.page_command("bind", 0, {}, "Row", "V", {}, "bar3d", 0, "Col");
      cube_project.format_chart(0, R"({"animateBy":"Year"})", {}, {});
      auto cube = JsonReader(cube_project.report_json()).parse();
      if (cube->get("error")) throw std::runtime_error(cube->get("error")->scalar);
      REQUIRE(cube->get("summary")->get("frames")->array.size() == 2);
      // A combination missing from a frame keeps its place: the second year has no A and Y, yet Y is still on the axis.
      Project gaps(root / "gaps.pbw");
      gaps.import_csv("gaps.csv", "Row,Col,Year,V\nA,X,1,1\nA,Y,1,2\nA,X,2,6\nB,X,2,4\nB,Y,1,3\n");
      gaps.page_command("bind", 0, {}, "Row", "V", {}, "bar3d", 0, "Col");
      gaps.format_chart(0, R"({"animateBy":"Year"})", {}, {});
      auto gapped = JsonReader(gaps.report_json()).parse();
      if (gapped->get("error")) throw std::runtime_error(gapped->get("error")->scalar);
      const auto& pictures = gapped->get("summary")->get("frames")->array;
      REQUIRE(pictures.size() == 2);
      for (const auto& picture : pictures) REQUIRE(picture.scalar.find(">Y<") != std::string::npos);
      still.format_chart(0, R"({"animateBy":"Country"})", {}, {});
      result = JsonReader(still.report_json()).parse();
      REQUIRE(result->get("error") != nullptr);  // a text column cannot animate a chart
    }
    {
      // A table sends the chosen columns, sorted and limited, says how many rows exist, and can total numeric columns.
      project.page_command("bind", 2, {}, {}, {}, {}, "table");
      auto result = JsonReader(project.report_json()).parse();
      if (result->get("error")) throw std::runtime_error(result->get("error")->scalar);
      auto* summary = result->get("summary");
      const auto* table = summary->get("table");
      REQUIRE(summary->get("data")->scalar == "true");
      REQUIRE(table->get("columns")->array.size() == 4);
      REQUIRE(table->get("rows")->array.size() == 3);
      REQUIRE(table->get("totals")->scalar == "null");
      REQUIRE(summary->get("visible")->scalar == "12");   // a table shows twelve rows and scrolls the rest, unless told otherwise
      project.format_chart(2, R"({"tableVisible":"0"})", {}, {});   // zero shows every row, and the card grows to fit
      REQUIRE(JsonReader(project.report_json()).parse()->get("summary")->get("visible")->scalar == "0");
      project.format_chart(2, R"({"tableVisible":"5"})", {}, {});
      REQUIRE(JsonReader(project.report_json()).parse()->get("summary")->get("visible")->scalar == "5");
      project.format_chart(2, R"({})", {}, {});
      project.format_chart(2, R"({"tableColumns":"Region\u001fSales","tableSort":"Sales","tableDescending":"true","tableLimit":"2","tableTotals":"sum"})", {}, {});
      result = JsonReader(project.report_json()).parse();
      if (result->get("error")) throw std::runtime_error(result->get("error")->scalar);
      summary = result->get("summary");
      table = summary->get("table");
      REQUIRE(table->get("columns")->array.size() == 2);
      REQUIRE(table->get("rows")->array.size() == 2);
      REQUIRE(summary->get("categories")->scalar == "3");   // 2 of 3 rows shown, never a silent cut
      REQUIRE(table->get("rows")->array.at(0).array.at(1).scalar == "25");  // largest first
      REQUIRE(table->get("totals")->array.at(1).scalar == "40");  // totals cover every row, not only those shown
      {
        // A table takes no column bindings, so a saved project that holds one must open again.
        project.save();
        Project reopened(file);
        const auto again = JsonReader(reopened.report_json()).parse();
        if (again->get("error")) throw std::runtime_error(again->get("error")->scalar);
        REQUIRE(again->get("report")->get("pages")->array.at(2).get("visuals")->array.at(0).get("plot")->scalar == "table");
      }
      bool unknown = false;
      try { project.format_chart(2, R"({"tableSort":"Nope"})", {}, {}); }
      catch (const pluss::Error&) { unknown = true; }
      if (!unknown) REQUIRE(JsonReader(project.report_json()).parse()->get("error") != nullptr);
      project.format_chart(2, "{}", {}, {});
    }
    {
      // A matrix crosses two text columns with a pivot; its totals come from the rows, not from the cells.
      project.page_command("bind", 2, {}, "Region", "Sales", {}, "matrix", 0, "Product");
      auto result = JsonReader(project.report_json()).parse();
      if (result->get("error")) throw std::runtime_error(result->get("error")->scalar);
      const auto* matrix = result->get("summary")->get("matrix");
      REQUIRE(matrix->get("rows")->array.size() == 2);       // East, West
      REQUIRE(matrix->get("columns")->array.size() == 2);    // A, B
      REQUIRE(matrix->get("rowTotals")->scalar == "null");
      project.format_chart(2, R"({"matrixAggregate":"mean","matrixRowTotals":"true","matrixColumnTotals":"true","matrixScale":"true"})", {}, {});
      result = JsonReader(project.report_json()).parse();
      if (result->get("error")) throw std::runtime_error(result->get("error")->scalar);
      matrix = result->get("summary")->get("matrix");
      REQUIRE(matrix->get("rowTotals")->array.size() == 2);
      REQUIRE(matrix->get("columnTotals")->array.size() == 2);
      REQUIRE(matrix->get("scale")->scalar == "true");
      bool same_column = false;
      try { project.page_command("bind", 2, {}, "Region", "Sales", {}, "matrix", 0, "Region"); JsonReader(project.report_json()).parse(); }
      catch (const pluss::Error&) { same_column = true; }
      if (!same_column) REQUIRE(JsonReader(project.report_json()).parse()->get("error") != nullptr);
      project.format_chart(2, "{}", {}, {});
    }
    {
      // Mark labels write each bar's or bin's value at its tip: more text than the same plot without them.
      const auto texts = [&] {
        const auto result = JsonReader(project.report_json()).parse();
        if (result->get("error")) throw std::runtime_error(result->get("error")->scalar);
        const auto& svg = result->get("summary")->get("svg")->scalar;
        std::size_t count = 0;
        for (auto at = svg.find("<text"); at != std::string::npos; at = svg.find("<text", at + 1)) ++count;
        return count;
      };
      for (const auto* plot : {"horizontal", "histogram"}) {
        project.page_command("bind", 2, {}, std::string_view(plot) == "histogram" ? "" : "Region", "Sales", {}, plot);
        project.format_chart(2, "{}", {}, {});
        const auto plain = texts();
        for (const auto* where : {"outside", "inside"}) {
          project.format_chart(2, std::string(R"({"markLabels":")") + where + R"("})", {}, {});
          REQUIRE(texts() > plain);
        }
      }
      project.page_command("bind", 2, {}, {}, "Sales", {}, "kpi");
      bool refused = false;
      try { project.format_chart(2, R"({"markLabels":"outside"})", {}, {}); }
      catch (const pluss::Error&) { refused = true; }
      REQUIRE(refused);
      project.format_chart(2, "{}", {}, {});
    }
    project.page_command("bind", 2, {}, "Region", "Sales", {}, "bar3d", 0, "Product");
    {
      const auto result = JsonReader(project.report_json()).parse();
      if (result->get("error")) throw std::runtime_error(result->get("error")->scalar);
      const auto& svg = result->get("summary")->get("svg")->scalar;
      REQUIRE(svg.find("<svg") != std::string::npos);
      REQUIRE(svg.find("East") != std::string::npos && svg.find("West") != std::string::npos);
      REQUIRE(result->get("summary")->get("unit")->scalar == "categories");
    }
    project.page_command("bind", 2, {}, "Region", "Sales", {}, "area");
    {
      // Slicers narrow every plot on the page; the choices come from the unfiltered table.
      project.page_command("bind", 2, {}, "Region", "Sales", {}, "area");
      project.slicer("add", 2, "Region");
      project.slicer("add", 2, "Sales");
      auto state = JsonReader(project.report_json()).parse();
      REQUIRE(state->get("slicerOptions")->get("Region")->get("values")->array.size() == 2);
      REQUIRE(state->get("slicerOptions")->get("Sales")->get("min")->scalar.size() > 0);
      project.slicer("set", 2, "Region", "East");
      state = JsonReader(project.report_json()).parse();
      if (state->get("error")) throw std::runtime_error(state->get("error")->scalar);
      REQUIRE(state->get("slicerOptions")->get("Region")->get("values")->array.size() == 2);
      REQUIRE(state->get("summary")->get("categories")->scalar == "1");
      bool refused = false;
      try { project.slicer("add", 2, "Region"); } catch (const pluss::Error&) { refused = true; }
      REQUIRE(refused);
      refused = false;
      try { project.slicer("set", 2, "Sales", "not-a-number/"); } catch (const pluss::Error&) { refused = true; }
      REQUIRE(refused);
      project.slicer("set", 2, "Region", {});
      project.slicer("remove", 2, "Sales");
      project.slicer("remove", 2, "Region");
    }
    project.page_command("tabColour", 1, {}, {}, {}, "#abcdef");
    project.page_command("hide", 2);
    project.page_command("lock", 1);
    project.move_page(1, 0);
    project.save();
    {
      Project moved(file);
      const auto snapshot = JsonReader(moved.report_json()).parse();
      const auto& list = snapshot->get("report")->get("pages")->array;
      REQUIRE(snapshot->get("report")->get("active")->scalar == "0");
      REQUIRE(list[0].get("name")->scalar == "Costs");
      REQUIRE(list[0].get("colour")->scalar == "#b64235");
      REQUIRE(list[1].get("name")->scalar == "Overview");
      REQUIRE(list[0].get("tabColour")->scalar == "#abcdef");
      REQUIRE(list[0].get("locked")->scalar == "true");
      REQUIRE(list[2].get("hidden")->scalar == "true");
      bool blocked = false;
      try { moved.page_command("remove", 0); } catch (const pluss::Error&) { blocked = true; }
      REQUIRE(blocked);
      moved.page_command("hide", 1);
      blocked = false;
      try { moved.page_command("hide", 0); } catch (const pluss::Error&) { blocked = true; }
      REQUIRE(blocked);
      moved.page_command("unhide", 2);
      moved.page_command("insertPage", 0);
      moved.move_page(1, 0, true);
      auto copied = JsonReader(moved.report_json()).parse();
      const auto& entries = copied->get("report")->get("pages")->array;
      REQUIRE(entries.size() == 5 && entries[0].get("tabColour")->scalar == "#abcdef");
      REQUIRE(entries[0].get("locked")->scalar == "false" && entries[1].get("table")->scalar.empty());
      REQUIRE(std::stod(snapshot->get("summary")->get("total")->scalar) == 10);
    }
    project.page_command("unhide", 2);
    project.page_command("unlock", 0);
    project.move_page(0, 1);
    project.save();
    Project reopened(file);
    auto report = JsonReader(reopened.report_json()).parse();
    REQUIRE(report && report->get("report")->get("pages")->array.size() == 3);
    REQUIRE(report->get("report")->get("active")->scalar == "1");
    REQUIRE(report->get("report")->get("pages")->array.at(2).get("plot")->scalar == "area");
    REQUIRE(report->get("report")->get("pages")->array.at(1).get("name")->scalar == "Costs");
    if (report->get("error")) throw std::runtime_error(report->get("error")->scalar);
    REQUIRE(report->get("summary") && report->get("summary")->get("svg")->scalar.find("<svg") != std::string::npos);
    REQUIRE(report->get("summary")->get("svg")->scalar.find("fill=\"rgb(182,66,53)\"") != std::string::npos);
    REQUIRE(std::stod(report->get("summary")->get("total")->scalar) == 10);
    reopened.page_command("select", 0);
    report = JsonReader(reopened.report_json()).parse();
    REQUIRE(std::stod(report->get("summary")->get("total")->scalar) == 40);
    REQUIRE(report->get("summary")->get("categories")->scalar == "2");
    REQUIRE(report->get("summary")->get("svg")->scalar.find("fill=\"rgb(57,127,196)\"") != std::string::npos);
    reopened.set_number_format("column", "Sales", NumberFormat{"currency", 2, true, false, "CAD"});
    report = JsonReader(reopened.report_json()).parse();
    REQUIRE(report->get("summary")->get("total")->scalar == "CA$40.00");
    reopened.page_command("remove", 0);
    reopened.page_command("remove", 0);
    bool rejected = false;
    try { reopened.page_command("remove", 0); }
    catch (const pluss::Error&) { rejected = true; }
    REQUIRE(rejected);
  }
  const auto project_file = root / "test.pbw";
  {
    pluss::bi::editor::Project project(project_file);
    project.import_csv("measurements.csv", "group,value\na,2\nb,5\na,7\n");
    project.filter("group", "text_eq", "a");
    auto state = pluss::bi::editor::JsonReader(project.state_json()).parse();
    REQUIRE(state && state->get("preview") && state->get("preview")->scalar.find("2 rows") != std::string::npos);
    REQUIRE(state->get("limits") && state->get("limits")->get("maxImportBytes") &&
            state->get("limits")->get("maxImportBytes")->scalar ==
                std::to_string(pluss::bi::editor::EditorPolicy::import_ceiling()));
    {
      // The import limit follows the computer: the ceiling is a share of memory, a user value can only lower it,
      // and nothing asked for means the ceiling.
      using pluss::bi::editor::EditorPolicy;
      const auto ceiling = EditorPolicy::import_ceiling();
      REQUIRE(ceiling >= EditorPolicy::min_ceiling_bytes);
      REQUIRE(EditorPolicy::physical_memory() == 0 || ceiling == EditorPolicy::physical_memory() / EditorPolicy::import_memory_multiple ||
              ceiling == EditorPolicy::min_ceiling_bytes);
      REQUIRE(EditorPolicy::import_limit() == ceiling);
      REQUIRE(EditorPolicy::import_limit(std::size_t{1000}) == 1000);
      REQUIRE(EditorPolicy::import_limit(ceiling * 2) == ceiling);
      REQUIRE(EditorPolicy::import_limit(std::size_t{0}) == ceiling);
      REQUIRE(EditorPolicy::max_extract_bytes() == ceiling * EditorPolicy::extract_multiple);
    }
    REQUIRE(state->get("preview")->scalar.find("data-grid") != std::string::npos);
    auto grid = pluss::bi::editor::JsonReader(project.grid_json(0, 1)).parse();
    REQUIRE(grid && grid->get("rows")->array.size() == 1);
    REQUIRE(grid->get("totalRows")->scalar == "2");
    grid = pluss::bi::editor::JsonReader(project.grid_json(1, 1)).parse();
    REQUIRE(grid->get("rows")->array.at(0).array.at(1).scalar == "7");
    const auto width = pluss::bi::editor::JsonReader(project.grid_column_width_json(0)).parse();
    REQUIRE(width && width->get("longest")->scalar == "group");
    const auto selected = pluss::bi::editor::JsonReader(
        project.selection_json({{0, 1}, {1, 1}, {0, 0}, {0, 1}})).parse();
    REQUIRE(selected && selected->get("selected")->scalar == "3");
    REQUIRE(selected->get("numericCount")->scalar == "2");
    REQUIRE(selected->get("sum")->scalar == "9.000000");
    bool rejected_window = false;
    try { (void)project.grid_json(0, pluss::bi::editor::EditorPolicy::max_window_rows + 1); }
    catch (const pluss::Error&) { rejected_window = true; }
    REQUIRE(rejected_window);
    bool rejected_column = false;
    try { (void)project.grid_column_width_json(3); }
    catch (const pluss::Error&) { rejected_column = true; }
    REQUIRE(rejected_column);
    project.filter("value", "gt", "3");
    state = pluss::bi::editor::JsonReader(project.state_json()).parse();
    REQUIRE(state && state->get("preview") && state->get("preview")->scalar.find("1 rows") != std::string::npos);
    const auto second_id = state->get("steps")->array.at(1).get("id")->scalar;
    project.edit_filter(std::stoull(second_id), "value", "gt", "8");
    state = pluss::bi::editor::JsonReader(project.state_json()).parse();
    REQUIRE(state->get("preview")->scalar.find("0 rows") != std::string::npos);
    REQUIRE(state->get("steps")->array.at(1).get("id")->scalar == second_id);
    project.undo();
    state = pluss::bi::editor::JsonReader(project.state_json()).parse();
    REQUIRE(state->get("preview")->scalar.find("1 rows") != std::string::npos);
    project.redo();
    state = pluss::bi::editor::JsonReader(project.state_json()).parse();
    REQUIRE(state->get("preview")->scalar.find("0 rows") != std::string::npos);
    project.remove_step(std::stoull(second_id));
    state = pluss::bi::editor::JsonReader(project.state_json()).parse();
    REQUIRE(state->get("preview")->scalar.find("2 rows") != std::string::npos);
    project.undo();
    project.undo();
    bool rejected = false;
    try { project.edit_filter(std::stoull(second_id), "missing", "gt", "3"); }
    catch (const pluss::Error&) { rejected = true; }
    REQUIRE(rejected);
    state = pluss::bi::editor::JsonReader(project.state_json()).parse();
    REQUIRE(state->get("preview")->scalar.find("1 rows") != std::string::npos);
    REQUIRE(state->get("steps")->array.at(1).get("id")->scalar == second_id);
    project.undo();
    project.save();
  }
  {
    pluss::bi::editor::Project reopened(project_file);
    auto state = pluss::bi::editor::JsonReader(reopened.state_json()).parse();
    REQUIRE(state && state->get("preview") && state->get("preview")->scalar.find("2 rows") != std::string::npos);
    REQUIRE(state->get("steps")->array.size() == 1);
    reopened.sort("value", false, true);
    state = pluss::bi::editor::JsonReader(reopened.state_json()).parse();
    REQUIRE(state->get("steps")->array.at(1).get("kind")->scalar == "sort");
    const auto grid = pluss::bi::editor::JsonReader(reopened.grid_json(0, 2)).parse();
    REQUIRE(grid && grid->get("rows")->array.at(0).array.at(1).scalar == "7");
    REQUIRE(grid->get("rows")->array.at(1).array.at(1).scalar == "2");
    const auto sort_id = std::stoull(state->get("steps")->array.at(1).get("id")->scalar);
    reopened.select_columns({"group"});
    state = pluss::bi::editor::JsonReader(reopened.state_json()).parse();
    REQUIRE(state->get("columns")->array.size() == 1);
    REQUIRE(state->get("preview")->scalar.find("1 columns") != std::string::npos);
    reopened.preview_step(sort_id);
    state = pluss::bi::editor::JsonReader(reopened.state_json()).parse();
    REQUIRE(state->get("preview")->scalar.find("2 columns") != std::string::npos);
    reopened.preview_final();
    bool rejected = false;
    try { reopened.sort("value", true, true); }
    catch (const pluss::Error&) { rejected = true; }
    REQUIRE(rejected);
    state = pluss::bi::editor::JsonReader(reopened.state_json()).parse();
    REQUIRE(state->get("steps")->array.size() == 3);
    reopened.save();
    reopened.export_html(root / "test.html");
    REQUIRE(fs::file_size(root / "test.html") > 100);
    {
      std::ifstream exported(root / "test.html");
      const std::string html((std::istreambuf_iterator<char>(exported)), std::istreambuf_iterator<char>());
      REQUIRE(html.find("<table>") != std::string::npos);
      REQUIRE(html.find("<pre>") == std::string::npos);
    }
  }
  {
    pluss::bi::editor::Project reopened(project_file);
    const auto state = pluss::bi::editor::JsonReader(reopened.state_json()).parse();
    REQUIRE(state && state->get("steps")->array.size() == 3);
    REQUIRE(state->get("columns")->array.size() == 1);
  }
  {
    const auto clean_file = root / "clean.pbw";
    pluss::bi::editor::Project project(clean_file);
    project.import_csv("quality.csv", "group,value\na,2\na,2\nb,\nc,4\n");
    auto quality = pluss::bi::editor::JsonReader(project.quality_json()).parse();
    REQUIRE(quality && quality->get("rows")->scalar == "4");
    REQUIRE(quality->get("duplicateRows")->scalar == "1");
    REQUIRE(quality->get("columns")->array.at(1).get("null")->scalar == "1");
    project.export_html(root / "null-preview.html");
    {
      std::ifstream exported(root / "null-preview.html");
      const std::string html((std::istreambuf_iterator<char>(exported)), std::istreambuf_iterator<char>());
      REQUIRE(html.find("<td class=\"numeric null-cell\"><span class=\"null-value\">null</span>") != std::string::npos);
    }
    project.fill_null("value", "0");
    quality = pluss::bi::editor::JsonReader(project.quality_json()).parse();
    REQUIRE(quality->get("columns")->array.at(1).get("null")->scalar == "0");
    project.drop_duplicates();
    quality = pluss::bi::editor::JsonReader(project.quality_json()).parse();
    REQUIRE(quality->get("rows")->scalar == "3");
    REQUIRE(quality->get("duplicateRows")->scalar == "0");
    project.save();
    pluss::bi::editor::Project reopened(clean_file);
    auto state = pluss::bi::editor::JsonReader(reopened.state_json()).parse();
    REQUIRE(state->get("steps")->array.size() == 2);
    REQUIRE(state->get("preview")->scalar.find("3 rows") != std::string::npos);
    bool rejected = false;
    try { reopened.fill_null("value", "not-a-number"); }
    catch (const pluss::Error&) { rejected = true; }
    REQUIRE(rejected);
    state = pluss::bi::editor::JsonReader(reopened.state_json()).parse();
    REQUIRE(state->get("steps")->array.size() == 2);
  }
  {
    pluss::bi::editor::Project project(root / "drop.pbw");
    project.import_csv("quality.csv", "group,value\na,2\nb,\nc,4\n");
    project.drop_null("value");
    const auto quality = pluss::bi::editor::JsonReader(project.quality_json()).parse();
    REQUIRE(quality && quality->get("rows")->scalar == "2");
  }
  {
    const auto multi_file = root / "multi.pbw";
    pluss::bi::editor::Project project(multi_file);
    project.import_csv("orders.csv", "id,amount\n1,10\n2,20\n3,30\n");
    project.filter("amount", "gt", "10");
    project.import_csv("customers.csv", "id,customer\n1,Ada\n2,Ben\n3,Cia\n");
    auto state = pluss::bi::editor::JsonReader(project.state_json()).parse();
    REQUIRE(state && state->get("tables")->array.size() == 2);
    REQUIRE(state->get("table")->scalar == "customers");
    project.select_table("orders");
    state = pluss::bi::editor::JsonReader(project.state_json()).parse();
    REQUIRE(state->get("steps")->array.size() == 1);
    REQUIRE(state->get("preview")->scalar.find("2 rows") != std::string::npos);
    const auto audit = pluss::bi::editor::JsonReader(
        project.inspect_join_json("customers", "id", "id")).parse();
    REQUIRE(audit && audit->get("cardinality")->scalar == "one-to-one");
    REQUIRE(audit->get("leftOrphans")->scalar == "0");
    REQUIRE(audit->get("rightOrphans")->scalar == "1");
    project.join_table("orders_with_customers", "customers", "id", "id", "inner");
    state = pluss::bi::editor::JsonReader(project.state_json()).parse();
    REQUIRE(state->get("tables")->array.size() == 3);
    REQUIRE(state->get("preview")->scalar.find("2 rows") != std::string::npos);
    REQUIRE(state->get("columns")->array.size() == 3);
    project.save();
    pluss::bi::editor::Project reopened(multi_file);
    state = pluss::bi::editor::JsonReader(reopened.state_json()).parse();
    REQUIRE(state->get("tables")->array.size() == 3);
    reopened.select_table("orders");
    state = pluss::bi::editor::JsonReader(reopened.state_json()).parse();
    REQUIRE(state->get("steps")->array.size() == 1);
    reopened.select_table("customers");
    state = pluss::bi::editor::JsonReader(reopened.state_json()).parse();
    REQUIRE(state->get("steps")->array.empty());
    bool rejected = false;
    try { reopened.import_csv("orders.csv", "id\n1\n"); }
    catch (const pluss::Error&) { rejected = true; }
    REQUIRE(rejected);
  }
  {
    const auto analysis_file = root / "analysis.pbw";
    pluss::bi::editor::Project project(analysis_file);
    project.import_csv("sales.csv", "region,sales\neast,2\nwest,5\neast,7\n");
    project.calculate("target", "sales", "multiply", "1.5");
    auto grid = pluss::bi::editor::JsonReader(project.grid_json(0, 3)).parse();
    REQUIRE(grid && grid->get("rows")->array.at(0).array.at(2).scalar == "3");
    REQUIRE(grid->get("rows")->array.at(2).array.at(2).scalar == "10.5");
    bool rejected = false;
    try { project.calculate("bad", "sales", "divide", "0"); }
    catch (const pluss::Error&) { rejected = true; }
    REQUIRE(rejected);
    project.summarize("region", "target", "sum");
    auto state = pluss::bi::editor::JsonReader(project.state_json()).parse();
    REQUIRE(state->get("steps")->array.size() == 2);
    REQUIRE(state->get("preview")->scalar.find("2 rows") != std::string::npos);
    REQUIRE(state->get("columns")->array.size() == 2);
    grid = pluss::bi::editor::JsonReader(project.grid_json(0, 2)).parse();
    REQUIRE(grid && grid->get("rows")->array.at(0).array.at(1).scalar == "13.5");
    project.undo();
    state = pluss::bi::editor::JsonReader(project.state_json()).parse();
    REQUIRE(state->get("preview")->scalar.find("3 rows") != std::string::npos);
    project.redo();
    project.save();
    pluss::bi::editor::Project reopened(analysis_file);
    state = pluss::bi::editor::JsonReader(reopened.state_json()).parse();
    REQUIRE(state->get("steps")->array.at(1).get("kind")->scalar == "summarize");
    REQUIRE(state->get("preview")->scalar.find("2 rows") != std::string::npos);
  }
  {
    const auto formula_file = root / "formula.pbw";
    pluss::bi::editor::Project project(formula_file);
    project.import_csv("sales.csv", "region,units,price\nEast,2,3\nWest,1,5\nEast,3,4\n");
    auto check = pluss::bi::editor::JsonReader(project.formula_preview_json(
        "data[units] * data[price]", false)).parse();
    REQUIRE(check && check->get("shape")->scalar == "column");
    check = pluss::bi::editor::JsonReader(project.formula_preview_json(
        "data[units, 2]", false)).parse();
    REQUIRE(check && check->get("shape")->scalar == "scalar");
    REQUIRE(check->get("value")->scalar == "1.000000");
    check = pluss::bi::editor::JsonReader(project.formula_preview_json(
        "SUM(data[units, 1:2])", true)).parse();
    REQUIRE(check && check->get("value")->scalar == "3.000000");
    check = pluss::bi::editor::JsonReader(project.formula_preview_json(
        "SUM(PICK(data[units], 1, 3))", true)).parse();
    REQUIRE(check && check->get("value")->scalar == "5.000000");
    check = pluss::bi::editor::JsonReader(project.formula_preview_json(
        "SUM(FILTER(data[units], data[region] == 'East'))", true)).parse();
    REQUIRE(check && check->get("value")->scalar == "5.000000");
    check = pluss::bi::editor::JsonReader(project.formula_preview_json(
        "LET(rate, 2, SUM(data[price, 1:2]) * rate)", true)).parse();
    REQUIRE(check && check->get("value")->scalar == "16.000000");
    bool invalid_row = false;
    try { (void)project.formula_preview_json("data[units, 0]", false); }
    catch (const pluss::Error&) { invalid_row = true; }
    REQUIRE(invalid_row);
    project.formula_column("revenue", "data[units] * data[price]");
    project.formula_column("large", "IF(data[revenue] > 10, data[revenue], 0)");
    project.formula_column("east", "IF(data[region] == 'East', 1, 0)");
    auto grid = pluss::bi::editor::JsonReader(project.grid_json(0, 3)).parse();
    REQUIRE(grid && grid->get("rows")->array.at(0).array.at(3).scalar == "6");
    REQUIRE(grid->get("rows")->array.at(2).array.at(4).scalar == "12");
    REQUIRE(grid->get("rows")->array.at(1).array.at(5).scalar == "0");
    project.formula_measure("total_revenue", "SUM(data[revenue])");
    project.formula_measure("orders", "COUNT(data[region])");
    auto state = pluss::bi::editor::JsonReader(project.state_json()).parse();
    REQUIRE(state->get("measures")->array.at(0).get("value")->scalar == "23.000000");
    REQUIRE(state->get("measures")->array.at(1).get("value")->scalar == "3.000000");
    project.filter("region", "text_eq", "East");
    state = pluss::bi::editor::JsonReader(project.state_json()).parse();
    REQUIRE(state->get("measures")->array.at(0).get("value")->scalar == "18.000000");
    bool rejected = false;
    try { project.formula_column("broken", "data[unknown] + 1"); }
    catch (const pluss::Error& error) {
      rejected = std::string(error.what()).find("Formula at character") != std::string::npos;
    }
    REQUIRE(rejected);
    rejected = false;
    try { project.formula_measure("bad", "data[revenue]"); }
    catch (const pluss::Error&) { rejected = true; }
    REQUIRE(rejected);
    project.save();
    pluss::bi::editor::Project reopened(formula_file);
    state = pluss::bi::editor::JsonReader(reopened.state_json()).parse();
    REQUIRE(state->get("steps")->array.size() == 6);
    REQUIRE(state->get("measures")->array.at(0).get("value")->scalar == "18.000000");
  }
  {
    using namespace pluss::bi::editor;
    const auto file = root / "expressions.pbw";
    Project project(file);
    project.import_csv("orders.csv", "Units,Unit Price,Cost\n2,10,5\n3,5,6\n");
    project.formula_column("Revenue", "[Units] × [\"Unit Price\"]");
    project.formula_column("Margin", "([Revenue] − [Cost]) ÷ [Revenue] × 100");
    project.formula_column("Tier", "LET(limit, 70, IF([Margin] > limit, 'high', 'low'))");
    project.formula_column("Double", "FOR([Units], ITEM * 2, NONE)");
    project.save();
    Project reopened(file);
    const auto grid = JsonReader(reopened.grid_json(0, 2)).parse();
    const auto& rows = grid->get("rows")->array;
    REQUIRE(rows[0].array[4].scalar == "75");
    REQUIRE(rows[0].array[5].scalar == "high");
    REQUIRE(rows[1].array[5].scalar == "low");
    REQUIRE(rows[1].array[6].scalar == "6");
  }
  {
    const auto range_file = root / "formula-range.pbw";
    pluss::bi::editor::Project project(range_file);
    project.import_csv("people.csv", "name,team,pay,score\nAda,Risk,95000,6\nBen,Other,120000,7\nCia,Quant,91000,5\nDan,Risk,80000,9\n");
    auto check = pluss::bi::editor::JsonReader(project.formula_preview_json(
        "IF(FALSE, 1 / 0, 5)", true)).parse();
    REQUIRE(check && check->get("value")->scalar == "5.000000");
    check = pluss::bi::editor::JsonReader(project.formula_preview_json(
        "SWITCH('Quant', 'Risk', 1 / 0, 'Quant', 2, 0)", true)).parse();
    REQUIRE(check && check->get("value")->scalar == "2.000000");
    check = pluss::bi::editor::JsonReader(project.formula_preview_json(
        "FOR(data[pay], ITEM * 2, NONE)", false)).parse();
    REQUIRE(check && check->get("shape")->scalar == "column" && check->get("rows")->scalar == "4");
    check = pluss::bi::editor::JsonReader(project.formula_preview_json(
        "FOR(data[pay:score], ITEM * 2, NONE)", false)).parse();
    REQUIRE(check && check->get("shape")->scalar == "table" && check->get("columns")->scalar == "2");
    check = pluss::bi::editor::JsonReader(project.formula_preview_json(
        "FOR(data[team:score], COLUMN(ITEM, 'pay') * 2, NONE)", false)).parse();
    REQUIRE(check && check->get("shape")->scalar == "column");
    check = pluss::bi::editor::JsonReader(project.formula_preview_json(
        "FOR(FILTER(data[pay], data[pay] < 0), 1 / 0, 42)", true)).parse();
    REQUIRE(check && check->get("value")->scalar == "42.000000");
    check = pluss::bi::editor::JsonReader(project.formula_preview_json(
        "LET(rate, 2, fee, 5,\n  SUM(data[score]) * rate + fee)", true)).parse();
    REQUIRE(check && check->get("value")->scalar == "59.000000");
    check = pluss::bi::editor::JsonReader(project.formula_preview_json(
        "LET(x, 40.9)", true)).parse();
    REQUIRE(check && check->get("value")->scalar == "40.900000");
    check = pluss::bi::editor::JsonReader(project.formula_preview_json(
        "LET(x, 10, y, x * 2, z, y + 3)", true)).parse();
    REQUIRE(check && check->get("value")->scalar == "23.000000");
    check = pluss::bi::editor::JsonReader(project.formula_preview_json(
        "LET(x, 10, y, x * 2); x + y", true)).parse();
    REQUIRE(check && check->get("value")->scalar == "30.000000");
    check = pluss::bi::editor::JsonReader(project.formula_preview_json(
        "LET(threshold, 90000);\n"
        "LET(high, FILTER(data[pay], data[pay] > threshold));\n"
        "SUM(high)", true)).parse();
    REQUIRE(check && check->get("value")->scalar == "306000.000000");
    check = pluss::bi::editor::JsonReader(project.formula_preview_json(
        "IF(TRUE, LET(rate, 2); SUM(data[score]) * rate, 1 / 0)", true)).parse();
    REQUIRE(check && check->get("value")->scalar == "54.000000");
    check = pluss::bi::editor::JsonReader(project.formula_preview_json(
        "FOR(data[pay:score], LET(pay, COLUMN(ITEM, 'pay')); SUM(pay), NONE)", true)).parse();
    REQUIRE(check && check->get("value")->scalar == "386000.000000");
    project.formula_column("high_pay", "IF(data[pay] > 90000, data[pay])");
    auto branch_grid = pluss::bi::editor::JsonReader(project.grid_json(0, 4)).parse();
    REQUIRE(branch_grid && branch_grid->get("rows")->array.at(3).array.at(4).scalar == "null");
    check = pluss::bi::editor::JsonReader(project.formula_preview_json(
        "SWITCH(data[team], 'Risk', 1, 'Quant', 2, 0)", false)).parse();
    REQUIRE(check && check->get("shape")->scalar == "column" && check->get("rows")->scalar == "4");
    const auto expression =
        "FILTER(data[name:score, 1:4], "
        "((data[team] == 'Risk') + (data[team] == 'Quant')) * "
        "(data[pay] > 90000) * (data[score] >= 5))";
    check = pluss::bi::editor::JsonReader(project.formula_preview_json(expression, false)).parse();
    REQUIRE(check && check->get("shape")->scalar == "table");
    REQUIRE(check->get("rows")->scalar == "2");
    REQUIRE(check->get("columns")->scalar == "4");
    project.formula_table(expression);
    auto grid = pluss::bi::editor::JsonReader(project.grid_json(0, 4)).parse();
    REQUIRE(grid && grid->get("rows")->array.size() == 2);
    REQUIRE(grid->get("rows")->array.at(0).array.at(0).scalar == "Ada");
    REQUIRE(grid->get("rows")->array.at(1).array.at(0).scalar == "Cia");
    project.save();
    pluss::bi::editor::Project reopened(range_file);
    grid = pluss::bi::editor::JsonReader(reopened.grid_json(0, 4)).parse();
    REQUIRE(grid && grid->get("rows")->array.size() == 2);
  }
  {
    // A table is stored as parquet and reopens with the same columns; a text copy an older project made is converted on save.
    const auto file = root / "stored-copy.pbw";
    const auto tables = fs::path(file.string() + ".assets") / pluss::bi::editor::EditorPolicy::asset_directory;
    {
      pluss::bi::editor::Project project(file);
      project.import_csv("sales.csv", "region,units\nEast,1\nWest,2\n");
      project.save();
      REQUIRE(fs::exists(tables / "sales.parquet") && !fs::exists(tables / "sales.csv"));
    }
    // Put the table back as text, the way an older project kept it: a csv beside the project, named in its file.
    {
      std::ifstream in(file);
      std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
      for (auto at = text.find("sales.parquet"); at != std::string::npos; at = text.find("sales.parquet"))
        text.replace(at, std::string("sales.parquet").size(), "sales.csv");
      std::ofstream(file, std::ios::trunc) << text;
      fs::remove(tables / "sales.parquet");
      std::ofstream(tables / "sales.csv") << "region,units\nEast,1\nWest,2\n";
    }
    {
      pluss::bi::editor::Project older(file);
      older.save();
      REQUIRE(fs::exists(tables / "sales.parquet") && !fs::exists(tables / "sales.csv"));
    }
    pluss::bi::editor::Project reopened(file);
    REQUIRE(reopened.grid_json(0, 2).find("East") != std::string::npos);
  }
  {
    // A scale shows a value in thousands, millions or billions with its letter; a percent is never scaled.
    pluss::bi::editor::NumberFormat scaled;
    scaled.style = "decimal";
    scaled.decimals = 1;
    scaled.scale = "millions";
    REQUIRE(pluss::bi::editor::format_number_text("58321003.9459", scaled) == "58.3M");
    scaled.show_unit = false;   // the letter can be left out, as in a column headed "Millions"
    scaled.decimals = 2;
    REQUIRE(pluss::bi::editor::format_number_text("71330000", scaled) == "71.33");
    scaled.show_unit = true;
    scaled.decimals = 1;
    scaled.negative_parentheses = true;
    REQUIRE(pluss::bi::editor::format_number_text("-1500000", scaled) == "(1.5M)");
    scaled.style = "general";
    scaled.scale = "thousands";
    REQUIRE(pluss::bi::editor::format_number_text("12345", scaled) == "12.3K");
    scaled.style = "percent";
    REQUIRE(pluss::bi::editor::format_number_text("0.25", scaled) == "25.0%");
    scaled.style = "decimal";
    scaled.scale = "trillions";
    bool refused = false;
    try { pluss::bi::editor::validate_number_format(scaled); } catch (const pluss::Error&) { refused = true; }
    REQUIRE(refused);
  }
  {
    const auto file = root / "number-format.pbw";
    pluss::bi::editor::Project project(file);
    project.import_csv("finance.csv", "amount,ratio\n-1234.5,0.25\n");
    pluss::bi::editor::NumberFormat table;
    table.style = "decimal";
    table.negative_parentheses = true;
    project.set_number_format("table", {}, table);
    auto column = table;
    column.style = "percent";
    column.decimals = 1;
    project.set_number_format("column", "ratio", column);
    auto grid = pluss::bi::editor::JsonReader(project.grid_json(0, 1)).parse();
    REQUIRE(grid && grid->get("rows")->array.at(0).array.at(0).scalar == "(1,234.50)");
    REQUIRE(grid->get("rows")->array.at(0).array.at(1).scalar == "25.0%");
    auto raw = pluss::bi::editor::JsonReader(
        project.formula_preview_json("SUM(data[ratio])", true)).parse();
    REQUIRE(raw && raw->get("value")->scalar == "0.250000");
    project.export_html(root / "format-preview.html");
    {
      std::ifstream exported(root / "format-preview.html");
      const std::string html((std::istreambuf_iterator<char>(exported)), std::istreambuf_iterator<char>());
      REQUIRE(html.find("(1,234.50)") != std::string::npos);
      REQUIRE(html.find("25.0%") != std::string::npos);
    }
    project.import_csv("other.csv", "amount\n1000\n");
    grid = pluss::bi::editor::JsonReader(project.grid_json(0, 1)).parse();
    REQUIRE(grid && grid->get("rows")->array.at(0).array.at(0).scalar == "1000");
    project.select_table("finance");
    project.save();
    pluss::bi::editor::Project reopened(file);
    grid = pluss::bi::editor::JsonReader(reopened.grid_json(0, 1)).parse();
    REQUIRE(grid && grid->get("rows")->array.at(0).array.at(1).scalar == "25.0%");
    reopened.select_table("other");
    grid = pluss::bi::editor::JsonReader(reopened.grid_json(0, 1)).parse();
    REQUIRE(grid && grid->get("rows")->array.at(0).array.at(0).scalar == "1000");
    reopened.select_table("finance");
    reopened.set_number_format("inherit", "ratio", {});
    grid = pluss::bi::editor::JsonReader(reopened.grid_json(0, 1)).parse();
    REQUIRE(grid && grid->get("rows")->array.at(0).array.at(1).scalar == "0.25");
  }
  {
    // A total of billions keeps its cents under a two-decimal format; General still reads short.
    const auto file = root / "number-digits.pbw";
    pluss::bi::editor::Project project(file);
    project.import_csv("totals.csv", "total\n111701729697.74\n");
    auto grid = pluss::bi::editor::JsonReader(project.grid_json(0, 1)).parse();
    REQUIRE(grid && grid->get("rows")->array.at(0).array.at(0).scalar == "111701729698");
    pluss::bi::editor::NumberFormat table;
    table.style = "decimal";
    project.set_number_format("table", {}, table);
    grid = pluss::bi::editor::JsonReader(project.grid_json(0, 1)).parse();
    REQUIRE(grid && grid->get("rows")->array.at(0).array.at(0).scalar == "111,701,729,697.74");
  }
  {
    // A plot of a scaled column reads its value axis as K, M or B, and its average card keeps the column's symbols without the scale.
    pluss::bi::editor::Project project(root / "scaled-axis.pbw");
    project.import_csv("sales.csv", "region,amount\nnorth,3000000\nsouth,1000000\n");
    pluss::bi::editor::NumberFormat millions;
    millions.style = "currency";
    millions.currency = "USD";
    millions.scale = "millions";
    project.set_number_format("column", "amount", millions);
    project.page_command("bind", 0, {}, "region", "amount");
    project.report_setting("shareHint", "false");
    project.share_html(root / "scaled-axis.dashboard.html");
    std::ifstream in(root / "scaled-axis.dashboard.html", std::ios::binary);
    const std::string file((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    REQUIRE(file.find("\"numbers\":\"compact\"") != std::string::npos);
    // A plot that follows the filters also carries the picture the editor draws, so a page with no filter in use looks as the editor does.
    REQUIRE(file.find("\"rest\":{\"svg\":") != std::string::npos);
    // A report can leave out the line that tells a reader to click a bar.
    REQUIRE(file.find("\"hint\":false") != std::string::npos);
    // A filtered plot is drawn by the editor's own engine, which the file carries, not by a second drawing written in the page.
    REQUIRE(file.find("id=\"engine-wasm\"") != std::string::npos);
    REQUIRE(file.find("PlussPlotEngine") != std::string::npos);
    for (const char* second_drawing : {"function drawBars", "function drawLine", "function drawPie", "function drawMap", "function ruleLines", "function axisChrome"})
      REQUIRE(file.find(second_drawing) == std::string::npos);
  }
  {
    // Plots of individual rows follow the filters of a shared file: the file keeps the rows of a small table, numbered in table order.
    pluss::bi::editor::Project project(root / "row-plots.pbw");
    std::string csv = "region,cost,sales,tier,year\n";
    for (int i = 0; i < 60; ++i) csv += std::string(i % 3 == 0 ? "east" : i % 3 == 1 ? "west" : "north") + "," + std::to_string(i % 7 + 1) + "," + std::to_string(i * 2 % 11 + 1) + "," + (i % 4 < 2 ? "gold" : "plain") + "," + std::to_string(2020 + i % 3) + "\n";
    project.import_csv("rows.csv", csv);
    project.page_command("bind", 0, {}, "cost", "sales", {}, "scatter");
    project.slicer("add", 0, "region", {});
    project.page_command("add", 0, {});
    project.page_command("bind", 1, {}, "region", "sales", {}, "box");
    project.slicer("add", 1, "region", {});
    project.page_command("add", 1, {});
    project.page_command("bind", 2, {}, {}, "sales", {}, "histogram");
    project.slicer("add", 2, "region", {});
    project.page_command("add", 2, {});
    project.page_command("bind", 3, {}, "region", "sales", {}, "heatmap", 0, "tier");
    project.slicer("add", 3, "region", {});
    // Statistics other than the total, a line beside a line, and plots that play through a column also follow the filters.
    const auto more = [&](std::size_t page, const char* plot, const char* group, const char* measure, const char* settings, const char* depth = "") {
      project.page_command("add", page - 1, {});
      project.page_command("bind", page, {}, group, measure, {}, plot, 0, depth);
      project.slicer("add", page, "region", {});
      project.format_chart(page, settings, {}, {});
    };
    more(4, "column", "region", "sales", R"({"aggregate":"mean"})");
    more(5, "column", "region", "sales", R"({"aggregate":"median"})");
    more(6, "line", "tier", "sales", R"({"aggregate":"max","compareWith":"cost","bandLow":"cost","bandHigh":"sales"})");
    more(7, "scatter", "cost", "sales", R"({"animateBy":"year"})");
    more(8, "column", "region", "sales", R"({"animateBy":"year"})");
    more(9, "line", "tier", "sales", R"({"lineMeasures":"cost","lineBy":"cost","smooth":"true","endTags":"true"})");
    project.report_setting("shareHint", "false");
    project.share_html(root / "row-plots.dashboard.html");
    std::ifstream in(root / "row-plots.dashboard.html", std::ios::binary);
    const std::string file((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    for (const char* shape : {"\"rowPlot\":{\"shape\":\"xy\"", "\"rowPlot\":{\"shape\":\"cat\"", "\"rowPlot\":{\"shape\":\"values\"", "\"rowPlot\":{\"shape\":\"grid\""})
      REQUIRE(file.find(shape) != std::string::npos);
    REQUIRE(file.find("\"(row)\"") != std::string::npos);
    REQUIRE(file.find("id=\"engine-wasm\"") != std::string::npos);
    for (const char* shown : {"\"stat\":\"mean\"", "\"stat\":\"median\"", "\"stat\":\"max\"", "\"overlays\":{\"compare\":\"cost\"", "\"by\":\"cost\",\"more\":[\"cost\"]", "\"animate\":{\"by\":\"year\""})
      REQUIRE(file.find(shown) != std::string::npos);
    REQUIRE(file.find("\"extras\":[{\"kind\":\"present\"") != std::string::npos);
  }
  {
    using namespace pluss::bi::editor;
    static_assert(EditorPolicy::pivot_fits(1, EditorPolicy::preview_columns - 1));
    static_assert(!EditorPolicy::pivot_fits(1, EditorPolicy::preview_columns));
    static_assert(EditorPolicy::pivot_fits(EditorPolicy::max_pivot_cells, 1));
    static_assert(!EditorPolicy::pivot_fits(EditorPolicy::max_pivot_cells + 1, 1));
    const auto file = root / "operations.pbw";
    Project project(file);
    project.import_csv("data.csv", "team,code,value\na,Ab,2\na,Bc,4\nb,Ab,3\nb,Bc,1\n");
    const auto state = JsonReader(project.state_json()).parse();
    REQUIRE(state && state->get("operations")->array.size() == operations::registry().size());
    std::set<std::string> ids;
    for (const auto& entry : state->get("operations")->array)
      REQUIRE(ids.insert(entry.get("id")->scalar).second);
    REQUIRE(state->get("textColumns")->array.size() == 2);
    const auto check = [&](std::string id, std::vector<std::string> args,
                           int rows, int row, int column, std::string expected) {
      project.operation(id, args);
      const auto grid = JsonReader(project.grid_json(0, 4)).parse();
      REQUIRE(grid && grid->get("totalRows")->scalar == std::to_string(rows));
      const auto actual = grid->get("rows")->array.at(row).array.at(column).scalar;
      if (actual != expected) throw std::runtime_error(id + " expected " + expected + ", got " + actual);
      project.undo();
    };
    check("upper", {"code", "result"}, 4, 0, 3, "AB");
    check("lower", {"code", "result"}, 4, 0, 3, "ab");
    {
      Project spaces(root / "trim.pbw");
      spaces.import_csv("spaces.csv", "code\n\" Ab \"\nBc\n");
      spaces.operation("trim", {"code", "result"});
      const auto trimmed = JsonReader(spaces.grid_json(0, 2)).parse();
      REQUIRE(trimmed && trimmed->get("rows")->array.at(0).array.at(1).scalar == "Ab");
    }
    check("rank", {"value", "result", "Highest first"}, 4, 1, 3, "1");
    check("rank", {"value", "result", "Lowest first"}, 4, 1, 3, "4");
    check("top", {"value", "2"}, 2, 0, 2, "4");
    check("bottom", {"value", "2"}, 2, 0, 2, "1");
    check("lag", {"value", "result", "2"}, 4, 2, 3, "2");
    check("lead", {"value", "result", "2"}, 4, 0, 3, "3");
    check("diff", {"value", "result", "1"}, 4, 2, 3, "-1");
    check("rolling_mean", {"value", "result", "2"}, 4, 1, 3, "3");
    check("cumsum", {"value", "result"}, 4, 3, 3, "10");
    check("cumprod", {"value", "result"}, 4, 3, 3, "24");
    check("cummin", {"value", "result"}, 4, 2, 3, "2");
    check("cummax", {"value", "result"}, 4, 2, 3, "4");
    check("pivot", {"team", "code", "value", "Sum"}, 2, 0, 1, "2");
    check("pivot", {"team", "code", "value", "Mean"}, 2, 0, 0, "a");
    check("pivot", {"team", "code", "value", "Median"}, 2, 1, 2, "1");
    check("group_var", {"team", "value"}, 2, 0, 1, "2");
    check("group_std", {"team", "value"}, 2, 0, 1, "1.41421356237");
    check("rename", {"team", "division"}, 4, 0, 0, "a");
    check("drop_column", {"code"}, 4, 0, 1, "2");
    check("sort", {"value", "Descending", "Last"}, 4, 0, 2, "4");
    check("calculate", {"value", "doubled", "multiply", "2"}, 4, 0, 3, "4");
    check("replace_number", {"value", "fixed", "2", "-3.5"}, 4, 0, 3, "-3.5");
    check("replace_text", {"code", "fixed", "Ab", "East"}, 4, 0, 3, "East");
    // A replacement may be empty, which takes the found text out; a step saved without it still replays.
    check("replace_text", {"code", "fixed", "A", ""}, 4, 0, 3, "b");
    check("replace_text", {"code", "fixed", "A"}, 4, 0, 3, "b");
    // Naming the result after its source replaces that column: the table keeps three columns.
    check("replace_text", {"code", "code", "Ab", "East"}, 4, 0, 1, "East");
    {
      project.operation("replace_text", {"code", "code", "Ab", "East"});
      const auto again = JsonReader(project.state_json()).parse();
      REQUIRE(again && again->get("columns")->array.size() == 3);
      project.undo();
    }
    check("group_count", {"team", "code"}, 2, 0, 1, "2");
    check("group_distinct", {"team", "code"}, 2, 0, 1, "2");
    check("group_summary", {"team", "value", "sum"}, 2, 0, 1, "6");
    check("group_summary", {"team", "value", "mean"}, 2, 0, 1, "3");
    check("group_summary", {"team", "value", "median"}, 2, 0, 1, "3");
    check("group_summary", {"team", "value", "min"}, 2, 0, 1, "2");
    check("group_summary", {"team", "value", "max"}, 2, 0, 1, "4");
    check("dense_rank", {"value", "result", "Highest first"}, 4, 0, 3, "3");
    check("pct_rank", {"value", "result", "Lowest first"}, 4, 0, 3, "0.5");
    {
      Project clean(root / "missing.pbw");
      clean.import_csv("missing.csv", "key,value\na,2\nb,\nc,6\nc,6\n");
      const auto cell = [&](int row, int col) {
        const auto grid = JsonReader(clean.grid_json(0, 4)).parse();
        return grid->get("rows")->array.at(row).array.at(col).scalar;
      };
      clean.operation("ffill", {"value", "previous"});
      clean.operation("bfill", {"value", "next"});
      clean.operation("interpolate", {"value", "linear"});
      REQUIRE(cell(1, 2) == "2" && cell(1, 3) == "6" && cell(1, 4) == "4");
      clean.operation("duplicates", {});
      clean.operation("drop_null", {"value"});
      REQUIRE(JsonReader(clean.grid_json(0, 4)).parse()->get("totalRows")->scalar == "2");
      clean.undo();
      clean.operation("fill_null", {"value", "9"});
      REQUIRE(cell(1, 1) == "9");
      clean.operation("to_text", {"value", "text"});
      const auto converted = JsonReader(clean.state_json()).parse();
      REQUIRE(converted->get("textColumns")->array.back().scalar == "text");
      clean.operation("to_number", {"text", "parsed"});
      REQUIRE(cell(1, 6) == "9");
      clean.operation("rename", {"parsed", "score"});
      clean.save();
      Project copy(root / "missing.pbw");
      REQUIRE(copy.grid_json(0, 4) == clean.grid_json(0, 4));
      REQUIRE(JsonReader(copy.state_json()).parse()->get("columns")->array.back().scalar == "score");
      copy.export_html(root / "clean-report.html");
      std::ifstream report(root / "clean-report.html");
      const std::string html((std::istreambuf_iterator<char>(report)), {});
      REQUIRE(html.find("score") != std::string::npos);
    }
    {
      Project special(root / "special.pbw");
      special.import_csv("special.csv", "key,raw,sign\na,-1,1\nb,0,1\nc,0,-1\nd,,1\ne,4,1\n");
      special.formula_column("value", "LOG(data[raw]) * data[sign]");
      special.operation("drop_nan", {"value"});
      REQUIRE(JsonReader(special.grid_json(0, 5)).parse()->get("totalRows")->scalar == "4");
      special.undo();
      special.operation("drop_inf", {"value"});
      REQUIRE(JsonReader(special.grid_json(0, 5)).parse()->get("totalRows")->scalar == "3");
      special.undo();
      special.operation("fill_nan", {"value", "1"});
      special.operation("fill_inf", {"value", "2"});
      const auto grid = JsonReader(special.grid_json(0, 5)).parse();
      REQUIRE(grid->get("rows")->array.at(0).array.at(3).scalar == "1");
      REQUIRE(grid->get("rows")->array.at(1).array.at(3).scalar == "2");
      REQUIRE(grid->get("rows")->array.at(2).array.at(3).scalar == "2");
      REQUIRE(JsonReader(special.quality_json()).parse()->get("columns")->array.at(3).get("null")->scalar == "1");
    }
    {
      Project ties(root / "ties.pbw");
      ties.import_csv("ties.csv", "team,value\na,8\na,8\na,4\nb,1\n");
      ties.operation("dense_rank", {"value", "dense", "Highest first"});
      ties.operation("pct_rank", {"value", "fraction", "Highest first"});
      const auto ranked = JsonReader(ties.grid_json(0, 4)).parse();
      REQUIRE(ranked->get("rows")->array.at(2).array.at(2).scalar == "2");
      REQUIRE(ranked->get("rows")->array.at(0).array.at(3).scalar == "0.375");
      ties.operation("group_distinct", {"team", "value"});
      REQUIRE(JsonReader(ties.grid_json(0, 2)).parse()->get("rows")->array.at(0).array.at(1).scalar == "2");
    }
    const auto reject = [&](std::string id, std::vector<std::string> args) {
      try { project.operation(id, args); }
      catch (const pluss::Error&) { return; }
      throw std::runtime_error("Accepted invalid operation " + id);
    };
    reject("unknown", {});
    reject("rename", {"team", "value"});
    reject("calculate", {"value", "bad", "divide", "0"});
    reject("replace_number", {"value", "bad", "1.5abc", "0"});
    reject("group_summary", {"value", "value", "sum"});
    reject("group_count", {"code", "code"});
    reject("group_summary", {"team", "code", "sum"});
    reject("to_number", {"code", "not_numeric"});
    reject("top", {"value", "5"});
    check("top", {"value", "4"}, 4, 0, 2, "4");
    reject("rank", {"value", "result", "invalid"});
    reject("lag", {"value", "result", "0"});
    reject("upper", {"value", "result"});
    reject("cumsum", {"team", "result"});
    reject("cumsum", {"value", "team"});
    reject("pivot", {"team", "code"});
    project.operation("rank", {"value", "position", "Highest first"});
    project.undo();
    project.redo();
    project.save();
    Project reopened(file);
    const auto restored = JsonReader(reopened.state_json()).parse();
    REQUIRE(restored && restored->get("steps")->array.size() == 1);
    const auto grid = JsonReader(reopened.grid_json(0, 4)).parse();
    REQUIRE(grid && grid->get("rows")->array.at(0).array.at(3).scalar == "3");
  }
  {
    using namespace pluss::bi::editor;
    const auto file = root / "function-catalogue.pbw";
    Project p(file);
    p.import_csv("metrics.csv", "team,x,y,gaps,when\nEast,1,2,1,2023-01-05\nWest,2,4,,2023-04-20\nEast,3,6,3,2024-07-09\nWest,4,8,4,2024-12-31\n");
    const auto catalogue = JsonReader(formula_functions_json()).parse();
    REQUIRE(catalogue && catalogue->kind == Json::Kind::Array);
    std::set<std::string> pending;
    for (const auto& fn : catalogue->array) {
      REQUIRE(!fn.get("category")->scalar.empty() && !fn.get("parameters")->scalar.empty());
      REQUIRE(pending.insert(fn.get("name")->scalar).second);
    }
    const auto result = [&](std::string expression) {
      const auto output = JsonReader(p.formula_preview_json(expression, false)).parse();
      REQUIRE(output && output->get("shape")->scalar == "scalar");
      return output->get("value")->scalar;
    };
    const auto scalar = [&](std::string expression, double expected) {
      pending.erase(expression.substr(0, expression.find('(')));
      const auto value = result(expression);
      if (!(std::abs(std::stod(value) - expected) < 1e-6))
        throw std::runtime_error(expression + " gave " + value);
    };
    for (const auto& [name, value] : std::map<std::string, double>{
        {"SUM", 10}, {"PRODUCT", 24}, {"AVG", 2.5}, {"MEAN", 2.5}, {"AVERAGE", 2.5},
        {"MEDIAN", 2.5}, {"MIN", 1}, {"MAX", 4}, {"COUNT", 4}, {"VAR", 5.0/3},
        {"VARP", 1.25}, {"STDEV", std::sqrt(5.0/3)}, {"STDEVP", std::sqrt(1.25)},
        {"SKEW", 0}, {"KURT", -1.2}})
      scalar(name + "(data[x])", value);
    scalar("CORR(data[x],data[y])", 1);
    scalar("COVAR(data[x],data[y])", 10.0/3);
    scalar("ABS(-3)", 3);
    scalar("LOG(1)", 0);
    scalar("EXP(0)", 1);
    scalar("ROUND(1.6)", 2);
    scalar("CLIP(9, 1, 3)", 3);
    // Maths beyond the basics: each function on a value, and the ones that take columns on a column too.
    scalar("SQRT(9)", 3); scalar("SQUARE(3)", 9);
    scalar("SIN(0)", 0); scalar("COS(0)", 1); scalar("TAN(0)", 0);
    scalar("ASIN(1)", 3.141592653589793/2); scalar("ACOS(1)", 0); scalar("ATAN(1)", 3.141592653589793/4);
    scalar("SINH(0)", 0); scalar("COSH(0)", 1); scalar("TANH(0)", 0);
    scalar("DEGREES(3.141592653589793)", 180); scalar("RADIANS(180)", 3.141592653589793);
    scalar("FLOOR(-1.5)", -2); scalar("CEIL(1.2)", 2); scalar("TRUNC(-1.7)", -1); scalar("SIGN(-4)", -1);
    scalar("LOG10(1000)", 3); scalar("LOG2(8)", 3); scalar("LOG1P(0)", 0); scalar("EXPM1(0)", 0);
    scalar("POW(2, 10)", 1024); scalar("MOD(-7, 3)", 2);
    scalar("ASINH(0)", 0); scalar("ACOSH(1)", 0); scalar("ATANH(0)", 0); scalar("RECIP(4)", 0.25);
    scalar("ERF(0)", 0); scalar("ERFC(0)", 1); scalar("LGAMMA(1)", 0); scalar("SIGMOID(0)", 0.5); scalar("LOGIT(0.5)", 0);
    scalar("CBRT(-27)", -3); scalar("EXP2(3)", 8); scalar("FRAC(2.75)", 0.75); scalar("LN(1)", 0); scalar("HYPOT(3, 4)", 5);
    scalar("LEN('East')", 4);
    scalar("ROWS(data[team:y, 2:4])", 3);
    scalar("COLUMNS(data[team:y])", 3);
    scalar("LET(k, 3, k * 2)", 6);
    scalar("IF(TRUE, 9, unknown())", 9);
    scalar("SWITCH(2, 2, 5, 0)", 5);
    scalar("FOR(data[x], SUM(ITEM), 0)", 10);
    for (const auto& [fn, value] : std::map<std::string, std::string>{
        {"TRIM", "aB"}, {"LTRIM", "aB "}, {"RTRIM", " aB"}, {"UPPER", " AB "},
        {"LOWER", " ab "}, {"PROPER", " Ab "}}) {
      REQUIRE(result(fn + "(' aB ')") == value);
      pending.erase(fn);
    }
    REQUIRE(result("CONCAT('ab', 'cd')") == "abcd");
    pending.erase("CONCAT");
    const auto aggregate = [&](std::string expression, double expected) {
      pending.erase(expression.substr(0, expression.find('(')));
      scalar("SUM(" + expression + ")", expected);
    };
    aggregate("FILTER(data[x],data[team] == 'East')", 4);
    aggregate("PICK(data[x],1,4)", 5);
    aggregate("COLUMN(data[x:y],'y')", 20);
    aggregate("COALESCE(data[gaps],0)", 8);
    aggregate("FFILL(data[gaps])", 9);
    aggregate("BFILL(data[gaps])", 11);
    aggregate("INTERPOLATE(data[gaps])", 10);
    aggregate("SQRT(data[x] * data[x])", 10);
    // The parts of a date: 5 Jan and 20 Apr 2023, 9 Jul and 31 Dec 2024.
    aggregate("YEAR(data[when])", 8094);
    aggregate("QUARTER(data[when])", 10);
    aggregate("MONTH(data[when])", 24);
    aggregate("DAY(data[when])", 65);
    aggregate("WEEKDAY(data[when])", 16);   // Sunday is 1 through Saturday is 7: Thursday 5, Thursday 5, Tuesday 3, Tuesday 3
    aggregate("POW(data[x], 2)", 30);
    aggregate("POW(data[x], 0.5) - SQRT(data[x])", 0);   // a fractional exponent on a whole-number column keeps its fraction
    aggregate("CBRT(data[x] * data[x] * data[x])", 10);
    aggregate("MOD(data[x], 2)", 2);
    aggregate("FLOOR(data[x] / 2)", 4);
    aggregate("CEIL(data[x] / 2)", 6);
    aggregate("TRUNC(data[x] / 2)", 4);
    aggregate("SIGN(data[x] - 2)", 1);
    aggregate("SQUARE(data[x])", 30);
    aggregate("SIN(data[x] * 0)", 0);
    aggregate("COS(data[x] * 0)", 4);
    aggregate("TAN(data[x] * 0)", 0);
    aggregate("ASIN(data[x] * 0)", 0);
    aggregate("ACOS(data[x] * 0 + 1)", 0);
    aggregate("ATAN(data[x] * 0)", 0);
    aggregate("SINH(data[x] * 0)", 0);
    aggregate("COSH(data[x] * 0)", 4);
    aggregate("TANH(data[x] * 0)", 0);
    aggregate("DEGREES(data[x] * 0)", 0);
    aggregate("RADIANS(data[x] * 0 + 180)", 4 * 3.141592653589793);
    aggregate("LOG10(data[x] * 0 + 100)", 8);
    aggregate("LOG2(data[x] * 0 + 8)", 12);
    aggregate("LOG1P(data[x] * 0)", 0);
    aggregate("EXPM1(data[x] * 0)", 0);
    aggregate("RECIP(data[x])", 25.0 / 12);
    aggregate("CBRT(data[x] * data[x] * data[x])", 10);
    aggregate("EXP2(data[x] * 0 + 3)", 32);
    aggregate("HYPOT(data[x] * 3, data[x] * 4)", 50);
    aggregate("FRAC(data[x] / 2)", 1);
    aggregate("SIGMOID(data[x] * 0)", 2);
    aggregate("LOGIT(data[x] * 0 + 0.5)", 0);
    aggregate("ASINH(data[x] * 0)", 0);
    aggregate("ERF(data[x] * 0)", 0);
    aggregate("LGAMMA(data[x] * 0 + 1)", 0);
    scalar("MAD(data[x])", 1);
    scalar("SE(data[x])", std::sqrt(5.0 / 3) / 2);
    scalar("RANGE(data[x])", 3);
    scalar("SUMSQ(data[x])", 30);
    scalar("RMS(data[x])", std::sqrt(7.5));
    scalar("CV(data[x])", std::sqrt(5.0 / 3) / 2.5);
    scalar("GEOMEAN(data[x])", std::pow(24.0, 0.25));
    scalar("HARMEAN(data[x])", 4.0 / (1 + 0.5 + 1.0 / 3 + 0.25));
    scalar("MODE(data[x])", 1);
    scalar("NDISTINCT(data[x])", 4);
    scalar("PERCENTILE(data[x], 50)", 2.5);
    scalar("IQR(data[x])", 1.5);
    scalar("SPEARMAN(data[x], data[y])", 1);
    scalar("KENDALL(data[x], data[y])", 1);
    aggregate("ZSCORE(data[x])", 0);
    aggregate("CUMSUM(data[x])", 20);
    aggregate("CUMMIN(data[x])", 4);
    aggregate("CUMMAX(data[x])", 10);
    aggregate("CUMPROD(data[x])", 33);
    aggregate("RANK(data[x])", 10);
    aggregate("DENSERANK(data[x])", 10);
    for (const auto& [fn, expected] : std::map<std::string, double>{
        {"ISNULL", 1}, {"NOTNULL", 3}, {"ISINF", 0}, {"ISNAN", 0}, {"ISFINITE", 4}}) {
      scalar("ROWS(FILTER(data[x], " + fn + (fn == "ISFINITE" ? "(data[x])))" : "(data[gaps])))"), expected);
      pending.erase(fn);
    }
    for (const auto& [fn, expected] : std::map<std::string, double>{
        {"LAG", 1}, {"LEAD", 3}, {"DIFF", 1}, {"MOVAVG", 1.5}, {"RETURNS", 1}, {"LOGRETURNS", std::log(2.0)}}) {
      const auto periods = fn == "MOVAVG" ? "2" : "1";
      p.formula_column("out", fn + "(data[x]," + periods + ")");
      const auto grid = JsonReader(p.grid_json(1, 1)).parse();
      const auto value = grid->get("rows")->array.front().array.back().scalar;
      if (!(std::abs(std::stod(value) - expected) < 1e-6)) throw std::runtime_error(fn + " gave " + value);
      p.undo();
      pending.erase(fn);
    }
    REQUIRE(pending.empty());
    for (const auto* bad : {"VAR(data[team])", "MEDIAN()", "TRIM(data[x])", "LAG(data[x],0)",
                            "MOVAVG(data[x,1:2],3)", "CORR(data[x],data[y,1:2])", "YEAR(data[x])"}) {
      bool rejected = false;
      try { (void)p.formula_preview_json(bad, false); }
      catch (const pluss::Error& e) { rejected = std::string_view(e.what()).starts_with("Formula at character 1:"); }
      REQUIRE(rejected);
    }
    p.formula_measure("median", "MEDIAN(data[x])");
    p.filter("team", "text_eq", "East");
    p.sort("x", false, true);
    p.formula_column("running", "CUMSUM(data[x])");
    p.formula_column("label", "UPPER(data[team])");
    p.import_csv("other.csv", "team,x\nWest,100\n");
    scalar("MEDIAN(data[x])", 100);
    p.select_table("metrics");
    scalar("MEDIAN(data[x])", 2);
    p.save();
    Project copy(file);
    const auto grid = JsonReader(copy.grid_json(0, 2)).parse();
    REQUIRE(grid->get("rows")->array.front().array.at(5).scalar == "3");
    REQUIRE(grid->get("rows")->array.back().array.at(5).scalar == "4");
    REQUIRE(grid->get("rows")->array.back().array.at(6).scalar == "EAST");
    const auto state = JsonReader(copy.state_json()).parse();
    REQUIRE(state->get("measures")->array.front().get("value")->scalar == "2.000000");
    copy.select_table("other");
    REQUIRE(JsonReader(copy.state_json()).parse()->get("columns")->array.size() == 2);
  }
  if (const char* bank_data = std::getenv("PLUSS_BI_BANK_DATA_DIR")) {
    const auto source = fs::path(bank_data) / "processed" / "customer_table.csv";
    std::ifstream input(source, std::ios::binary);
    REQUIRE(input.good());
    const std::string csv((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    const auto bank_project = std::getenv("PLUSS_BI_BANK_PROJECT")
        ? fs::path(std::getenv("PLUSS_BI_BANK_PROJECT")) : root / "enterprise-bank.pbw";
    pluss::bi::editor::Project project(bank_project);
    const bool fresh_project = !project.has_source();
    if (fresh_project) project.import_csv("customer_table.csv", csv);
    auto state = pluss::bi::editor::JsonReader(project.state_json()).parse();
    REQUIRE(state && state->get("preview")->scalar.find("4500 rows") != std::string::npos);
    const std::vector<std::pair<std::string, std::string>> formulas = {
        {"COUNT(data[client_id])", "scalar"},
        {"SUM(data[total_loan_amount])", "scalar"},
        {"AVG(data[total_loan_amount])", "scalar"},
        {"MIN(data[total_loan_amount])", "scalar"},
        {"MAX(data[total_loan_amount])", "scalar"},
        {"ABS(data[net_flow])", "column"},
        {"LOG(data[card_count] + 1)", "column"},
        {"EXP(data[has_loan])", "column"},
        {"ROUND(data[customer_age_years_at_obs])", "column"},
        {"ISNULL(data[mean_loan_amount])", "column"},
        {"ISNAN(data[mean_loan_amount])", "column"},
        {"CLIP(data[total_loan_amount], 0, 100000)", "column"},
        {"COALESCE(data[total_loan_amount], 0)", "column"},
        {"PICK(data[client_id], 1, 5, 10)", "column"},
        {"FILTER(data[client_id], data[has_loan] == 1)", "column"},
        {"IF(data[has_loan] == 1, data[total_loan_amount], 0)", "column"},
        {"SWITCH(data[has_loan], 1, 10, 0, 0)", "column"},
        {"FOR(data[total_loan_amount:mean_loan_amount], ITEM * 2, NONE)", "table"},
        {"LET(rate, 2, SUM(data[total_loan_amount]) * rate)", "scalar"},
        {"LET(rate, 2); LET(loans, data[total_loan_amount] * rate); SUM(loans)", "scalar"},
        {"COLUMN(data[client_id:gender, 1:10], 'client_id')", "column"},
        {"FILTER(data[client_id:gender], data[has_loan] == 1)", "table"},
    };
    for (const auto& [formula, shape] : formulas) {
      const auto result = pluss::bi::editor::JsonReader(project.formula_preview_json(formula, false)).parse();
      REQUIRE(result && result->get("shape") && result->get("shape")->scalar == shape);
      if (formula == "COUNT(data[client_id])")
        REQUIRE(result->get("value")->scalar == "4500.000000");
      if (formula == "SUM(data[total_loan_amount])")
        REQUIRE(result->get("value")->scalar == "103261740.000000");
      if (formula == "AVG(data[total_loan_amount])")
        REQUIRE(result->get("value")->scalar == "22947.053333");
      if (formula == "FILTER(data[client_id], data[has_loan] == 1)")
        REQUIRE(result->get("rows")->scalar == "682");
    }
    if (fresh_project) {
      project.formula_measure("customer_count", "COUNT(data[client_id])");
      project.formula_measure("total_loans", "SUM(data[total_loan_amount])");
    }
    const auto has_table = [&](std::string_view name) {
      const auto snapshot = pluss::bi::editor::JsonReader(project.state_json()).parse();
      for (const auto& table : snapshot->get("tables")->array)
        if (table.get("name")->scalar == name) return true;
      return false;
    };
    for (const auto& name : {"bank_product_table", "loan_model_table",
                              "risk_scoring_table", "loan_model_ready_table"}) {
      if (has_table(name)) continue;
      const auto file = fs::path(bank_data) / "processed" / (std::string(name) + ".csv");
      std::ifstream table_input(file, std::ios::binary);
      REQUIRE(table_input.good());
      project.import_csv(file.filename().string(),
          std::string((std::istreambuf_iterator<char>(table_input)), std::istreambuf_iterator<char>()));
    }
    if (!has_table("region_mix")) {
      project.import_csv("region_mix.csv", csv);
      project.summarize("district_region", "client_id", "count");
    }
    project.select_table("region_mix");
    const auto region = pluss::bi::editor::JsonReader(project.state_json()).parse();
    REQUIRE(region && region->get("preview")->scalar.find("8 rows") != std::string::npos);
    project.select_table("customer_table");
    project.save();
  }
  {
    // A table added from a file path is read again from it: the steps and pages stay, new rows arrive, and a file that breaks a
    // step is refused with nothing changed. A project that reopens still knows where each table came from.
    using namespace pluss::bi::editor;
    const auto refused = [&](auto&& change) { try { change(); } catch (const pluss::Error&) { return true; } return false; };
    const auto write = [&](const char* text) { std::ofstream out(root / "feed.csv", std::ios::binary | std::ios::trunc); out << text; };
    write("Region,Sales\nEast,25\nWest,10\n");
    {
      Project project(root / "refresh.pbw");
      project.import_csv("feed.csv", "Region,Sales\nEast,25\nWest,10\n");
      REQUIRE(refused([&] { (void)project.refresh(); }));                       // an uploaded file has nowhere to go back to
      project.remember_origin("feed", (root / "feed.csv").string(), {});
      project.page_command("bind", 0, {}, "Region", "Sales");
      project.filter("Sales", "gt", "5");
      REQUIRE(project.origin_of("feed") == (root / "feed.csv").string());
      write("Region,Sales\nEast,25\nWest,10\nNorth,7\nSouth,3\n");
      const auto done = project.refresh();
      REQUIRE(done.size() == 1);
      REQUIRE(done[0].before == 2);
      REQUIRE(done[0].after == 4);
      REQUIRE(project.report_json().find("North") != std::string::npos);        // the new row arrives
      REQUIRE(project.report_json().find("South") == std::string::npos);        // the filter step stays and still applies
      write("Region,Revenue\nEast,25\n");                                       // the column the filter reads is gone
      REQUIRE(refused([&] { (void)project.refresh(); }));
      REQUIRE(project.report_json().find("North") != std::string::npos);        // nothing changed
      write("");
      REQUIRE(refused([&] { (void)project.refresh(); }));
      write("Region,Sales\nEast,26\n");
      project.save();
    }
    {
      Project reopened(root / "refresh.pbw");
      REQUIRE(reopened.origin_of("feed") == (root / "feed.csv").string());
      REQUIRE(reopened.refresh().front().after == 1);                           // read again after the project was reopened
    }
  }
  {
    // The plot engine of a shared page is the editor's own drawing built for the browser. Each request stored beside it is drawn here, and
    // the picture must match the one the module drew (stored next to the request) to the precision the pictures are written in: the
    // numbers may differ in the last digit between processors that fuse multiply and add and ones that do not, the text may not differ.
    const fs::path cases = fs::path(__FILE__).parent_path().parent_path() / "wasm" / "cases";
    const auto read = [](const fs::path& file) {   // a checkout may write the stored files with the line endings of the system
      std::ifstream in(file, std::ios::binary);
      std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
      text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
      return text;
    };
    // The same text, with every number within a thousandth of a pixel of its partner; empty when they agree, else where they part.
    const auto parting = [](const std::string& a, const std::string& b) -> std::string {
      std::size_t i = 0, j = 0;
      const auto numeric = [](char c) { return (c >= '0' && c <= '9') || c == '.' || c == '-'; };
      const auto where = [&] { return " at " + std::to_string(i) + ": [" + a.substr(i > 40 ? i - 40 : 0, 90) + "] against [" + b.substr(j > 40 ? j - 40 : 0, 90) + "]"; };
      while (i < a.size() && j < b.size()) {
        if (numeric(a[i]) && numeric(b[j])) {
          std::size_t ei = i, ej = j;
          while (ei < a.size() && numeric(a[ei])) ++ei;
          while (ej < b.size() && numeric(b[ej])) ++ej;
          const double x = std::strtod(a.substr(i, ei - i).c_str(), nullptr), y = std::strtod(b.substr(j, ej - j).c_str(), nullptr);
          if (std::abs(x - y) > 1e-3 * std::max(1.0, std::abs(x) * 1e-3)) return where();
          i = ei; j = ej;
        } else if (a[i] != b[j]) return where();
        else { ++i; ++j; }
      }
      return i == a.size() && j == b.size() ? std::string() : " at the end (" + std::to_string(a.size()) + " against " + std::to_string(b.size()) + " characters)";
    };
    std::size_t drawn = 0;
    std::string failures;
    for (const auto& entry : fs::directory_iterator(cases)) {
      if (entry.path().extension() != ".json") continue;
      const auto picture = pluss::bi::editor::engine::draw_request(read(entry.path()));
      const bool failed = !picture.empty() && picture.front() == '\x01';
      const auto expected = read(fs::path(entry.path()).replace_extension(failed ? ".error" : ".svg"));
      const auto got = failed ? picture.substr(1) : picture;
      // PLUSS_BI_REWRITE_PICTURES=1 stores what the engine draws now, after a change that is meant to alter the pictures.
      if (std::getenv("PLUSS_BI_REWRITE_PICTURES") && !parting(got, expected).empty()) {
        std::ofstream out(fs::path(entry.path()).replace_extension(failed ? ".error" : ".svg"), std::ios::binary | std::ios::trunc);
        out << got;
        continue;
      }
      if (const auto apart = parting(got, expected); !apart.empty()) {
        // The colours in drawing order, for both pictures, so a difference in what a mark shows can be told from one in where it sits.
        const auto colours = [](const std::string& svg) {
          std::string list;
          for (std::size_t at = svg.find("rgb("), taken = 0; at != std::string::npos && taken < 30; at = svg.find("rgb(", at + 4), ++taken)
            list += svg.substr(at + 4, svg.find(')', at) - at - 4) + ";";
          return list;
        };
        failures += "\n" + entry.path().filename().string() + apart + "\n  colours " + colours(got) + "\n  stored  " + colours(expected);
      }
      ++drawn;
    }
    if (!failures.empty()) throw std::runtime_error("The plot engine draws these differently from their stored pictures:" + failures);
    REQUIRE(drawn >= 20);
  }
  {
    // A KPI card's trend sits in a box of its own: with a margin outside and padding inside, so the line never touches the card's edge, and a left-aligned card's text keeps clear of it.
    namespace kpi = pluss::bi::editor::kpi;
    kpi::Card card;
    const pluss::bi::editor::NumberFormat plain;
    card.format = &plain;
    card.left = true;
    card.value = 1;
    card.trend = {1, 3, 2, 5, 4};
    const auto outer = kpi::trend_box(card), inner = outer.content();
    REQUIRE(inner.x > outer.x && inner.y > outer.y);
    REQUIRE(inner.x + inner.w < outer.x + outer.w && inner.y + inner.h < outer.y + outer.h);
    REQUIRE(outer.x + outer.w <= pluss::bi::editor::EditorPolicy::report_width);
    REQUIRE(outer.x >= pluss::bi::editor::EditorPolicy::report_width * (1 - pluss::bi::editor::EditorPolicy::kpi_trend_width) - 1e-9);
    card.left = false;
    const auto band = kpi::trend_box(card);
    REQUIRE(band.w == pluss::bi::editor::EditorPolicy::report_width && band.y + band.h == pluss::bi::editor::EditorPolicy::report_height);
    REQUIRE(kpi::svg(card).find("<path") != std::string::npos);
    // A box the user placed is used as given, and the picture names its frame so the editor can draw the handle.
    card.left = true;
    card.trend_at = std::array<double, 4>{0.5, 0.1, 0.4, 0.3};
    const auto placed = kpi::trend_box(card);
    REQUIRE(std::abs(placed.x - 0.5 * pluss::bi::editor::EditorPolicy::report_width) < 1e-9);
    REQUIRE(std::abs(placed.h - 0.3 * pluss::bi::editor::EditorPolicy::report_height) < 1e-9);
    REQUIRE(kpi::svg(card).find("data-trend-box") != std::string::npos);
    // A text box is drawn inside its frame with the card's own words in place of its tokens, and with the standard lines off only the boxes remain.
    card.label = "Net Sales";
    card.texts.push_back({0.1, 0.1, 0.8, 0.3, "{name}: {value}", "centre", 0, 600, -1, {}});
    const auto boxed = kpi::svg(card);
    REQUIRE(boxed.find("Net Sales: 1") != std::string::npos && boxed.find("data-text-box=\"0\"") != std::string::npos);
    card.standard = false;
    REQUIRE(kpi::svg(card).find("font-weight=\"600\"") != std::string::npos);
  }
  fs::remove_all(root);
  return 0;
}

// An uncaught exception ends a Windows test without a word; say what it was.
// The rules of a canvas page: items that never overlap, snap into gaps, and push their neighbours when an edge is dragged.
void canvas_geometry_tests() {
  using namespace pluss::bi::editor::canvas;
  using pluss::bi::editor::EditorPolicy;
  const Rect page{0, 0, whole, whole};
  REQUIRE(overlaps({0, 0, 100, 100}, {50, 50, 100, 100}));
  REQUIRE(!overlaps({0, 0, 100, 100}, {100, 0, 100, 100}));   // touching edges do not overlap
  REQUIRE(inside({0, 0, whole, whole}, page));
  REQUIRE(!inside({0, 0, whole + 1, 10}, page));
  const std::vector<Rect> left{{0, 0, 500, whole}};   // a block on the left half
  // Dropped in the free right half, an item keeps its size and snaps to the left block's edge and the page's edges.
  auto landed = drop(left, page, 510, 5, 490, 990);
  REQUIRE(landed && landed->x == 500);               // 10 from the neighbour: its left edge snapped onto it
  REQUIRE(landed->right() == whole);                 // the right edge snapped to the page
  REQUIRE(landed->bottom() == whole);                // and the bottom
  // An item wider than the gap is clipped to the gap, so it fills it.
  landed = drop(left, page, 500, 0, 900, 400);
  REQUIRE(landed && landed->x == 500 && landed->w == 500);
  // A point on another item, or past the page, is refused: there is no room to drop.
  REQUIRE(!drop(left, page, 100, 100, 100, 100));
  REQUIRE(!drop(left, page, whole, 0, 100, 100));
  // A gap under the least size on a side is refused.
  const std::vector<Rect> nearly{{0, 0, 980, whole}};
  REQUIRE(!drop(nearly, page, 985, 0, 100, 100));
  // The item that is being moved does not block its own landing.
  const std::vector<Rect> two{{0, 0, 400, whole}, {400, 0, 600, whole}};
  REQUIRE(drop(two, page, 410, 10, 590, 980, std::size_t{1}).has_value());
  // Dragging the right edge of the left block into its neighbour makes the neighbour give up the same width.
  const auto pushed = drag_edge(two, 0, Edge::Right, 600, page);
  REQUIRE(pushed[0].w == 600 && pushed[1].x == 600 && pushed[1].w == 400);
  // A neighbour keeps its least width: the edge stops where it can give no more.
  const auto stopped = drag_edge(two, 0, Edge::Right, 990, page);
  REQUIRE(stopped[1].w == EditorPolicy::canvas_least && stopped[0].right() == stopped[1].x);
  // Free space is taken before any neighbour is touched.
  const std::vector<Rect> gap{{0, 0, 300, whole}, {600, 0, 400, whole}};
  const auto filled = drag_edge(gap, 0, Edge::Right, 500, page);
  REQUIRE(filled[0].w == 500 && filled[1] == gap[1]);
  // The bottom edge and the top edge work the same way on the other axis, and an item cannot shrink under the least size.
  const std::vector<Rect> stack{{0, 0, whole, 500}, {0, 500, whole, 500}};
  const auto taller = drag_edge(stack, 0, Edge::Bottom, 700, page);
  REQUIRE(taller[0].h == 700 && taller[1].y == 700 && taller[1].h == 300);
  const auto up = drag_edge(stack, 1, Edge::Top, 300, page);
  REQUIRE(up[1].y == 300 && up[0].h == 300);
  const auto tiny = drag_edge(stack, 0, Edge::Bottom, 0, page);
  REQUIRE(tiny[0].h == EditorPolicy::canvas_least);
}

int main() {
  try { canvas_geometry_tests(); return run_tests(); }
  catch (const std::exception& error) { std::cerr << "test failed: " << error.what() << std::endl; return 1; }
}
