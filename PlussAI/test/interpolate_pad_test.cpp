// pluss::ai::interpolate, pad and pooling against values taken from torch 2.6, forward and gradient.

#include <pluss/pluss.h>
#include <pluss/ai/interpolate.h>
#include <pluss/ai/pad.h>
#include <pluss/ai/conv.h>
#include <pluss/ai/pooling.h>

#ifdef PLUSS_AI_HAS_CATCH2
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <limits>
#include <vector>

#include "gpu_places.h"

namespace {

using pluss::ScalarType;
using pluss::Series;
using pluss::ai::InterpolationMode;

Series input() {
  return pluss::series::make(std::vector<double>{0, 1, 4, 9, 16, 8, 2, 15, 13, 13, 15, 2, 8, 16, 9, 4, 1, 0, 1, 4})
      .to(ScalarType::Float64)
      .reshape({1, 1, 4, 5});
}

void check(const Series& actual, const std::vector<double>& expected) {
  const std::vector<double> values = actual.to(ScalarType::Float64).contiguous().items<double>();
  REQUIRE(values.size() == expected.size());
  for (std::size_t i = 0; i < expected.size(); ++i) CHECK(std::abs(values[i] - expected[i]) < 1e-12);
}

}  // namespace

TEST_CASE("interpolate matches torch, with gradients") {
  Series x = input();
  x.tracks_slope_(true);
  const Series bilinear = pluss::ai::interpolate(x, {3, 2}, {InterpolationMode::Bilinear});
  check(bilinear.reshape({6}), {1.2083333333333333, 11.125, 4.375, 13.625, 2.3333333333333344, 3.8333333333333375});
  bilinear.sum().reverse();
  check(x.sensitivity().reshape({20}),
        {0.20833333333333334, 0.625, 0.0, 0.625, 0.20833333333333334, 0.16666666666666666, 0.5, 0.0, 0.5,
         0.16666666666666666, 0.16666666666666674, 0.5000000000000002, 0.0, 0.5000000000000002, 0.16666666666666674,
         0.20833333333333326, 0.6249999999999998, 0.0, 0.6249999999999998, 0.20833333333333326});

  const Series bicubic = pluss::ai::interpolate(input(), {3, 2}, {InterpolationMode::Bicubic, false, true});
  check(bicubic.reshape({6}), {2.57168159348379, 11.147137786266418, 8.093540781481998, 12.740005974614311,
                               3.352385214634985, 3.9566804953388495});

  const Series bytes = (input() * 15.0).to(ScalarType::UInt8);
  const Series small = pluss::ai::interpolate(bytes, {3, 2}, {InterpolationMode::Bicubic, false, true});
  CHECK(small.scalar_type() == ScalarType::UInt8);
  check(small.reshape({6}), {39, 167, 122, 191, 51, 60});
}

TEST_CASE("pooling matches torch, with gradients, on the CPU and on each GPU") {
  std::vector<std::pair<pluss::Platform, ScalarType>> places{{pluss::pCPU, ScalarType::Float64},
                                                             {pluss::pCPU, ScalarType::Float32}};
  for (const auto& gpu : gpu_places::all()) places.push_back({gpu.platform, ScalarType::Float32});
  for (const auto& [platform, dtype] : places) {
    const auto near = [dtype = dtype](const Series& actual, const std::vector<double>& expected) {
      const std::vector<double> values =
          actual.to(pluss::pCPU).to(ScalarType::Float64).contiguous().items<double>();
      REQUIRE(values.size() == expected.size());
      const double tolerance = dtype == ScalarType::Float64 ? 1e-12 : 2e-5;
      for (std::size_t i = 0; i < expected.size(); ++i) CHECK(std::abs(values[i] - expected[i]) < tolerance);
    };
    const auto pooled = [&, platform = platform, dtype = dtype](const auto& pool, const std::vector<double>& values,
                                                                const std::vector<double>& gradient) {
      Series x = input().to(dtype).to(platform);
      x.tracks_slope_(true);
      const Series y = pool(x);
      CHECK(y.platform() == platform);
      near(y.flatten(), values);
      y.sum().reverse();
      near(x.sensitivity().flatten(), gradient);
    };
    pluss::ai::PoolOptions window;
    window.kernel = {3, 3};
    window.stride = {2, 2};
    window.padding = {1, 1};
    pooled([&](const Series& x) { return pluss::ai::max_pool2d(x, window); }, {8, 15, 16, 15, 16, 16},
           {0, 0, 0, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0, 2, 0, 0, 0, 0, 0, 0});
    window.count_include_pad = false;
    pooled([&](const Series& x) { return pluss::ai::avg_pool2d(x, window); },
           {2.75, 7.333333333333333, 12.75, 5.333333333333333, 6.444444444444445, 9.333333333333334},
           {0.25, 0.41666666666666663, 0.16666666666666666, 0.41666666666666663, 0.25, 0.41666666666666663,
            0.6944444444444444, 0.2777777777777778, 0.6944444444444443, 0.41666666666666663, 0.16666666666666666,
            0.2777777777777778, 0.1111111111111111, 0.2777777777777778, 0.16666666666666666, 0.16666666666666666,
            0.2777777777777778, 0.1111111111111111, 0.2777777777777778, 0.16666666666666666});
    const double sixth = 1.0 / 6.0;
    const double third = 1.0 / 3.0;
    pooled([](const Series& x) { return pluss::ai::adaptive_pool2d(x, {3, 2}); },
           {5, 11.666666666666666, 8.333333333333334, 12.333333333333334, 5, 6.333333333333333},
           {sixth, sixth, third, sixth, sixth, third, third, 2 * third, third, third, third, third, 2 * third, third,
            third, sixth, sixth, third, sixth, sixth});
  }
  CHECK_THROWS_AS(pluss::ai::max_pool2d(input(), {.kernel = {3, 3}, .padding = {2, 2}}), pluss::Error);
  CHECK_THROWS_AS(pluss::ai::avg_pool2d(input().to(ScalarType::Int64)), pluss::Error);
}

TEST_CASE("SAME padding follows TensorFlow's rule") {
  const Series x = pluss::series::arange(0, 25, 1).to(ScalarType::Float64).reshape({1, 1, 5, 5});
  pluss::ai::PoolOptions window;
  window.kernel = {2, 2};
  window.stride = {2, 2};
  window.same = true;
  // 5 -> 3 positions with one padded place, after: the last row and column average only what is there.
  const Series mean = pluss::ai::avg_pool2d(x, window);
  CHECK(mean.sizes()[2] == 3);
  check(mean.reshape({9}), {3, 5, 6.5, 13, 15, 16.5, 20.5, 22.5, 24});
  check(pluss::ai::max_pool2d(x, window).reshape({9}), {6, 8, 9, 16, 18, 19, 21, 23, 24});

  const Series weight = pluss::series::ones({1, 1, 2, 2}, pluss::Config{}.with_dtype(ScalarType::Float64));
  const Series sums = pluss::ai::conv2d(x, weight, Series(), pluss::ai::same_padding, {2, 2});
  check(sums.reshape({9}), {12, 20, 13, 52, 60, 33, 41, 45, 24});

  window.padding = {1, 1};
  CHECK_THROWS_AS(pluss::ai::max_pool2d(x, window), pluss::Error);
}

TEST_CASE("max pooling over a large window treats NaN as the CPU does, on each GPU") {
  std::vector<float> values(40 * 40, 1.0f);
  values[7] = std::numeric_limits<float>::quiet_NaN();
  values[1000] = std::numeric_limits<float>::quiet_NaN();  // the later NaN is the one the gradient goes to
  const Series x = pluss::make_series(values, {1, 1, 40, 40});
  for (const auto& device : gpu_places::all())
  for (const std::int64_t out : {1, 20}) {  // a window shared by a thread group, and one of a single thread
    Series cpu = x.clone();
    Series gpu = x.to(device.platform);
    cpu.tracks_slope_(true);
    gpu.tracks_slope_(true);
    pluss::ai::adaptive_pool2d(cpu, {out, out}, pluss::ai::PoolKind::Max).sum().reverse();
    const Series pooled = pluss::ai::adaptive_pool2d(gpu, {out, out}, pluss::ai::PoolKind::Max);
    CHECK(pooled.to(pluss::pCPU).isnan().to(ScalarType::Int64).sum().item<std::int64_t>() == (out == 1 ? 1 : 2));
    pooled.sum().reverse();
    CHECK((gpu.sensitivity().to(pluss::pCPU) - cpu.sensitivity()).abs().max().item<float>() == 0.0f);
  }
}

TEST_CASE("pad matches torch, with gradients") {
  Series x = input();
  x.tracks_slope_(true);
  const Series padded = pluss::ai::pad(x, {2, 1, 1, 0}, pluss::ai::PadMode::Reflect);
  check(padded.reshape({40}),
        {15, 2, 8, 2, 15, 13, 13, 13, 4, 1, 0, 1, 4, 9, 16, 9, 15, 2, 8, 2, 15, 13, 13, 13, 8, 2, 15, 2, 8, 16, 9, 16,
         0,  1, 4, 1, 0,  1,  4,  1});
  padded.sum().reverse();
  check(x.sensitivity().reshape({20}), {1, 2, 2, 2, 1, 2, 4, 4, 4, 2, 1, 2, 2, 2, 1, 1, 2, 2, 2, 1});

  CHECK_THROWS_AS(pluss::ai::pad(input(), {5, 0, 0, 0}, pluss::ai::PadMode::Reflect), pluss::Error);
  CHECK_THROWS_AS(pluss::ai::interpolate(input().reshape({4, 5}), {2, 2}), pluss::Error);
}
#else
int main() { return 0; }
#endif
