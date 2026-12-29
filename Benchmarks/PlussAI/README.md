# PlussAI benchmarks

Accuracy and speed, in the same folder. An accuracy report says whether the numbers are right; a speed report says how long a call takes. Time measurements are dated, one-machine results; the speed tables of 2026-12-28 were measured on university-cluster compute nodes allocated whole to the job, so no other work shared the machine. Accuracy tables can be reproduced anywhere. Rerun the commands in a report before quoting it.

## Accuracy and speed together

| report | question it answers |
|---|---|
| [classic against scikit-learn](CLASSIC_VS_SKLEARN.md) | Does the model and preprocessing engine give the same numbers as scikit-learn, and how fast is it? Quality and speed tables, with the bug the comparison found. |
| [lymph accuracy audit](LYMPH_REPORT.md) | Does the DataFrame interface give exactly the numbers of the engine underneath, and the numbers scikit-learn gives where it computes things itself? Test inventory, bugs found and fixed, conventions. |
| [NodeK against torch and TensorFlow](NODEK_PARITY.md) | Do the NodeK modules, losses and optimizers return the same outputs, input gradients, parameter gradients and parameter trajectories as torch and TensorFlow? Every case in a table, the differences found and fixed, the conventions where TensorFlow differs. |
| [Ice against NodeK and torchvision](ICE_PARITY.md) | Does training through Ice end with the weights of the same run written out by hand with NodeK (every optimizer, loss, accumulation, shuffling, penalty, clipping, resume), and do Ice's image models compute what torchvision's do? |
| [data-parallel training](NN_DATA_PARALLEL.md) | Does a step on several replicas end with the parameters of one-device training (MLP, convolution, LSTM, float32 and float64, unequal shards), and how long does a step take with 1, 2 and 4 replicas (CPU, cluster node)? |
| [data-parallel training on several GPUs](NN_MULTI_GPU_BENCHMARKING.md) | Does a step on two GPUs end with the parameters of the one-GPU step on V100, L40S and A100 cards, and how long does it take with 1 and 2 GPUs, against PyTorch on the same node? Where the time goes, and what is not done. |

## Speed

- [classic models against scikit-learn](CLASSIC_SKLEARN_BENCHMARKING.md): fit time, predict time and quality for the models that exist in both libraries. Programs: [`classic_bench.cpp`](../../PlussAI/benchmarks/classic_bench.cpp) and [`classic_vs_sklearn.py`](../../PlussAI/benchmarks/classic_vs_sklearn.py).
- [classic models against MATLAB](CLASSIC_MATLAB_BENCHMARKING.md): fit time, predict time and quality for the same models with the Statistics and Machine Learning Toolbox. Programs: [`classic_vs_matlab.m`](../../PlussAI/benchmarks/classic_vs_matlab.m), [`classic_vs_matlab.py`](../../PlussAI/benchmarks/classic_vs_matlab.py).
- [lymph over classic](LYMPH_OVERHEAD_BENCHMARKING.md): what the DataFrame layer costs in fit and predict time for the same model on the same rows. Program: [`lymph_overhead_bench.cpp`](../../PlussAI/benchmarks/lymph_overhead_bench.cpp).
- [NodeK and Ice speed](SPEED_BENCHMARKS.md): how long NodeK layers, losses and optimizers, and an Ice training call, take next to torch and TensorFlow on one machine (dated, CPU, float32; Apple laptop and a Linux cluster node).
- NodeK primitives against torch: [`benchmark.py`](../../PlussAI/NodeK/parity/benchmark.py) (no report written yet).
