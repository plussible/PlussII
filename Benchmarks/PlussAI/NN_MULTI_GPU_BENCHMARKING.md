# Data-parallel training on several GPUs

What this report covers: whether a step on two GPUs ends with the parameters of the one-GPU step, and how long a step takes with 1 and 2 GPUs, on three GPU types of the cluster, each with the same model measured by PyTorch on the same node in the same job. All runs are single-type: no node of the cluster holds two different GPU types for one process, so a team of unlike GPUs could not be run, and it is not claimed here. Programs: [`nn_multi_gpu_bench.cpp`](../../PlussAI/benchmarks/nn_multi_gpu_bench.cpp) (the pluss side), the PyTorch runner beside it, and the tests [`nn_multi_gpu_test.cpp`](../../PlussAI/test/nn_multi_gpu_test.cpp). Chapter: the parallel guide, "Training on several GPUs".

## Setup

**Table 1. Machines**

| GPU | node | partition | CPU | driver | cards used |
|---|---|---|---|---|---|
| Tesla V100-PCIE (16 GB) | fg2 | gpu-v100 | 2 x Xeon Gold 6148, 80 threads | 580.196.07 | 2 |
| NVIDIA L40S (46 GB) | mlg5 | gpu-l40 | 2 x Xeon Gold 5416S, 32 threads | 620.70.10 | 2 |
| NVIDIA A100 80GB PCIe | mg5 | gpu-a100 | 2 x Xeon Silver 4316, 40 threads | 620.70.10 | 2 |

Every job had its node to itself (exclusive allocation), ran the pluss program and then PyTorch 2.5.1 (CUDA 12.1, NCCL 2.21.5) on that same node, and every ratio below compares numbers from one job. pluss was built in release mode with CUDA 12.6.2, cuDNN 9.7.1 and kernels for sm_70, sm_80, sm_89 and sm_90, from the source tree of the commit that holds this report. The two V100 cards and the two L40S cards talk over PCIe through the CPU interconnect (`nvidia-smi topo -m` shows SYS); the two A100 cards are joined by an NVLink bridge (NV12). Each configuration uses the same global batch, model, data and seeds for 1 and 2 GPUs, and every run starts a fresh model. Timings are float32, 30 timed steps per run after warm-up, the median of 7 runs.

## Accuracy

The 2-GPU step against the 1-GPU step, float64, 5 Adam steps, an even batch: the largest parameter difference and the largest loss difference.

**Table 2. Accuracy: 2 GPUs against 1 GPU after 5 Adam steps (float64), largest absolute difference**

| GPU | model | parameters | loss |
|---|---|---|---|
| V100 | MLP | 3.93e-12 | 6.39e-11 |
| V100 | convolution | 1.86e-15 | 2.84e-14 |
| V100 | LSTM | 4.29e-14 | 1.11e-16 |
| L40S | MLP | 6.87e-12 | 1.02e-10 |
| L40S | convolution | 1.86e-15 | 3.55e-15 |
| L40S | LSTM | 1.28e-14 | 2.22e-16 |
| A100 | MLP | 3.12e-13 | 1.02e-12 |
| A100 | convolution | 1.11e-16 | 0 |
| A100 | LSTM | 7.61e-14 | 1.11e-16 |

The peer route and the all-reduce route give identical numbers in every row. The MLP differences are larger than the others because its 21 million parameters add up in a different order when the gradient is the sum of two halves. The test program also checks an uneven batch, weighted shards, SGD and Adam, float32, and one optimizer per replica, on 2 GPUs; all of it passed on V100 (fg1, fg2) and H100 (mgh5, mgh3) nodes.

Across types, the loss after the last timed step, from the same seeds, is the same on every GPU type to the five printed digits: 0.82362 (MLP), 0.60305 (convolution), 0.96457 (LSTM).

## Performance

**Table 3. Performance: milliseconds per training step (float32, median of 7 runs); pluss with one optimizer per replica and all-reduce, against PyTorch DistributedDataParallel (DDP) and DataParallel (DP), same node**

| GPU | model | pluss 1 GPU | pluss 2 GPUs | pluss speed-up | PyTorch 1 GPU | DDP 2 GPUs | DDP speed-up | DP 2 GPUs |
|---|---|---|---|---|---|---|---|---|
| V100 | MLP 1024-4096-4096-1, batch 16384 | 187.8 | 158.0 | x1.19 | 152.6 | 83.6 | x1.83 | 92.8 |
| V100 | convolution, batch 2048 | 7.2 | 25.0 | x0.29 | 2.7 | 1.6 | x1.72 | 5.4 |
| V100 | LSTM 1->256, 64 steps, batch 2048 | 158.8 | 180.1 | x0.88 | 29.2 | 17.4 | x1.68 | 17.9 |
| L40S | MLP | 83.9 | 119.1 | x0.70 | 57.7 | 32.3 | x1.79 | 35.4 |
| L40S | convolution | 6.3 | 54.0 | x0.12 | 3.0 | 1.3 | x2.34 | 3.0 |
| L40S | LSTM | 91.9 | 103.2 | x0.89 | 10.1 | 5.8 | x1.75 | 5.9 |
| A100 | MLP | 147.5 | 144.0 | x1.02 | 109.1 | 56.9 | x1.92 | 57.8 |
| A100 | convolution | 5.3 | 17.9 | x0.30 | 1.7 | 1.0 | x1.65 | 2.9 |
| A100 | LSTM | 103.9 | 130.4 | x0.80 | 9.3 | 7.1 | x1.32 | 7.1 |

Read this table plainly. PyTorch gains 1.3x to 2.3x from the second GPU on every model and type; pluss does not: it gains 1.0x to 1.2x on the MLP (V100 and A100), loses on the L40S, and is several times slower on two GPUs than on one for the convolution and, by 10 to 20 percent, for the LSTM. On a single GPU pluss is also behind PyTorch on all three models (MLP 1.2 to 1.5x slower, convolution 2 to 3x, LSTM 3 to 10x), so the 2-GPU gap in absolute time is larger than the speed-up columns show.

Where pluss stands in the repository's own earlier versions: since the first measurements the one-GPU LSTM step fell from 3,200 to 4,500 ms to 92 to 159 ms, the one-GPU convolution step from 10 ms to 7 ms on the V100, and the optimizer step on the V100 from 6.1 to 1.6 ms. The MLP on 2 V100 cards went from x1.03 to x1.19.

**Table 4. Performance: the three ways pluss reduces gradients, MLP on 2 GPUs, milliseconds per step**

| GPU | one optimizer, peer copies | one optimizer, all-reduce | one optimizer per replica, all-reduce |
|---|---|---|---|
| V100 | 179.0 | 164.5 | 158.0 |
| L40S | 121.6 | 130.3 | 119.1 |
| A100 | 155.7 | 132.2 | 144.0 |

A profile of one V100 step with a one-optimizer team (node fg2, an earlier build of the same code) shows where the time goes: forward and backward of a half batch 82 ms on each card (171 ms for the whole batch on one card), moving the half batch to the second card 10 ms, bringing the second card's parameters back after the update 25 ms, averaging the gradient packs 28 ms, optimizer step 4 ms. The one optimizer per replica form removes the parameter copy-back and the pack average; a single all-reduce of all gradients as one 84 MB buffer takes 12 to 13 ms on a V100 pair, with or without NCCL's direct peer path forced. What remains after those two copies is the half-batch compute (82 ms of the 158 ms step on the V100) plus the shard move and synchronization, and on the convolution the two replicas running at once are slower than the same two run one after the other (about 21 ms against 14 ms on a V100 pair), which points at contention between the two replica threads and is not resolved.

**Table 5. Performance: shard sizing, MLP on 2 GPUs, milliseconds per step**

| GPU | equal shards | `Shards::Speed` | `Given`, first device 3x | `Given`, last device 0.25x |
|---|---|---|---|---|
| V100 | 179.8 | 236.0 | 275.2 | 297.6 |
| L40S | 99.3 | 140.0 | 247.4 | 268.0 |
| A100 | 146.0 | 177.4 | 313.5 | 371.8 |

The two cards of a node are identical, so the best sizing is equal shards, and every uneven choice is slower. The speeds `Speed` measured agreed to within 1 percent between the two cards (V100 9565 and 9594, L40S 24979 and 24920, A100 12481 and 12527 Gflop/s), so the weighting it chose was close to equal and its cost is the measurement and the unequal rounding. Table 5 does not show a gain from weighting because no node holds two unlike cards.

## Not done, and why

- **Speed-up.** pluss does not yet scale across two GPUs the way PyTorch does. The measured causes are in Table 4's text: the gradient exchange and shard move are not overlapped with the backward pass, the convolution replicas contend when run on two threads, and the single-card kernels (matrix product, convolution, LSTM backward through cuDNN) are slower than PyTorch's. These are open; no claim of parity is made.
- **Four GPUs.** The 4-GPU run on the four-H100 node was queued and had not run when this report was written. No 4-GPU number is given.
- **Mixed GPU types.** No node of the cluster holds two GPU types for one process, so the equal-against-speed-weighted comparison across types was not run.
- **Multi-node.** Not provided: one machine only.
- **CPU data-parallel timing on the cluster.** Not reported: the cluster build predates the CPU BLAS now in the repository, so its CPU matrix products would not be representative.
