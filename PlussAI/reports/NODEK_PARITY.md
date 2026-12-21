# NodeK against torch and TensorFlow

NodeK is the layer of `pluss::ai::nn` that holds the modules, losses and optimizers every neural model in PlussAI is built
from (`pluss::ai::ice` trains them; `pluss::ai::insight`, `pluss::ai::sonic` and `pluss::ai::nlp` build on them). This report
asks one question over and over: **given the same inputs and the same parameters, does NodeK return the same output, the same
input gradients and the same parameter gradients as torch and TensorFlow?**

Companion reports: [lymph against classic](LYMPH_REPORT.md) (the same question one level up) and
[classic against scikit-learn](CLASSIC_VS_SKLEARN.md).

## How a case is checked

| step | what happens |
|---|---|
| 1. Inputs | A fixed-seed NumPy generator makes the inputs and, for modules that hold parameters, the parameter values. They are written to files, so all three libraries read the same numbers. |
| 2. NodeK | A small program ([`runner.cpp`](../NodeK/parity/modules/runner.cpp)) builds the NodeK module with the case's options, loads the parameters, runs the forward pass, multiplies the output by a fixed random sensitivity, sums, and runs the backward pass. It writes the output, the gradient of every input and the gradient of every parameter. |
| 3. References | The same forward and backward pass is run in torch (autograd) and in TensorFlow (`GradientTape`) from the same files. Where a library has no such function, the case is run against the other library only, or against the formula written out (the case says so). |
| 4. Comparison | Output, input gradients and parameter gradients are compared element by element. The number reported is the largest `abs(a - b) / max(abs(b), 1)`. |
| 5. Verdict | A case agrees when that number is at most 1e-9 (float64) or 1e-4 (float32) against torch. TensorFlow evaluates a few functions (erf, softplus, tanh-based GELU) less precisely, so the tolerance against it is 3e-8 (float64) and 5e-4 (float32); the **torch ~ TF** column compares the two references with each other, so the reader can tell a reference's own noise from a NodeK difference. |

Each case runs in float64 and float32 on the CPU. The programs and the report generator are in
[`NodeK/parity/modules`](../NodeK/parity/modules); the environment is `nlp_env` (torch 2.13.0, TensorFlow 2.16.1, NumPy 1.26.4).

Reproduce:

```bash
tool/pluss build nodek_module_parity_runner --build-dir <a build folder>
python3 PlussAI/NodeK/parity/modules/module_parity.py <build folder>/bin/nodek_module_parity_runner --json results.json
python3 PlussAI/NodeK/parity/modules/report.py results.json PlussAI/reports/NODEK_PARITY.md
```

## Summary

| family | comparisons | agree with torch | agree with TensorFlow | torch ~ TF agree | worst difference vs torch |
|---|---|---|---|---|---|
| activation | 84 | 84 / 84 | 76 / 76 | 76 / 76 | 3.3e-07 |
| loss | 100 | 100 / 100 | 61 / 61 | 61 / 61 | 1.7e-06 |

In all, NodeK agrees with torch in **184 of 184** comparisons. A comparison is one case in one dtype, checking the output and every gradient.

## Differences found and fixed

| # | where | what differed | resolution |
|---|---|---|---|
| 1 | `LeakyReLU`, `Series::leaky_relu` (backward) | At an input of exactly 0 the gradient was 1; torch and TensorFlow give the negative slope there (they treat 0 as non-positive). | The backward pass now uses a strict `x > 0`. Covered by the "(edge values)" cases. |
| 2 | `losses::CrossEntropy` with `label_smoothing` and `class_weight` | The smoothing term used the class weights divided by their sum; torch uses the weights as given and divides by the number of classes. The loss differed by about 5% for non-uniform weights and agreed only when all weights were equal. | The smoothing term is now `-(sum_c w_c log p_c) / C`, as in torch. Covered by the "label smoothing with class weights" cases. |

## Activation

Largest relative difference, per case and dtype. The gradient columns are the larger of the input-gradient and parameter-gradient differences; `n/a` means the library has no such function, `none` that the case has no gradient to compare.

| case | dtype | torch: output | torch: gradients | TensorFlow: output | TensorFlow: gradients | torch ~ TF | verdict |
|---|---|---|---|---|---|---|---|
| relu | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| relu (edge values) | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| sigmoid | float64 | 5.6e-17 | 5.6e-17 | 1.1e-16 | 1.1e-16 | agree | agrees |
| sigmoid (edge values) | float64 | 0 | 5.6e-17 | 1.1e-16 | 2.4e-16 | agree | agrees |
| tanh | float64 | 1.1e-16 | 2.8e-16 | 1.1e-16 | 2.8e-16 | agree | agrees |
| tanh (edge values) | float64 | 0 | 9.1e-18 | 0 | 0 | agree | agrees |
| silu | float64 | 1.1e-16 | 2.1e-16 | 1.8e-16 | 1.9e-16 | agree | agrees |
| silu (edge values) | float64 | 1.6e-16 | 1.2e-16 | 1.6e-16 | 2.0e-15 | agree | agrees |
| identity | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| identity (edge values) | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| softplus beta=1.0 threshold=20.0 | float64 | 1.1e-16 | 2.2e-16 | 1.6e-16 | 2.2e-16 | agree | agrees |
| softplus beta=1.0 threshold=20.0 (edge values) | float64 | 5.6e-17 | 5.6e-17 | 9.3e-11 | 1.2e-09 | agree | agrees |
| softplus beta=2.5 threshold=20.0 | float64 | 5.6e-17 | 2.0e-16 | n/a | n/a | n/a | agrees |
| softplus beta=2.5 threshold=20.0 (edge values) | float64 | 0 | 1.1e-16 | n/a | n/a | n/a | agrees |
| softplus beta=1.0 threshold=3.0 | float64 | 1.1e-16 | 3.3e-16 | n/a | n/a | n/a | agrees |
| softplus beta=1.0 threshold=3.0 (edge values) | float64 | 5.6e-17 | 5.6e-17 | n/a | n/a | n/a | agrees |
| leaky_relu slope=0.01 | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| leaky_relu slope=0.01 (edge values) | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| leaky_relu slope=0.2 | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| leaky_relu slope=0.2 (edge values) | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| elu alpha=1.0 | float64 | 1.1e-16 | 5.6e-17 | 1.1e-16 | 5.6e-17 | agree | agrees |
| elu alpha=1.0 (edge values) | float64 | 1.1e-17 | 3.5e-18 | 0 | 8.3e-17 | agree | agrees |
| elu alpha=0.4 | float64 | 2.8e-17 | 5.6e-17 | 5.6e-17 | 5.6e-17 | agree | agrees |
| elu alpha=0.4 (edge values) | float64 | 4.3e-18 | 5.6e-17 | 0 | 5.6e-17 | agree | agrees |
| gelu (exact) | float64 | 1.3e-16 | 2.2e-16 | 5.0e-09 | 1.1e-08 | agree | agrees |
| gelu (exact) (edge values) | float64 | 1.1e-16 | 5.6e-17 | 4.1e-09 | 3.8e-09 | agree | agrees |
| gelu (tanh approximation) | float64 | 1.1e-16 | 2.2e-16 | 8.2e-10 | 1.2e-09 | agree | agrees |
| gelu (tanh approximation) (edge values) | float64 | 5.6e-17 | 4.2e-17 | 3.3e-10 | 6.7e-10 | agree | agrees |
| hardshrink lambd=0.5 | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| hardshrink lambd=0.5 (edge values) | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| hardshrink lambd=1.5 | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| hardshrink lambd=1.5 (edge values) | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| softmax dim=-1 (rank 3) | float64 | 2.2e-16 | 4.0e-16 | 2.2e-16 | 4.0e-16 | agree | agrees |
| log_softmax dim=-1 (rank 3) | float64 | 4.4e-16 | 2.5e-16 | 2.8e-16 | 2.2e-16 | agree | agrees |
| softmax dim=0 (rank 3) | float64 | 1.1e-16 | 1.1e-16 | 1.1e-16 | 5.6e-17 | agree | agrees |
| log_softmax dim=0 (rank 3) | float64 | 1.7e-16 | 1.1e-16 | 1.5e-16 | 1.1e-16 | agree | agrees |
| softmax dim=1 (rank 3) | float64 | 1.1e-16 | 2.8e-17 | 2.2e-16 | 1.5e-16 | agree | agrees |
| log_softmax dim=1 (rank 3) | float64 | 2.1e-16 | 3.6e-16 | 2.1e-16 | 4.4e-16 | agree | agrees |
| softmax large logits (stability) | float64 | 4.4e-16 | 4.4e-16 | 4.4e-16 | 4.4e-16 | agree | agrees |
| log_softmax large logits (stability) | float64 | 4.4e-16 | 3.4e-16 | 4.4e-16 | 5.1e-16 | agree | agrees |
| prelu num_parameters=1 | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| prelu num_parameters=6 | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| relu | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| relu (edge values) | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| sigmoid | float32 | 3.0e-08 | 3.0e-08 | 6.0e-08 | 6.0e-08 | agree | agrees |
| sigmoid (edge values) | float32 | 0 | 3.7e-09 | 0 | 0 | agree | agrees |
| tanh | float32 | 3.0e-08 | 6.0e-08 | 6.0e-08 | 1.2e-07 | agree | agrees |
| tanh (edge values) | float32 | 3.0e-08 | 3.0e-08 | 6.0e-08 | 3.0e-07 | agree | agrees |
| silu | float32 | 6.7e-08 | 6.0e-08 | 1.2e-07 | 8.9e-08 | agree | agrees |
| silu (edge values) | float32 | 8.3e-08 | 3.0e-08 | 0 | 0 | agree | agrees |
| identity | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| identity (edge values) | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| softplus beta=1.0 threshold=20.0 | float32 | 1.2e-07 | 6.0e-08 | 1.1e-07 | 6.0e-08 | agree | agrees |
| softplus beta=1.0 threshold=20.0 (edge values) | float32 | 0 | 3.7e-09 | 0 | 0 | agree | agrees |
| softplus beta=2.5 threshold=20.0 | float32 | 9.3e-10 | 2.0e-07 | n/a | n/a | n/a | agrees |
| softplus beta=2.5 threshold=20.0 (edge values) | float32 | 6.0e-08 | 1.5e-08 | n/a | n/a | n/a | agrees |
| softplus beta=1.0 threshold=3.0 | float32 | 1.2e-07 | 1.1e-07 | n/a | n/a | n/a | agrees |
| softplus beta=1.0 threshold=3.0 (edge values) | float32 | 0 | 6.0e-08 | n/a | n/a | n/a | agrees |
| leaky_relu slope=0.01 | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| leaky_relu slope=0.01 (edge values) | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| leaky_relu slope=0.2 | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| leaky_relu slope=0.2 (edge values) | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| elu alpha=1.0 | float32 | 6.0e-08 | 0 | 6.0e-08 | 1.2e-07 | agree | agrees |
| elu alpha=1.0 (edge values) | float32 | 1.0e-08 | 0 | 0 | 4.8e-09 | agree | agrees |
| elu alpha=0.4 | float32 | 3.0e-08 | 1.5e-08 | 2.2e-08 | 1.5e-08 | agree | agrees |
| elu alpha=0.4 (edge values) | float32 | 4.0e-09 | 0 | 0 | 1.1e-09 | agree | agrees |
| gelu (exact) | float32 | 1.2e-07 | 1.3e-07 | 1.1e-07 | 2.0e-07 | agree | agrees |
| gelu (exact) (edge values) | float32 | 3.0e-08 | 7.5e-08 | 8.0e-08 | 1.2e-07 | agree | agrees |
| gelu (tanh approximation) | float32 | 1.5e-08 | 7.5e-08 | 7.7e-08 | 1.3e-07 | agree | agrees |
| gelu (tanh approximation) (edge values) | float32 | 3.0e-08 | 7.8e-08 | 3.0e-08 | 2.8e-04 | agree | agrees |
| hardshrink lambd=0.5 | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| hardshrink lambd=0.5 (edge values) | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| hardshrink lambd=1.5 | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| hardshrink lambd=1.5 (edge values) | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| softmax dim=-1 (rank 3) | float32 | 1.8e-07 | 2.1e-07 | 8.9e-08 | 1.1e-07 | agree | agrees |
| log_softmax dim=-1 (rank 3) | float32 | 1.6e-07 | 3.3e-07 | 1.2e-07 | 3.3e-07 | agree | agrees |
| softmax dim=0 (rank 3) | float32 | 6.0e-08 | 7.5e-09 | 1.2e-07 | 1.1e-07 | agree | agrees |
| log_softmax dim=0 (rank 3) | float32 | 1.1e-07 | 1.7e-07 | 1.2e-07 | 2.3e-07 | agree | agrees |
| softmax dim=1 (rank 3) | float32 | 3.0e-08 | 6.0e-08 | 1.2e-07 | 1.1e-07 | agree | agrees |
| log_softmax dim=1 (rank 3) | float32 | 1.2e-07 | 2.4e-07 | 1.2e-07 | 2.4e-07 | agree | agrees |
| softmax large logits (stability) | float32 | 1.1e-16 | 5.6e-17 | 1.1e-16 | 5.6e-17 | agree | agrees |
| log_softmax large logits (stability) | float32 | 0 | 9.5e-08 | 0 | 9.5e-08 | agree | agrees |
| prelu num_parameters=1 | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| prelu num_parameters=6 | float32 | 0 | 7.6e-08 | 0 | 7.6e-08 | agree | agrees |

## Loss

Largest relative difference, per case and dtype. The gradient columns are the larger of the input-gradient and parameter-gradient differences; `n/a` means the library has no such function, `none` that the case has no gradient to compare.

| case | dtype | torch: output | torch: gradients | TensorFlow: output | TensorFlow: gradients | torch ~ TF | verdict |
|---|---|---|---|---|---|---|---|
| mse reduction=mean | float64 | 0 | 5.6e-17 | 0 | 0 | agree | agrees |
| l1 reduction=mean | float64 | 2.2e-16 | 0 | 2.2e-16 | 0 | agree | agrees |
| mse reduction=sum | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| l1 reduction=sum | float64 | 1.5e-16 | 0 | 1.5e-16 | 0 | agree | agrees |
| mse reduction=none | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| l1 reduction=none | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| huber delta=1.0 reduction=mean | float64 | 0 | 1.7e-18 | 0 | 1.7e-18 | agree | agrees |
| huber delta=1.0 reduction=none | float64 | 0 | 5.6e-17 | 0 | 5.6e-17 | agree | agrees |
| huber delta=0.3 reduction=mean | float64 | 0 | 8.7e-19 | 0 | 0 | agree | agrees |
| huber delta=0.3 reduction=none | float64 | 5.6e-17 | 2.8e-17 | 5.6e-17 | 2.8e-17 | agree | agrees |
| huber delta=2.5 reduction=mean | float64 | 0 | 6.9e-18 | 0 | 6.9e-18 | agree | agrees |
| huber delta=2.5 reduction=none | float64 | 0 | 2.2e-16 | 0 | 2.2e-16 | agree | agrees |
| smooth_l1 beta=1.0 reduction=mean | float64 | 0 | 6.9e-18 | n/a | n/a | n/a | agrees |
| smooth_l1 beta=1.0 reduction=sum | float64 | 0 | 0 | n/a | n/a | n/a | agrees |
| smooth_l1 beta=0.5 reduction=mean | float64 | 0 | 6.9e-18 | n/a | n/a | n/a | agrees |
| smooth_l1 beta=0.5 reduction=sum | float64 | 0 | 0 | n/a | n/a | n/a | agrees |
| bce_with_logits reduction=mean | float64 | 2.3e-16 | 6.9e-18 | 2.3e-16 | 1.7e-18 | agree | agrees |
| bce_with_logits reduction=sum | float64 | 1.2e-16 | 1.4e-16 | 1.2e-16 | 1.8e-16 | agree | agrees |
| bce_with_logits reduction=none | float64 | 5.6e-17 | 1.3e-16 | 2.6e-16 | 1.1e-16 | agree | agrees |
| bce_with_logits weight | float64 | 0 | 5.6e-17 | 2.0e-16 | 1.4e-17 | agree | agrees |
| bce_with_logits positive-class weight | float64 | 1.7e-16 | 2.8e-17 | 0 | 6.9e-18 | agree | agrees |
| bce_with_logits extreme logits (stability) | float64 | 0 | 6.9e-18 | 8.8e-27 | 1.9e-26 | agree | agrees |
| cross_entropy reduction=mean | float64 | 0 | 1.7e-17 | 0 | 1.4e-17 | agree | agrees |
| nll reduction=mean | float64 | 0 | 0 | n/a | n/a | n/a | agrees |
| cross_entropy reduction=sum | float64 | 0 | 4.4e-16 | 0 | 3.3e-16 | agree | agrees |
| nll reduction=sum | float64 | 0 | 0 | n/a | n/a | n/a | agrees |
| cross_entropy reduction=none | float64 | 0 | 2.2e-16 | 0 | 2.2e-16 | agree | agrees |
| nll reduction=none | float64 | 0 | 0 | n/a | n/a | n/a | agrees |
| cross_entropy class weights (mean) | float64 | 0 | 3.5e-17 | n/a | n/a | n/a | agrees |
| cross_entropy class weights (sum) | float64 | 0 | 2.2e-16 | n/a | n/a | n/a | agrees |
| nll class weights (mean) | float64 | 0 | 0 | n/a | n/a | n/a | agrees |
| cross_entropy label_smoothing=0.1 | float64 | 0 | 5.6e-17 | 0 | 2.8e-17 | agree | agrees |
| cross_entropy label_smoothing=0.4 | float64 | 0 | 3.5e-17 | 0 | 2.8e-17 | agree | agrees |
| cross_entropy label_smoothing with class weights | float64 | 0 | 5.6e-17 | n/a | n/a | n/a | agrees |
| cross_entropy probability targets | float64 | 3.4e-16 | 5.6e-17 | 0 | 5.6e-17 | agree | agrees |
| cross_entropy probability targets, smoothing and class weights | float64 | 0 | 3.3e-16 | n/a | n/a | n/a | agrees |
| cross_entropy ignore_index | float64 | 0 | 5.6e-17 | n/a | n/a | n/a | agrees |
| nll ignore_index | float64 | 0 | 0 | n/a | n/a | n/a | agrees |
| cross_entropy class_dim=1 on [N, C, L] | float64 | 1.4e-16 | 5.4e-20 | 0 | 5.4e-20 | agree | agrees |
| sigmoid_focal alpha=0.25 gamma=2.0 reduction=mean | float64 | 0 | 5.6e-17 | 0 | 4.2e-17 | agree | agrees |
| sigmoid_focal alpha=0.5 gamma=1.0 reduction=sum | float64 | 0 | 2.8e-17 | 1.1e-16 | 1.1e-16 | agree | agrees |
| sigmoid_focal alpha=-1.0 gamma=2.0 reduction=none | float64 | 2.8e-17 | 5.6e-17 | 4.3e-16 | 5.1e-16 | agree | agrees |
| sigmoid_focal alpha=0.75 gamma=0.0 reduction=mean | float64 | 0 | 1.4e-17 | 5.6e-17 | 1.4e-17 | agree | agrees |
| ctc reduction=mean | float64 | 0 | 2.0e-17 | n/a | n/a | n/a | agrees |
| ctc reduction=sum | float64 | 1.6e-16 | 3.3e-15 | n/a | n/a | n/a | agrees |
| ctc reduction=none | float64 | 1.8e-16 | 3.9e-15 | n/a | n/a | n/a | agrees |
| dice binary smooth=1.0 | float64 | 1.1e-16 | 3.5e-18 | n/a | n/a | n/a | agrees |
| dice 4 classes smooth=1.0 | float64 | 0 | 4.6e-19 | n/a | n/a | n/a | agrees |
| dice binary smooth=0.001 | float64 | 0 | 4.3e-18 | n/a | n/a | n/a | agrees |
| dice 4 classes smooth=0.001 | float64 | 0 | 1.7e-18 | n/a | n/a | n/a | agrees |
| mse reduction=mean | float32 | 0 | 1.5e-08 | 7.9e-08 | 0 | agree | agrees |
| l1 reduction=mean | float32 | 0 | 1.9e-09 | 1.2e-07 | 1.9e-09 | agree | agrees |
| mse reduction=sum | float32 | 0 | 0 | 1.0e-07 | 0 | agree | agrees |
| l1 reduction=sum | float32 | 0 | 0 | 7.9e-08 | 0 | agree | agrees |
| mse reduction=none | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| l1 reduction=none | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| huber delta=1.0 reduction=mean | float32 | 6.0e-08 | 2.3e-10 | 1.2e-07 | 1.2e-10 | agree | agrees |
| huber delta=1.0 reduction=none | float32 | 0 | 6.0e-08 | 0 | 6.0e-08 | agree | agrees |
| huber delta=0.3 reduction=mean | float32 | 0 | 4.7e-10 | 0 | 0 | agree | agrees |
| huber delta=0.3 reduction=none | float32 | 6.0e-08 | 0 | 6.0e-08 | 0 | agree | agrees |
| huber delta=2.5 reduction=mean | float32 | 0 | 5.6e-09 | 6.0e-08 | 7.5e-09 | agree | agrees |
| huber delta=2.5 reduction=none | float32 | 0 | 1.2e-07 | 0 | 1.2e-07 | agree | agrees |
| smooth_l1 beta=1.0 reduction=mean | float32 | 6.0e-08 | 1.9e-09 | n/a | n/a | n/a | agrees |
| smooth_l1 beta=1.0 reduction=sum | float32 | 6.5e-08 | 0 | n/a | n/a | n/a | agrees |
| smooth_l1 beta=0.5 reduction=mean | float32 | 0 | 1.9e-09 | n/a | n/a | n/a | agrees |
| smooth_l1 beta=0.5 reduction=sum | float32 | 0 | 0 | n/a | n/a | n/a | agrees |
| bce_with_logits reduction=mean | float32 | 6.3e-08 | 7.5e-09 | 6.3e-08 | 1.9e-09 | agree | agrees |
| bce_with_logits reduction=sum | float32 | 6.7e-08 | 9.8e-09 | 6.7e-08 | 1.0e-08 | agree | agrees |
| bce_with_logits reduction=none | float32 | 1.0e-07 | 7.2e-08 | 1.8e-07 | 7.3e-08 | agree | agrees |
| bce_with_logits weight | float32 | 1.1e-07 | 3.0e-08 | 0 | 1.5e-08 | agree | agrees |
| bce_with_logits positive-class weight | float32 | 0 | 9.5e-08 | 0 | 1.2e-07 | agree | agrees |
| bce_with_logits extreme logits (stability) | float32 | 0 | 1.8e-27 | 8.8e-27 | 1.8e-27 | agree | agrees |
| cross_entropy reduction=mean | float32 | 0 | 7.5e-09 | 0 | 7.5e-09 | agree | agrees |
| nll reduction=mean | float32 | 0 | 0 | n/a | n/a | n/a | agrees |
| cross_entropy reduction=sum | float32 | 0 | 6.0e-08 | 0 | 6.0e-08 | agree | agrees |
| nll reduction=sum | float32 | 0 | 0 | n/a | n/a | n/a | agrees |
| cross_entropy reduction=none | float32 | 7.4e-08 | 6.0e-08 | 7.4e-08 | 6.0e-08 | agree | agrees |
| nll reduction=none | float32 | 0 | 0 | n/a | n/a | n/a | agrees |
| cross_entropy class weights (mean) | float32 | 6.4e-08 | 7.5e-09 | n/a | n/a | n/a | agrees |
| cross_entropy class weights (sum) | float32 | 1.0e-07 | 1.0e-07 | n/a | n/a | n/a | agrees |
| nll class weights (mean) | float32 | 6.4e-08 | 0 | n/a | n/a | n/a | agrees |
| cross_entropy label_smoothing=0.1 | float32 | 7.1e-08 | 1.5e-08 | 0 | 1.5e-08 | agree | agrees |
| cross_entropy label_smoothing=0.4 | float32 | 7.6e-08 | 1.5e-08 | 0 | 3.7e-08 | agree | agrees |
| cross_entropy label_smoothing with class weights | float32 | 0 | 1.5e-08 | n/a | n/a | n/a | agrees |
| cross_entropy probability targets | float32 | 0 | 6.0e-08 | 0 | 9.6e-08 | agree | agrees |
| cross_entropy probability targets, smoothing and class weights | float32 | 0 | 1.2e-07 | n/a | n/a | n/a | agrees |
| cross_entropy ignore_index | float32 | 8.4e-08 | 1.5e-08 | n/a | n/a | n/a | agrees |
| nll ignore_index | float32 | 0 | 0 | n/a | n/a | n/a | agrees |
| cross_entropy class_dim=1 on [N, C, L] | float32 | 1.5e-07 | 7.5e-09 | 1.5e-07 | 9.3e-09 | agree | agrees |
| sigmoid_focal alpha=0.25 gamma=2.0 reduction=mean | float32 | 0 | 9.3e-10 | 3.0e-08 | 1.9e-09 | agree | agrees |
| sigmoid_focal alpha=0.5 gamma=1.0 reduction=sum | float32 | 0 | 6.0e-08 | 0 | 1.1e-07 | agree | agrees |
| sigmoid_focal alpha=-1.0 gamma=2.0 reduction=none | float32 | 8.8e-08 | 1.2e-07 | 1.4e-07 | 1.1e-07 | agree | agrees |
| sigmoid_focal alpha=0.75 gamma=0.0 reduction=mean | float32 | 0 | 7.5e-09 | 3.0e-08 | 2.2e-08 | agree | agrees |
| ctc reduction=mean | float32 | 0 | 2.0e-07 | 0 | none | agree | agrees |
| ctc reduction=sum | float32 | 0 | 3.2e-07 | 0 | none | agree | agrees |
| ctc reduction=none | float32 | 7.9e-08 | 1.7e-06 | 7.9e-08 | none | agree | agrees |
| dice binary smooth=1.0 | float32 | 0 | 3.7e-09 | n/a | n/a | n/a | agrees |
| dice 4 classes smooth=1.0 | float32 | 6.0e-08 | 3.3e-09 | n/a | n/a | n/a | agrees |
| dice binary smooth=0.001 | float32 | 0 | 3.7e-09 | n/a | n/a | n/a | agrees |
| dice 4 classes smooth=0.001 | float32 | 6.0e-08 | 2.3e-10 | n/a | n/a | n/a | agrees |
