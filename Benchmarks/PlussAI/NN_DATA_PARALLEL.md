# Data-parallel training on one machine: accuracy and speed

`pluss::nn::parallel::DataParallel`, CPU. Measured on 2026-12-28 on a university-cluster compute node used exclusively by this job (two Intel Xeon Gold 5320, 52 cores, one thread each, Rocky Linux 8.10, GCC 13.3.0, Release, source revision `1863a152f`), so no other work shares the machine. Program: `PlussAI/benchmarks/nn_data_parallel_bench.cpp`.
Several replicas of one model take shards of each batch; the gradients are combined by shard size and one Adam step is
applied to the primary. The batch is the same for every replica count.

## Accuracy

**Table 1. Accuracy: largest parameter difference and largest loss difference against one-device training, after 5 Adam steps**

| model | type | replicas | parameters | loss |
|---|---|---|---|---|
| mlp | float64 | 2 | 1.39e-16 | 2.22e-16 |
| mlp | float32 | 2 | 2.98e-08 | 1.19e-07 |
| conv | float64 | 2 | 5.55e-17 | 4.44e-16 |
| conv | float32 | 2 | 2.98e-08 | 2.38e-07 |
| lstm | float64 | 2 | 5.55e-17 | 2.22e-16 |
| lstm | float32 | 2 | 2.98e-08 | 0.00e+00 |
| mlp | float64 | 4 | 1.67e-16 | 2.22e-16 |
| mlp | float32 | 4 | 8.94e-08 | 1.19e-07 |
| conv | float64 | 4 | 6.25e-17 | 8.88e-16 |
| conv | float32 | 4 | 2.98e-08 | 2.38e-07 |
| lstm | float64 | 4 | 1.11e-16 | 2.22e-16 |
| lstm | float32 | 4 | 2.98e-08 | 0.00e+00 |
| mlp odd | float64 | 4 | 2.36e-16 | 4.44e-16 |

Shards of equal size and a mean loss: float64 agrees to about 3e-16 (rounding of a different order of additions), float32 to about 9e-8 in parameters and 2.4e-7 in loss. `mlp odd` is a batch of 10 rows over 4 replicas (shards of 3, 3, 2, 2), weighted by rows. The test `PlussAI/test/nn_data_parallel_test.cpp` asserts below 1e-12 (float64) and 1e-5 (float32), bit-for-bit equality across worker counts, and the sum reduction.
Batch normalization is not covered: its statistics depend on the cut, so the default refuses it; `Primary` and `Average` accept it without promising equality. Dropout masks differ per shard, so equality is not expected with dropout either.

## Speed

**Table 2. Performance: milliseconds per training step on the cluster node, with the speed-up over one replica**

| model | replicas | ms/step | speed-up |
|---|---|---|---|
| mlp 64-64-64-1 | 1 | 7.34 | x1.00 |
| mlp 64-64-64-1 | 2 | 3.78 | x1.94 |
| mlp 64-64-64-1 | 4 | 2.27 | x3.24 |
| mlp 64-256-256-1 | 1 | 328.63 | x1.00 |
| mlp 64-256-256-1 | 2 | 163.65 | x2.01 |
| mlp 64-256-256-1 | 4 | 81.26 | x4.04 |
| mlp 64-512-512-1 | 1 | 3533.96 | x1.00 |
| mlp 64-512-512-1 | 2 | 1783.16 | x1.98 |
| mlp 64-512-512-1 | 4 | 639.25 | x5.53 |
| conv 1->8 channels 3x3 on 16x16 | 1 | 6.85 | x1.00 |
| conv 1->8 channels 3x3 on 16x16 | 2 | 5.35 | x1.28 |
| conv 1->8 channels 3x3 on 16x16 | 4 | 3.08 | x2.23 |

Raw output: [`nn_data_parallel_linux_x86_64_2026-12-28.txt`](../../PlussAI/benchmarks/nn_data_parallel_linux_x86_64_2026-12-28.txt) (best of 5 runs of 8 to 40 steps).

Two replicas take about half the time of one for the three MLPs (1.94, 2.01, 1.98 times faster); four replicas take 3.2, 4.0 and 5.5 times less. The convolution model
scales less (1.3 and 2.2 times); its steps are short (6.9 ms at one replica). The loss after the last step is the same for every replica count in every row (the columns are
identical to the printed digits). Speed-ups this close to the replica count mean that one replica leaves cores idle on this Linux build, which links no CPU BLAS (matrix products use the portable routines); the other replicas use those cores.
The step time of the large MLP at one replica (3.5 s) is that portable matrix product, not a limit of the method. The value above 4 for the largest model was not
isolated; each shard's activations are a quarter of the size, which is one candidate.

### Earlier measurement: Apple M1 Pro, a loaded machine

Before the cluster run, the same program was run on an Apple M1 Pro (10 cores) that other sessions were also using (load average 40 to 90), with run A having the
tape's single global lock (before `f5bdb1a20`) and run B the 256 striped locks. On that machine a single replica already spread each operation over every core (Apple's Accelerate), so replicas had no
cores to add and ratios under about 3 were noise.

**Table 3. Performance: milliseconds per training step, with the speed-up over one replica; run A has the tape's single global lock (before f5bdb1a20), run B has the 256 striped locks**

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


## Tests

`PlussAI/test/nn_data_parallel_test.cpp`, 10 cases, all passing before and after the rebase onto the striped tape locks: equality with one device (MLP in float64 and float32, convolution, LSTM; 1, 2 and 4 replicas; SGD with momentum and Adam), unequal shards weighted by rows, bit-identical results with 1, 4 and all worker threads, the sum reduction, `average` and `total` on hand-made packs, errors (empty shard, mismatched architecture or type, bad weights, loss that is not one number), and the buffer policies on a model with batch normalization.

## Not done

Replicas on a GPU platform (not run), more than one GPU (needs a device-side all-reduce and device selection), more than one machine (needs a communicator and a launcher), and an Ice `ExecutionPolicy` replica count (Ice models cannot build their own replicas).
