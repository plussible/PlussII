# NodeK against torch and TensorFlow

NodeK is the layer of `pluss::ai::nn` that holds the modules, losses and optimizers every neural model in PlussAI is built
from (`pluss::ai::ice` trains them; `pluss::ai::insight`, `pluss::ai::sonic` and `pluss::ai::nlp` build on them). This report
asks one question over and over: **given the same inputs and the same parameters, does NodeK return the same output, the same
input gradients and the same parameter gradients as torch and TensorFlow?**

Companion reports: [lymph against classic](LYMPH_REPORT.md) (the same question one level up) and
[classic against scikit-learn](CLASSIC_VS_SKLEARN.md).

## How a case is checked

**Table 1. Method: the five steps of one comparison**

| step | what happens |
|---|---|
| 1. Inputs | A fixed-seed NumPy generator makes the inputs and, for modules that hold parameters, the parameter values. They are written to files, so all three libraries read the same numbers. |
| 2. NodeK | A small program ([`runner.cpp`](../../PlussAI/NodeK/parity/modules/runner.cpp)) builds the NodeK module with the case's options, loads the parameters, runs the forward pass, multiplies the output by a fixed random sensitivity, sums, and runs the backward pass. It writes the output, the gradient of every input and the gradient of every parameter. |
| 3. References | The same forward and backward pass is run in torch (autograd) and in TensorFlow (`GradientTape`) from the same files. Where a library has no such function, the case is run against the other library only, or against the formula written out (the case says so). |
| 4. Comparison | Output, input gradients and parameter gradients are compared element by element. The number reported is the largest `abs(a - b) / max(abs(b), 1)`. |
| 5. Verdict | A case agrees when that number is at most 1e-9 (float64) or 1e-4 (float32) against torch. TensorFlow evaluates a few functions (erf, softplus, tanh-based GELU) less precisely, so the tolerance against it is 3e-8 (float64) and 5e-4 (float32); the **torch ~ TF** column compares the two references with each other, so the reader can tell a reference's own noise from a NodeK difference. |

Table 1 describes one comparison. Each case runs in float64 and float32 on the CPU. The programs and the report generator are in
[`NodeK/parity/modules`](../../PlussAI/NodeK/parity/modules); the environment is `nlp_env` (torch 2.13.0, TensorFlow 2.16.1, NumPy 1.26.4).

Reproduce:

```bash
tool/pluss build nodek_module_parity_runner --build-dir <a build folder>
python3 PlussAI/NodeK/parity/modules/module_parity.py <build folder>/bin/nodek_module_parity_runner --json results.json
python3 PlussAI/NodeK/parity/modules/report.py results.json PlussAI/reports/NODEK_PARITY.md
```

## Accuracy

Tables in this part say whether NodeK returns the same numbers as torch and TensorFlow. Table 2 counts the comparisons for each family, Table 3 lists what the comparison found and fixed, the family tables after them (from Table 4 to Table 13) give the numbers case by case, Table 14 counts the image functions, and the GPU part after them repeats the comparisons with NodeK on a GPU.

### Summary

**Table 2. Accuracy: agreement with torch and TensorFlow, by family**

| family | comparisons | agree with torch | agree with TensorFlow | differ from TensorFlow by convention | torch ~ TF agree | worst difference vs torch |
|---|---|---|---|---|---|---|
| activation | 84 | 84 / 84 | 75 / 76 | 1 | 75 / 76 | 3.3e-07 |
| loss | 100 | 100 / 100 | 61 / 61 | 0 | 61 / 61 | 1.7e-06 |
| normalization | 32 | 32 / 32 | 22 / 30 | 8 | 30 / 30 | 1.9e-06 |
| layers | 14 | 14 / 14 | 10 / 10 | 0 | 10 / 10 | 0 |
| pooling | 50 | 50 / 50 | 28 / 28 | 0 | 16 / 16 | 1.2e-07 |
| convolution | 40 | 40 / 40 | 32 / 32 | 0 | 28 / 28 | 2.4e-06 |
| recurrent | 48 | 48 / 48 | 44 / 44 | 0 | 44 / 44 | 1.4e-06 |
| attention | 28 | 28 / 28 | 20 / 20 | 0 | 20 / 20 | 2.6e-06 |
| transformer | 60 | 60 / 60 | 51 / 52 | 1 | 51 / 52 | 8.9e-06 |
| optimizer | 76 | 76 / 76 | 17 / 32 | 15 | 17 / 32 | 4.8e-07 |

In all, NodeK agrees with torch in **532 of 532** comparisons. A comparison is one case in one dtype, checking the output and every gradient.

### Differences found and fixed

**Table 3. Accuracy: differences found and fixed**

| # | where | what differed | resolution |
|---|---|---|---|
| 1 | `LeakyReLU`, `Series::leaky_relu` (backward) | At an input of exactly 0 the gradient was 1; torch and TensorFlow give the negative slope there (they treat 0 as non-positive). | The backward pass now uses a strict `x > 0`. Covered by the "(edge values)" cases. |
| 2 | `losses::CrossEntropy` with `label_smoothing` and `class_weight` | The smoothing term used the class weights divided by their sum; torch uses the weights as given and divides by the number of classes. The loss differed by about 5% for non-uniform weights and agreed only when all weights were equal. | The smoothing term is now `-(sum_c w_c log p_c) / C`, as in torch. Covered by the "label smoothing with class weights" cases. |
| 3 | `optim::SGD` with `momentum` and `dampening` | The momentum buffer was damped on a parameter's first step; torch starts the buffer from the gradient and damps from the second step. After 12 steps with dampening 0.3 the parameters were 20% apart. | The first step of each parameter starts its buffer from the gradient (the loop, batched and fused update paths all do this). Covered by the "momentum 0.9 dampening 0.3" cases and by `nn_optim_test`. |
| 4 | `optim::Adam`, `optim::AdamW`, `optim::Minimax` with `amsgrad` | The running maximum was taken over the bias-corrected second moment; the method (and torch and Keras) takes it over the uncorrected one and corrects afterwards. The two differ whenever the correction changes between steps, from the second step on (0.6% on the test problem). | The maximum is taken over the uncorrected moment and then corrected. Covered by the "amsgrad" cases and by `nn_optim_test`. |

### Activation

Largest relative difference, per case and dtype. The gradient columns are the larger of the input-gradient and parameter-gradient differences; `n/a` means the library has no such function, `none` that the case has no gradient to compare.

**Table 4. Accuracy: activation, largest relative difference per case and dtype**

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
| gelu (exact) (edge values) | float64 | 1.1e-16 | 1.7e-16 | 4.1e-09 | 3.8e-09 | agree | agrees |
| gelu (tanh approximation) | float64 | 1.3e-16 | 3.0e-16 | 8.2e-10 | 1.2e-09 | agree | agrees |
| gelu (tanh approximation) (edge values) | float64 | 0 | 2.8e-17 | 3.3e-10 | 6.7e-10 | agree | agrees |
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
| sigmoid | float32 | 3.0e-08 | 3.0e-08 | 6.0e-08 | 3.0e-08 | agree | agrees |
| sigmoid (edge values) | float32 | 0 | 3.7e-09 | 2.2e-16 | 1.1e-16 | agree | agrees |
| tanh | float32 | 3.0e-08 | 6.0e-08 | 6.0e-08 | 1.2e-07 | agree | agrees |
| tanh (edge values) | float32 | 3.0e-08 | 3.0e-08 | 2.4e-07 | 1.2e-06 | agree | agrees |
| silu | float32 | 6.7e-08 | 6.0e-08 | 8.7e-08 | 9.4e-08 | agree | agrees |
| silu (edge values) | float32 | 8.3e-08 | 3.0e-08 | 3.6e-15 | 7.1e-15 | agree | agrees |
| identity | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| identity (edge values) | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| softplus beta=1.0 threshold=20.0 | float32 | 1.2e-07 | 6.0e-08 | 1.1e-07 | 6.0e-08 | agree | agrees |
| softplus beta=1.0 threshold=20.0 (edge values) | float32 | 0 | 3.7e-09 | 0 | 2.2e-16 | agree | agrees |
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
| gelu (exact) | float32 | 1.2e-07 | 1.2e-07 | 1.2e-07 | 7.2e-08 | agree | agrees |
| gelu (exact) (edge values) | float32 | 3.0e-08 | 7.5e-08 | 0 | 7.5e-09 | agree | agrees |
| gelu (tanh approximation) | float32 | 1.5e-08 | 6.0e-08 | 1.1e-07 | 9.1e-08 | agree | agrees |
| gelu (tanh approximation) (edge values) | float32 | 0 | 0 | (convention) 2.4e-06 | 1.1e-03 | differ | agrees |
| hardshrink lambd=0.5 | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| hardshrink lambd=0.5 (edge values) | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| hardshrink lambd=1.5 | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| hardshrink lambd=1.5 (edge values) | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| softmax dim=-1 (rank 3) | float32 | 1.8e-07 | 2.1e-07 | 1.2e-07 | 2.2e-07 | agree | agrees |
| log_softmax dim=-1 (rank 3) | float32 | 1.6e-07 | 3.3e-07 | 1.6e-07 | 2.2e-07 | agree | agrees |
| softmax dim=0 (rank 3) | float32 | 6.0e-08 | 7.5e-09 | 1.2e-07 | 1.8e-07 | agree | agrees |
| log_softmax dim=0 (rank 3) | float32 | 1.1e-07 | 1.7e-07 | 8.9e-08 | 1.7e-07 | agree | agrees |
| softmax dim=1 (rank 3) | float32 | 3.0e-08 | 6.0e-08 | 6.0e-08 | 1.0e-07 | agree | agrees |
| log_softmax dim=1 (rank 3) | float32 | 1.2e-07 | 2.4e-07 | 9.3e-08 | 1.8e-07 | agree | agrees |
| softmax large logits (stability) | float32 | 1.1e-16 | 5.6e-17 | 1.1e-16 | 5.6e-17 | agree | agrees |
| log_softmax large logits (stability) | float32 | 0 | 9.5e-08 | 0 | 1.2e-07 | agree | agrees |
| prelu num_parameters=1 | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| prelu num_parameters=6 | float32 | 0 | 7.6e-08 | 0 | 7.6e-08 | agree | agrees |
*gelu (tanh approximation) (edge values), TensorFlow:* TensorFlow's float32 gradient of the tanh approximation is only good to about 1e-3 at inputs of 35 (the torch ~ TF column shows the two references disagree by the same amount); NodeK equals torch.


### Loss

Largest relative difference, per case and dtype. The gradient columns are the larger of the input-gradient and parameter-gradient differences; `n/a` means the library has no such function, `none` that the case has no gradient to compare.

**Table 5. Accuracy: loss, largest relative difference per case and dtype**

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
| mse reduction=mean | float32 | 0 | 1.5e-08 | 0 | 0 | agree | agrees |
| l1 reduction=mean | float32 | 0 | 1.9e-09 | 0 | 1.9e-09 | agree | agrees |
| mse reduction=sum | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| l1 reduction=sum | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| mse reduction=none | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| l1 reduction=none | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| huber delta=1.0 reduction=mean | float32 | 6.0e-08 | 2.3e-10 | 0 | 1.2e-10 | agree | agrees |
| huber delta=1.0 reduction=none | float32 | 0 | 6.0e-08 | 0 | 6.0e-08 | agree | agrees |
| huber delta=0.3 reduction=mean | float32 | 0 | 4.7e-10 | 0 | 0 | agree | agrees |
| huber delta=0.3 reduction=none | float32 | 6.0e-08 | 0 | 6.0e-08 | 0 | agree | agrees |
| huber delta=2.5 reduction=mean | float32 | 0 | 5.6e-09 | 0 | 7.5e-09 | agree | agrees |
| huber delta=2.5 reduction=none | float32 | 0 | 1.2e-07 | 0 | 1.2e-07 | agree | agrees |
| smooth_l1 beta=1.0 reduction=mean | float32 | 6.0e-08 | 1.9e-09 | n/a | n/a | n/a | agrees |
| smooth_l1 beta=1.0 reduction=sum | float32 | 6.5e-08 | 0 | n/a | n/a | n/a | agrees |
| smooth_l1 beta=0.5 reduction=mean | float32 | 0 | 1.9e-09 | n/a | n/a | n/a | agrees |
| smooth_l1 beta=0.5 reduction=sum | float32 | 0 | 0 | n/a | n/a | n/a | agrees |
| bce_with_logits reduction=mean | float32 | 6.3e-08 | 7.5e-09 | 0 | 1.9e-09 | agree | agrees |
| bce_with_logits reduction=sum | float32 | 6.7e-08 | 9.8e-09 | 0 | 9.8e-09 | agree | agrees |
| bce_with_logits reduction=none | float32 | 1.0e-07 | 7.2e-08 | 1.3e-07 | 7.2e-08 | agree | agrees |
| bce_with_logits weight | float32 | 1.1e-07 | 3.0e-08 | 1.1e-07 | 1.5e-08 | agree | agrees |
| bce_with_logits positive-class weight | float32 | 0 | 9.5e-08 | 0 | 6.0e-08 | agree | agrees |
| bce_with_logits extreme logits (stability) | float32 | 0 | 1.8e-27 | 8.8e-27 | 1.8e-27 | agree | agrees |
| cross_entropy reduction=mean | float32 | 0 | 7.5e-09 | 1.4e-07 | 1.5e-08 | agree | agrees |
| nll reduction=mean | float32 | 0 | 0 | n/a | n/a | n/a | agrees |
| cross_entropy reduction=sum | float32 | 0 | 6.0e-08 | 8.0e-08 | 6.0e-08 | agree | agrees |
| nll reduction=sum | float32 | 0 | 0 | n/a | n/a | n/a | agrees |
| cross_entropy reduction=none | float32 | 7.4e-08 | 6.0e-08 | 7.4e-08 | 6.0e-08 | agree | agrees |
| nll reduction=none | float32 | 0 | 0 | n/a | n/a | n/a | agrees |
| cross_entropy class weights (mean) | float32 | 6.4e-08 | 7.5e-09 | n/a | n/a | n/a | agrees |
| cross_entropy class weights (sum) | float32 | 1.0e-07 | 1.0e-07 | n/a | n/a | n/a | agrees |
| nll class weights (mean) | float32 | 6.4e-08 | 0 | n/a | n/a | n/a | agrees |
| cross_entropy label_smoothing=0.1 | float32 | 7.1e-08 | 1.5e-08 | 0 | 1.5e-08 | agree | agrees |
| cross_entropy label_smoothing=0.4 | float32 | 7.6e-08 | 1.5e-08 | 0 | 3.0e-08 | agree | agrees |
| cross_entropy label_smoothing with class weights | float32 | 0 | 1.5e-08 | n/a | n/a | n/a | agrees |
| cross_entropy probability targets | float32 | 0 | 6.0e-08 | 0 | 6.0e-08 | agree | agrees |
| cross_entropy probability targets, smoothing and class weights | float32 | 0 | 1.2e-07 | n/a | n/a | n/a | agrees |
| cross_entropy ignore_index | float32 | 8.4e-08 | 1.5e-08 | n/a | n/a | n/a | agrees |
| nll ignore_index | float32 | 0 | 0 | n/a | n/a | n/a | agrees |
| cross_entropy class_dim=1 on [N, C, L] | float32 | 1.5e-07 | 7.5e-09 | 0 | 7.5e-09 | agree | agrees |
| sigmoid_focal alpha=0.25 gamma=2.0 reduction=mean | float32 | 0 | 9.3e-10 | 0 | 1.9e-09 | agree | agrees |
| sigmoid_focal alpha=0.5 gamma=1.0 reduction=sum | float32 | 0 | 6.0e-08 | 0 | 8.8e-08 | agree | agrees |
| sigmoid_focal alpha=-1.0 gamma=2.0 reduction=none | float32 | 8.8e-08 | 1.2e-07 | 1.1e-07 | 2.1e-07 | agree | agrees |
| sigmoid_focal alpha=0.75 gamma=0.0 reduction=mean | float32 | 0 | 7.5e-09 | 0 | 7.5e-09 | agree | agrees |
| ctc reduction=mean | float32 | 0 | 2.0e-07 | 0 | none | agree | agrees |
| ctc reduction=sum | float32 | 0 | 3.2e-07 | 0 | none | agree | agrees |
| ctc reduction=none | float32 | 7.9e-08 | 1.7e-06 | 7.9e-08 | none | agree | agrees |
| dice binary smooth=1.0 | float32 | 0 | 3.7e-09 | n/a | n/a | n/a | agrees |
| dice 4 classes smooth=1.0 | float32 | 6.0e-08 | 3.3e-09 | n/a | n/a | n/a | agrees |
| dice binary smooth=0.001 | float32 | 0 | 3.7e-09 | n/a | n/a | n/a | agrees |
| dice 4 classes smooth=0.001 | float32 | 6.0e-08 | 2.3e-10 | n/a | n/a | n/a | agrees |

### Normalization

Largest relative difference, per case and dtype. The gradient columns are the larger of the input-gradient and parameter-gradient differences; `n/a` means the library has no such function, `none` that the case has no gradient to compare.

**Table 6. Accuracy: normalization, largest relative difference per case and dtype**

| case | dtype | torch: output | torch: gradients | TensorFlow: output | TensorFlow: gradients | torch ~ TF | verdict |
|---|---|---|---|---|---|---|---|
| layer_norm [N, D] eps=1e-05 | float64 | 4.4e-16 | 3.3e-16 | 3.3e-16 | 4.1e-16 | agree | agrees |
| layer_norm [N, D] eps=0.01 | float64 | 2.2e-16 | 6.0e-16 | 2.2e-16 | 3.3e-16 | agree | agrees |
| layer_norm [N, T, D] eps=1e-05 | float64 | 2.2e-16 | 4.4e-16 | 4.4e-16 | 4.4e-16 | agree | agrees |
| layer_norm [N, T, D] eps=0.01 | float64 | 3.1e-16 | 5.6e-16 | 4.0e-16 | 4.4e-16 | agree | agrees |
| batch_norm training momentum=0.1 affine=True | float64 | 5.1e-16 | 1.8e-15 | (convention) 5.6e-03 | 6.0e-16 | agree | agrees |
| batch_norm training momentum=0.1 affine=False | float64 | 4.4e-16 | 4.1e-16 | (convention) 5.6e-03 | 4.3e-16 | agree | agrees |
| batch_norm training momentum=0.4 affine=True | float64 | 5.6e-16 | 1.1e-15 | (convention) 1.3e-02 | 6.3e-16 | agree | agrees |
| batch_norm training momentum=0.4 affine=False | float64 | 5.6e-16 | 3.6e-16 | (convention) 1.3e-02 | 3.9e-16 | agree | agrees |
| batch_norm evaluation | float64 | 4.8e-16 | 3.1e-15 | 4.8e-16 | 1.3e-15 | agree | agrees |
| group_norm groups=1 | float64 | 9.0e-16 | 1.9e-15 | 7.2e-16 | 4.6e-16 | agree | agrees |
| group_norm groups=2 | float64 | 6.7e-16 | 3.1e-15 | 5.8e-16 | 3.9e-16 | agree | agrees |
| group_norm groups=3 | float64 | 4.9e-16 | 1.2e-15 | 3.7e-16 | 6.2e-16 | agree | agrees |
| group_norm groups=6 | float64 | 5.4e-16 | 2.2e-15 | 5.7e-16 | 4.4e-16 | agree | agrees |
| group_norm without affine | float64 | 5.7e-16 | 4.5e-16 | n/a | n/a | n/a | agrees |
| instance_norm affine=False | float64 | 2.2e-16 | 4.2e-16 | 3.3e-16 | 4.4e-16 | agree | agrees |
| instance_norm affine=True | float64 | 3.7e-16 | 1.8e-15 | 4.4e-16 | 1.2e-15 | agree | agrees |
| layer_norm [N, D] eps=1e-05 | float32 | 1.1e-07 | 2.8e-07 | 1.1e-07 | 2.4e-07 | agree | agrees |
| layer_norm [N, D] eps=0.01 | float32 | 1.8e-07 | 2.4e-07 | 7.5e-08 | 1.5e-07 | agree | agrees |
| layer_norm [N, T, D] eps=1e-05 | float32 | 1.4e-07 | 4.2e-07 | 1.7e-07 | 1.8e-07 | agree | agrees |
| layer_norm [N, T, D] eps=0.01 | float32 | 1.8e-07 | 5.4e-07 | 1.8e-07 | 3.6e-07 | agree | agrees |
| batch_norm training momentum=0.1 affine=True | float32 | 2.9e-07 | 3.4e-07 | (convention) 5.6e-03 | 4.5e-07 | agree | agrees |
| batch_norm training momentum=0.1 affine=False | float32 | 2.4e-07 | 2.5e-07 | (convention) 5.6e-03 | 3.7e-07 | agree | agrees |
| batch_norm training momentum=0.4 affine=True | float32 | 2.9e-07 | 8.9e-07 | (convention) 1.3e-02 | 4.3e-07 | agree | agrees |
| batch_norm training momentum=0.4 affine=False | float32 | 2.4e-07 | 2.3e-07 | (convention) 1.3e-02 | 3.7e-07 | agree | agrees |
| batch_norm evaluation | float32 | 2.4e-07 | 1.7e-06 | 3.1e-07 | 9.6e-07 | agree | agrees |
| group_norm groups=1 | float32 | 2.2e-07 | 5.0e-07 | 2.4e-07 | 2.4e-07 | agree | agrees |
| group_norm groups=2 | float32 | 2.0e-07 | 5.9e-07 | 2.4e-07 | 1.9e-07 | agree | agrees |
| group_norm groups=3 | float32 | 1.9e-07 | 1.1e-06 | 1.9e-07 | 1.8e-07 | agree | agrees |
| group_norm groups=6 | float32 | 2.9e-07 | 1.9e-06 | 2.4e-07 | 2.4e-07 | agree | agrees |
| group_norm without affine | float32 | 1.8e-07 | 1.7e-07 | n/a | n/a | n/a | agrees |
| instance_norm affine=False | float32 | 1.2e-07 | 1.2e-07 | 1.3e-07 | 2.2e-07 | agree | agrees |
| instance_norm affine=True | float32 | 2.4e-07 | 5.5e-07 | 2.2e-07 | 7.2e-07 | agree | agrees |
*batch_norm training momentum=0.1 affine=True, TensorFlow:* after a training step the running variance is updated with the unbiased batch variance in torch and NodeK (divide by n - 1) and with the biased one in TensorFlow (divide by n); output and gradients agree.

*batch_norm training momentum=0.1 affine=False, TensorFlow:* after a training step the running variance is updated with the unbiased batch variance in torch and NodeK (divide by n - 1) and with the biased one in TensorFlow (divide by n); output and gradients agree.

*batch_norm training momentum=0.4 affine=True, TensorFlow:* after a training step the running variance is updated with the unbiased batch variance in torch and NodeK (divide by n - 1) and with the biased one in TensorFlow (divide by n); output and gradients agree.

*batch_norm training momentum=0.4 affine=False, TensorFlow:* after a training step the running variance is updated with the unbiased batch variance in torch and NodeK (divide by n - 1) and with the biased one in TensorFlow (divide by n); output and gradients agree.


### Layers

Largest relative difference, per case and dtype. The gradient columns are the larger of the input-gradient and parameter-gradient differences; `n/a` means the library has no such function, `none` that the case has no gradient to compare.

**Table 7. Accuracy: layers, largest relative difference per case and dtype**

| case | dtype | torch: output | torch: gradients | TensorFlow: output | TensorFlow: gradients | torch ~ TF | verdict |
|---|---|---|---|---|---|---|---|
| pixel_shuffle factor=2 | float64 | 0 | 0 | n/a | n/a | n/a | agrees |
| pixel_unshuffle factor=2 | float64 | 0 | 0 | n/a | n/a | n/a | agrees |
| flatten from dim 1 | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| flatten from dim 2 | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| embedding [N] (repeated indices accumulate gradient) | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| embedding [N, T] (repeated indices accumulate gradient) | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| dropout in evaluation mode | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| dropout p=0.1 in training mode (property check) | float64 | n/a | n/a | n/a | n/a | n/a | no reference |
| dropout p=0.5 in training mode (property check) | float64 | n/a | n/a | n/a | n/a | n/a | no reference |
| pixel_shuffle factor=2 | float32 | 0 | 0 | n/a | n/a | n/a | agrees |
| pixel_unshuffle factor=2 | float32 | 0 | 0 | n/a | n/a | n/a | agrees |
| flatten from dim 1 | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| flatten from dim 2 | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| embedding [N] (repeated indices accumulate gradient) | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| embedding [N, T] (repeated indices accumulate gradient) | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| dropout in evaluation mode | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| dropout p=0.1 in training mode (property check) | float32 | n/a | n/a | n/a | n/a | n/a | no reference |
| dropout p=0.5 in training mode (property check) | float32 | n/a | n/a | n/a | n/a | n/a | no reference |

### Pooling

Largest relative difference, per case and dtype. The gradient columns are the larger of the input-gradient and parameter-gradient differences; `n/a` means the library has no such function, `none` that the case has no gradient to compare.

**Table 8. Accuracy: pooling, largest relative difference per case and dtype**

| case | dtype | torch: output | torch: gradients | TensorFlow: output | TensorFlow: gradients | torch ~ TF | verdict |
|---|---|---|---|---|---|---|---|
| max_pool k=2 stride=2 pad=0 ceil=0 | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| avg_pool k=2 stride=2 pad=0 ceil=0 include_pad=1 | float64 | 1.1e-16 | 0 | 1.1e-16 | 0 | agree | agrees |
| avg_pool k=2 stride=2 pad=0 ceil=0 include_pad=0 | float64 | 1.1e-16 | 0 | 1.1e-16 | 0 | agree | agrees |
| max_pool k=3 stride=2 pad=1 ceil=0 | float64 | 0 | 1.1e-16 | n/a | n/a | n/a | agrees |
| avg_pool k=3 stride=2 pad=1 ceil=0 include_pad=1 | float64 | 2.2e-16 | 1.1e-16 | n/a | n/a | n/a | agrees |
| avg_pool k=3 stride=2 pad=1 ceil=0 include_pad=0 | float64 | 2.2e-16 | 1.1e-16 | n/a | n/a | n/a | agrees |
| max_pool k=3 stride=1 pad=0 ceil=0 | float64 | 0 | 3.3e-16 | 0 | 3.3e-16 | agree | agrees |
| avg_pool k=3 stride=1 pad=0 ceil=0 include_pad=1 | float64 | 2.2e-16 | 3.3e-16 | 2.2e-16 | 1.7e-16 | agree | agrees |
| avg_pool k=3 stride=1 pad=0 ceil=0 include_pad=0 | float64 | 2.2e-16 | 1.7e-16 | 2.2e-16 | 1.1e-16 | agree | agrees |
| max_pool k=2 stride=2 pad=0 ceil=1 | float64 | 0 | 0 | n/a | n/a | n/a | agrees |
| avg_pool k=2 stride=2 pad=0 ceil=1 include_pad=1 | float64 | 1.1e-16 | 0 | n/a | n/a | n/a | agrees |
| avg_pool k=2 stride=2 pad=0 ceil=1 include_pad=0 | float64 | 1.1e-16 | 0 | n/a | n/a | n/a | agrees |
| max_pool k=3 stride=2 pad=1 ceil=1 | float64 | 0 | 1.5e-16 | n/a | n/a | n/a | agrees |
| avg_pool k=3 stride=2 pad=1 ceil=1 include_pad=1 | float64 | 2.2e-16 | 1.1e-16 | n/a | n/a | n/a | agrees |
| avg_pool k=3 stride=2 pad=1 ceil=1 include_pad=0 | float64 | 2.2e-16 | 2.2e-16 | n/a | n/a | n/a | agrees |
| max_pool dilation=2 | float64 | 0 | 2.2e-16 | n/a | n/a | n/a | agrees |
| avg_pool divisor_override=4 | float64 | 2.3e-16 | 1.1e-16 | n/a | n/a | n/a | agrees |
| max_pool SAME k=3 stride=2 | float64 | n/a | n/a | 0 | 1.4e-16 | n/a | no reference |
| avg_pool SAME k=3 stride=2 | float64 | n/a | n/a | 2.2e-16 | 1.1e-16 | n/a | no reference |
| max_pool SAME k=2 stride=2 | float64 | n/a | n/a | 0 | 0 | n/a | no reference |
| avg_pool SAME k=2 stride=2 | float64 | n/a | n/a | 1.1e-16 | 0 | n/a | no reference |
| max_pool SAME k=3 stride=3 | float64 | n/a | n/a | 0 | 0 | n/a | no reference |
| avg_pool SAME k=3 stride=3 | float64 | n/a | n/a | 1.1e-16 | 2.8e-17 | n/a | no reference |
| adaptive_avg_pool size=(1, 1) | float64 | 4.2e-17 | 4.3e-19 | 4.2e-17 | 4.3e-19 | agree | agrees |
| adaptive_max_pool size=(1, 1) | float64 | 0 | 0 | 0 | 0 | agree | agrees |
| adaptive_avg_pool size=(3, 3) | float64 | 1.7e-16 | 5.6e-17 | n/a | n/a | n/a | agrees |
| adaptive_max_pool size=(3, 3) | float64 | 0 | 0 | n/a | n/a | n/a | agrees |
| adaptive_avg_pool size=(4, 5) | float64 | 1.7e-16 | 1.1e-16 | n/a | n/a | n/a | agrees |
| adaptive_max_pool size=(4, 5) | float64 | 0 | 5.6e-17 | n/a | n/a | n/a | agrees |
| adaptive_avg_pool size=(9, 8) | float64 | 0 | 0 | n/a | n/a | n/a | agrees |
| adaptive_max_pool size=(9, 8) | float64 | 0 | 0 | n/a | n/a | n/a | agrees |
| max_pool k=2 stride=2 pad=0 ceil=0 | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| avg_pool k=2 stride=2 pad=0 ceil=0 include_pad=1 | float32 | 6.0e-08 | 0 | 6.0e-08 | 0 | agree | agrees |
| avg_pool k=2 stride=2 pad=0 ceil=0 include_pad=0 | float32 | 6.0e-08 | 0 | 6.0e-08 | 0 | agree | agrees |
| max_pool k=3 stride=2 pad=1 ceil=0 | float32 | 0 | 1.2e-07 | n/a | n/a | n/a | agrees |
| avg_pool k=3 stride=2 pad=1 ceil=0 include_pad=1 | float32 | 6.0e-08 | 6.0e-08 | n/a | n/a | n/a | agrees |
| avg_pool k=3 stride=2 pad=1 ceil=0 include_pad=0 | float32 | 1.0e-07 | 6.0e-08 | n/a | n/a | n/a | agrees |
| max_pool k=3 stride=1 pad=0 ceil=0 | float32 | 0 | 1.2e-07 | 0 | 1.2e-07 | agree | agrees |
| avg_pool k=3 stride=1 pad=0 ceil=0 include_pad=1 | float32 | 8.9e-08 | 1.2e-07 | 8.9e-08 | 8.9e-08 | agree | agrees |
| avg_pool k=3 stride=1 pad=0 ceil=0 include_pad=0 | float32 | 8.9e-08 | 8.9e-08 | 8.9e-08 | 1.2e-07 | agree | agrees |
| max_pool k=2 stride=2 pad=0 ceil=1 | float32 | 0 | 0 | n/a | n/a | n/a | agrees |
| avg_pool k=2 stride=2 pad=0 ceil=1 include_pad=1 | float32 | 6.0e-08 | 0 | n/a | n/a | n/a | agrees |
| avg_pool k=2 stride=2 pad=0 ceil=1 include_pad=0 | float32 | 6.0e-08 | 0 | n/a | n/a | n/a | agrees |
| max_pool k=3 stride=2 pad=1 ceil=1 | float32 | 0 | 1.1e-07 | n/a | n/a | n/a | agrees |
| avg_pool k=3 stride=2 pad=1 ceil=1 include_pad=1 | float32 | 6.0e-08 | 6.0e-08 | n/a | n/a | n/a | agrees |
| avg_pool k=3 stride=2 pad=1 ceil=1 include_pad=0 | float32 | 1.0e-07 | 6.0e-08 | n/a | n/a | n/a | agrees |
| max_pool dilation=2 | float32 | 0 | 1.2e-07 | n/a | n/a | n/a | agrees |
| avg_pool divisor_override=4 | float32 | 1.2e-07 | 6.0e-08 | n/a | n/a | n/a | agrees |
| max_pool SAME k=3 stride=2 | float32 | n/a | n/a | 0 | 2.4e-07 | n/a | no reference |
| avg_pool SAME k=3 stride=2 | float32 | n/a | n/a | 1.0e-07 | 6.0e-08 | n/a | no reference |
| max_pool SAME k=2 stride=2 | float32 | n/a | n/a | 0 | 0 | n/a | no reference |
| avg_pool SAME k=2 stride=2 | float32 | n/a | n/a | 6.0e-08 | 0 | n/a | no reference |
| max_pool SAME k=3 stride=3 | float32 | n/a | n/a | 0 | 0 | n/a | no reference |
| avg_pool SAME k=3 stride=3 | float32 | n/a | n/a | 6.0e-08 | 1.5e-08 | n/a | no reference |
| adaptive_avg_pool size=(1, 1) | float32 | 1.5e-08 | 1.9e-09 | 3.0e-08 | 1.9e-09 | agree | agrees |
| adaptive_max_pool size=(1, 1) | float32 | 0 | 0 | 0 | 0 | agree | agrees |
| adaptive_avg_pool size=(3, 3) | float32 | 6.0e-08 | 3.0e-08 | n/a | n/a | n/a | agrees |
| adaptive_max_pool size=(3, 3) | float32 | 0 | 0 | n/a | n/a | n/a | agrees |
| adaptive_avg_pool size=(4, 5) | float32 | 1.2e-07 | 6.0e-08 | n/a | n/a | n/a | agrees |
| adaptive_max_pool size=(4, 5) | float32 | 0 | 1.2e-07 | n/a | n/a | n/a | agrees |
| adaptive_avg_pool size=(9, 8) | float32 | 0 | 0 | n/a | n/a | n/a | agrees |
| adaptive_max_pool size=(9, 8) | float32 | 0 | 0 | n/a | n/a | n/a | agrees |

### Convolution

Largest relative difference, per case and dtype. The gradient columns are the larger of the input-gradient and parameter-gradient differences; `n/a` means the library has no such function, `none` that the case has no gradient to compare.

**Table 9. Accuracy: convolution, largest relative difference per case and dtype**

| case | dtype | torch: output | torch: gradients | TensorFlow: output | TensorFlow: gradients | torch ~ TF | verdict |
|---|---|---|---|---|---|---|---|
| conv2d out=6 k=(3, 3) stride=(1, 1) pad=(0, 0) dilation=1 groups=1 bias=True | float64 | 1.4e-15 | 7.4e-15 | 1.3e-15 | 7.4e-15 | agree | agrees |
| conv2d out=6 k=(3, 3) stride=(1, 1) pad=(1, 1) dilation=1 groups=1 bias=True | float64 | 1.4e-15 | 1.1e-14 | 1.3e-15 | 3.1e-15 | agree | agrees |
| conv2d out=6 k=(3, 3) stride=(2, 2) pad=(1, 1) dilation=1 groups=1 bias=False | float64 | 1.1e-15 | 0 | 1.8e-15 | 2.3e-15 | agree | agrees |
| conv2d out=8 k=(3, 3) stride=(1, 1) pad=(2, 2) dilation=2 groups=1 bias=True | float64 | 1.1e-15 | 4.7e-15 | n/a | n/a | n/a | agrees |
| conv2d out=4 k=(3, 3) stride=(1, 1) pad=(1, 1) dilation=1 groups=4 bias=True | float64 | 5.6e-16 | 3.6e-15 | n/a | n/a | n/a | agrees |
| conv2d out=4 k=(3, 3) stride=(2, 2) pad=(1, 1) dilation=1 groups=2 bias=True | float64 | 5.0e-16 | 2.7e-15 | n/a | n/a | n/a | agrees |
| conv2d out=5 k=(1, 1) stride=(1, 1) pad=(0, 0) dilation=1 groups=1 bias=True | float64 | 0 | 1.1e-15 | 4.4e-16 | 2.6e-15 | agree | agrees |
| conv2d out=6 k=(3, 5) stride=(1, 2) pad=(1, 2) dilation=1 groups=1 bias=True | float64 | 2.6e-15 | 3.9e-15 | 2.0e-15 | 3.9e-15 | agree | agrees |
| conv2d SAME stride=1 | float64 | n/a | n/a | 1.6e-15 | 6.7e-15 | n/a | no reference |
| conv2d SAME stride=2 | float64 | n/a | n/a | 1.8e-15 | 3.0e-15 | n/a | no reference |
| conv1d out=6 k=3 stride=1 pad=0 dilation=1 groups=1 | float64 | 0 | 1.4e-15 | 4.4e-16 | 2.0e-15 | agree | agrees |
| conv1d out=6 k=3 stride=2 pad=1 dilation=1 groups=1 | float64 | 0 | 1.0e-15 | 4.4e-16 | 1.0e-15 | agree | agrees |
| conv1d out=4 k=3 stride=1 pad=2 dilation=2 groups=2 | float64 | 4.2e-16 | 8.7e-16 | n/a | n/a | n/a | agrees |
| conv1d out=5 k=5 stride=1 pad=2 dilation=1 groups=1 | float64 | 0 | 4.1e-16 | 1.1e-15 | 1.6e-15 | agree | agrees |
| conv3d out=4 k=3 stride=1 pad=0 | float64 | 1.8e-15 | 4.0e-15 | 1.5e-15 | 3.0e-15 | agree | agrees |
| conv3d out=4 k=3 stride=2 pad=1 | float64 | 2.0e-15 | 1.3e-15 | 1.0e-15 | 1.2e-15 | agree | agrees |
| conv3d out=3 k=2 stride=1 pad=1 | float64 | 1.0e-15 | 5.6e-15 | 8.9e-16 | 6.2e-15 | agree | agrees |
| conv_transpose2d out=6 k=3 stride=1 pad=0 extra=0 dilation=1 groups=1 | float64 | 0 | 4.7e-15 | 6.5e-16 | 4.7e-15 | agree | agrees |
| conv_transpose2d out=6 k=3 stride=2 pad=1 extra=1 dilation=1 groups=1 | float64 | 0 | 1.9e-15 | 4.4e-16 | 2.1e-15 | agree | agrees |
| conv_transpose2d out=4 k=4 stride=2 pad=1 extra=0 dilation=1 groups=1 | float64 | 0 | 7.1e-15 | 4.4e-16 | 5.6e-15 | agree | agrees |
| conv_transpose2d out=6 k=3 stride=2 pad=0 extra=0 dilation=2 groups=1 | float64 | 0 | 6.9e-15 | n/a | n/a | n/a | agrees |
| conv_transpose2d out=4 k=3 stride=2 pad=1 extra=1 dilation=1 groups=2 | float64 | 2.8e-16 | 1.8e-15 | n/a | n/a | n/a | agrees |
| conv2d out=6 k=(3, 3) stride=(1, 1) pad=(0, 0) dilation=1 groups=1 bias=True | float32 | 0 | 1.8e-07 | 8.3e-07 | 3.4e-06 | agree | agrees |
| conv2d out=6 k=(3, 3) stride=(1, 1) pad=(1, 1) dilation=1 groups=1 bias=True | float32 | 0 | 9.5e-07 | 8.3e-07 | 2.5e-06 | agree | agrees |
| conv2d out=6 k=(3, 3) stride=(2, 2) pad=(1, 1) dilation=1 groups=1 bias=False | float32 | 8.3e-07 | 0 | 7.2e-07 | 1.4e-06 | agree | agrees |
| conv2d out=8 k=(3, 3) stride=(1, 1) pad=(2, 2) dilation=2 groups=1 bias=True | float32 | 0 | 1.8e-07 | n/a | n/a | n/a | agrees |
| conv2d out=4 k=(3, 3) stride=(1, 1) pad=(1, 1) dilation=1 groups=4 bias=True | float32 | 2.7e-07 | 7.2e-07 | n/a | n/a | n/a | agrees |
| conv2d out=4 k=(3, 3) stride=(2, 2) pad=(1, 1) dilation=1 groups=2 bias=True | float32 | 2.2e-07 | 7.2e-07 | n/a | n/a | n/a | agrees |
| conv2d out=5 k=(1, 1) stride=(1, 1) pad=(0, 0) dilation=1 groups=1 bias=True | float32 | 0 | 2.5e-07 | 1.2e-07 | 1.8e-06 | agree | agrees |
| conv2d out=6 k=(3, 5) stride=(1, 2) pad=(1, 2) dilation=1 groups=1 bias=True | float32 | 0 | 3.0e-07 | 1.4e-06 | 1.7e-06 | agree | agrees |
| conv2d SAME stride=1 | float32 | n/a | n/a | 7.8e-07 | 2.9e-06 | n/a | no reference |
| conv2d SAME stride=2 | float32 | n/a | n/a | 6.0e-07 | 7.2e-07 | n/a | no reference |
| conv1d out=6 k=3 stride=1 pad=0 dilation=1 groups=1 | float32 | 0 | 8.6e-08 | 2.4e-07 | 8.9e-07 | agree | agrees |
| conv1d out=6 k=3 stride=2 pad=1 dilation=1 groups=1 | float32 | 0 | 1.7e-07 | 2.4e-07 | 5.0e-07 | agree | agrees |
| conv1d out=4 k=3 stride=1 pad=2 dilation=2 groups=2 | float32 | 2.3e-07 | 4.1e-07 | n/a | n/a | n/a | agrees |
| conv1d out=5 k=5 stride=1 pad=2 dilation=1 groups=1 | float32 | 0 | 3.6e-07 | 3.6e-07 | 8.5e-07 | agree | agrees |
| conv3d out=4 k=3 stride=1 pad=0 | float32 | 1.1e-06 | 1.4e-06 | 8.8e-07 | 1.7e-06 | agree | agrees |
| conv3d out=4 k=3 stride=2 pad=1 | float32 | 1.1e-06 | 6.0e-07 | 6.0e-07 | 7.2e-07 | agree | agrees |
| conv3d out=3 k=2 stride=1 pad=1 | float32 | 4.6e-07 | 1.4e-06 | 7.1e-07 | 2.2e-06 | agree | agrees |
| conv_transpose2d out=6 k=3 stride=1 pad=0 extra=0 dilation=1 groups=1 | float32 | 0 | 7.2e-07 | 3.6e-07 | 2.3e-06 | agree | agrees |
| conv_transpose2d out=6 k=3 stride=2 pad=1 extra=1 dilation=1 groups=1 | float32 | 0 | 3.9e-07 | 2.4e-07 | 1.0e-06 | agree | agrees |
| conv_transpose2d out=4 k=4 stride=2 pad=1 extra=0 dilation=1 groups=1 | float32 | 0 | 1.9e-06 | 2.3e-07 | 3.8e-06 | agree | agrees |
| conv_transpose2d out=6 k=3 stride=2 pad=0 extra=0 dilation=2 groups=1 | float32 | 0 | 2.4e-06 | n/a | n/a | n/a | agrees |
| conv_transpose2d out=4 k=3 stride=2 pad=1 extra=1 dilation=1 groups=2 | float32 | 2.4e-07 | 2.4e-06 | n/a | n/a | n/a | agrees |

### Recurrent

Weights are drawn once and given to all three libraries (NodeK's `layer<i>.weight_ih` and so on map to torch's `weight_ih_l<layer>` and `_reverse`, and to the Keras layer weights, reordering GRU gates where Keras orders them differently). `output` includes the final hidden state, and for LSTM the final cell state.

Largest relative difference, per case and dtype. The gradient columns are the larger of the input-gradient and parameter-gradient differences; `n/a` means the library has no such function, `none` that the case has no gradient to compare.

**Table 10. Accuracy: recurrent, largest relative difference per case and dtype**

| case | dtype | torch: output | torch: gradients | TensorFlow: output | TensorFlow: gradients | torch ~ TF | verdict |
|---|---|---|---|---|---|---|---|
| simple layers=1 bidirectional=False batch_first=False act=tanh | float64 | 2.2e-16 | 7.8e-16 | 1.7e-16 | 2.2e-16 | agree | agrees |
| simple layers=1 bidirectional=False batch_first=True act=tanh | float64 | 1.7e-16 | 5.6e-16 | 1.7e-16 | 5.5e-16 | agree | agrees |
| simple layers=2 bidirectional=False batch_first=False act=tanh | float64 | 1.4e-16 | 9.9e-16 | 2.2e-16 | 2.2e-16 | agree | agrees |
| simple layers=1 bidirectional=True batch_first=False act=tanh | float64 | 2.2e-16 | 1.3e-15 | 1.7e-16 | 3.0e-16 | agree | agrees |
| simple layers=2 bidirectional=True batch_first=True act=tanh | float64 | 2.2e-16 | 1.0e-15 | 2.8e-16 | 2.8e-16 | agree | agrees |
| simple layers=1 bidirectional=False batch_first=False act=tanh initial state | float64 | 2.2e-16 | 6.7e-16 | 2.2e-16 | 2.2e-16 | agree | agrees |
| simple layers=2 bidirectional=True batch_first=False act=tanh initial state | float64 | 2.8e-16 | 1.3e-15 | 3.3e-16 | 4.1e-16 | agree | agrees |
| simple layers=1 bidirectional=False batch_first=False act=relu | float64 | 0 | 2.8e-17 | 2.2e-16 | 1.1e-16 | agree | agrees |
| gru layers=1 bidirectional=False batch_first=False | float64 | 3.3e-16 | 5.6e-16 | 2.8e-16 | 4.4e-16 | agree | agrees |
| gru layers=1 bidirectional=False batch_first=True | float64 | 2.2e-16 | 7.8e-16 | 2.2e-16 | 1.7e-16 | agree | agrees |
| gru layers=2 bidirectional=False batch_first=False | float64 | 1.1e-16 | 5.6e-16 | 1.7e-16 | 8.3e-17 | agree | agrees |
| gru layers=1 bidirectional=True batch_first=False | float64 | 3.3e-16 | 1.0e-15 | 2.8e-16 | 3.3e-16 | agree | agrees |
| gru layers=2 bidirectional=True batch_first=True | float64 | 2.2e-16 | 6.7e-16 | 2.2e-16 | 1.7e-16 | agree | agrees |
| gru layers=1 bidirectional=False batch_first=False initial state | float64 | 2.2e-16 | 6.7e-16 | 1.9e-16 | 2.8e-16 | agree | agrees |
| gru layers=2 bidirectional=True batch_first=False initial state | float64 | 2.2e-16 | 7.5e-16 | 3.3e-16 | 2.2e-16 | agree | agrees |
| lstm layers=1 bidirectional=False batch_first=False | float64 | 1.1e-16 | 6.7e-16 | 1.7e-16 | 1.7e-16 | agree | agrees |
| lstm layers=1 bidirectional=False batch_first=True | float64 | 1.2e-16 | 7.8e-16 | 2.2e-16 | 1.1e-16 | agree | agrees |
| lstm layers=2 bidirectional=False batch_first=False | float64 | 1.1e-16 | 3.9e-16 | 1.1e-16 | 4.9e-17 | agree | agrees |
| lstm layers=1 bidirectional=True batch_first=False | float64 | 1.1e-16 | 4.7e-16 | 2.2e-16 | 2.2e-16 | agree | agrees |
| lstm layers=2 bidirectional=True batch_first=True | float64 | 1.7e-16 | 5.0e-16 | 2.2e-16 | 4.9e-17 | agree | agrees |
| lstm layers=1 bidirectional=False batch_first=False initial state | float64 | 1.3e-16 | 5.6e-16 | 1.7e-16 | 1.1e-16 | agree | agrees |
| lstm layers=2 bidirectional=True batch_first=False initial state | float64 | 1.1e-16 | 6.7e-16 | 2.2e-16 | 2.2e-16 | agree | agrees |
| lstm layers=1 bidirectional=False batch_first=False proj=3 | float64 | 1.1e-16 | 2.1e-16 | n/a | n/a | n/a | agrees |
| lstm layers=2 bidirectional=True batch_first=False proj=3 | float64 | 2.2e-16 | 4.0e-16 | n/a | n/a | n/a | agrees |
| simple layers=1 bidirectional=False batch_first=False act=tanh | float32 | 1.2e-07 | 8.3e-07 | 1.8e-07 | 3.3e-07 | agree | agrees |
| simple layers=1 bidirectional=False batch_first=True act=tanh | float32 | 1.2e-07 | 7.7e-07 | 1.3e-07 | 2.4e-07 | agree | agrees |
| simple layers=2 bidirectional=False batch_first=False act=tanh | float32 | 1.2e-07 | 4.8e-07 | 1.8e-07 | 8.9e-08 | agree | agrees |
| simple layers=1 bidirectional=True batch_first=False act=tanh | float32 | 1.8e-07 | 1.4e-06 | 1.8e-07 | 3.6e-07 | agree | agrees |
| simple layers=2 bidirectional=True batch_first=True act=tanh | float32 | 1.5e-07 | 1.1e-06 | 1.8e-07 | 1.8e-07 | agree | agrees |
| simple layers=1 bidirectional=False batch_first=False act=tanh initial state | float32 | 1.2e-07 | 6.0e-07 | 1.8e-07 | 1.5e-07 | agree | agrees |
| simple layers=2 bidirectional=True batch_first=False act=tanh initial state | float32 | 2.1e-07 | 1.0e-06 | 1.8e-07 | 2.4e-07 | agree | agrees |
| simple layers=1 bidirectional=False batch_first=False act=relu | float32 | 1.2e-07 | 1.2e-07 | 1.2e-07 | 0 | agree | agrees |
| gru layers=1 bidirectional=False batch_first=False | float32 | 6.0e-08 | 2.1e-07 | 1.2e-07 | 1.4e-07 | agree | agrees |
| gru layers=1 bidirectional=False batch_first=True | float32 | 8.9e-08 | 6.5e-07 | 1.2e-07 | 1.2e-07 | agree | agrees |
| gru layers=2 bidirectional=False batch_first=False | float32 | 6.0e-08 | 3.1e-07 | 8.9e-08 | 3.7e-08 | agree | agrees |
| gru layers=1 bidirectional=True batch_first=False | float32 | 6.0e-08 | 5.4e-07 | 1.2e-07 | 1.8e-07 | agree | agrees |
| gru layers=2 bidirectional=True batch_first=True | float32 | 6.0e-08 | 3.4e-07 | 1.2e-07 | 1.2e-07 | agree | agrees |
| gru layers=1 bidirectional=False batch_first=False initial state | float32 | 1.2e-07 | 3.6e-07 | 8.9e-08 | 1.8e-07 | agree | agrees |
| gru layers=2 bidirectional=True batch_first=False initial state | float32 | 2.7e-07 | 4.7e-07 | 2.4e-07 | 3.6e-07 | agree | agrees |
| lstm layers=1 bidirectional=False batch_first=False | float32 | 1.2e-07 | 1.3e-07 | 8.9e-08 | 7.5e-08 | agree | agrees |
| lstm layers=1 bidirectional=False batch_first=True | float32 | 8.9e-08 | 2.4e-07 | 8.9e-08 | 6.0e-08 | agree | agrees |
| lstm layers=2 bidirectional=False batch_first=False | float32 | 1.2e-07 | 2.0e-07 | 8.9e-08 | 2.2e-08 | agree | agrees |
| lstm layers=1 bidirectional=True batch_first=False | float32 | 1.2e-07 | 3.0e-07 | 8.9e-08 | 1.2e-07 | agree | agrees |
| lstm layers=2 bidirectional=True batch_first=True | float32 | 1.2e-07 | 1.3e-07 | 1.2e-07 | 3.7e-08 | agree | agrees |
| lstm layers=1 bidirectional=False batch_first=False initial state | float32 | 7.1e-08 | 1.8e-07 | 1.2e-07 | 8.9e-08 | agree | agrees |
| lstm layers=2 bidirectional=True batch_first=False initial state | float32 | 1.2e-07 | 3.2e-07 | 1.2e-07 | 1.2e-07 | agree | agrees |
| lstm layers=1 bidirectional=False batch_first=False proj=3 | float32 | 6.0e-08 | 1.8e-07 | n/a | n/a | n/a | agrees |
| lstm layers=2 bidirectional=True batch_first=False proj=3 | float32 | 1.2e-07 | 2.1e-07 | n/a | n/a | n/a | agrees |

### Attention

Multi-head attention with its masks, and the linear layer, against torch's `MultiheadAttention` and Keras' `MultiHeadAttention` (the attention weights are compared as well as the output).

Largest relative difference, per case and dtype. The gradient columns are the larger of the input-gradient and parameter-gradient differences; `n/a` means the library has no such function, `none` that the case has no gradient to compare.

**Table 11. Accuracy: attention, largest relative difference per case and dtype**

| case | dtype | torch: output | torch: gradients | TensorFlow: output | TensorFlow: gradients | torch ~ TF | verdict |
|---|---|---|---|---|---|---|---|
| multihead_attention batch_first=False bias=True average_weights=True | float64 | 5.6e-16 | 1.8e-15 | 6.7e-16 | 5.3e-16 | agree | agrees |
| multihead_attention batch_first=False bias=True average_weights=False | float64 | 8.3e-16 | 2.1e-15 | 8.9e-16 | 5.6e-16 | agree | agrees |
| multihead_attention batch_first=False bias=False average_weights=True | float64 | 6.2e-16 | 7.2e-15 | n/a | n/a | n/a | agrees |
| multihead_attention batch_first=False bias=False average_weights=False | float64 | 6.8e-16 | 2.5e-15 | n/a | n/a | n/a | agrees |
| multihead_attention batch_first=True bias=True average_weights=True | float64 | 5.6e-16 | 1.7e-15 | 6.7e-16 | 4.4e-16 | agree | agrees |
| multihead_attention batch_first=True bias=True average_weights=False | float64 | 7.5e-16 | 1.8e-15 | 7.9e-16 | 7.8e-16 | agree | agrees |
| multihead_attention batch_first=True bias=False average_weights=True | float64 | 9.1e-16 | 1.7e-15 | n/a | n/a | n/a | agrees |
| multihead_attention batch_first=True bias=False average_weights=False | float64 | 7.0e-16 | 1.8e-15 | n/a | n/a | n/a | agrees |
| multihead_attention with an attention mask | float64 | 5.9e-16 | 1.7e-15 | 5.6e-16 | 8.7e-16 | agree | agrees |
| multihead_attention with a key padding mask | float64 | 6.7e-16 | 2.1e-15 | 5.6e-16 | 1.1e-15 | agree | agrees |
| multihead_attention with both masks | float64 | 5.9e-16 | 2.1e-15 | 4.4e-16 | 9.6e-16 | agree | agrees |
| multihead_attention causal | float64 | 8.9e-16 | 3.8e-15 | 6.4e-16 | 1.1e-15 | agree | agrees |
| linear layer (Fusion) bias=True | float64 | 0 | 4.6e-16 | 2.2e-16 | 8.7e-16 | agree | agrees |
| linear layer (Fusion) bias=False | float64 | 0 | 5.7e-16 | 2.2e-16 | 8.9e-16 | agree | agrees |
| multihead_attention batch_first=False bias=True average_weights=True | float32 | 3.6e-07 | 1.2e-06 | 2.4e-07 | 3.6e-07 | agree | agrees |
| multihead_attention batch_first=False bias=True average_weights=False | float32 | 2.8e-07 | 1.7e-06 | 2.3e-07 | 5.4e-07 | agree | agrees |
| multihead_attention batch_first=False bias=False average_weights=True | float32 | 3.3e-07 | 1.4e-06 | n/a | n/a | n/a | agrees |
| multihead_attention batch_first=False bias=False average_weights=False | float32 | 5.6e-07 | 7.2e-07 | n/a | n/a | n/a | agrees |
| multihead_attention batch_first=True bias=True average_weights=True | float32 | 3.0e-07 | 1.7e-06 | 3.2e-07 | 1.0e-06 | agree | agrees |
| multihead_attention batch_first=True bias=True average_weights=False | float32 | 3.6e-07 | 1.6e-06 | 2.4e-07 | 3.0e-07 | agree | agrees |
| multihead_attention batch_first=True bias=False average_weights=True | float32 | 4.2e-07 | 1.3e-06 | n/a | n/a | n/a | agrees |
| multihead_attention batch_first=True bias=False average_weights=False | float32 | 4.8e-07 | 1.4e-06 | n/a | n/a | n/a | agrees |
| multihead_attention with an attention mask | float32 | 2.4e-07 | 7.2e-07 | 3.0e-07 | 6.0e-07 | agree | agrees |
| multihead_attention with a key padding mask | float32 | 2.4e-07 | 9.8e-07 | 3.0e-07 | 3.0e-07 | agree | agrees |
| multihead_attention with both masks | float32 | 2.1e-07 | 8.0e-07 | 3.0e-07 | 3.0e-07 | agree | agrees |
| multihead_attention causal | float32 | 5.5e-07 | 2.6e-06 | 4.2e-07 | 6.5e-07 | agree | agrees |
| linear layer (Fusion) bias=True | float32 | 1.1e-07 | 1.9e-07 | 1.1e-07 | 2.7e-07 | agree | agrees |
| linear layer (Fusion) bias=False | float32 | 1.2e-07 | 0 | 2.4e-07 | 3.6e-07 | agree | agrees |

### Transformer

Encoder and decoder layers, stacks of them with and without the final norm, and the whole transformer, against torch's modules; TensorFlow has no such layers, so its reference is composed from Keras attention, normalization and dense operations.

Largest relative difference, per case and dtype. The gradient columns are the larger of the input-gradient and parameter-gradient differences; `n/a` means the library has no such function, `none` that the case has no gradient to compare.

**Table 12. Accuracy: transformer, largest relative difference per case and dtype**

| case | dtype | torch: output | torch: gradients | TensorFlow: output | TensorFlow: gradients | torch ~ TF | verdict |
|---|---|---|---|---|---|---|---|
| encoder_layer act=relu norm_first=False batch_first=False | float64 | 7.8e-16 | 4.1e-15 | 9.4e-16 | 1.2e-15 | agree | agrees |
| decoder_layer act=relu norm_first=False batch_first=False | float64 | 1.3e-15 | 5.5e-15 | 1.3e-15 | 1.4e-15 | agree | agrees |
| encoder_layer act=relu norm_first=False batch_first=True | float64 | 6.9e-16 | 2.6e-15 | 8.0e-16 | 1.0e-15 | agree | agrees |
| decoder_layer act=relu norm_first=False batch_first=True | float64 | 1.8e-15 | 6.1e-15 | 1.1e-15 | 1.6e-15 | agree | agrees |
| encoder_layer act=relu norm_first=True batch_first=False | float64 | 1.2e-15 | 4.1e-15 | 1.2e-15 | 4.2e-15 | agree | agrees |
| decoder_layer act=relu norm_first=True batch_first=False | float64 | 1.4e-15 | 4.3e-15 | 1.4e-15 | 2.8e-15 | agree | agrees |
| encoder_layer act=relu norm_first=True batch_first=True | float64 | 1.3e-15 | 3.7e-15 | 1.3e-15 | 1.8e-15 | agree | agrees |
| decoder_layer act=relu norm_first=True batch_first=True | float64 | 2.0e-15 | 5.2e-15 | 2.0e-15 | 6.3e-15 | agree | agrees |
| encoder_layer act=gelu norm_first=False batch_first=False | float64 | 1.0e-15 | 5.2e-15 | (convention) 1.2e-08 | 4.6e-08 | differ | agrees |
| decoder_layer act=gelu norm_first=False batch_first=False | float64 | 1.5e-15 | 1.1e-14 | 8.6e-09 | 2.0e-08 | agree | agrees |
| encoder_layer act=gelu norm_first=False batch_first=True | float64 | 1.1e-15 | 2.4e-15 | 1.1e-08 | 1.0e-08 | agree | agrees |
| decoder_layer act=gelu norm_first=False batch_first=True | float64 | 1.1e-15 | 5.3e-15 | 9.3e-09 | 2.0e-08 | agree | agrees |
| encoder_layer act=gelu norm_first=True batch_first=False | float64 | 1.4e-15 | 9.4e-15 | 1.1e-08 | 2.2e-08 | agree | agrees |
| decoder_layer act=gelu norm_first=True batch_first=False | float64 | 1.6e-15 | 1.3e-14 | 1.2e-08 | 2.2e-08 | agree | agrees |
| encoder_layer act=gelu norm_first=True batch_first=True | float64 | 1.3e-15 | 7.5e-15 | 1.3e-08 | 2.1e-08 | agree | agrees |
| decoder_layer act=gelu norm_first=True batch_first=True | float64 | 1.3e-15 | 1.1e-14 | 1.2e-08 | 2.0e-08 | agree | agrees |
| encoder_layer with a causal mask | float64 | 5.9e-16 | 3.5e-15 | 8.9e-16 | 1.8e-15 | agree | agrees |
| decoder_layer with a causal mask | float64 | 1.1e-15 | 5.6e-15 | 1.0e-15 | 3.2e-15 | agree | agrees |
| encoder_layer without biases | float64 | 1.4e-15 | 4.0e-15 | n/a | n/a | n/a | agrees |
| encoder layers=1 final_norm=True | float64 | 2.0e-15 | 4.6e-15 | 1.1e-15 | 2.1e-15 | agree | agrees |
| decoder layers=1 final_norm=True | float64 | 1.2e-15 | 6.6e-15 | 1.0e-15 | 1.8e-15 | agree | agrees |
| encoder layers=3 final_norm=True | float64 | 1.3e-15 | 6.2e-15 | 1.5e-15 | 1.7e-15 | agree | agrees |
| decoder layers=3 final_norm=True | float64 | 1.1e-15 | 7.1e-15 | 1.6e-15 | 2.2e-15 | agree | agrees |
| encoder layers=1 final_norm=False | float64 | 1.6e-15 | 7.3e-15 | 8.3e-16 | 2.4e-15 | agree | agrees |
| decoder layers=1 final_norm=False | float64 | 1.6e-15 | 4.3e-15 | 1.6e-15 | 1.4e-15 | agree | agrees |
| encoder layers=3 final_norm=False | float64 | 1.1e-15 | 5.6e-15 | 1.6e-15 | 2.7e-15 | agree | agrees |
| decoder layers=3 final_norm=False | float64 | 1.3e-15 | 7.9e-15 | 2.3e-15 | 3.9e-15 | agree | agrees |
| encoder with a causal mask | float64 | 1.2e-15 | 4.3e-15 | n/a | n/a | n/a | agrees |
| transformer 1 + 1 layers norm_first=False | float64 | 1.2e-15 | 6.0e-15 | n/a | n/a | n/a | agrees |
| transformer 1 + 1 layers norm_first=True | float64 | 1.2e-15 | 4.0e-15 | n/a | n/a | n/a | agrees |
| encoder_layer act=relu norm_first=False batch_first=False | float32 | 3.6e-07 | 2.4e-06 | 3.4e-07 | 5.8e-07 | agree | agrees |
| decoder_layer act=relu norm_first=False batch_first=False | float32 | 6.9e-07 | 1.6e-06 | 5.1e-07 | 1.1e-06 | agree | agrees |
| encoder_layer act=relu norm_first=False batch_first=True | float32 | 4.1e-07 | 1.6e-06 | 3.2e-07 | 7.7e-07 | agree | agrees |
| decoder_layer act=relu norm_first=False batch_first=True | float32 | 1.1e-06 | 3.4e-06 | 1.1e-06 | 1.4e-06 | agree | agrees |
| encoder_layer act=relu norm_first=True batch_first=False | float32 | 7.2e-07 | 3.4e-06 | 6.9e-07 | 1.5e-06 | agree | agrees |
| decoder_layer act=relu norm_first=True batch_first=False | float32 | 1.5e-06 | 2.3e-06 | 8.3e-07 | 8.9e-07 | agree | agrees |
| encoder_layer act=relu norm_first=True batch_first=True | float32 | 8.9e-07 | 2.4e-06 | 6.0e-07 | 1.8e-06 | agree | agrees |
| decoder_layer act=relu norm_first=True batch_first=True | float32 | 1.1e-06 | 4.1e-06 | 7.0e-07 | 1.8e-06 | agree | agrees |
| encoder_layer act=gelu norm_first=False batch_first=False | float32 | 4.8e-07 | 2.9e-06 | 4.8e-07 | 8.3e-07 | agree | agrees |
| decoder_layer act=gelu norm_first=False batch_first=False | float32 | 7.2e-07 | 2.0e-06 | 6.6e-07 | 1.4e-06 | agree | agrees |
| encoder_layer act=gelu norm_first=False batch_first=True | float32 | 5.5e-07 | 2.1e-06 | 3.6e-07 | 5.4e-07 | agree | agrees |
| decoder_layer act=gelu norm_first=False batch_first=True | float32 | 8.3e-07 | 2.1e-06 | 6.9e-07 | 1.5e-06 | agree | agrees |
| encoder_layer act=gelu norm_first=True batch_first=False | float32 | 6.6e-07 | 1.7e-06 | 6.6e-07 | 1.3e-06 | agree | agrees |
| decoder_layer act=gelu norm_first=True batch_first=False | float32 | 8.3e-07 | 5.1e-06 | 9.8e-07 | 2.6e-06 | agree | agrees |
| encoder_layer act=gelu norm_first=True batch_first=True | float32 | 7.2e-07 | 2.6e-06 | 1.0e-06 | 1.3e-06 | agree | agrees |
| decoder_layer act=gelu norm_first=True batch_first=True | float32 | 9.2e-07 | 4.0e-06 | 7.8e-07 | 1.4e-06 | agree | agrees |
| encoder_layer with a causal mask | float32 | 6.0e-07 | 1.4e-06 | 3.6e-07 | 6.6e-07 | agree | agrees |
| decoder_layer with a causal mask | float32 | 8.9e-07 | 3.0e-06 | 7.5e-07 | 1.8e-06 | agree | agrees |
| encoder_layer without biases | float32 | 6.6e-07 | 8.9e-06 | n/a | n/a | n/a | agrees |
| encoder layers=1 final_norm=True | float32 | 6.9e-07 | 2.3e-06 | 9.2e-07 | 2.1e-06 | agree | agrees |
| decoder layers=1 final_norm=True | float32 | 4.8e-07 | 2.2e-06 | 5.6e-07 | 1.4e-06 | agree | agrees |
| encoder layers=3 final_norm=True | float32 | 6.9e-07 | 6.7e-06 | 6.8e-07 | 5.5e-06 | agree | agrees |
| decoder layers=3 final_norm=True | float32 | 3.9e-07 | 3.2e-06 | 1.0e-06 | 1.1e-06 | agree | agrees |
| encoder layers=1 final_norm=False | float32 | 6.3e-07 | 2.8e-06 | 6.6e-07 | 1.8e-06 | agree | agrees |
| decoder layers=1 final_norm=False | float32 | 5.3e-07 | 3.9e-06 | 6.6e-07 | 2.0e-06 | agree | agrees |
| encoder layers=3 final_norm=False | float32 | 6.0e-07 | 4.4e-06 | 6.0e-07 | 1.9e-06 | agree | agrees |
| decoder layers=3 final_norm=False | float32 | 5.1e-07 | 2.7e-06 | 1.3e-06 | 1.2e-06 | agree | agrees |
| encoder with a causal mask | float32 | 6.3e-07 | 3.5e-06 | n/a | n/a | n/a | agrees |
| transformer 1 + 1 layers norm_first=False | float32 | 1.1e-06 | 1.7e-06 | n/a | n/a | n/a | agrees |
| transformer 1 + 1 layers norm_first=True | float32 | 1.0e-06 | 4.3e-06 | n/a | n/a | n/a | agrees |
*encoder_layer act=gelu norm_first=False batch_first=False, TensorFlow:* TensorFlow's float64 erf, used by the exact GELU, is good to about 1e-8 only (the torch ~ TF column shows the two references disagree by the same amount); NodeK equals torch.


### Optimizer

Each case starts a vector and a matrix parameter from the same values and applies the same 12 gradients, handed to the optimizer directly (so the update rule is tested without automatic differentiation). The numbers are the largest difference in the parameters after any of the 12 steps. Gradient clipping in NodeK works on each parameter's gradient on its own (by value, or by the norm of that gradient), the same as Keras' `clipnorm`; the torch reference clips each parameter separately to match, because torch's own function clips by the norm of all gradients together. `Minimax` has no counterpart in either library and is covered by its own tests; its `amsgrad` option was corrected with Adam's.

Largest relative difference, per case and dtype. The gradient columns are the larger of the input-gradient and parameter-gradient differences; `n/a` means the library has no such function, `none` that the case has no gradient to compare.

**Table 13. Accuracy: optimizer, largest relative difference per case and dtype**

| case | dtype | torch: output | torch: gradients | TensorFlow: output | TensorFlow: gradients | torch ~ TF | verdict |
|---|---|---|---|---|---|---|---|
| SGD plain | float64 | 3.3e-16 | none | 1.6e-08 | none | agree | agrees |
| SGD momentum 0.9 | float64 | 3.5e-16 | none | (convention) 1.6e-07 | none | differ | agrees |
| SGD momentum 0.9 dampening 0.3 | float64 | 1.1e-15 | none | n/a | n/a | n/a | agrees |
| SGD nesterov | float64 | 3.5e-16 | none | (convention) 1.8e-07 | none | differ | agrees |
| SGD weight decay | float64 | 2.2e-16 | none | n/a | n/a | n/a | agrees |
| SGD momentum and weight decay | float64 | 2.2e-16 | none | n/a | n/a | n/a | agrees |
| SGD maximize | float64 | 3.3e-16 | none | n/a | n/a | n/a | agrees |
| SGD momentum with gradient clipping by value | float64 | 1.4e-16 | none | n/a | n/a | n/a | agrees |
| SGD momentum with gradient clipping by norm | float64 | 3.3e-16 | none | n/a | n/a | n/a | agrees |
| Adagrad plain | float64 | 1.5e-16 | none | n/a | n/a | n/a | agrees |
| Adagrad lr_decay 0.1 | float64 | 5.6e-17 | none | n/a | n/a | n/a | agrees |
| Adagrad weight decay | float64 | 2.2e-16 | none | n/a | n/a | n/a | agrees |
| Adagrad initial accumulator 0.5 | float64 | 1.1e-16 | none | n/a | n/a | n/a | agrees |
| Adagrad maximize | float64 | 1.2e-16 | none | n/a | n/a | n/a | agrees |
| Adam plain | float64 | 2.8e-17 | none | (convention) 3.5e-07 | none | differ | agrees |
| Adam amsgrad | float64 | 2.8e-17 | none | (convention) 3.5e-07 | none | differ | agrees |
| Adam weight decay | float64 | 1.1e-16 | none | n/a | n/a | n/a | agrees |
| Adam beta1 0.5 beta2 0.9 | float64 | 5.6e-17 | none | 3.3e-09 | none | agree | agrees |
| Adam maximize | float64 | 2.8e-17 | none | n/a | n/a | n/a | agrees |
| Adam eps 1e-3 | float64 | 5.6e-17 | none | (convention) 1.7e-03 | none | differ | agrees |
| AdamW plain | float64 | 5.6e-17 | none | (convention) 5.1e-07 | none | differ | agrees |
| AdamW weight decay 0.1 | float64 | 1.1e-16 | none | (convention) 5.1e-07 | none | differ | agrees |
| AdamW amsgrad | float64 | 5.6e-17 | none | (convention) 5.1e-07 | none | differ | agrees |
| AdamW maximize | float64 | 2.8e-17 | none | n/a | n/a | n/a | agrees |
| Adam with gradient clipping by value | float64 | 0 | none | n/a | n/a | n/a | agrees |
| Adam with gradient clipping by norm | float64 | 5.6e-17 | none | n/a | n/a | n/a | agrees |
| NAdam plain | float64 | 1.9e-10 | none | (convention) 4.0e-03 | none | differ | agrees |
| NAdam weight decay | float64 | 1.9e-10 | none | n/a | n/a | n/a | agrees |
| NAdam decoupled weight decay | float64 | 1.9e-10 | none | n/a | n/a | n/a | agrees |
| NAdam momentum_decay 0.01 | float64 | 9.9e-11 | none | n/a | n/a | n/a | agrees |
| NAdam maximize | float64 | 1.9e-10 | none | n/a | n/a | n/a | agrees |
| RMSprop plain | float64 | 1.7e-16 | none | (convention) 3.3e-07 | none | differ | agrees |
| RMSprop momentum 0.5 | float64 | 1.1e-16 | none | (convention) 6.5e-07 | none | differ | agrees |
| RMSprop centered | float64 | 1.6e-16 | none | (convention) 3.4e-07 | none | differ | agrees |
| RMSprop centered with momentum | float64 | 1.1e-16 | none | (convention) 6.6e-07 | none | differ | agrees |
| RMSprop weight decay | float64 | 2.2e-16 | none | n/a | n/a | n/a | agrees |
| RMSprop alpha 0.9 | float64 | 2.8e-17 | none | 9.8e-09 | none | agree | agrees |
| RMSprop maximize | float64 | 1.1e-16 | none | n/a | n/a | n/a | agrees |
| SGD plain | float32 | 1.3e-07 | none | 0 | none | agree | agrees |
| SGD momentum 0.9 | float32 | 2.0e-07 | none | 2.2e-07 | none | agree | agrees |
| SGD momentum 0.9 dampening 0.3 | float32 | 4.5e-07 | none | n/a | n/a | n/a | agrees |
| SGD nesterov | float32 | 2.2e-07 | none | 2.6e-07 | none | agree | agrees |
| SGD weight decay | float32 | 3.0e-07 | none | n/a | n/a | n/a | agrees |
| SGD momentum and weight decay | float32 | 1.2e-07 | none | n/a | n/a | n/a | agrees |
| SGD maximize | float32 | 1.2e-07 | none | n/a | n/a | n/a | agrees |
| SGD momentum with gradient clipping by value | float32 | 3.6e-07 | none | n/a | n/a | n/a | agrees |
| SGD momentum with gradient clipping by norm | float32 | 2.4e-07 | none | n/a | n/a | n/a | agrees |
| Adagrad plain | float32 | 1.2e-07 | none | n/a | n/a | n/a | agrees |
| Adagrad lr_decay 0.1 | float32 | 3.0e-08 | none | n/a | n/a | n/a | agrees |
| Adagrad weight decay | float32 | 6.0e-08 | none | n/a | n/a | n/a | agrees |
| Adagrad initial accumulator 0.5 | float32 | 8.1e-08 | none | n/a | n/a | n/a | agrees |
| Adagrad maximize | float32 | 6.0e-08 | none | n/a | n/a | n/a | agrees |
| Adam plain | float32 | 9.3e-08 | none | 4.5e-07 | none | agree | agrees |
| Adam amsgrad | float32 | 0 | none | 4.5e-07 | none | agree | agrees |
| Adam weight decay | float32 | 3.0e-08 | none | n/a | n/a | n/a | agrees |
| Adam beta1 0.5 beta2 0.9 | float32 | 3.0e-08 | none | 3.0e-08 | none | agree | agrees |
| Adam maximize | float32 | 9.4e-08 | none | n/a | n/a | n/a | agrees |
| Adam eps 1e-3 | float32 | 0 | none | (convention) 1.7e-03 | none | differ | agrees |
| AdamW plain | float32 | 4.2e-07 | none | 9.2e-07 | none | agree | agrees |
| AdamW weight decay 0.1 | float32 | 4.2e-07 | none | 9.2e-07 | none | agree | agrees |
| AdamW amsgrad | float32 | 4.2e-07 | none | 9.2e-07 | none | agree | agrees |
| AdamW maximize | float32 | 4.2e-07 | none | n/a | n/a | n/a | agrees |
| Adam with gradient clipping by value | float32 | 6.0e-08 | none | n/a | n/a | n/a | agrees |
| Adam with gradient clipping by norm | float32 | 3.0e-08 | none | n/a | n/a | n/a | agrees |
| NAdam plain | float32 | 3.6e-07 | none | (convention) 4.0e-03 | none | differ | agrees |
| NAdam weight decay | float32 | 3.7e-07 | none | n/a | n/a | n/a | agrees |
| NAdam decoupled weight decay | float32 | 3.6e-07 | none | n/a | n/a | n/a | agrees |
| NAdam momentum_decay 0.01 | float32 | 4.7e-07 | none | n/a | n/a | n/a | agrees |
| NAdam maximize | float32 | 3.6e-07 | none | n/a | n/a | n/a | agrees |
| RMSprop plain | float32 | 2.3e-07 | none | 4.5e-07 | none | agree | agrees |
| RMSprop momentum 0.5 | float32 | 3.6e-07 | none | 8.8e-07 | none | agree | agrees |
| RMSprop centered | float32 | 1.8e-07 | none | 4.3e-07 | none | agree | agrees |
| RMSprop centered with momentum | float32 | 4.8e-07 | none | 8.3e-07 | none | agree | agrees |
| RMSprop weight decay | float32 | 1.7e-07 | none | n/a | n/a | n/a | agrees |
| RMSprop alpha 0.9 | float32 | 1.8e-07 | none | 1.8e-07 | none | agree | agrees |
| RMSprop maximize | float32 | 1.8e-07 | none | n/a | n/a | n/a | agrees |
*SGD momentum 0.9, TensorFlow:* Keras holds the learning rate and the momentum constants as float32, so a float64 run differs by about 1e-7 from the first step (the torch ~ TF column shows the same).

*SGD nesterov, TensorFlow:* Keras holds the learning rate and the momentum constants as float32, so a float64 run differs by about 1e-7 from the first step (the torch ~ TF column shows the same).

*Adam plain, TensorFlow:* Keras applies epsilon to the bias-corrected-free second moment (epsilon-hat), torch and NodeK to the corrected one; the difference is of the order of epsilon times the gradient scale; Keras holds the learning rate and the momentum constants as float32, so a float64 run differs by about 1e-7 from the first step (the torch ~ TF column shows the same).

*Adam amsgrad, TensorFlow:* Keras applies epsilon to the bias-corrected-free second moment (epsilon-hat), torch and NodeK to the corrected one; the difference is of the order of epsilon times the gradient scale; Keras holds the learning rate and the momentum constants as float32, so a float64 run differs by about 1e-7 from the first step (the torch ~ TF column shows the same).

*Adam eps 1e-3, TensorFlow:* Keras applies epsilon to the bias-corrected-free second moment (epsilon-hat), torch and NodeK to the corrected one; the difference is of the order of epsilon times the gradient scale; Keras holds the learning rate and the momentum constants as float32, so a float64 run differs by about 1e-7 from the first step (the torch ~ TF column shows the same).

*AdamW plain, TensorFlow:* Keras applies epsilon to the bias-corrected-free second moment (epsilon-hat), torch and NodeK to the corrected one; the difference is of the order of epsilon times the gradient scale; Keras holds the learning rate and the momentum constants as float32, so a float64 run differs by about 1e-7 from the first step (the torch ~ TF column shows the same).

*AdamW weight decay 0.1, TensorFlow:* Keras applies epsilon to the bias-corrected-free second moment (epsilon-hat), torch and NodeK to the corrected one; the difference is of the order of epsilon times the gradient scale; Keras holds the learning rate and the momentum constants as float32, so a float64 run differs by about 1e-7 from the first step (the torch ~ TF column shows the same).

*AdamW amsgrad, TensorFlow:* Keras applies epsilon to the bias-corrected-free second moment (epsilon-hat), torch and NodeK to the corrected one; the difference is of the order of epsilon times the gradient scale; Keras holds the learning rate and the momentum constants as float32, so a float64 run differs by about 1e-7 from the first step (the torch ~ TF column shows the same).

*NAdam plain, TensorFlow:* Keras folds epsilon into the bias correction and starts its momentum schedule one step later than torch and NodeK; the two update rules differ from the first step; Keras holds the learning rate and the momentum constants as float32, so a float64 run differs by about 1e-7 from the first step (the torch ~ TF column shows the same).

*RMSprop plain, TensorFlow:* Keras and torch place epsilon differently around the square root of the running average; the difference shows only while the averages are small; Keras holds the learning rate and the momentum constants as float32, so a float64 run differs by about 1e-7 from the first step (the torch ~ TF column shows the same).

*RMSprop momentum 0.5, TensorFlow:* Keras and torch place epsilon differently around the square root of the running average; the difference shows only while the averages are small; Keras holds the learning rate and the momentum constants as float32, so a float64 run differs by about 1e-7 from the first step (the torch ~ TF column shows the same).

*RMSprop centered, TensorFlow:* Keras and torch place epsilon differently around the square root of the running average; the difference shows only while the averages are small; Keras holds the learning rate and the momentum constants as float32, so a float64 run differs by about 1e-7 from the first step (the torch ~ TF column shows the same).

*RMSprop centered with momentum, TensorFlow:* Keras and torch place epsilon differently around the square root of the running average; the difference shows only while the averages are small; Keras holds the learning rate and the momentum constants as float32, so a float64 run differs by about 1e-7 from the first step (the torch ~ TF column shows the same).


### Spatial functions

The functions that work on images are checked one case at a time against torch's: each case compares the value and the gradient with respect to every input, in the dtype it names, on the CPU. Table 14 counts agreeing cases, not differences; a case agrees at the tolerance of its dtype. The program is [`run_parity.py`](../../PlussAI/NodeK/parity/run_parity.py).

**Table 14. Accuracy: spatial functions against torch, agreeing cases**

| function | what the cases vary | cases | agree with torch |
|---|---|---|---|
| `interpolate` | nearest, nearest-exact, bilinear and bicubic resizing, with and without `align_corners` and `antialias`; up, down and mixed sizes; float32, float64 and uint8 | 270 | 270 / 270 |
| `pad` | constant, reflect, replicate and circular padding, with positive and negative amounts | 60 | 60 / 60 |
| max pooling | kernels, strides, padding, dilation and ceil mode, with ties | 132 | 132 / 132 |
| average pooling | padding counted or not in the divisor, ceil mode, an explicit divisor, and TensorFlow's SAME padding | 164 | 164 / 164 |
| adaptive pooling | output sizes that do and do not divide the input | 78 | 78 / 78 |
| `conv2d`, value and input gradient | strides, padding, dilation, groups and SAME padding | 64 | 64 / 64 |
| `conv2d`, weight gradient | the same settings | 44 | 44 / 44 |
| `conv2d`, bias gradient | the same settings | 22 | 22 / 22 |
| `conv_transpose2d`, value and input gradient | strides, padding, output padding, dilation and groups | 32 | 32 / 32 |
| `conv_transpose2d`, weight gradient | the same settings | 32 | 32 / 32 |
| `group_norm` | 1, several and every channel as the group count, on 2-, 3- and 4-dimensional inputs | 19 | 19 / 19 |
| `batch_norm`, training | batch statistics | 8 | 8 / 8 |
| `batch_norm`, evaluation | stored running statistics | 8 | 8 / 8 |
| `grid_sample` | bilinear and nearest sampling, zeros and border padding, `align_corners` | 64 | 64 / 64 |
| `grid_sample`, gradient with respect to the sampling points | bilinear sampling, zeros and border padding, `align_corners` | 32 | 32 / 32 |

In all, 1029 of 1029 cases agree.

### Metal (MPS)

The module, loss and optimizer cases of the tables above are run again with NodeK's modules, inputs and parameters on the Metal (MPS) GPU (mps) and compared with the same torch results computed on the CPU. Metal has no 64-bit floating point, so only the float32 cases are run. The runner records the device each result was computed on and a case that ran anywhere else does not count. The same tolerance as on the CPU is used (1e-4 relative for float32), which a GPU meets because the sums it forms differ from the CPU's only in the last few digits. Table 15 counts the cases and Table 16 the image functions.

**Table 15. Accuracy: NodeK on Metal (MPS) against torch on the CPU, by family**

| family | comparisons | agree with torch | worst difference |
|---|---|---|---|
| activation | 42 | 42 / 42 | 2.7e-07 |
| loss | 50 | 50 / 50 | 1.3e-06 |
| normalization | 16 | 16 / 16 | 1.4e-06 |
| layers | 7 | 7 / 7 | 0 |
| pooling | 25 | 25 / 25 | 1.2e-07 |
| convolution | 20 | 20 / 20 | 3.8e-06 |
| recurrent | 24 | 24 / 24 | 1.9e-06 |
| attention | 14 | 14 / 14 | 2.0e-06 |
| transformer | 30 | 30 / 30 | 5.3e-06 |
| optimizer | 38 | 38 / 38 | 4.8e-07 |

In all, 266 of 266 comparisons agree.

**Table 16. Accuracy: spatial functions on Metal (MPS) against torch on the CPU, agreeing cases**

| function | cases | agree with torch |
|---|---|---|
| `interpolate` | 180 | 180 / 180 |
| `pad` | 40 | 40 / 40 |
| max pooling | 66 | 66 / 66 |
| average pooling | 82 | 82 / 82 |
| adaptive pooling | 48 | 48 / 48 |
| `conv2d`, value and input gradient | 32 | 32 / 32 |
| `conv2d`, weight gradient | 22 | 22 / 22 |
| `conv2d`, bias gradient | 11 | 11 / 11 |
| `conv_transpose2d`, value and input gradient | 16 | 16 / 16 |
| `conv_transpose2d`, weight gradient | 16 | 16 / 16 |
| `group_norm` | 9 | 9 / 9 |
| `batch_norm`, training | 4 | 4 / 4 |
| `batch_norm`, evaluation | 4 | 4 / 4 |
| `grid_sample` | 32 | 32 / 32 |
| `grid_sample`, gradient with respect to the sampling points | 16 | 16 / 16 |

In all, 578 of 578 cases agree. The float64 cases are left out because Metal has no 64-bit floating point.

### CUDA

The module, loss and optimizer cases of the tables above are run again with NodeK's modules, inputs and parameters on the CUDA GPU (cuda, NVIDIA RTX PRO 6000 Blackwell) and compared with the same torch results computed on the CPU. Both the float32 and the float64 cases are run. The runner records the device each result was computed on and a case that ran anywhere else does not count. The same tolerance as on the CPU is used (1e-4 relative for float32), which a GPU meets because the sums it forms differ from the CPU's only in the last few digits. Table 17 counts the cases and Table 18 the image functions.

**Table 17. Accuracy: NodeK on CUDA against torch on the CPU, by family**

| family | comparisons | agree with torch | worst difference |
|---|---|---|---|
| activation | 84 | 84 / 84 | 2.4e-07 |
| loss | 100 | 100 / 100 | 1.7e-06 |
| normalization | 32 | 32 / 32 | 1.7e-06 |
| layers | 14 | 14 / 14 | 0 |
| pooling | 50 | 50 / 50 | 1.2e-07 |
| convolution | 40 | 40 / 40 | 2.4e-06 |
| recurrent | 48 | 48 / 48 | 1.6e-06 |
| attention | 28 | 28 / 28 | 3.0e-06 |
| transformer | 60 | 60 / 60 | 9.3e-06 |
| optimizer | 76 | 76 / 76 | 4.8e-07 |

In all, 532 of 532 comparisons agree.

**Table 18. Accuracy: spatial functions on CUDA against torch on the CPU, agreeing cases**

| function | cases | agree with torch | agree with torch, TF32 off |
|---|---|---|---|
| `interpolate` | 270 | 270 / 270 | 270 / 270 |
| `pad` | 60 | 60 / 60 | 60 / 60 |
| max pooling | 132 | 132 / 132 | 132 / 132 |
| average pooling | 164 | 164 / 164 | 164 / 164 |
| adaptive pooling | 78 | 78 / 78 | 78 / 78 |
| `conv2d`, value and input gradient | 64 | 62 / 64 | 64 / 64 |
| `conv2d`, weight gradient | 44 | 42 / 44 | 44 / 44 |
| `conv2d`, bias gradient | 22 | 22 / 22 | 22 / 22 |
| `conv_transpose2d`, value and input gradient | 32 | 32 / 32 | 32 / 32 |
| `conv_transpose2d`, weight gradient | 32 | 32 / 32 | 32 / 32 |
| `group_norm` | 19 | 19 / 19 | 19 / 19 |
| `batch_norm`, training | 8 | 8 / 8 | 8 / 8 |
| `batch_norm`, evaluation | 8 | 8 / 8 | 8 / 8 |
| `grid_sample` | 64 | 64 / 64 | 64 / 64 |
| `grid_sample`, gradient with respect to the sampling points | 32 | 32 / 32 | 32 / 32 |

In all, 1025 of 1029 cases agree. With TF32 matrix arithmetic switched off (`PLUSS_CUDA_ALLOW_TF32=0`) 1029 of 1029 agree: the float32 convolutions run on tensor cores in TF32 by default, as torch's do, which keeps about 10 bits of each product and shows as a relative difference of 1e-3 in the weight gradient of a convolution that sums 7840 terms. The float64 cases are left out because Metal has no 64-bit floating point.

## Performance

Tables in this part say how long a call takes, not whether it is right. These tables were measured on an Apple laptop; the same calls on a Linux cluster node (used by that run alone, and with no CPU BLAS linked in that build) are in Tables 3 to 5 of [SPEED_BENCHMARKS.md](SPEED_BENCHMARKS.md#on-a-cluster-node-linux-x86-64). The numbers are medians on one machine on the day they were taken (float32, CPU, every library at its own default number of threads, TensorFlow's GPU hidden); they are not a claim about any other machine. The full method, the Ice training timings and what was changed because of them are in [SPEED_BENCHMARKS.md](SPEED_BENCHMARKS.md). Table 19 has the timings.

**Table 19. Performance: time of one forward and backward call, in milliseconds**

| work | NodeK build (ms) | NodeK (ms) | torch (ms) | TensorFlow (ms) | torch / NodeK | TensorFlow / NodeK |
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

A ratio above 1 means NodeK took less time. *Build* is the time NodeK spends creating the layer and loading the given weights in each call; it is measured on the same call with the inputs cut to one row and is already subtracted from the NodeK column, because torch and TensorFlow are timed on tensors they already hold.
