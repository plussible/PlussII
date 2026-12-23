# Training with data-parallel replicas

You have a model and a batch, and you want the step on that batch to be shared among several copies of the model, each working on part of the rows, without changing what the step computes. This page does that on one machine, checks that the result is the one-device result, and shows where it stops being so.

## How it works

You build the replicas yourself: models of the same architecture, one per shard, and an optimizer on the first of them, the primary. A `pluss::ai::nn::parallel::DataParallel` holds them. Each `step(batch, loss)` does five things:

1. cuts every tensor of the batch along its first dimension into one shard per replica, with row counts that differ by at most one;
2. runs `loss(replica, shard)` for every replica at the same time, each followed by backward;
3. combines the replicas' gradients, weighting each by the rows of its shard, so that the result is the gradient of the mean over the whole batch;
4. applies one optimizer step to the primary, which is where the optimizer's gradient clipping acts;
5. copies the new values to the other replicas, so that all replicas hold the same values before the next step.

Because the combined gradient equals the whole-batch gradient, the step equals the one-device step. The only difference is the order in which the additions happen, which moves the last digits of a floating-point result and no more. The gradients are added in a fixed order, so the answer does not depend on how many threads run the replicas.

All replicas live on one platform and in one type. A gradient is never moved to the host to be combined, and a replica on another platform is an error.

## Worked tour

### One device against four replicas

The same regression, trained for 30 steps once on a single model and once on four replicas. The two end at the same predictions.

<!-- example: NodeK/guide/parallel_1.cpp -->
```cpp
// The same regression trained once on one device and once on four replicas: the results agree.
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
  out.print_defaults(PrintOptions{}.fixed(8));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

  // Data: y = sin(x0) + x1 * x2 - 0.5 * x3, 256 rows.
  const pluss::Series x = pluss::series::randn({256, 4}, cfg, 1ULL);
  const pluss::Series y = (x.select(1, 0).sin() + x.select(1, 1) * x.select(1, 2) - x.select(1, 3) * 0.5).reshape({256, 1});

  // One device.
  Regressor alone(cfg);
  pluss::nn::optim::Adam alone_optimizer(alone->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.02});

  // Four replicas: the first is the primary and carries the optimizer.
  Regressor r0(cfg), r1(cfg), r2(cfg), r3(cfg);
  pluss::nn::optim::Adam team_optimizer(r0->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.02});
  par::DataParallel team({r0.get(), r1.get(), r2.get(), r3.get()}, team_optimizer);
  std::vector<Regressor*> replicas{&r0, &r1, &r2, &r3};

  for (int step = 1; step <= 30; ++step) {
    alone_optimizer.clear();
    const pluss::Series loss_alone = pluss::nn::losses::MSE(alone->forward(x), y);
    loss_alone.reverse();
    alone_optimizer.step();

    const pluss::Series loss_team = team.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
      return pluss::nn::losses::MSE((*replicas[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
    });
    if (step % 10 == 0) out.writeln("step", step, "loss on one device", loss_alone.item<double>(), "on four replicas", loss_team.item<double>());
  }

  const pluss::Series gap = (alone->forward(x) - r0->forward(x)).abs().max();
  out.writeln("largest difference between the two models' predictions", gap.item<double>());
}
```

Output

```text
step 10 loss on one device 0.99114932 on four replicas 0.99114932
step 20 loss on one device 0.93325249 on four replicas 0.93325249
step 30 loss on one device 0.83490709 on four replicas 0.83490709
largest difference between the two models' predictions 0.00000000
```
<!-- /example -->

### A batch that does not divide evenly

Fifty rows cannot be cut into four equal shards. The shards have 13, 13, 12 and 12 rows, and each counts by its rows, so the step still equals the one-device step.

<!-- example: NodeK/guide/parallel_2.cpp -->
```cpp
// A batch that does not divide evenly: 50 rows over 4 replicas. The shards have 13, 13, 12 and 12 rows and are weighted by
// them, so the step still equals the one-device step.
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
  out.print_defaults(PrintOptions{}.fixed(10));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  const pluss::Series x = pluss::series::randn({50, 4}, cfg, 1ULL);
  const pluss::Series y = pluss::series::randn({50, 1}, cfg, 2ULL);

  for (const auto& shard : par::split(x, 4)) out.writeln("shard of", shard.sizes()[0], "rows");

  Regressor alone(cfg), r0(cfg), r1(cfg), r2(cfg), r3(cfg);
  pluss::nn::optim::SGD alone_optimizer(alone->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  pluss::nn::optim::SGD team_optimizer(r0->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallel team({r0.get(), r1.get(), r2.get(), r3.get()}, team_optimizer);
  std::vector<Regressor*> replicas{&r0, &r1, &r2, &r3};

  alone_optimizer.clear();
  const pluss::Series loss_alone = pluss::nn::losses::MSE(alone->forward(x), y);
  loss_alone.reverse();
  alone_optimizer.step();
  const pluss::Series loss_team = team.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    return pluss::nn::losses::MSE((*replicas[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
  });
  out.writeln("loss on one device", loss_alone.item<double>(), "on four replicas", loss_team.item<double>());

  // Without the weights the shards would count equally and the gradient would be slightly off: compare the two means of
  // the first parameter's gradient pieces by hand.
  const std::vector<std::vector<pluss::Series>> packs{{pluss::make_series(std::vector<double>{1.0}, {1}, cfg)},
                                                      {pluss::make_series(std::vector<double>{2.0}, {1}, cfg)}};
  out.writeln("equal weights", par::average(packs)[0].items<double>(), "weights 13 and 12", par::average(packs, {13.0, 12.0})[0].items<double>());
}
```

Output

```text
shard of 13 rows
shard of 13 rows
shard of 12 rows
shard of 12 rows
loss on one device 1.9193536059 on four replicas 1.9193536059
equal weights [1.5000000000] weights 13 and 12 [1.4800000000]
```
<!-- /example -->

### A model with running statistics

Batch normalization keeps running statistics that each replica updates from its own shard. The default refuses such a model; `BufferPolicy::Average` averages the replicas' statistics by shard size and gives the average back to every replica.

<!-- example: NodeK/guide/parallel_3.cpp -->
```cpp
// A convolutional model with batch normalization. Its running statistics depend on how a batch is cut, so a data-parallel
// step needs a buffer policy; this program trains with Average and shows the replicas agree afterwards.
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct StripeNetImpl final : pluss::nn::Module {
  pluss::nn::Conv conv;
  pluss::nn::BatchNorm norm;
  pluss::nn::Fusion head;
  explicit StripeNetImpl(const pluss::Config& cfg)
      : Module(true),
        conv(pluss::nn::ConvOptions{.in_channels = 1, .out_channels = 4, .kernel_size = {3, 3}, .padding = {1, 1}, .cfg = cfg, .seed = 5ULL}),
        norm(pluss::nn::BatchNormOptions{.channels = 4, .cfg = cfg}),
        head(4 * 6 * 6, 1, true, cfg, 6ULL) {
    module_record("conv", conv);
    module_record("norm", norm);
    module_record("head", head);
  }
  pluss::Series forward(const pluss::Series& x) const {
    return head->forward(norm->forward(conv->forward(x)).relu().reshape({x.sizes()[0], 4 * 6 * 6}));
  }
};
PLUSS_MODULE(StripeNet);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float32).with_platform(pluss::pCPU);

  // Pictures of 6 x 6 pixels; the target is the mean brightness of the left half.
  const pluss::Series pictures = pluss::series::randn({32, 1, 6, 6}, cfg, 1ULL);
  const pluss::Series target = pictures.slice(3, 0, 3).reshape({32, 18}).mean(1).reshape({32, 1});

  StripeNet a(cfg), b(cfg);
  pluss::nn::optim::Adam optimizer(a->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.02});
  std::vector<StripeNet*> replicas{&a, &b};
  auto loss = [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    return pluss::nn::losses::MSE((*replicas[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
  };

  par::DataParallel refused({a.get(), b.get()}, optimizer);
  try {
    (void)refused.step(pictures, target, loss);
  } catch (const pluss::Error& e) {
    out.writeln("default policy:", e.message());
  }

  par::DataParallelOptions options;
  options.buffers = par::BufferPolicy::Average;
  par::DataParallel team({a.get(), b.get()}, optimizer, options);
  for (int step = 1; step <= 20; ++step) {
    const pluss::Series value = team.step(pictures, target, loss);
    if (step % 5 == 0) out.writeln("step", step, "loss", value.item<double>());
  }
  const auto buffers_a = a->named_buffers();
  const auto buffers_b = b->named_buffers();
  for (std::size_t k = 0; k < buffers_a.size(); ++k) {
    out.writeln(buffers_a[k].name, "differs between replicas by", buffers_a[k].series->sub(*buffers_b[k].series).abs().max().item<double>());
  }
}
```

Output

```text
default policy: pluss::nn::parallel::DataParallel::step: the model has buffers (the running statistics of a normalization layer), which depend on how the batch is cut; set DataParallelOptions::buffers to Primary or Average to accept that
step 5 loss 0.338932
step 10 loss 0.130116
step 15 loss 0.016262
step 20 loss 0.027406
norm.running_mean differs between replicas by 0.000000
norm.running_var differs between replicas by 0.000000
```
<!-- /example -->

### A full run

Shuffled minibatches for 40 epochs on three replicas, then the primary evaluated on rows it never saw.

<!-- example: NodeK/guide/parallel_4.cpp -->
```cpp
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
```

Output

```text
epoch 10 training loss 0.86898
epoch 20 training loss 0.51517
epoch 30 training loss 0.12863
epoch 40 training loss 0.05618
held-out loss 0.04951 label variance 1.68971
```
<!-- /example -->

## Decisions

- **Replicas are yours.** Nothing copies a model's structure: you build the replicas with the same constructor, and `DataParallel` copies the primary's values into them, at construction and after every step. Build as many as the batch has rows, at most.
- **Mean or sum.** Say how your loss reduces over the rows of a shard in `DataParallelOptions::reduction`: `Mean` (the default) weighs shards by their rows; `Sum` adds their gradients. Use the same reduction on the whole batch to know what the one-device step would be.
- **Buffers.** `Refuse` (the default) is the only policy under which the step is guaranteed to equal the one-device step. `Primary` and `Average` accept a model with running statistics, but each replica normalizes with the statistics of its own shard, so the result is a data-parallel result, not the one-device result.
- **Threads.** `DataParallelOptions::workers` limits how many replicas run at once. The result is the same for any value.
- **Several GPUs or machines.** Not supported. Replicas live on one platform of one machine.

## Pitfalls

### A summed loss with the default reduction

The default weighs shards as if the loss were a mean. If your loss is a sum over rows, the combined gradient is too small by the number of replicas, and the step differs from the one-device step until `LossReduction::Sum` is set. The first line below is the wrong setting.

<!-- example: NodeK/guide/parallel_5.cpp -->
```cpp
// A pitfall: a loss that is a sum over rows, combined as if it were a mean. The default reduction is Mean; for a summed
// loss the step differs from the one-device step by a factor that grows with the replicas, until LossReduction::Sum is set.
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct RegressorImpl final : pluss::nn::Module {
  pluss::nn::Fusion hidden, head;
  pluss::nn::Dropout drop;
  RegressorImpl(const pluss::Config& cfg, double p)
      : Module(true), hidden(4, 16, true, cfg, 11ULL), head(16, 1, true, cfg, 12ULL), drop(p, 3ULL) {
    module_record("hidden", hidden);
    module_record("head", head);
    module_record("drop", drop);
  }
  pluss::Series forward(const pluss::Series& x) const { return head->forward(drop->forward(hidden->forward(x).tanh())); }
};
PLUSS_MODULE(Regressor);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  const pluss::Series x = pluss::series::randn({16, 4}, cfg, 1ULL);
  const pluss::Series y = pluss::series::randn({16, 1}, cfg, 2ULL);
  const pluss::nn::losses::MSEOptions sum{.reduction = pluss::nn::LossReduction::Sum};

  Regressor alone(cfg, 0.0);
  pluss::nn::optim::SGD alone_optimizer(alone->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.001});
  alone_optimizer.clear();
  pluss::nn::losses::MSE(alone->forward(x), y, sum).reverse();
  alone_optimizer.step();

  for (const auto reduction : {pluss::nn::LossReduction::Mean, pluss::nn::LossReduction::Sum}) {
    Regressor a(cfg, 0.0), b(cfg, 0.0), c(cfg, 0.0), d(cfg, 0.0);
    pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.001});
    par::DataParallelOptions options;
    options.reduction = reduction;
    par::DataParallel team({a.get(), b.get(), c.get(), d.get()}, optimizer, options);
    std::vector<Regressor*> replicas{&a, &b, &c, &d};
    (void)team.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
      return pluss::nn::losses::MSE((*replicas[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1], sum);
    });
    const pluss::Series gap = (alone->forward(x) - a->forward(x)).abs().max();
    out.writeln(reduction == pluss::nn::LossReduction::Mean ? "Mean" : "Sum", "largest difference from the one-device step", gap.item<double>());
  }
}
```

Output

```text
Mean largest difference from the one-device step 0.0916146497
Sum largest difference from the one-device step 0.0000000000
```
<!-- /example -->

### A batch with fewer rows than replicas

The last batch of an epoch is often short. A shard would be empty, so the step is refused before any replica runs; drop the short batch or train it with fewer replicas.

<!-- example: NodeK/guide/parallel_6.cpp -->
```cpp
// A pitfall: a batch with fewer rows than replicas. A shard would be empty, so the step is refused before any replica runs.
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct RegressorImpl final : pluss::nn::Module {
  pluss::nn::Fusion hidden, head;
  pluss::nn::Dropout drop;
  RegressorImpl(const pluss::Config& cfg, double p)
      : Module(true), hidden(4, 16, true, cfg, 11ULL), head(16, 1, true, cfg, 12ULL), drop(p, 3ULL) {
    module_record("hidden", hidden);
    module_record("head", head);
    module_record("drop", drop);
  }
  pluss::Series forward(const pluss::Series& x) const { return head->forward(drop->forward(hidden->forward(x).tanh())); }
};
PLUSS_MODULE(Regressor);

int main() {
  OutputEngine out;
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  Regressor a(cfg, 0.0), b(cfg, 0.0), c(cfg, 0.0), d(cfg, 0.0);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallel team({a.get(), b.get(), c.get(), d.get()}, optimizer);
  std::vector<Regressor*> replicas{&a, &b, &c, &d};
  auto loss = [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    return pluss::nn::losses::MSE((*replicas[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
  };
  // The last batch of an epoch is often short: 3 rows here, for 4 replicas.
  const pluss::Series x = pluss::series::randn({3, 4}, cfg, 1ULL);
  const pluss::Series y = pluss::series::randn({3, 1}, cfg, 2ULL);
  try {
    (void)team.step(x, y, loss);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
```

Output

```text
pluss::nn::parallel::split: 3 rows cannot fill 4 shards: a shard would be empty
```
<!-- /example -->

### Dropout

Each replica draws its own dropout masks over its own shard, so the masks differ from those of the whole batch. The gradient is combined exactly, but the step is not the one-device step. Without dropout the two agree.

<!-- example: NodeK/guide/parallel_7.cpp -->
```cpp
// A pitfall: dropout. Each replica draws its own masks over its own shard, so the step is not the one-device step even
// though the gradient is combined exactly; with dropout off the two agree.
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct RegressorImpl final : pluss::nn::Module {
  pluss::nn::Fusion hidden, head;
  pluss::nn::Dropout drop;
  RegressorImpl(const pluss::Config& cfg, double p)
      : Module(true), hidden(4, 16, true, cfg, 11ULL), head(16, 1, true, cfg, 12ULL), drop(p, 3ULL) {
    module_record("hidden", hidden);
    module_record("head", head);
    module_record("drop", drop);
  }
  pluss::Series forward(const pluss::Series& x) const { return head->forward(drop->forward(hidden->forward(x).tanh())); }
};
PLUSS_MODULE(Regressor);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  const pluss::Series x = pluss::series::randn({16, 4}, cfg, 1ULL);
  const pluss::Series y = pluss::series::randn({16, 1}, cfg, 2ULL);
  for (const double p : {0.0, 0.3}) {
    Regressor alone(cfg, p), a(cfg, p), b(cfg, p);
    pluss::nn::optim::SGD alone_optimizer(alone->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
    pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
    par::DataParallel team({a.get(), b.get()}, optimizer);
    std::vector<Regressor*> replicas{&a, &b};
    alone_optimizer.clear();
    pluss::nn::losses::MSE(alone->forward(x), y).reverse();
    alone_optimizer.step();
    (void)team.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
      return pluss::nn::losses::MSE((*replicas[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
    });
    alone->eval();
    a->eval();
    out.writeln("dropout", p, "largest difference from the one-device step", (alone->forward(x) - a->forward(x)).abs().max().item<double>());
  }
}
```

Output

```text
dropout 0.0000000000 largest difference from the one-device step 0.0000000000
dropout 0.3000000000 largest difference from the one-device step 0.0521646132
```
<!-- /example -->

## Where next

- [`DataParallel`](../api/nn/parallel/DataParallel.md), [`step`](../api/nn/parallel/DataParallel/step.md), [`sync`](../api/nn/parallel/DataParallel/sync.md), [`size`](../api/nn/parallel/DataParallel/size.md), [`primary`](../api/nn/parallel/DataParallel/primary.md)
- [`DataParallelOptions`](../api/nn/parallel/DataParallelOptions.md)
- [`split`](../api/nn/parallel/split.md), [`average`](../api/nn/parallel/average.md), [`total`](../api/nn/parallel/total.md)
