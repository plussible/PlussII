// Multinomial logistic regression against numbers worked out by hand and against the binomial fit.
#include <pluss/ma.h>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using pluss::ScalarType;
using pluss::Series;
namespace cls = pluss::subsp::stats::classification;
namespace reg = pluss::subsp::stats::regression;

void expect(bool condition, const std::string& message) {
  if (!condition) throw std::runtime_error(message);
}
bool approx(double a, double b, double tol = 1e-9) { return std::abs(a - b) <= tol; }

const auto cfg = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
Series vec(const std::vector<double>& d) { return pluss::make_series(d, {static_cast<std::int64_t>(d.size())}, cfg); }
Series mat(const std::vector<double>& d, std::int64_t r, std::int64_t c) { return pluss::make_series(d, {r, c}, cfg); }
std::vector<double> flat(const Series& s) { return s.to(ScalarType::Float64).reshape({-1}).items<double>(); }

template <class F>
bool refused(F&& f) {
  try { f(); } catch (const pluss::Error&) { return true; }
  return false;
}

}  // namespace

int main() {
  try {
    // Only the class shares: 2, 3 and 5 rows of classes 0, 1 and 2. The coefficients are the log ratios of the counts to the
    // reference class, the standard errors are sqrt(1/n_k + 1/n_0), and the fitted probabilities are the shares.
    const auto y = vec({0, 0, 1, 1, 1, 2, 2, 2, 2, 2});
    const auto shares = cls::multinomial_fit(y, mat({}, 10, 0));
    expect(shares.nobs == 10 && shares.classes == 3 && shares.converged, "shares: counts and convergence");
    const auto b = flat(shares.coefficients), se = flat(shares.std_errors);
    expect(b.size() == 2 && approx(b[0], std::log(1.5), 1e-7) && approx(b[1], std::log(2.5), 1e-7), "shares: coefficients are log count ratios");
    expect(approx(se[0], std::sqrt(1.0 / 3.0 + 0.5), 1e-6) && approx(se[1], std::sqrt(1.0 / 5.0 + 0.5), 1e-6), "shares: standard errors");
    const auto p = flat(shares.fitted_probabilities);
    expect(approx(p[0], 0.2, 1e-7) && approx(p[1], 0.3, 1e-7) && approx(p[2], 0.5, 1e-7), "shares: probabilities");
    expect(approx(shares.log_likelihood, 2 * std::log(0.2) + 3 * std::log(0.3) + 5 * std::log(0.5), 1e-7), "shares: log-likelihood");
    expect(approx(shares.pseudo_rsquared, 0.0, 1e-9), "shares: nothing explained");
    expect(approx(shares.aic, -2.0 * shares.log_likelihood + 4.0) && approx(shares.bic, -2.0 * shares.log_likelihood + 2.0 * std::log(10.0)), "shares: AIC and BIC");
    expect(shares.coefficient_names.size() == 1 && shares.coefficient_names[0] == "const", "shares: only the intercept");

    // Two classes are a logistic regression: the coefficients and the likelihood equal the binomial fit.
    const auto x = vec({1, 2, 3, 4, 5, 6, 7, 8});
    const auto two = vec({0, 0, 1, 0, 1, 0, 1, 1});
    const auto multi2 = cls::multinomial_fit(two, x);
    reg::GLMOptions glm_options;
    glm_options.family = reg::GLMFamily::Binomial;
    const auto binom = reg::glm_fit(two, x, glm_options);
    const auto bm = flat(multi2.coefficients), bg = flat(binom.coefficients);
    expect(approx(bm[0], bg[0], 1e-6) && approx(bm[1], bg[1], 1e-6), "two classes: coefficients equal the binomial fit");
    expect(approx(multi2.log_likelihood, binom.log_likelihood, 1e-6), "two classes: log-likelihood equals the binomial fit");
    const auto sm = flat(multi2.std_errors), sg = flat(binom.std_errors);
    expect(approx(sm[0], sg[0], 1e-5) && approx(sm[1], sg[1], 1e-5), "two classes: standard errors equal the binomial fit");

    // Three classes with a predictor: at the maximum the score equations hold, so each class's probabilities add up to its count and
    // are orthogonal to the predictor.
    const auto x3 = vec({1, 2, 3, 5.5, 4, 5, 6, 8, 7.5, 9, 10, 11});
    const auto y3 = vec({0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2});
    const auto fit3 = cls::multinomial_fit(y3, x3, {.predictor_names = {"x"}});
    expect(fit3.converged && fit3.nobs == 12 && fit3.classes == 3, "three classes: converged");
    expect(fit3.coefficient_names.size() == 2 && fit3.coefficient_names[1] == "x", "three classes: names");
    const auto probs = flat(fit3.fitted_probabilities), xs = flat(x3);
    for (int k = 0; k < 3; ++k) {
      double count = 0.0, along = 0.0, expected_count = 0.0, expected_along = 0.0;
      for (int i = 0; i < 12; ++i) {
        const bool member = static_cast<int>(flat(y3)[i]) == k;
        count += member ? 1.0 : 0.0;
        along += member ? xs[i] : 0.0;
        expected_count += probs[i * 3 + k];
        expected_along += probs[i * 3 + k] * xs[i];
      }
      expect(approx(count, expected_count, 1e-6) && approx(along, expected_along, 1e-5), "three classes: score equations");
    }
    for (int i = 0; i < 12; ++i) expect(approx(probs[i * 3] + probs[i * 3 + 1] + probs[i * 3 + 2], 1.0, 1e-9), "three classes: rows add up to 1");
    expect(fit3.pseudo_rsquared > 0.0 && fit3.log_likelihood > fit3.null_log_likelihood, "three classes: the predictor explains something");
    const auto lower = flat(fit3.conf_lower), upper = flat(fit3.conf_upper), est = flat(fit3.coefficients);
    for (std::size_t i = 0; i < est.size(); ++i) expect(lower[i] < est[i] && est[i] < upper[i], "three classes: intervals contain the estimate");
    for (const double v : flat(fit3.p_values)) expect(v >= 0.0 && v <= 1.0, "three classes: p-values");

    // Prediction at the training rows equals the fitted probabilities, and a new row has probabilities adding up to 1.
    const auto again = flat(cls::multinomial_predict(fit3, x3));
    for (std::size_t i = 0; i < again.size(); ++i) expect(approx(again[i], probs[i], 1e-12), "predict at the training rows");
    const auto fresh = flat(cls::multinomial_predict(fit3, vec({0.0, 12.0})));
    expect(fresh.size() == 6 && fresh[0] > fresh[2] && fresh[5] > fresh[3], "predict: low x is class 0, high x is class 2");
    expect(cls::predict(cls::multinomial_predict(fit3, vec({0.0, 12.0}))).items<double>()[1] == 2.0, "predict names the class");

    // Without an intercept, and a missing row.
    const auto nan = std::numeric_limits<double>::quiet_NaN();
    const auto bare = cls::multinomial_fit(y3, x3, {.add_intercept = false});
    expect(bare.coefficient_names.size() == 1 && flat(bare.coefficients).size() == 2, "no intercept: one term for each class");
    const auto gappy = cls::multinomial_fit(vec({0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 1}), vec({1, 2, 3, 5.5, 4, 5, 6, 8, 7.5, 9, 10, 11, nan}));
    expect(gappy.nobs == 12 && gappy.dropped_observations == 1 && approx(gappy.log_likelihood, fit3.log_likelihood, 1e-9), "a missing row is dropped and counted");
    expect(refused([&] { (void)cls::multinomial_fit(vec({0, 1, 0, 1, 0, 1, 1}), vec({1, 2, 3, 4, 5, 6, nan}), {.drop_missing = false}); }), "a missing row is refused when asked");

    // Errors.
    expect(refused([&] { (void)cls::multinomial_fit(vec({0, 1, 2.5}), vec({1, 2, 3})); }), "class numbers are whole");
    expect(refused([&] { (void)cls::multinomial_fit(vec({0, 0, 0, 0}), vec({1, 2, 3, 4})); }), "needs two classes");
    expect(refused([&] { (void)cls::multinomial_fit(vec({0, 2, 0, 2, 0, 2}), vec({1, 2, 3, 4, 5, 6})); }), "a class with no rows");
    expect(refused([&] { (void)cls::multinomial_fit(vec({0, 1, 0, 1}), vec({1, 2, 3})); }), "row mismatch");
    expect(refused([&] { (void)cls::multinomial_fit(two, x, {.alpha = 1.5}); }), "alpha range");
    expect(refused([&] { (void)cls::multinomial_fit(vec({0, 1}), vec({1, 2})); }), "too few rows");
    expect(refused([&] { (void)cls::multinomial_fit(two, mat({1, 2, 2, 4, 3, 6, 4, 8, 5, 10, 6, 12, 7, 14, 8, 16}, 8, 2)); }), "collinear predictors");
    expect(refused([&] { (void)cls::multinomial_predict(fit3, mat({1, 2, 3, 4}, 2, 2)); }), "predict: width must match");

    std::cout << "multinomial regression checks passed\n";
    return 0;
  } catch (const std::exception& e) {
    std::cerr << "multinomial regression test failed: " << e.what() << "\n";
    return 1;
  }
}
