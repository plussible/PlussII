// Heteroskedasticity-robust covariance for least squares: HC0 to HC3 on a five-point line, against standard errors worked out
// independently (sandwich of (X'X)^-1 around the squared residuals, with the leverage corrections of HC2 and HC3).
#include <pluss/ma.h>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using pluss::ScalarType;
using pluss::Series;
namespace reg = pluss::subsp::stats::regression;

void expect(bool condition, const std::string& message) {
  if (!condition) throw std::runtime_error(message);
}

bool approx(double a, double b, double tol) { return std::abs(a - b) <= tol; }

std::vector<double> items(const Series& s) { return s.to(ScalarType::Float64).items<double>(); }

}  // namespace

int main() {
  try {
    const auto cfg = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
    const auto x = pluss::make_series(std::vector<double>{1, 2, 3, 4, 5}, {5, 1}, cfg);
    const auto y = pluss::make_series(std::vector<double>{2, 4, 5, 4, 5}, {5}, cfg);

    const auto errors = [&](reg::OLSCovarianceType type) {
      reg::OLSOptions options;
      options.covariance = type;
      const auto fit = reg::ols_fit(y, x, options, cfg);
      expect(fit.covariance_type == type, "the result records the covariance type");
      return items(fit.std_errors);
    };

    const auto classical = errors(reg::OLSCovarianceType::Nonrobust);
    expect(approx(classical[1], std::sqrt(0.8) / std::sqrt(10.0), 1e-9), "the classical slope error is unchanged");

    const struct { reg::OLSCovarianceType type; double intercept, slope; } expected[] = {
        {reg::OLSCovarianceType::HC0, 0.74135012, 0.18547237},
        {reg::OLSCovarianceType::HC1, 0.95707889, 0.23944380},
        {reg::OLSCovarianceType::HC2, 1.10621620, 0.27979584},
        {reg::OLSCovarianceType::HC3, 1.68923663, 0.42976026},
    };
    for (const auto& row : expected) {
      const auto got = errors(row.type);
      expect(approx(got[0], row.intercept, 1e-6), "robust intercept error");
      expect(approx(got[1], row.slope, 1e-6), "robust slope error");
    }

    // The estimates, the fit statistics and the classical F test do not depend on the covariance choice.
    reg::OLSOptions robust;
    robust.covariance = reg::OLSCovarianceType::HC3;
    const auto a = reg::ols_fit(y, x, {}, cfg);
    const auto b = reg::ols_fit(y, x, robust, cfg);
    expect(approx(items(a.coefficients)[1], items(b.coefficients)[1], 1e-12) && approx(a.rsquared, b.rsquared, 1e-12), "estimates are unchanged");
    // The intervals and p-values follow the robust errors: a larger error gives a wider interval.
    expect(items(b.conf_int.reshape({-1}))[3] - items(b.conf_int.reshape({-1}))[2] > items(a.conf_int.reshape({-1}))[3] - items(a.conf_int.reshape({-1}))[2], "a larger error widens the interval");

    // Weighted fits use the weighted residuals; equal weights of 1 reproduce the unweighted answer.
    reg::OLSOptions weighted;
    weighted.covariance = reg::OLSCovarianceType::HC0;
    weighted.weights = pluss::make_series(std::vector<double>{1, 1, 1, 1, 1}, {5}, cfg);
    expect(approx(items(reg::ols_fit(y, x, weighted, cfg).std_errors)[1], 0.18547237, 1e-6), "unit weights change nothing");

    std::cout << "ols robust covariance checks passed\n";
    return 0;
  } catch (const std::exception& e) {
    std::cerr << "ols robust covariance test failed: " << e.what() << "\n";
    return 1;
  }
}
