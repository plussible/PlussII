# PlussAI reports

| report | question it answers |
|---|---|
| [classic against scikit-learn](CLASSIC_VS_SKLEARN.md) | Does the model and preprocessing engine give the same numbers as scikit-learn, and how fast is it? Quality and speed tables, with the bug the comparison found. |
| [lymph accuracy audit](LYMPH_REPORT.md) | Does the DataFrame interface give exactly the numbers of the engine underneath, and the numbers scikit-learn gives where it computes things itself? Test inventory, bugs found and fixed, conventions. |
| [NodeK against torch and TensorFlow](NODEK_PARITY.md) | Do the NodeK modules, losses and optimizers return the same outputs, input gradients, parameter gradients and parameter trajectories as torch and TensorFlow? Every case in a table, the differences found and fixed, the conventions where TensorFlow differs. |
| [Ice against NodeK and torchvision](ICE_PARITY.md) | Does training through Ice end with the weights of the same run written out by hand with NodeK (every optimizer, loss, accumulation, shuffling, penalty, clipping, resume), and do Ice's image models compute what torchvision's do? |
| [NodeK and Ice speed](SPEED_BENCHMARKS.md) | How long do NodeK layers, losses and optimizers, and an Ice training call, take next to torch and TensorFlow on one machine (dated, CPU, float32)? |

Further benchmark notes live in [`../benchmarks/`](../benchmarks/README.md). Time measurements are dated, one-machine results;
quality tables can be reproduced anywhere.
