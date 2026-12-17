// A view, a slice and the Series they come from read the same values on a GPU, whichever of them was written last, and
// making them does not change any of it. Strided copies on a GPU give what the CPU gives.

#include <pluss/pluss.h>

#include "CodeM/core/Series.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace {

using pluss::ScalarType;
using pluss::Series;

std::vector<double> values(const Series& s) {
  return s.to(pluss::pCPU).to(ScalarType::Float64).contiguous().reshape({-1}).items<double>();
}

// 1..4, computed on the device, so that only the device holds them.
Series on_device(pluss::Platform place) {
  return pluss::series::arange(0, 4, 1).to(ScalarType::Float32).to(place).add(1.0);
}

// What the device computes from the values, which is what a stale device copy would get wrong.
std::vector<double> seen(const Series& s) { return values(s.add(0.0)); }

using V = std::vector<double>;

void check_views(pluss::Platform place) {
  {
    Series view;
    { const Series y = on_device(place); view = y.view({2, 2}); }
    CHECK(seen(view) == V{1, 2, 3, 4});
  }
  {
    Series middle;
    { const Series y = on_device(place); middle = y.slice(0, 1, 3); }
    CHECK(seen(middle) == V{2, 3});
  }
  {
    const Series y = on_device(place);
    Series first = y.slice(0, 0, 1);
    first.fill_(7.0);
    CHECK(seen(y) == V{7, 2, 3, 4});
    CHECK(seen(y.view({2, 2})) == V{7, 2, 3, 4});
  }
  {
    const Series y = on_device(place);
    CHECK(seen(y) == V{1, 2, 3, 4});
    Series second = y.slice(0, 1, 2);
    second.fill_(9.0);
    CHECK(seen(y) == V{1, 9, 3, 4});
    CHECK(seen(second) == V{9});
  }
  {
    const Series y = on_device(place);
    Series square = y.view({2, 2});
    square.add_(10.0);
    CHECK(seen(y) == V{11, 12, 13, 14});
    CHECK(seen(square) == V{11, 12, 13, 14});
  }
  {
    Series y = on_device(place);
    const Series square = y.view({2, 2});
    const Series tail = y.slice(0, 2, 4);
    y.add_(10.0);
    CHECK(seen(square) == V{11, 12, 13, 14});
    CHECK(seen(tail) == V{13, 14});
  }
}

void check_copies(pluss::Platform place) {
  const Series base = pluss::series::arange(0, 120, 1).reshape({2, 3, 4, 5});
  for (const ScalarType type : {ScalarType::Float32, ScalarType::Int64, ScalarType::UInt8}) {
    const Series cpu = base.to(type);
    const Series gpu = cpu.to(place).add(0);
    const auto same = [&](const Series& a, const Series& b) {
      CHECK(a.platform() == place);
      CHECK(values(a) == values(b));
    };
    same(gpu.transpose(1, 3).contiguous(), cpu.transpose(1, 3).contiguous());
    same(gpu.permute({3, 1, 0, 2}).contiguous(), cpu.permute({3, 1, 0, 2}).contiguous());
    same(gpu.slice(2, 1, 3).slice(3, 0, 5, 2).contiguous(), cpu.slice(2, 1, 3).slice(3, 0, 5, 2).contiguous());
    same(gpu.select(1, 2).unsqueeze(1).expand({2, 4, 4, 5}), cpu.select(1, 2).unsqueeze(1).expand({2, 4, 4, 5}));
    Series into = pluss::series::arange(0, 120, 1).reshape({2, 3, 4, 5}).to(type).to(place).mul(0);
    into.copy_(gpu.permute({0, 1, 2, 3}));
    same(into, cpu);
    Series turned = into.mul(0).reshape({5, 4, 3, 2});
    turned.copy_(gpu.permute({3, 2, 1, 0}));
    same(turned, cpu.permute({3, 2, 1, 0}));
  }

  Series x = pluss::series::arange(0, 3, 1).to(ScalarType::Float32).reshape({3, 1}).to(place);
  x.tracks_slope_(true);
  x.expand({2, 3, 4}).mul(2.0).sum().reverse();
  CHECK(values(x.sensitivity()) == V{16, 16, 16});
}

constexpr std::int64_t kSkipped = 3;  // elements ahead of each slice, so that it starts partway into its memory

// `values` placed kSkipped elements into a longer Series on `place`.
Series part_way_in(const Series& values, pluss::Platform place) {
  const std::int64_t n = values.numel();
  Series longer = pluss::series::arange(0, n + 2 * kSkipped, 1).to(values.scalar_type());
  longer.slice(0, kSkipped, kSkipped + n).copy_(values.reshape({n}));
  return longer.to(place).slice(0, kSkipped, kSkipped + n).view(values.sizes());
}

Series part_way_in(std::vector<std::int64_t> shape, std::uint64_t seed, pluss::Platform place) {
  return part_way_in(pluss::series::rand(shape, ScalarType::Float32, seed).mul(10.0), place);
}

void check_offsets(pluss::Platform place) {
  namespace la = pluss::subsp::linearalg;
  struct Inputs {
    Series x, y, ids, definite;  // `definite` is symmetric positive definite
  };
  const auto inputs = [](pluss::Platform at) {
    const Series ids = pluss::series::arange(0, 16, 1).remainder(4.0).to(ScalarType::Int64).reshape({4, 4});
    const Series x = pluss::series::rand({4, 4}, ScalarType::Float32, 4);
    const Series definite = x.matmul(x.transpose(0, 1)) + pluss::series::eye(4, 4, ScalarType::Float32) * 4.0;
    return Inputs{part_way_in({4, 4}, 1, at), part_way_in({4, 4}, 2, at), part_way_in(ids, at),
                  part_way_in(definite, at)};
  };
  const Inputs cpu = inputs(pluss::pCPU);
  const Inputs gpu = inputs(place);
  using Op = std::pair<std::string, std::function<Series(const Inputs&)>>;
  const std::vector<Op> ops = {
      {"add", [](const Inputs& in) { return in.x + in.y; }},
      {"exp", [](const Inputs& in) { return in.x.mul(0.1).exp(); }},
      {"sum", [](const Inputs& in) { return in.x.sum(1); }},
      {"max", [](const Inputs& in) { return in.x.max(); }},
      {"argmax", [](const Inputs& in) { return in.x.argmax(1); }},
      {"softmax", [](const Inputs& in) { return in.x.softmax(1); }},
      {"matmul", [](const Inputs& in) { return in.x.matmul(in.y); }},
      {"cumsum", [](const Inputs& in) { return in.x.cumsum(1); }},
      {"cumprod", [](const Inputs& in) { return in.x.mul(0.2).cumprod(0); }},
      {"cast", [](const Inputs& in) { return in.x.to(ScalarType::Int32).to(ScalarType::Float32); }},
      {"gather", [](const Inputs& in) { return in.x.gather(1, in.ids); }},
      {"scatter", [](const Inputs& in) { return in.x.scatter(1, in.ids, in.y); }},
      {"scatter_add", [](const Inputs& in) { return in.x.scatter_add(1, in.ids, in.y); }},
      {"unique", [](const Inputs& in) { return in.ids.unique(true); }},
      {"nonzero", [](const Inputs& in) { return in.ids.nonzero(); }},
  };
  for (const auto& [name, op] : ops) {
    INFO(name);
    const std::vector<double> expected = values(op(cpu));
    const std::vector<double> got = values(op(gpu));
    REQUIRE(got.size() == expected.size());
    for (std::size_t i = 0; i < got.size(); ++i) CHECK(got[i] == Catch::Approx(expected[i]).epsilon(1e-4).margin(1e-4));
  }

  // Solvers run where there is a kernel for them; MPS has none and raises rather than going through the CPU.
  if (place == pluss::pMPS) {
    CHECK_THROWS_AS(la::cholesky(gpu.definite), pluss::Error);
    CHECK_THROWS_AS(la::inverse(gpu.definite), pluss::Error);
  } else {
    CHECK(values(la::cholesky(gpu.definite)).size() == 16);
    CHECK(values(la::inverse(gpu.definite)).size() == 16);
    CHECK(values(la::triangular_solve(gpu.definite, gpu.y, false)).size() == 16);
    CHECK(values(la::cholesky_solve(la::cholesky(gpu.definite), gpu.y)).size() == 16);
  }

  // Writing into a slice changes the slice and nothing around it.
  const auto written = [&](const std::function<void(Series&)>& write) {
    Series all = pluss::series::arange(0, 10, 1).to(ScalarType::Float32).to(place).add(0.0);
    Series middle = all.slice(0, kSkipped, 7);
    write(middle);
    return seen(all);
  };
  const Series four = pluss::series::arange(0, 4, 1).to(ScalarType::Float32).add(20.0).to(place);
  CHECK(written([](Series& m) { m.fill_(1.0); }) == V{0, 1, 2, 1, 1, 1, 1, 7, 8, 9});
  CHECK(written([](Series& m) { m.add_(1.0); }) == V{0, 1, 2, 4, 5, 6, 7, 7, 8, 9});
  CHECK(written([](Series& m) { m.mul_(m); }) == V{0, 1, 2, 9, 16, 25, 36, 7, 8, 9});
  CHECK(written([&](Series& m) { m.copy_(four); }) == V{0, 1, 2, 20, 21, 22, 23, 7, 8, 9});
}

}  // namespace

TEST_CASE("views, slices and strided copies on a GPU", "[gpu][views]") {
  for (const pluss::Platform place : {pluss::pCPU, pluss::pMPS, pluss::pCUDA}) {
    try {
      pluss::series::arange(0, 1, 1).to(ScalarType::Float32).to(place);
    } catch (const pluss::Error&) {
      continue;  // not on this machine
    }
    INFO("platform " << static_cast<int>(place));
    check_views(place);
    check_copies(place);
    check_offsets(place);
  }
}
