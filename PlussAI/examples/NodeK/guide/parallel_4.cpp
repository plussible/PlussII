// A full run: shuffled minibatches for several epochs on three replicas, then the primary evaluated on held-out rows.
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct RegressorImpl final : pluss::nn::Module {
  pluss::nn::Fusion hidden, head;
  explicit RegressorImpl(const pluss::Config& cfg)
      : Module(true), hidden(4, 16, true, cfg, 11ULL), head(16, 1, true, cfg, 12ULL) {
    module_record("hidden", hidden);
    module_record("head", head);
  }
  pluss::Series forward(const pluss::Series& x) const { return head->forward(hidden->forward(x).tanh()); }
};
PLUSS_MODULE(Regressor);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float32).with_platform(pluss::pCPU);

  const pluss::Series x = pluss::series::randn({400, 4}, cfg, 1ULL);
  const pluss::Series y = (x.select(1, 0).sin() + x.select(1, 1) * x.select(1, 2) - x.select(1, 3) * 0.5).reshape({400, 1});
  const pluss::Series train_x = x.slice(0, 0, 320), train_y = y.slice(0, 0, 320);
  const pluss::Series test_x = x.slice(0, 320, 400), test_y = y.slice(0, 320, 400);

  Regressor a(cfg), b(cfg), c(cfg);
  pluss::nn::optim::Adam optimizer(a->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.01});
  par::DataParallel team({a.get(), b.get(), c.get()}, optimizer);
  std::vector<Regressor*> replicas{&a, &b, &c};
  auto loss = [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    return pluss::nn::losses::MSE((*replicas[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
  };

  // Minibatches of 40 rows: 8 per epoch, each cut into shards of 14, 13 and 13 rows.
  for (int epoch = 1; epoch <= 40; ++epoch) {
    const pluss::Series order = pluss::series::randperm(320, cfg, static_cast<std::uint64_t>(epoch));
    pluss::Series epoch_loss = pluss::series::zeros({}, cfg);
    for (std::int64_t first = 0; first < 320; first += 40) {
      const pluss::Series rows = order.slice(0, first, first + 40).to(pluss::ScalarType::Int64);
      epoch_loss = epoch_loss + team.step(train_x.index_select(0, rows), train_y.index_select(0, rows), loss);
    }
    if (epoch % 10 == 0) out.writeln("epoch", epoch, "training loss", (epoch_loss / 8.0).item<double>());
  }

  team.primary().eval();
  out.writeln("held-out loss", pluss::nn::losses::MSE(a->forward(test_x), test_y).item<double>(), "label variance", test_y.var().item<double>());
}
