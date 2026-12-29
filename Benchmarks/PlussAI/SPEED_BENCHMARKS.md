# NodeK and Ice speed against torch and TensorFlow

Measured on 2026-12-21 on one machine (arm64, Darwin), float32, CPU only, every library at its own default number of threads (torch 8). TensorFlow's GPU plugin is hidden so all three run on the CPU. These are dated measurements of that machine, not a claim about any other one, and not a statement that one library is faster than another in general.

Table 1 times single NodeK calls (a module, a loss or an optimizer step) and Table 2 times whole Ice training runs, both on an Apple laptop on 2026-12-21; Tables 3 to 5, [at the end](#on-a-cluster-node-linux-x86-64), repeat them on a cluster node on 2026-12-28.

## How it was measured

Each row is one call of the same work in all three libraries, from the same files and the same values. The reported number is the median over 9 repetitions after two warm-up calls, in milliseconds. A layer or loss row builds the layer, loads the weights, runs the forward pass and the backward pass (the sum of the output times a fixed sensitivity). An optimizer row builds the optimizer and applies 12 update steps to two parameters (1,000,000 values each) with given gradients. Ratio is the other library's time divided by NodeK's, so a number above 1 means NodeK took less time.

Reproduce with `python PlussAI/NodeK/parity/modules/module_bench.py <nodek_module_parity_runner> --json results.json` (built with `pluss build nodek_module_parity_runner`); it needs torch and TensorFlow in the Python environment.

Every table here is a performance table (how long a call takes). The accuracy tables, which say whether the numbers are right, are in [NODEK_PARITY.md](NODEK_PARITY.md) and [ICE_PARITY.md](ICE_PARITY.md).

## NodeK modules, losses and optimizers

**Table 1. Performance: NodeK against torch and TensorFlow, time of one forward and backward call, in milliseconds**

| work | build (ms) | NodeK (ms) | torch (ms) | TensorFlow (ms) | torch / NodeK | TensorFlow / NodeK |
|---|---|---|---|---|---|---|
| linear 512 x 1024 -> 1024 | 3.42 | 2.90 | 4.16 | 25.10 | 1.43 | 8.64 |
| conv2d 3x3, 16 -> 32 channels, 8 x 64 x 64 | 0.03 | 1.95 | 5.67 | 17.07 | 2.91 | 8.78 |
| layer_norm 64 x 128 x 512 | 0.00 | 5.56 | 4.93 | 65.65 | 0.89 | 11.80 |
| gelu 256 x 4096 | 0.02 | 2.25 | 1.95 | 8.30 | 0.87 | 3.69 |
| cross_entropy 4096 x 1000 | 0.00 | 3.38 | 4.86 | 6.79 | 1.44 | 2.01 |
| LSTM 50 steps, batch 32, 64 -> 128 | 0.42 | 16.12 | 17.42 | 107.12 | 1.08 | 6.65 |
| multi-head attention 64 x 16 x 256, 8 heads | 0.97 | 5.82 | 8.63 | 98.08 | 1.48 | 16.86 |
| transformer encoder layer 64 x 16 x 256, 8 heads, ff 1024 | 5.44 | 14.77 | 14.04 | 87.64 | 0.95 | 5.93 |
| SGD momentum 0.9, 12 steps over 2 x 1M values | 0.00 | 22.95 | 36.49 | 67.28 | 1.59 | 2.93 |
| Adam, 12 steps over 2 x 1M values | 0.00 | 62.61 | 53.15 | 150.72 | 0.85 | 2.41 |
| AdamW, 12 steps over 2 x 1M values | 0.00 | 62.74 | 62.93 | 185.49 | 1.00 | 2.96 |
| RMSprop, 12 steps over 2 x 1M values | 0.00 | 47.03 | 54.48 | 118.14 | 1.16 | 2.51 |

Reading Table 1: a NodeK layer row builds the layer (random initial weights) and loads the given weights in every call, which torch and TensorFlow do not do inside the timed call. That construction time is measured separately, on the same call with the inputs cut to one row and no backward pass, and subtracted from the NodeK figure (the 'build' column). The linear row builds 1,000,000 random weights, about 3.7 ms. The torch and TensorFlow figures include copying the NumPy inputs in and the gradients out.

What the first measurement of this report found and what changed: GELU and layer norm were built from six to a dozen element-wise operations each (a pass and an allocation per operation), and a recurrent layer selected each time step with a gather whose gradient built a full-size zero tensor per step, so the backward pass grew with the square of the sequence length. GELU, layer norm and the LSTM gate arithmetic now run as one pass each on the CPU, and a whole LSTM layer is one tape operation with its backward pass through time written out. The first measurement (construction included, a loaded machine) had GELU at 4.7 ms, layer norm at 9.1 ms, the LSTM at 53 ms and the transformer layer at 21 ms.

## Ice training

One whole training call on random data: a three-layer network (features, width, width, 1) with ReLU, Adam at 1e-3, mean squared error, batches in file order, no validation, no clipping. Ice runs `Outline::learn`; torch runs a hand-written loop (zero_grad, loss, backward, step); TensorFlow runs `Sequential.fit` in Keras. Median of 5 calls after one warm-up, in seconds.

**Table 2. Performance: Ice against a torch loop and Keras fit, training time of a three-layer network, in seconds**

| rows | features | width | batch | epochs | Ice (s) | torch loop (s) | Keras fit (s) | torch / Ice | Keras / Ice |
|---|---|---|---|---|---|---|---|---|---|
| 20000 | 32 | 128 | 256 | 5 | 0.272 | 0.235 | 0.674 | 0.86 | 2.47 |
| 20000 | 32 | 128 | 32 | 3 | 0.896 | 0.797 | 0.970 | 0.89 | 1.08 |
| 50000 | 64 | 256 | 512 | 3 | 0.649 | 0.443 | 0.972 | 0.68 | 1.50 |

Repeat the run before drawing a conclusion from a close row.

## On a cluster node (Linux x86-64)

Measured on 2026-12-28 at source revision `1863a152f`, float32, CPU only, on university-cluster compute nodes allocated whole to the run (nothing else was running on them): two Intel Xeon Gold 5320, 52 cores with one thread each, Rocky Linux 8.10, GCC 13.3.0 for NodeK and Ice (Release), torch 2.16.0 (CPU build), TensorFlow 2.22.1 (CPU build) in a Python 3.12 environment with numpy 2.2.6. Tables 3 and 4 ran on one such node and Table 5 on another of the same type; the load average of each node before its run was below 0.1. Each library uses its own default thread count (torch 52) in Tables 3 and 4; Table 5 limits torch and TensorFlow to 16 threads, and NodeK and Ice always use every hardware thread of the machine. The measurement is the one described above (median of 9 repetitions after two warm-ups; Ice: median of 5 calls after one). Raw results: [`nodek_module_bench_linux_x86_64_2026-12-28.json`](../../PlussAI/benchmarks/nodek_module_bench_linux_x86_64_2026-12-28.json), [`ice_bench_linux_x86_64_2026-12-28.json`](../../PlussAI/benchmarks/ice_bench_linux_x86_64_2026-12-28.json) and [`ice_bench_linux_x86_64_threads16_2026-12-28.json`](../../PlussAI/benchmarks/ice_bench_linux_x86_64_threads16_2026-12-28.json).

**Table 3. Performance: NodeK against torch and TensorFlow on the cluster node, time of one forward and backward call, in milliseconds**

| work | build (ms) | NodeK (ms) | torch (ms) | TensorFlow (ms) | torch / NodeK | TensorFlow / NodeK |
|---|---|---|---|---|---|---|
| linear 512 x 1024 -> 1024 | 10.61 | 5042.12 | 2.47 | 11.13 | 0.000 | 0.002 |
| conv2d 3x3, 16 -> 32 channels, 8 x 64 x 64 | 0.16 | 36.97 | 1.34 | 7.11 | 0.036 | 0.192 |
| layer_norm 64 x 128 x 512 | 0.01 | 3.77 | 2.76 | 37.56 | 0.733 | 9.967 |
| gelu 256 x 4096 | 0.04 | 1.86 | 0.88 | 4.69 | 0.476 | 2.523 |
| cross_entropy 4096 x 1000 | 0.00 | 92.79 | 2.65 | 4.24 | 0.029 | 0.046 |
| LSTM 50 steps, batch 32, 64 -> 128 | 0.97 | 642.55 | 5.25 | 179.12 | 0.008 | 0.279 |
| multi-head attention 64 x 16 x 256, 8 heads | 2.55 | 1511.58 | 6.82 | 58.38 | 0.005 | 0.039 |
| transformer encoder layer 64 x 16 x 256, 8 heads, ff 1024 | 13.02 | 4221.05 | 11.57 | 54.02 | 0.003 | 0.013 |
| SGD momentum 0.9, 12 steps over 2 x 1M values | 0.00 | 88.30 | 50.38 | 83.26 | 0.571 | 0.943 |
| Adam, 12 steps over 2 x 1M values | 0.00 | 194.83 | 40.24 | 162.83 | 0.207 | 0.836 |
| AdamW, 12 steps over 2 x 1M values | 0.00 | 193.49 | 42.39 | 176.56 | 0.219 | 0.912 |
| RMSprop, 12 steps over 2 x 1M values | 0.00 | 166.99 | 59.52 | 114.79 | 0.356 | 0.687 |

**Table 4. Performance: Ice against a torch loop and Keras fit on the cluster node, every library at its default thread count (52), training time of a three-layer network, in seconds**

| rows | features | width | batch | epochs | Ice (s) | torch loop (s) | Keras fit (s) | torch / Ice | Keras / Ice |
|---|---|---|---|---|---|---|---|---|---|
| 20000 | 32 | 128 | 256 | 5 | 6.915 | 29.897 | 1.189 | 4.324 | 0.172 |
| 20000 | 32 | 128 | 32 | 3 | 4.846 | 1.409 | 1.912 | 0.291 | 0.395 |
| 50000 | 64 | 256 | 512 | 3 | 45.132 | 34.171 | 1.387 | 0.757 | 0.031 |

**Table 5. Performance: Ice against a torch loop and Keras fit on the cluster node, torch and TensorFlow limited to 16 threads, training time of a three-layer network, in seconds**

| rows | features | width | batch | epochs | Ice (s) | torch loop (s) | Keras fit (s) | torch / Ice | Keras / Ice |
|---|---|---|---|---|---|---|---|---|---|
| 20000 | 32 | 128 | 256 | 5 | 6.909 | 0.428 | 1.231 | 0.062 | 0.178 |
| 20000 | 32 | 128 | 32 | 3 | 4.837 | 1.381 | 1.980 | 0.285 | 0.409 |
| 50000 | 64 | 256 | 512 | 3 | 45.052 | 0.413 | 1.361 | 0.009 | 0.030 |

Reading Tables 3 to 5:

- NodeK is slower than torch on every row of Table 3 here, by a factor of 1.4 (layer norm) to 2 000 (linear layer: 5.0 s against 2.5 ms). The rows where matrix products dominate are the slowest relative to torch (linear 2 000 times, the transformer layer 365, attention 222, the LSTM 122); this revision links no CPU BLAS on Linux, so those products run through the portable routines, where the Apple build above uses Accelerate. The convolution (27 times) and the cross-entropy (35 times) are also well behind; GELU (2.1 times), layer norm (1.4 times) and the optimizers (1.8 to 4.8 times) are close.
- Ice training follows the same pattern: 6.9 s against 0.43 s for a torch loop limited to 16 threads on the first configuration, and 45 s against 0.41 s on the third, whose width of 256 makes the matrix products larger. Keras' `fit` is faster than Ice on every configuration (1.2 s, 2.0 s and 1.4 s with 16 threads).
- Table 4 shows what a default thread count does on a 52-core node: torch's training loop takes 29.9 s on the first configuration and 34 s on the third, against 0.43 s and 0.41 s with 16 threads (Table 5), because 52 threads share very small matrix products. A torch-only run of the first configuration took 0.43 s with 16 threads, 0.36 s with 8 and 0.37 s with 1 thread, against 30 s with 52. Compare Ice with the 16-thread column, not the default one.
- The rows are for the revision named above; a CPU BLAS provider for Linux would change the matrix-product rows and Tables 4 and 5 and is the next measurement to repeat.
