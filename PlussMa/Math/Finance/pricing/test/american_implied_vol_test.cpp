#include <pluss/ma.h>

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

namespace fin = pluss::subsp::math::finance;
namespace mod = pluss::subsp::math::finance::module;
using pluss::Config;
using pluss::ScalarType;

void expect(bool cond, const std::string& msg) {
  if (!cond) throw std::runtime_error(msg);
}

Config f64_cpu() { return Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU); }

mod::Field american(fin::pricing::OptionType type, const std::vector<double>& strikes, const std::vector<double>& volatility, mod::Engine engine, double maturity) {
  const Config cfg = f64_cpu();
  const auto n = static_cast<std::int64_t>(strikes.size());
  return mod::Field{
      .instrument = fin::instrument::Vanilla{.type = type,
                                              .strike = pluss::make_series(strikes, {n}, cfg),
                                              .maturity = pluss::series::full({n}, maturity, cfg),
                                              .exercise = fin::pricing::ExerciseStyle::American},
      .market = fin::market::State{.spot = pluss::series::full({n}, 100.0, cfg),
                                   .rate = pluss::series::full({n}, 0.04, cfg),
                                   .dividend_yield = pluss::series::full({n}, 0.01, cfg)},
      .model = fin::model::BlackScholes{.volatility = pluss::make_series(volatility, {n}, cfg)},
      .controls = mod::Controls{.engine = engine}};
}

// Prices American options at known volatilities with the field's engine, then recovers the volatilities from the prices.
void round_trip(fin::pricing::OptionType type, mod::Engine engine, double maturity, double tolerance, const char* what) {
  const std::vector<double> strikes{85, 95, 100, 105, 115, 130};
  const std::vector<double> volatility{0.2, 0.28, 0.35, 0.45, 0.6, 0.9};
  auto field = american(type, strikes, volatility, engine, maturity);
  const auto prices = field.price(f64_cpu()).price;
  const auto implied = field.implied_vol(prices, {}, f64_cpu()).to(pluss::pCPU, ScalarType::Float64).host<double>();
  for (std::size_t i = 0; i < strikes.size(); ++i) {
    expect(std::isfinite(implied[i]), std::string(what) + ": no implied volatility for strike " + std::to_string(strikes[i]));
    // Deep in-the-money options near their intrinsic value carry little information about volatility: the price, not the volatility, is the test.
    auto back = american(type, {strikes[i]}, {implied[i]}, engine, maturity);
    const double repriced = back.price(f64_cpu()).price.host<double>()[0];
    const double quoted = prices.to(pluss::pCPU, ScalarType::Float64).host<double>()[i];
    expect(std::abs(repriced - quoted) < tolerance, std::string(what) + ": repricing at the implied volatility misses the quote at strike " + std::to_string(strikes[i]) + " by " + std::to_string(std::abs(repriced - quoted)));
  }
}

void test_unattainable_and_errors() {
  auto field = american(fin::pricing::OptionType::Put, {100, 100}, {0.2, 0.2}, mod::Engine::Spectral, 1.0);
  // below the intrinsic value of a put struck at 100 on a spot of 100 minus nothing is still attainable; far below the value of a deep option is not
  auto deep = american(fin::pricing::OptionType::Put, {150, 150}, {0.2, 0.2}, mod::Engine::Spectral, 1.0);
  const auto impossible = pluss::make_series(std::vector<double>{1.0, std::nan("")}, {2}, f64_cpu());  // 50 of intrinsic value cannot be priced at 1.0, and a NaN is no quote
  const auto out = deep.implied_vol(impossible, {}, f64_cpu()).host<double>();
  expect(std::isnan(out[0]), "a quote below the intrinsic value has no implied volatility");
  expect(std::isnan(out[1]), "a NaN quote has no implied volatility");
  // a bad option in a strip names itself in the error
  bool named = false;
  try {
    auto bad = american(fin::pricing::OptionType::Put, {100, 100, 100}, {0.2, 0.2, -0.1}, mod::Engine::Spectral, 1.0);
    (void)bad.price(f64_cpu());
  } catch (const pluss::Error& e) {
    named = std::string(e.message()).find("volatility") != std::string::npos;
  }
  expect(named, "an invalid volatility in a strip is reported");
  (void)field;
}

}  // namespace

int main() {
  try {
    round_trip(fin::pricing::OptionType::Put, mod::Engine::Spectral, 1.0, 1e-5, "spectral put");
    round_trip(fin::pricing::OptionType::Call, mod::Engine::Spectral, 0.5, 1e-5, "spectral call");
    round_trip(fin::pricing::OptionType::Put, mod::Engine::Lattice, 0.25, 1e-6, "lattice put");
    test_unattainable_and_errors();
    std::cout << "american_implied_vol_test passed\n";
    return 0;
  } catch (const std::exception& e) {
    std::cerr << "american_implied_vol_test failed: " << e.what() << "\n";
    return 1;
  }
}
