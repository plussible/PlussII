# NodeK and Ice speed against torch and TensorFlow

Measured on 2026-12-21 on one machine (arm64, Darwin), float32, CPU only, every library at its own default number of threads (torch 8). TensorFlow's GPU plugin is hidden so all three run on the CPU. These are dated measurements of that machine, not a claim about any other one, and not a statement that one library is faster than another in general.

## How it was measured

Each row is one call of the same work in all three libraries, from the same files and the same values. The reported number is the median over 9 repetitions after two warm-up calls, in milliseconds. A layer or loss row builds the layer, loads the weights, runs the forward pass and the backward pass (the sum of the output times a fixed sensitivity). An optimizer row builds the optimizer and applies 12 update steps to two parameters (1,000,000 values each) with given gradients. Ratio is the other library's time divided by NodeK's, so a number above 1 means NodeK took less time.

Reproduce with `python PlussAI/NodeK/parity/modules/module_bench.py <nodek_module_parity_runner> --json results.json` (built with `pluss build nodek_module_parity_runner`); it needs torch and TensorFlow in the Python environment.

## NodeK modules, losses and optimizers

| work | NodeK (ms) | torch (ms) | TensorFlow (ms) | torch / NodeK | TensorFlow / NodeK |
|---|---|---|---|---|---|
| linear 512 x 1024 -> 1024 | 7.08 | 4.77 | 29.44 | 0.67 | 4.16 |
| conv2d 3x3, 16 -> 32 channels, 8 x 64 x 64 | 2.05 | 6.94 | 19.61 | 3.39 | 9.57 |
| layer_norm 64 x 128 x 512 | 9.35 | 5.91 | 78.20 | 0.63 | 8.36 |
| gelu 256 x 4096 | 5.44 | 2.42 | 8.68 | 0.44 | 1.60 |
| cross_entropy 4096 x 1000 | 3.97 | 5.97 | 7.14 | 1.50 | 1.80 |
| LSTM 50 steps, batch 32, 64 -> 128 | 52.84 | 17.01 | 100.75 | 0.32 | 1.91 |
| multi-head attention 64 x 16 x 256, 8 heads | 6.87 | 9.62 | 100.86 | 1.40 | 14.68 |
| transformer encoder layer 64 x 16 x 256, 8 heads, ff 1024 | 21.72 | 15.97 | 92.60 | 0.74 | 4.26 |
| SGD momentum 0.9, 12 steps over 2 x 1M values | 23.75 | 39.53 | 72.10 | 1.66 | 3.04 |
| Adam, 12 steps over 2 x 1M values | 63.20 | 63.44 | 164.17 | 1.00 | 2.60 |
| AdamW, 12 steps over 2 x 1M values | 64.86 | 72.93 | 186.47 | 1.12 | 2.88 |
| RMSprop, 12 steps over 2 x 1M values | 50.27 | 58.80 | 128.89 | 1.17 | 2.56 |

Reading the table: a layer row also contains the cost of constructing the layer and copying its weights in, which is why the small rows are dominated by that fixed part. The rows where NodeK is slower than torch (linear, layer norm, GELU, LSTM and the transformer layer) are the places to look for speed work; the convolution, cross-entropy, attention and optimizer rows are at or ahead of torch on this machine.

## Ice training

One whole training call on random data: a three-layer network (features, width, width, 1) with ReLU, Adam at 1e-3, mean squared error, batches in file order, no validation, no clipping. Ice runs `Outline::learn`; torch runs a hand-written loop (zero_grad, loss, backward, step); TensorFlow runs `Sequential.fit` in Keras. Median of 5 calls after one warm-up, in seconds.

| rows | features | width | batch | epochs | Ice (s) | torch loop (s) | Keras fit (s) | torch / Ice | Keras / Ice |
|---|---|---|---|---|---|---|---|---|---|
| 20000 | 32 | 128 | 256 | 5 | 0.285 | 0.531 | 1.696 | 1.86 | 5.95 |
| 20000 | 32 | 128 | 32 | 3 | 0.938 | 1.893 | 1.072 | 2.02 | 1.14 |
| 50000 | 64 | 256 | 512 | 3 | 1.061 | 0.481 | 0.963 | 0.45 | 0.91 |

The torch and Keras timings of this table varied by up to a factor of two between two runs on the same machine (the first run of the Keras column, before its GPU was hidden, was several times slower), so the ratios are indicative only; repeat the run before drawing a conclusion from a close row.
