#include "pluss/ma/natsci/common.h"

#include <cmath>
#include <cstdint>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <string>

namespace common = pluss::subsp::natsci::common;
namespace spatial = common::spatial;
namespace spectral = spatial::spectral;

namespace {

void expect(bool condition, const std::string &message) {
  if (!condition)
    throw std::runtime_error(message);
}

template <class F> void expect_failure(F &&call, const std::string &message) {
  try {
    call();
  } catch (const pluss::Error &) {
    return;
  }
  throw std::runtime_error(message);
}

spatial::PeriodicGrid line(std::int64_t n) {
  return spatial::make_periodic_grid(
      {n}, {common::ScalarQuantity<common::Length>::from_si(1.0 / static_cast<double>(n))});
}

void test_round_trip_and_solve() {
  const auto grid = line(16);
  const auto x = pluss::series::arange(0, 16, 1, pluss::ScalarType::Float64).mul(2.0 * std::numbers::pi / 16.0);
  const auto u = x.mul(2.0).sin().add(x.mul(3.0).cos().mul(0.5));
  const auto back = spectral::inverse(spectral::forward(u, grid), grid);
  expect(back.sub(u).abs().amax().item<double>() < 1e-13, "forward then inverse did not return the field");
  for (const bool wide : {false, true}) {
    const auto rhs = wide ? spatial::wide_laplacian(u, grid) : spatial::laplacian(u, grid);
    const auto solved = spectral::solve(rhs, grid, wide);
    expect(solved.sub(u).abs().amax().item<double>() < 1e-10, "solve did not return the field with zero mean");
  }
}

void test_symbol_marks_null_modes() {
  const auto grid = line(8);
  const auto compact = spectral::symbol(grid, false, pluss::ScalarType::Float64);
  const auto wide = spectral::symbol(grid, true, pluss::ScalarType::Float64);
  const auto keep_c = compact.keep.items<double>(), keep_w = wide.keep.items<double>();
  expect(keep_c[0] == 0.0 && !std::signbit(keep_c[0]), "the null mode of the compact symbol is not +0");
  expect(keep_w[0] == 0.0 && keep_w[4] == 0.0 && keep_w[1] == 1.0, "the wide symbol has the wrong null modes");
  expect(compact.value.items<double>()[0] == 1.0, "the null mode of the symbol is not set to one");
}

void test_inputs_are_checked() {
  const auto grid = line(16);
  const auto real = pluss::series::zeros({16}, pluss::ScalarType::Float64);
  const auto complex = pluss::series::zeros({9}, pluss::ScalarType::Complex128);
  expect_failure([&] { (void)spectral::forward(pluss::series::zeros({10}, pluss::ScalarType::Float64), grid); }, "forward accepted a field of the wrong length");
  expect_failure([&] { (void)spectral::forward(pluss::series::zeros({16}, pluss::ScalarType::Int64), grid); }, "forward accepted an integer field");
  expect_failure([&] { (void)spectral::inverse(pluss::series::zeros({5}, pluss::ScalarType::Complex128), grid); }, "inverse accepted a spectrum of the wrong length");
  expect_failure([&] { (void)spectral::inverse(real, grid); }, "inverse accepted a real spectrum");
  expect_failure([&] { (void)spectral::symbol(grid, false, pluss::ScalarType::Int64); }, "symbol accepted an integer dtype");
  expect_failure([&] { (void)spectral::solve(pluss::series::zeros({10}, pluss::ScalarType::Float64), grid, false); }, "solve accepted a field of the wrong length");
  expect_failure([&] { (void)spectral::solve(pluss::series::zeros({16}, pluss::ScalarType::Complex128), grid, false); }, "solve accepted a complex field");
  expect(spectral::inverse(complex, grid).size(0) == 16, "inverse of a valid spectrum has the wrong length");
}

} // namespace

int main() {
  try {
    test_round_trip_and_solve();
    test_symbol_marks_null_modes();
    test_inputs_are_checked();
    std::cout << "NatSci spectral checks passed\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
