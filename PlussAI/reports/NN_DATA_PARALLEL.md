# Data-parallel training on one machine: accuracy and speed

`pluss::nn::parallel::DataParallel`, CPU, 10 hardware threads. Program: `PlussAI/benchmarks/nn_data_parallel_bench.cpp`.
Several replicas of one model take shards of each batch; the gradients are combined by shard size and one Adam step is
applied to the primary. The batch is the same for every replica count.

## Accuracy

**Table 1. Accuracy: largest parameter difference and largest loss difference against one-device training, after 5 Adam steps**

| model | type | replicas | parameters | loss |
|---|---|---|---|---|
| mlp | float64 | 2 | 1.39e-16 | 1.11e-16 |
| mlp | float32 | 2 | 6.71e-08 | 1.19e-07 |
| conv | float64 | 2 | 5.55e-17 | 4.44e-16 |
| conv | float32 | 2 | 5.96e-08 | 1.19e-07 |
| lstm | float64 | 2 | 1.11e-16 | 2.22e-16 |
| lstm | float32 | 2 | 2.98e-08 | 1.19e-07 |
| mlp | float64 | 4 | 1.87e-16 | 2.22e-16 |
| mlp | float32 | 4 | 3.73e-08 | 1.19e-07 |
| conv | float64 | 4 | 2.78e-17 | 2.22e-16 |
| conv | float32 | 4 | 2.98e-08 | 2.38e-07 |
| lstm | float64 | 4 | 5.55e-17 | 0.00e+00 |
| lstm | float32 | 4 | 2.98e-08 | 1.19e-07 |
| mlp odd | float64 | 4 | 2.91e-16 | 2.22e-16 |

Shards of equal size and a mean loss: float64 agrees to about 3e-16 (rounding of a different order of additions), float32 to about 7e-8 in parameters and 2e-7 in loss. `mlp odd` is a batch of 10 rows over 4 replicas (shards of 3, 3, 2, 2), weighted by rows. The test `PlussAI/test/nn_data_parallel_test.cpp` asserts below 1e-12 (float64) and 1e-5 (float32), bit-for-bit equality across worker counts, and the sum reduction.
Batch normalization is not covered: its statistics depend on the cut, so the default refuses it; `Primary` and `Average` accept it without promising equality. Dropout masks differ per shard, so equality is not expected with dropout either.

## Speed

**Table 2. Performance: milliseconds per training step, with the speed-up over one replica; run A has the tape's single global lock (before f5bdb1a20), run B has the 256 striped locks**

| model | replicas | A ms/step | A speed-up | B ms/step | B speed-up |
|---|---|---|---|---|---|
| mlp 64-64-64-1 | 1 | 0.47 | x1.00 | 0.32 | x1.00 |
| mlp 64-64-64-1 | 2 | 1.21 | x0.39 | 0.39 | x0.82 |
| mlp 64-64-64-1 | 4 | 2.10 | x0.22 | 0.52 | x0.61 |
| mlp 64-256-256-1 | 1 | 4.80 | x1.00 | 2.84 | x1.00 |
| mlp 64-256-256-1 | 2 | 4.42 | x1.09 | 1.92 | x1.48 |
| mlp 64-256-256-1 | 4 | 3.98 | x1.21 | 1.59 | x1.79 |
| mlp 64-512-512-1 | 1 | 16.92 | x1.00 | 7.52 | x1.00 |
| mlp 64-512-512-1 | 2 | 16.36 | x1.03 | 8.14 | x0.92 |
| mlp 64-512-512-1 | 4 | 14.08 | x1.20 | 7.09 | x1.06 |
| conv 1->8 channels 3x3 on 16x16 | 1 | 1.83 | x1.00 | 1.03 | x1.00 |
| conv 1->8 channels 3x3 on 16x16 | 2 | 1.39 | x1.32 | 0.72 | x1.43 |
| conv 1->8 channels 3x3 on 16x16 | 4 | 2.52 | x0.73 | 0.65 | x1.58 |

The machine was shared and loaded throughout: load average 40 to 90 on 10 cores during these runs, so ratios under about 3 are noise and these tables show no reliable speed-up. What they do show is that the step is correct and that replicas neither help nor hurt much once the model is large. Two reasons are expected. A single replica already spreads each Series operation over all cores, so replicas mostly trade that parallelism for parallelism between replicas; and a small model (the first model) pays the cost of the parallel loop, the combination and the copy back more than it gains. The tape lock was striped between A and B and B is a little better on the middle sizes, within the noise. A quiet machine and larger per-replica work (a model whose single-device step does not already use every core) are needed to say more.

## Tests

`PlussAI/test/nn_data_parallel_test.cpp`, 10 cases, all passing before and after the rebase onto the striped tape locks: equality with one device (MLP in float64 and float32, convolution, LSTM; 1, 2 and 4 replicas; SGD with momentum and Adam), unequal shards weighted by rows, bit-identical results with 1, 4 and all worker threads, the sum reduction, `average` and `total` on hand-made packs, errors (empty shard, mismatched architecture or type, bad weights, loss that is not one number), and the buffer policies on a model with batch normalization.

## Not done

Replicas on a GPU platform (not run), more than one GPU (needs a device-side all-reduce and device selection), more than one machine (needs a communicator and a launcher), and an Ice `ExecutionPolicy` replica count (Ice models cannot build their own replicas).
