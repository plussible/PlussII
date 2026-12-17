// Gradient history must not outlive the results it belongs to. A reverse rule that held its own result made a cycle:
// training then kept every intermediate of every step.

#include <pluss/pluss.h>
#include <pluss/nn.h>
#include <pluss/subsp/math/diff.h>

#include "CodeM/core/Series.h"
#include "CodeM/core/SeriesTape.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "gpu_places.h"

namespace {

namespace nn = pluss::nn;
namespace la = pluss::subsp::linearalg;
using pluss::ScalarType;
using pluss::Series;
using Op = std::pair<std::string, std::function<Series(const Series&, const Series&)>>;

std::size_t states() { return pluss::codem::series_tape::live_states(); }

Series leaf(std::vector<std::int64_t> shape, std::uint64_t seed, pluss::Platform place) {
  Series x = pluss::series::rand(shape, ScalarType::Float32, seed).add(0.5).to(place);
  x.tracks_slope_(true);
  return x;
}

// What is left once the result is gone, after a forward pass alone and after reverse().
void leaves_nothing(const std::string& name, const std::function<Series()>& build) {
  INFO(name);
  const std::size_t before = states();
  { const Series out = build(); }
  CHECK(states() == before);
  {
    const Series out = build();
    out.sum().reverse();
  }
  // Reverse gives the leaves their sensitivities, which they keep.
  const std::size_t after = states();
  {
    const Series out = build();
    out.sum().reverse();
  }
  CHECK(states() == after);
}

std::vector<Op> elementwise() {
  return {
      {"add", [](const Series& x, const Series& y) { return x + y; }},
      {"sub", [](const Series& x, const Series& y) { return x - y; }},
      {"mul", [](const Series& x, const Series& y) { return x * y; }},
      {"div", [](const Series& x, const Series& y) { return x / y; }},
      {"pow", [](const Series& x, const Series& y) { return x.pow(y); }},
      {"maximum", [](const Series& x, const Series& y) { return x.maximum(y); }},
      {"minimum", [](const Series& x, const Series& y) { return x.minimum(y); }},
      {"exp", [](const Series& x, const Series&) { return x.exp(); }},
      {"log", [](const Series& x, const Series&) { return x.log(); }},
      {"sqrt", [](const Series& x, const Series&) { return x.sqrt(); }},
      {"tanh", [](const Series& x, const Series&) { return x.tanh(); }},
      {"sigmoid", [](const Series& x, const Series&) { return x.sigmoid(); }},
      {"relu", [](const Series& x, const Series&) { return x.relu(); }},
      {"abs", [](const Series& x, const Series&) { return x.abs(); }},
      {"square", [](const Series& x, const Series&) { return x.square(); }},
      {"softmax", [](const Series& x, const Series&) { return x.softmax(1); }},
      {"log_softmax", [](const Series& x, const Series&) { return x.log_softmax(1); }},
      {"sum", [](const Series& x, const Series&) { return x.sum(1); }},
      {"mean", [](const Series& x, const Series&) { return x.mean(0); }},
      {"max", [](const Series& x, const Series&) { return x.max(); }},
      {"prod", [](const Series& x, const Series&) { return x.prod(1); }},
      {"var", [](const Series& x, const Series&) { return x.var(std::int64_t{1}); }},
      {"cumsum", [](const Series& x, const Series&) { return x.cumsum(1); }},
      {"cumprod", [](const Series& x, const Series&) { return x.cumprod(1); }},
      {"clamp", [](const Series& x, const Series&) { return x.clamp(0.6, 0.9); }},
      {"matmul", [](const Series& x, const Series& y) { return x.matmul(y); }},
      {"select", [](const Series& x, const Series&) { return x.select(0, 1); }},
      {"slice", [](const Series& x, const Series&) { return x.slice(1, 0, 2); }},
      {"reshape", [](const Series& x, const Series&) { return x.reshape({x.numel()}); }},
      {"transpose", [](const Series& x, const Series&) { return x.transpose(0, 1).contiguous(); }},
      {"unite", [](const Series& x, const Series& y) { return x.unite({y}, 0); }},
      {"chain", [](const Series& x, const Series& y) { return (x * y + x).relu().sigmoid().exp().sqrt(); }},
  };
}

std::vector<Op> layers() {
  return {
      {"fusion", [](const Series& x, const Series& y) { return nn::fusion(x, y); }},
      {"cross entropy",
       [](const Series& x, const Series&) {
         const Series ids = pluss::series::arange(0, x.size(0), 1).to(ScalarType::Int64).to(x.platform());
         return nn::losses::CrossEntropy(x, ids);
       }},
  };
}

std::vector<Op> solvers() {
  const auto spd = [](const Series& x) {
    return x.matmul(x.transpose(0, 1)) + pluss::series::eye(x.size(0), x.size(0), ScalarType::Float32).to(x.platform()) * 4.0;
  };
  return {
      {"inverse", [spd](const Series& x, const Series&) { return la::inverse(spd(x)); }},
      {"cholesky", [spd](const Series& x, const Series&) { return la::cholesky(spd(x)); }},
      {"cholesky_solve", [spd](const Series& x, const Series& y) { return la::cholesky_solve(la::cholesky(spd(x)), y); }},
      {"cholesky_inverse", [spd](const Series& x, const Series&) { return la::cholesky_inverse(la::cholesky(spd(x))); }},
      {"triangular_solve", [spd](const Series& x, const Series& y) { return la::triangular_solve(spd(x), y, false); }},
      {"det", [spd](const Series& x, const Series&) { return la::det(spd(x)); }},
      {"qr_q", [](const Series& x, const Series&) { return la::qr_q(x); }},
      {"qr_r", [](const Series& x, const Series&) { return la::qr_r(x); }},
      {"svd_s", [](const Series& x, const Series&) { return la::svd_s(x); }},
      {"svd", [](const Series& x, const Series&) { return la::svd(x, false).s; }},
      {"eigvalsh", [spd](const Series& x, const Series&) { return la::eigvalsh(spd(x)); }},
      {"eigh", [spd](const Series& x, const Series&) { return la::eigh(spd(x)).vectors; }},
      {"pinverse", [spd](const Series& x, const Series&) { return la::pinverse(spd(x)); }},
  };
}

void check(pluss::Platform place) {
  const Series x = leaf({4, 4}, 1, place);
  const Series y = leaf({4, 4}, 2, place);
  for (const auto& group : {elementwise(), layers(), solvers()}) {
    for (const auto& [name, op] : group) {
      if (place == pluss::pMPS) {
        try {
          op(x, y);
        } catch (const pluss::Error&) {
          continue;  // no MPS kernel: it raises, so there is no history to free
        }
      }
      leaves_nothing(name, [&] { return op(x, y); });
    }
  }

  const Series images = leaf({2, 3, 8, 8}, 3, place);
  nn::Conv2d conv(3, 4, 3, {.padding = 1});
  nn::BatchNorm norm(4);
  nn::MaxPool2d pool(2);
  nn::LSTM lstm(nn::LSTMOptions(8, 8));
  nn::GRU gru(nn::GRUOptions(8, 8));
  conv->to(place);
  norm->to(place);
  lstm->to(place);
  gru->to(place);
  leaves_nothing("conv, batch norm, pool", [&] { return pool->forward(norm->forward(conv->forward(images)).relu()); });
  const Series sequence = leaf({2, 5, 8}, 4, place);
  leaves_nothing("lstm", [&] { return std::get<0>(lstm->forward(sequence)); });
  leaves_nothing("gru", [&] { return std::get<0>(gru->forward(sequence)); });
}

}  // namespace

TEST_CASE("gradient history is freed with the results") {
  check(pluss::pCPU);
  for (const auto& gpu : gpu_places::all()) {
    INFO(gpu.name);
    check(gpu.platform);
  }
}

TEST_CASE("a very long chain of operations is freed without running out of stack") {
  const std::size_t before = states();
  {
    Series x = pluss::series::rand({2}, ScalarType::Float32, 1);
    x.tracks_slope_(true);
    Series total = x;
    for (int i = 0; i < 200000; ++i) total = total + x;
  }
  CHECK(states() == before);
}

TEST_CASE("second derivatives still follow rules that read their own result") {
  // f = sum of g(x); the Hessian is diagonal with g''.
  const Series x = pluss::series::make(std::vector<double>{0.3, 1.1});
  const auto second = [&](const std::function<Series(const Series&)>& g) {
    const Series h = pluss::subsp::math::diff::hessian([&](const Series& at) { return g(at).sum(); }, x).second;
    return h.reshape({4}).items<double>();
  };
  const auto expect = [&](const std::vector<double>& got, const std::function<double(double)>& f) {
    CHECK(got[0] == Catch::Approx(f(0.3)));
    CHECK(got[3] == Catch::Approx(f(1.1)));
    CHECK(got[1] == Catch::Approx(0.0).margin(1e-12));
  };
  expect(second([](const Series& a) { return a.exp(); }), [](double v) { return std::exp(v); });
  expect(second([](const Series& a) { return a.sqrt(); }), [](double v) { return -0.25 * std::pow(v, -1.5); });
  expect(second([](const Series& a) { return a.tanh(); }),
         [](double v) { return -2.0 * std::tanh(v) * (1.0 - std::tanh(v) * std::tanh(v)); });
  expect(second([](const Series& a) { return a.sigmoid(); }), [](double v) {
    const double s = 1.0 / (1.0 + std::exp(-v));
    return s * (1.0 - s) * (1.0 - 2.0 * s);
  });
}

TEST_CASE("a new layer's values are leaves, so they can be set again before training") {
  // Initialisation used to be recorded as part of a computation, and setting a weight afterwards broke reverse().
  nn::Conv2d conv(2, 3, 3);
  nn::Fusion dense(4, 4);
  const auto set_again = [](Series& weight) {
    CHECK(pluss::codem::series_tape::is_leaf(weight));
    const nn::DisableGrad quiet;
    weight.copy_(pluss::series::rand(weight.sizes(), weight.scalar_type(), 9));
  };
  set_again(conv->weight());
  set_again(dense->weight());
  conv->forward(leaf({1, 2, 5, 5}, 5, pluss::pCPU)).sum().reverse();
  dense->forward(leaf({2, 4}, 6, pluss::pCPU)).sum().reverse();
  CHECK(conv->weight().sensitivity().defined());
}
