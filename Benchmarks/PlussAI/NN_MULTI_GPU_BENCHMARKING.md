# Data-parallel training on several GPUs

What this report covers: whether a step on two GPUs ends with the parameters of the one-GPU step, and how long a step takes with 1 and 2 GPUs, on the three GPU types of the University of Calgary ARC cluster that have two GPUs in one node. All runs are single-type: no ARC node holds two different GPU types for one process, so a team of unlike GPUs could not be run, and it is not claimed here. Programs: [`nn_multi_gpu_bench.cpp`](../../PlussAI/benchmarks/nn_multi_gpu_bench.cpp) (this report's tables) and the tests [`nn_multi_gpu_test.cpp`](../../PlussAI/test/nn_multi_gpu_test.cpp). Chapter: the parallel guide, "Training on several GPUs".

## Setup

**Table 1. Machines**

| GPU | node | partition | driver | CUDA runtime | cards used |
|---|---|---|---|---|---|
| NVIDIA L40S (46 GB) | mlg6 | gpu-l40 | 620.70.10 (CUDA 13.5) | 12.6 | 2 |
| Tesla V100-PCIE (16 GB) | fg7 | gpu-v100 | 580.196.07 (CUDA 13.0) | 12.6 | 2 |
| NVIDIA A100 80GB PCIe | mg5 | gpu-a100 | 620.70.10 (CUDA 13.5) | 12.6 | 2 |
| NVIDIA H100 PCIe (Table 4 only) | mgh1 | gpu-h100 | 620.70.10 (CUDA 13.5) | 12.6 | 2 |

The two cards of a node talk over PCIe through the CPU root complex (`nvidia-smi topo -m` shows SYS), with no NVLink. Each configuration is one job on one node: the global batch, model, data and seeds are the same for 1 and 2 GPUs. Every run starts a fresh model, takes 5 warm-up steps that are not timed, then times 30 steps; each table row is the median of 7 runs. Float32, Adam. The kernels are built for compute capabilities 7.0, 8.0, 8.9 and 9.0, which covers all three types.

## Accuracy

The 2-GPU step against the 1-GPU step, float64, 5 Adam steps, an even batch: the largest parameter difference and the largest loss difference.

**Table 2. Accuracy: 2 GPUs against 1 GPU after 5 Adam steps (float64), largest absolute difference**

| GPU | model | route | parameters | loss |
|---|---|---|---|---|
| L40S | MLP | peer / collective | 6.87e-12 | 1.03e-10 |
| L40S | convolution | peer / collective | 1.86e-15 | 7.11e-15 |
| L40S | LSTM | peer / collective | 3.39e-14 | 1.11e-16 |
| V100 | MLP | peer / collective | 3.90e-12 | 6.43e-11 |
| V100 | convolution | peer / collective | 1.87e-15 | 7.11e-15 |
| V100 | LSTM | peer / collective | 4.05e-14 | 2.22e-16 |
| A100 | MLP | peer / collective | 3.08e-13 | 9.09e-13 |
| A100 | convolution | peer / collective | 1.39e-16 | 1.42e-14 |
| A100 | LSTM | peer / collective | 4.10e-14 | 2.22e-16 |

The peer route and the all-reduce route give identical numbers in every row. The MLP differences are larger than the others because its 21 million parameters add up in a different order when the gradient is the sum of two halves. The test program [`nn_multi_gpu_test.cpp`](../../PlussAI/test/nn_multi_gpu_test.cpp) also checks uneven shards, shards sized by weights, float32 (to 1e-5) and the refused cases, and passed on the same three types.

Across types, the loss after the last timed step, from the same seeds, is the same on every GPU type to the five printed digits: 0.82362 (MLP), 0.60305 (convolution), 0.96457 (LSTM). That is evidence that results do not depend on the GPU generation at that precision; it is not a tolerance for a team that mixes types, which was not run.

## Performance

**Table 3. Performance: milliseconds per training step, 1 GPU and 2 GPUs (float32, median of 7 runs)**

| GPU | model | 1 GPU | 2 GPUs, peer | 2 GPUs, all-reduce | speed-up, all-reduce |
|---|---|---|---|---|---|
| L40S | MLP 1024-4096-4096-1, batch 16384 | 98.2 | 147.9 | 143.5 | x0.68 |
| L40S | convolution, batch 2048 | 7.9 | 44.5 | 43.0 | x0.18 |
| L40S | LSTM 1->256, 64 steps, batch 2048 | 4021.7 | 893.8 | 884.7 | x4.55 |
| V100 | MLP | 191.8 | 213.8 | 186.9 | x1.03 |
| V100 | convolution | 10.3 | 29.1 | 28.3 | x0.36 |
| V100 | LSTM | 3221.9 | 870.4 | 833.6 | x3.87 |
| A100 | MLP | 162.9 | 185.4 | 182.1 | x0.89 |
| A100 | convolution | 7.6 | 50.5 | 50.0 | x0.15 |
| A100 | LSTM | 4547.6 | 733.6 | 726.7 | x6.20 |

Read this table plainly: on the MLP and the convolution, two GPUs are not faster than one in this version, and the convolution is much slower. Only the LSTM gains, and its gain is larger than the 2x that two GPUs can give, which means the one-GPU LSTM step is slower than it should be (the same batch on one device is not running efficiently); the LSTM column should not be read as the scaling of the method.

**Table 4. Performance: where a 2-GPU step goes, on node mgh1 with two NVIDIA H100 PCIe cards, `gpu-h100` partition (milliseconds, median of 10)**

| part | MLP | convolution |
|---|---|---|
| forward and backward, whole batch, device 0 | 61.3 | 4.9 |
| forward and backward, half batch, device 0 | 33.9 | 7.3 |
| forward and backward, half batch, device 1 | 31.0 | 7.7 |
| both half batches at once, one thread each | 32.6 | 18.8 |
| move the half batch to device 1 | 5.9 | 3.4 |
| move the largest gradient from device 1 to device 0 | 75.3 | 1.0 |
| add two gradients / multiply one by a number, device 0 | 0.4 / 0.4 | 0.3 / 0.3 |
| average of the two gradient packs | 105.4 | 2.3 |
| optimizer step | 8.6 | 0.7 |
| `DataParallel::step`, 2 devices | 105.8 | 27.8 |

The same split was seen on the L40S node (a 112 ms average of the two gradient packs in a 118 ms step). Two causes show in the table. For the MLP, copying one 64 MB gradient between the two devices takes 75 ms (under 1 GB/s), while adding or scaling the same gradient takes 0.4 ms: the copy of device memory that was just written on the other device is what costs, and it accounts for nearly all of the 106 ms step. For the convolution, the two replicas running at the same time take 18.8 ms where each alone takes 7 ms, so the replicas contend for something shared between threads on the host side; the compute itself is small. Both are open, see below.

**Table 5. Performance: shard sizing, MLP on 2 GPUs, milliseconds per step**

| GPU | equal shards | `Shards::Speed` | `Given`, first device 3x | `Given`, last device 0.25x |
|---|---|---|---|---|
| L40S | 146.9 | 340.5 | 317.2 | 339.7 |
| V100 | 215.7 | 296.3 | 306.4 | 327.3 |
| A100 | 183.3 | 383.8 | 393.2 | 420.0 |

The two cards of a node are identical, so the best sizing is equal shards, and every uneven choice is slower; the measured speeds that `Speed` used differed by up to 1.5x between two identical cards (L40S: 13632 and 24596 Gflop/s), so on these nodes the measurement is not accurate enough to size shards. The speed measurement was changed after these runs (a warm-up and the best of three rounds) and has not been rerun on a GPU. A mixed run, which would show whether weights help on unlike cards, could not be done here.

## Not done, and why

- **Four GPUs.** The 1/2/4-GPU run on the four-H100 node (job queued on `mgh5` in the `gpu-h100` partition) had not started when this report was written. No 4-GPU number is given.
- **Mixed GPU types.** No ARC node holds two GPU types for one process, so the equal-against-speed-weighted comparison across types was not run.
- **Speed-up.** The slow gradient copy and the slow concurrent convolution replicas above are the next things to fix; until then the 2-GPU speed-up is below 1 on the MLP and the convolution.
- **Multi-node.** Not provided: one machine only.
- **Comparison with torch DistributedDataParallel.** Not run: no torch with working NCCL was available on the cluster without installing it.
- **Exit.** One V100 run ended with a bus error after printing all results; a cleanup of the all-reduce resources at exit was added afterwards and has not been run on that GPU type.
