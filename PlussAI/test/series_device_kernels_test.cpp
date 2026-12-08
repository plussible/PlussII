// Series kernels that image work leans on: flip, broadcast arithmetic, casts, and reads of views of data the GPU wrote.
// Where MPS is available every result is compared with the CPU's.

#include <pluss/pluss.h>
#include <pluss/ai/interpolate.h>
#include <pluss/ai/pad.h>

#ifdef PLUSS_AI_HAS_CATCH2
#include <catch2/catch_test_macros.hpp>

#include "CodeM/native/mps/MPSRuntime.h"

namespace {

using pluss::ScalarType;
using pluss::Series;

Series numbers(std::initializer_list<std::int64_t> shape) {
  std::int64_t n = 1;
  for (const std::int64_t d : shape) n *= d;
  return pluss::series::arange(0, static_cast<double>(n), 1)
      .fmod(251.0)
      .to(ScalarType::Float32)
      .reshape(std::vector<std::int64_t>(shape));
}

double gap(const Series& a, const Series& b) {
  return (a.to(pluss::pCPU).to(ScalarType::Float64) - b.to(pluss::pCPU).to(ScalarType::Float64))
      .abs()
      .max()
      .item<double>();
}

}  // namespace

TEST_CASE("flip, broadcast and casts on the CPU") {
  const Series x = numbers({2, 3, 4, 5});
  CHECK(gap(x.flip(3).flip(3), x) == 0);
  CHECK(x.flip(3).flatten().pos(0).item<double>() == x.flatten().pos(4).item<double>());
  CHECK(gap(x.flip(1).select(1, 0), x.select(1, 2)) == 0);

  const Series channel = numbers({3, 1, 1});
  const Series broadcast = x - channel;
  CHECK(gap(broadcast.select(1, 2), x.select(1, 2) - 2.0) == 0);

  CHECK(gap(x.to(ScalarType::UInt8).to(ScalarType::Float32), x) == 0);
  CHECK(x.to(ScalarType::Bool).to(ScalarType::Int64).sum().item<double>() == 119);

  Series leaf = numbers({2, 3});
  leaf.tracks_slope_(true);
  (leaf.flip(1) * numbers({2, 3})).sum().reverse();
  CHECK(gap(leaf.sensitivity(), numbers({2, 3}).flip(1)) == 0);
}

TEST_CASE("view and reshape infer one -1, as torch does") {
  std::vector<pluss::Platform> places{pluss::pCPU};
  if (pluss::mps::is_ready()) places.push_back(pluss::pMPS);
  for (const pluss::Platform platform : places) {
    const Series x = pluss::series::arange(0, 24, 1).to(ScalarType::Float32).to(platform).reshape({2, 3, 4});
    CHECK(x.reshape({-1}).sizes()[0] == 24);
    CHECK(x.view({4, -1}).sizes()[1] == 6);
    CHECK(x.reshape({2, -1, 2}).sizes()[1] == 6);
    // A strided input goes through the copying path.
    CHECK(x.transpose(0, 1).reshape({-1, 8}).sizes()[0] == 3);
    CHECK_THROWS_AS(x.reshape({-1, -1}), pluss::Error);
    CHECK_THROWS_AS(x.reshape({5, -1}), pluss::Error);
    CHECK_THROWS_AS(x.reshape({-2, 12}), pluss::Error);
    CHECK_THROWS_AS(x.view({0, -1}), pluss::Error);
    CHECK(pluss::series::arange(0, 0, 1).reshape({-1}).numel() == 0);
  }
  Series leaf = pluss::series::arange(0, 6, 1).to(ScalarType::Float64);
  leaf.tracks_slope_(true);
  leaf.reshape({2, -1}).sum().reverse();
  CHECK(leaf.sensitivity().sizes()[0] == 6);
}

TEST_CASE("MPS agrees with the CPU") {
  if (!pluss::codem::native::mps::runtime_available()) return;
  const Series x = numbers({2, 3, 40, 31});
  const Series g = x.to(pluss::pMPS);

  // A view of data written on the device must not read what the host held before the write.
  const Series written = g * 1.0;
  CHECK(gap(written.slice(1, 1, 2).contiguous(), x.slice(1, 1, 2)) == 0);
  const Series again = g * 1.0;
  CHECK(gap(again.slice(1, 0, 1) * 0.5, x.slice(1, 0, 1) * 0.5) == 0);

  const Series channel = numbers({3, 1, 1}) + 1.0;
  CHECK(gap(g - channel.to(pluss::pMPS), x - channel) == 0);
  CHECK(gap(channel.to(pluss::pMPS) - g, channel - x) == 0);
  const Series row = numbers({31}) + 1.0;
  CHECK(gap(g + row.to(pluss::pMPS), x + row) == 0);

  const Series bytes = x.to(ScalarType::UInt8);
  for (int dim = 0; dim < 4; ++dim) {
    CHECK(gap(g.flip(dim), x.flip(dim)) == 0);
    CHECK(gap(bytes.to(pluss::pMPS).flip(dim), bytes.flip(dim)) == 0);
  }

  using pluss::ai::InterpolationMode;
  const pluss::ai::InterpolateOptions bicubic{InterpolationMode::Bicubic, false, true};
  CHECK(gap(pluss::ai::interpolate(g, {17, 50}, bicubic), pluss::ai::interpolate(x, {17, 50}, bicubic)) < 1e-3);
  CHECK(gap(pluss::ai::interpolate(bytes.to(pluss::pMPS), {17, 50}, bicubic),
            pluss::ai::interpolate(bytes, {17, 50}, bicubic)) == 0);
  CHECK(gap(pluss::ai::pad(bytes.to(pluss::pMPS), {2, -1, 3, 0}, pluss::ai::PadMode::Reflect),
            pluss::ai::pad(bytes, {2, -1, 3, 0}, pluss::ai::PadMode::Reflect)) == 0);

  Series host = x.clone();
  Series device = x.to(pluss::pMPS).clone();
  host.tracks_slope_(true);
  device.tracks_slope_(true);
  pluss::ai::pad(pluss::ai::interpolate(host, {20, 20}, bicubic), {2, 2, 2, 2}, pluss::ai::PadMode::Replicate)
      .sum()
      .reverse();
  pluss::ai::pad(pluss::ai::interpolate(device, {20, 20}, bicubic), {2, 2, 2, 2}, pluss::ai::PadMode::Replicate)
      .sum()
      .reverse();
  CHECK(gap(device.sensitivity(), host.sensitivity()) < 1e-4);
}
#else
int main() { return 0; }
#endif
