#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct NetImpl final : pluss::nn::Module {
  pluss::nn::Fusion first, second;
  NetImpl(const pluss::Config& cfg, std::uint64_t seed)
      : Module(true), first(3, 4, true, cfg, seed), second(4, 1, true, cfg, seed + 1) {
    module_record("first", first);
    module_record("second", second);
  }
  pluss::Series forward(const pluss::Series& x) const { return second->forward(first->forward(x).tanh()); }
};
PLUSS_MODULE(Net);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // Errors: a loss that is not one number, tensors with different row counts, and more replicas than rows.
  Net a(cfg, 1ULL), b(cfg, 1ULL), c(cfg, 1ULL);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallel dp({a.get(), b.get(), c.get()}, optimizer);
  std::vector<Net*> models{&a, &b, &c};
  const pluss::Series x = pluss::series::randn({6, 3}, cfg, 2ULL);
  const pluss::Series y = pluss::series::randn({6, 1}, cfg, 3ULL);
  auto per_row = [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    return (*models[static_cast<std::size_t>(r)])->forward(shard[0]).sub(shard[1]).square();
  };
  try {
    (void)dp.step(x, y, per_row);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  try {
    (void)dp.step(x, y.slice(0, 0, 4), per_row);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  try {
    (void)dp.step(x.slice(0, 0, 2), y.slice(0, 0, 2), per_row);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
