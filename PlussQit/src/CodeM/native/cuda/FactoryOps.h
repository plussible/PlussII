#pragma once

#include "CodeM/core/Series.h"

namespace pluss::codem::native::cuda {

bool native_factory_enabled() noexcept;
bool native_factory_strict() noexcept;

bool supports_zeros_factory_baseline(ScalarType dtype) noexcept;
bool supports_ones_factory_baseline(ScalarType dtype) noexcept;
bool supports_full_factory_baseline(ScalarType dtype) noexcept;
bool supports_arange_factory_baseline(ScalarType dtype) noexcept;
bool supports_linspace_factory_baseline(ScalarType dtype) noexcept;
bool supports_eye_factory_baseline(ScalarType dtype) noexcept;
bool supports_rand_factory_baseline(ScalarType dtype) noexcept;
bool supports_randn_factory_baseline(ScalarType dtype) noexcept;

bool run_fill_factory(Series& out, double value);
bool run_arange_factory(Series& out, double start, double step);
bool run_linspace_factory(Series& out, double start, double end);
bool run_eye_factory(Series& out, std::int64_t n, std::int64_t m);
bool run_uniform_factory(Series& out, std::uint64_t seed, double lo, double hi);
bool run_normal_factory(Series& out, std::uint64_t seed, double mean, double stddev);
bool run_randint_factory(Series& out, std::uint64_t seed, std::int64_t lo, std::int64_t hi);
bool run_bernoulli_factory(Series& out, std::uint64_t seed, double p);
bool run_randperm_factory(Series& out, std::uint64_t seed);
bool run_complex_factory(const Series& real, const Series& imag, Series& out);
bool run_polar_factory(const Series& abs, const Series& angle, Series& out);

} // namespace pluss::codem::native::cuda
