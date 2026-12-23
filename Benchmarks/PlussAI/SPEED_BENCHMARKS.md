# NodeK and Ice speed against torch and TensorFlow

Measured on 2026-12-21 on one machine (arm64, Darwin), float32, CPU only, every library at its own default number of threads (torch 8). TensorFlow's GPU plugin is hidden so all three run on the CPU. These are dated measurements of that machine, not a claim about any other one, and not a statement that one library is faster than another in general.

Table 1 times single NodeK calls (a module, a loss or an optimizer step) and Table 2 times whole Ice training runs.

## How it was measured

Each row is one call of the same work in all three libraries, from the same files and the same values. The reported number is the median over 9 repetitions after two warm-up calls, in milliseconds. A layer or loss row builds the layer, loads the weights, runs the forward pass and the backward pass (the sum of the output times a fixed sensitivity). An optimizer row builds the optimizer and applies 12 update steps to two parameters (1,000,000 values each) with given gradients. Ratio is the other library's time divided by NodeK's, so a number above 1 means NodeK took less time.

Reproduce with `python PlussAI/NodeK/parity/modules/module_bench.py <nodek_module_parity_runner> --json results.json` (built with `pluss build nodek_module_parity_runner`); it needs torch and TensorFlow in the Python environment.

Every table here is a performance table (how long a call takes). The accuracy tables, which say whether the numbers are right, are in [NODEK_PARITY.md](../../PlussAI/reports/NODEK_PARITY.md) and [ICE_PARITY.md](../../PlussAI/reports/ICE_PARITY.md).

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
