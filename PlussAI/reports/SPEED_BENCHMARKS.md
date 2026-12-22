# NodeK and Ice speed against torch and TensorFlow

Measured on 2026-12-21 on one machine (arm64, Darwin), float32, CPU only, every library at its own default number of threads (torch 8). TensorFlow's GPU plugin is hidden so all three run on the CPU. These are dated measurements of that machine, not a claim about any other one, and not a statement that one library is faster than another in general.

## How it was measured

Each row is one call of the same work in all three libraries, from the same files and the same values. The reported number is the median over 9 repetitions after two warm-up calls, in milliseconds. A layer or loss row builds the layer, loads the weights, runs the forward pass and the backward pass (the sum of the output times a fixed sensitivity). An optimizer row builds the optimizer and applies 12 update steps to two parameters (1,000,000 values each) with given gradients. Ratio is the other library's time divided by NodeK's, so a number above 1 means NodeK took less time.

Reproduce with `python PlussAI/NodeK/parity/modules/module_bench.py <nodek_module_parity_runner> --json results.json` (built with `pluss build nodek_module_parity_runner`); it needs torch and TensorFlow in the Python environment.

## NodeK modules, losses and optimizers

| work | NodeK (ms) | torch (ms) | TensorFlow (ms) | torch / NodeK | TensorFlow / NodeK |
|---|---|---|---|---|---|
| linear 512 x 1024 -> 1024 | 6.96 | 4.80 | 28.24 | 0.69 | 4.06 |
| conv2d 3x3, 16 -> 32 channels, 8 x 64 x 64 | 2.20 | 7.24 | 19.63 | 3.29 | 8.91 |
| layer_norm 64 x 128 x 512 | 8.12 | 6.12 | 74.79 | 0.75 | 9.21 |
| gelu 256 x 4096 | 3.02 | 2.55 | 9.06 | 0.84 | 3.00 |
| cross_entropy 4096 x 1000 | 3.93 | 6.07 | 8.30 | 1.55 | 2.11 |
| LSTM 50 steps, batch 32, 64 -> 128 | 31.37 | 21.55 | 114.08 | 0.69 | 3.64 |
| multi-head attention 64 x 16 x 256, 8 heads | 6.93 | 10.41 | 102.70 | 1.50 | 14.81 |
| transformer encoder layer 64 x 16 x 256, 8 heads, ff 1024 | 21.21 | 15.91 | 93.07 | 0.75 | 4.39 |
| SGD momentum 0.9, 12 steps over 2 x 1M values | 23.95 | 41.69 | 74.88 | 1.74 | 3.13 |
| Adam, 12 steps over 2 x 1M values | 65.00 | 66.10 | 167.43 | 1.02 | 2.58 |
| AdamW, 12 steps over 2 x 1M values | 66.77 | 77.16 | 192.22 | 1.16 | 2.88 |
| RMSprop, 12 steps over 2 x 1M values | 49.49 | 59.66 | 128.23 | 1.21 | 2.59 |

Reading the table: the NodeK figure of a layer row includes constructing the layer (random initial weights) and copying the given weights in, while the torch and TensorFlow rows call the operation on tensors they already have. For the linear row that construction is about 4 of the 7 milliseconds, so the row measures the construction more than the product. The remaining rows where NodeK is behind torch are layer norm, GELU, the LSTM and the transformer layer.

What the first measurement of this report found and what changed: GELU and layer norm were built from six to a dozen element-wise operations each (a pass and an allocation per operation), and a recurrent layer selected each time step with a gather whose gradient built a full-size zero tensor per step. They now run as one pass each on the CPU (GELU, layer norm, the LSTM gate arithmetic) and as one tape operation for a whole LSTM layer with its backward pass through time. The first measurement had GELU at 4.7 ms, layer norm at 9.1 ms and the LSTM at 53 ms.

## Ice training

One whole training call on random data: a three-layer network (features, width, width, 1) with ReLU, Adam at 1e-3, mean squared error, batches in file order, no validation, no clipping. Ice runs `Outline::learn`; torch runs a hand-written loop (zero_grad, loss, backward, step); TensorFlow runs `Sequential.fit` in Keras. Median of 5 calls after one warm-up, in seconds.

| rows | features | width | batch | epochs | Ice (s) | torch loop (s) | Keras fit (s) | torch / Ice | Keras / Ice |
|---|---|---|---|---|---|---|---|---|---|
| 20000 | 32 | 128 | 256 | 5 | 0.285 | 0.531 | 1.696 | 1.86 | 5.95 |
| 20000 | 32 | 128 | 32 | 3 | 0.938 | 1.893 | 1.072 | 2.02 | 1.14 |
| 50000 | 64 | 256 | 512 | 3 | 1.061 | 0.481 | 0.963 | 0.45 | 0.91 |

The torch and Keras timings of this table varied by up to a factor of two between two runs on the same machine (the first run of the Keras column, before its GPU was hidden, was several times slower), so the ratios are indicative only; repeat the run before drawing a conclusion from a close row.
