# Ice against NodeK, torchvision and the reference loops

Ice is the layer of `pluss::ai::ice` that trains and runs models: `Model::learn`, the `Coach`, callbacks, checkpoints, and a
set of ready-made models. It is built on NodeK (the modules, losses and optimizers of `pluss::ai::nn`) and, for its image models, on
the ops of NodeV. This report asks whether Ice does what its options say and nothing else: **does a run through Ice end with
the same weights as the same run written out by hand with NodeK, and does an Ice model compute what the reference
implementation of that model computes?**

Companion reports: [NodeK against torch and TensorFlow](NODEK_PARITY.md), which establishes that the NodeK pieces Ice uses
(losses, optimizers) agree with torch and TensorFlow; [lymph against classic](LYMPH_REPORT.md), the same question one level up.

## How a case is checked

| part | how |
|---|---|
| Training | Two copies of the same model start from the same weights (float64, CPU). One is trained with `Model::learn`. The other is trained by a loop written in the test with NodeK only: it builds the batches, computes the loss, adds the penalties, divides by the accumulation window, calls the NodeK optimizer, and applies the early stopping rule. The weights, the training loss of every epoch and the validation loss of every epoch must agree to 1e-11. |
| Resuming | A run of N epochs is compared with a run of 3 epochs that is stopped, then resumed from its checkpoint for the rest. The weights must agree to 1e-11 and the resumed run must train exactly the remaining epochs. |
| Models | The reference model is built with torchvision, given random weights (batch-norm statistics included) and run in float64. Its weights are written to a `.safetensors` file under the names Ice uses, loaded into the Ice model (every parameter and buffer must be found with the right shape), and the same input is run in evaluation mode. The output and the output of every stage must agree to 1e-9 (relative to `max(abs(reference), 1)`). |

The test is [`ice_nodek_equivalence_test.cpp`](../../PlussAI/test/ice_nodek_equivalence_test.cpp); the model comparison is
[`model_parity.py`](../../PlussAI/Ice/parity/model_parity.py) with its runner [`runner.cpp`](../../PlussAI/Ice/parity/runner.cpp).
Measured on one machine (Apple silicon, CPU), against torch 2.13 and torchvision 0.21.


## Accuracy

Tables in this part say whether Ice returns the same numbers as its reference. Each number is a difference, so smaller is better. Table 1 counts the comparisons of each kind and Table 2 lists what the audit found and fixed. Training is in Table 3, resuming in Table 4, the image models in Table 5, the U-Net in Table 6, and the transformer blocks, TextJudge, forecaster and agent in Table 7, Table 8, Table 9 and Table 11, and standardization, early stopping and save/load in Table 10. The whole temporal fusion transformer is judged on its results in Table 22 and Table 23. With Ice on a GPU, on Metal: the Outline cases in Table 12 and the transformer in Table 24 and Table 25; the image, text, forecaster and agent models in Table 14, Table 15, Table 16, Table 17; on CUDA: the Outline cases in Table 13 and the transformer in Table 26 and Table 27; the image, text, forecaster and agent models in Table 18, Table 19, Table 20, Table 21.

### Summary

**Table 1. Accuracy: agreement of every Ice comparison, by kind**

| what | cases | agree |
|---|---|---|
| Training against the hand-written NodeK loop | 35 | 35 / 35 |
| Resuming from a checkpoint against the uninterrupted run | 8 | 8 / 8 |
| Image models against torchvision | 9 | 9 / 9 |
| U-Net against the Pytorch-UNet layout written in torch | 3 | 3 / 3 |
| Temporal fusion transformer blocks against pytorch-forecasting | 9 | 9 / 9 |
| TextJudge against torch | 5 | 5 / 5 |
| Autoregressive forecaster against a hand-written torch forecaster | 5 | 5 / 5 |
| Standardization, early stopping and save/load against a torch loop | 7 | 7 / 7 |
| Action-value agent against a hand-written dueling double-Q step | 8 | 8 / 8 |

### What the audit found and fixed

**Table 2. Accuracy: differences found and fixed**

| # | where | what differed | resolution |
|---|---|---|---|
| 1 | `Coach::learn` with `accumulation_steps` > 1 | When the number of batches in an epoch was not a multiple of `accumulation_steps`, the batches of the last, shorter window after the first were divided by the number of batches left in the epoch instead of by the size of the window. With 5 batches and `accumulation_steps` 3 the last two batches were weighted 1/2 and 1 instead of 1/2 and 1/2. | Every window is the average of its own batches. Covered by "accumulation 3, 4, 5, 7". |
| 2 | `TensorSource`, `DataSetSource` with `shuffle` | The rows were shuffled once, so every epoch visited them in the same order. `loader::DataLoader` (and the usual convention) reshuffles each epoch. | Epoch `e` is shuffled with `seed + e`, in both sources. Covered by "shuffle, 4 epochs" and the resume cases. |
| 3 | `val_loss` and `assess` with `l1_penalty` / `l2_penalty` | The penalties on the weights were added to the validation loss during training, but not to the loss `assess` reports, so the same model on the same data had two different "losses". The early-stopping monitor also saw the penalty. | The penalties belong to the training objective only; validation and test losses are the loss alone. Covered by "validation loss with penalties". |

The optimizers and losses Ice calls are the NodeK ones; the differences found in them (SGD dampening on the first step, `amsgrad`, the leaky-ReLU gradient at 0, cross-entropy label smoothing with class weights) are in the table of [the NodeK report](NODEK_PARITY.md).

### Training against the hand-written NodeK loop

Each row is one run of 3 to 12 epochs on 23 rows (batches of 5, so the last batch is short) with a small two-layer network. The columns are the largest absolute difference over all weights, over the training loss of every epoch, and over the validation loss of every epoch.

**Table 3. Accuracy: Ice training against the hand-written NodeK loop, largest absolute difference**

| case | weights | training loss | validation loss | verdict |
|---|---|---|---|---|
| Adam MSE | 0 | 0 | none | agrees |
| AdamW MSE | 0 | 0 | none | agrees |
| SGD MSE | 0 | 0 | none | agrees |
| RMSProp MSE | 0 | 0 | none | agrees |
| Adagrad MSE | 0 | 0 | none | agrees |
| NAdam MSE | 0 | 0 | none | agrees |
| BCEWithLogits | 0 | 0 | none | agrees |
| CrossEntropy | 0 | 0 | none | agrees |
| accumulation 2 | 0 | 0 | none | agrees |
| accumulation 2 Adam | 0 | 0 | none | agrees |
| accumulation 3 | 0 | 0 | none | agrees |
| accumulation 3 Adam | 0 | 0 | none | agrees |
| accumulation 4 | 0 | 0 | none | agrees |
| accumulation 4 Adam | 0 | 0 | none | agrees |
| accumulation 5 | 0 | 0 | none | agrees |
| accumulation 5 Adam | 0 | 0 | none | agrees |
| accumulation 7 | 0 | 0 | none | agrees |
| accumulation 7 Adam | 0 | 0 | none | agrees |
| shuffle, 4 epochs | 0 | 0 | none | agrees |
| shuffle with accumulation 2 | 0 | 0 | none | agrees |
| weight decay with Adam | 0 | 0 | none | agrees |
| weight decay with AdamW | 0 | 0 | none | agrees |
| weight decay with SGD | 0 | 0 | none | agrees |
| weight decay with RMSProp | 0 | 0 | none | agrees |
| weight decay with Adagrad | 0 | 0 | none | agrees |
| weight decay with NAdam | 0 | 0 | none | agrees |
| NAdam decoupled weight decay | 0 | 0 | none | agrees |
| L1 and L2 penalties | 0 | 0 | none | agrees |
| L2 penalty with SGD and accumulation 2 | 0 | 0 | none | agrees |
| clipping by value | 0 | 0 | none | agrees |
| clipping by norm | 0 | 0 | none | agrees |
| label smoothing | 0 | 0 | none | agrees |
| validation loss with penalties | 0 | 0 | 0 | agrees |
| restore best weights | 0 | 0 | 0 | agrees |
| early stopping | 0 | 0 | 0 | agrees |

### Resuming from a checkpoint

**Table 4. Accuracy: resumed run against the uninterrupted run, largest absolute difference**

| case | weights after the resumed run | verdict |
|---|---|---|
| resume with Adam, shuffle and accumulation 2 | 0 | agrees |
| resume with AdamW, shuffle and accumulation 2 | 0 | agrees |
| resume with SGD, shuffle and accumulation 2 | 0 | agrees |
| resume with RMSProp, shuffle and accumulation 2 | 0 | agrees |
| resume with Adagrad, shuffle and accumulation 2 | 0 | agrees |
| resume with NAdam, shuffle and accumulation 2 | 1.4e-12 | agrees |
| resume with validation and restore best weights | 0 | agrees |
| resume with early stopping | 0 | agrees |

### Image models against torchvision

**Table 5. Accuracy: image models against torchvision, largest difference**

| model | output | every stage | verdict |
|---|---|---|---|
| ResNet-18 classes=10 channels=3 input=64x64 | 1.2e-14 | 5.3e-12 | agrees |
| ResNet-18 classes=7 channels=1 input=48x48 | 8.9e-15 | 1.6e-12 | agrees |
| ResNet-34 classes=10 channels=3 input=64x64 | 1.2e-13 | 5.0e-12 | agrees |
| ResNet-34 classes=7 channels=1 input=48x48 | 8.0e-15 | 1.4e-11 | agrees |
| ResNet-50 classes=10 channels=3 input=64x64 | 1.5e-13 | 2.2e-11 | agrees |
| ResNet-50 classes=7 channels=1 input=48x48 | 8.2e-14 | 1.7e-10 | agrees |
| ViT layers=2 width=16 heads=2 patch=8 image=32 | 5.0e-16 | 1.9e-15 | agrees |
| ViT layers=3 width=24 heads=4 patch=4 image=16 | 2.2e-16 | 2.0e-15 | agrees |
| ViT layers=1 width=8 heads=1 patch=16 image=32 | 1.7e-16 | 1.2e-15 | agrees |

### U-Net

`ice::models::UNet` has no counterpart in torch or torchvision, so the oracle is the widely used Pytorch-UNet layout written out in torch: two 3x3 convolutions (no bias) each followed by batch norm and ReLU at every level, 2x2 max-pooling down, a 2x2 stride-2 transposed convolution up, the skipped feature map concatenated in front of the upsampled one, and a 1x1 convolution at the end. The weights are copied by name, evaluation mode, float64, input 2 x channels x size x size.

**Table 6. Accuracy: U-Net against the Pytorch-UNet layout in torch, largest difference**

| model | output | verdict |
|---|---|---|
| UNet classes=2 channels=3 width=8 depth=2 input=32x32 | 1.9e-16 | agrees |
| UNet classes=5 channels=1 width=4 depth=3 input=32x32 | 1.1e-16 | agrees |
| UNet classes=3 channels=3 width=6 depth=1 input=24x24 | 1.1e-16 | agrees |

### Temporal fusion transformer blocks against pytorch-forecasting

The gated residual network, the gated add-and-norm block and the quantile loss, in float64. pytorch-forecasting's quantile loss is twice the pinball loss, so its value is halved before comparing.

**Table 7. Accuracy: Temporal fusion transformer blocks against pytorch-forecasting, largest difference**

| case | largest difference | verdict |
|---|---|---|
| gated residual network width=4 hidden=8 context=0 | 6.1e-16 | agrees |
| gated residual network width=6 hidden=6 context=0 | 4.4e-16 | agrees |
| gated residual network width=5 hidden=12 context=3 | 1.7e-16 | agrees |
| gated residual network width=8 hidden=4 context=8 | 1.9e-16 | agrees |
| gated add-and-norm width=4 | 4.4e-16 | agrees |
| gated add-and-norm width=16 | 2.6e-16 | agrees |
| quantile loss quantiles=[0.1, 0.5, 0.9] (pytorch-forecasting's is twice the pinball loss) | 0 | agrees |
| quantile loss quantiles=[0.02, 0.25, 0.5, 0.75, 0.98] (pytorch-forecasting's is twice the pinball loss) | 0 | agrees |
| quantile loss quantiles=[0.5] (pytorch-forecasting's is twice the pinball loss) | 0 | agrees |


### TextJudge against torch

A bag of word embeddings (mean of each document's rows), a linear layer, cross-entropy and Adam on the whole data set, trained for K steps from the same starting weights; float32 training, so the tolerance is 2e-5.

**Table 8. Accuracy: TextJudge against torch, largest difference**

| case | largest difference | verdict |
|---|---|---|
| 2 labels, width 4, 12 documents, 1 steps at 0.01 | 7.2e-09 | agrees |
| 2 labels, width 8, 30 documents, 20 steps at 0.01 | 8.0e-07 | agrees |
| 3 labels, width 6, 25 documents, 10 steps at 0.05 | 1.7e-07 | agrees |
| 4 labels, width 16, 40 documents, 30 steps at 0.003 | 1.0e-06 | agrees |
| 3 labels, width 5, 9 documents, 50 steps at 0.02 | 1.1e-06 | agrees |


### Autoregressive forecaster against a hand-written recurrent forecaster in torch

An LSTM over the encoder window (step features and the previous target), a linear adapter for the decoder step, a linear head giving a mean and a scale (softplus plus 1e-4), Gaussian negative log-likelihood, Adam. Compared: the free-running forecast and its loss at the starting weights, then the weights and the forecast after training with the true previous target fed back (teacher forcing). The torch LSTM has two biases; the second is frozen at zero because NodeK keeps one.

**Table 9. Accuracy: Autoregressive forecaster against a hand-written recurrent forecaster in torch, largest difference**

| case | largest difference | verdict |
|---|---|---|
| encoder 5 x 2, decoder 3 x 2, hidden 6 x 1, 1 epochs of batch 12 | 6.0e-08 | agrees |
| encoder 5 x 2, decoder 3 x 2, hidden 6 x 1, 5 epochs of batch 4 | 1.2e-07 | agrees |
| encoder 8 x 3, decoder 4 x 1, hidden 8 x 2, 4 epochs of batch 7 | 6.0e-08 | agrees |
| encoder 4 x 1, decoder 1 x 3, hidden 5 x 1, 6 epochs of batch 6 | 8.9e-08 | agrees |
| encoder 3 x 2, decoder 6 x 2, hidden 10 x 2, 3 epochs of batch 5 | 1.2e-07 | agrees |


### Standardization, early stopping and save/load against a torch loop

A two-layer network (`Outline`) trained with mean squared error and Adam from the same starting weights. DataFrame cases train with `standardize = true`; the reference standardizes with the column means and the population standard deviation. Split cases stop early on the validation loss (patience, minimum improvement, last or best weights). In every case a freshly built model loads the saved file and must predict exactly what the trained one did.

**Table 10. Accuracy: Standardization, early stopping and save/load against a torch loop, largest difference**

| case | largest difference | verdict |
|---|---|---|
| DataFrame standardization, 20 rows x 3 columns of scale 1, 4 epochs of batch 6 | 1.2e-07 | agrees |
| DataFrame standardization, 30 rows x 4 columns of scale 100, 3 epochs of batch 8 | 2.4e-07 | agrees |
| DataFrame standardization, 17 rows x 2 columns of scale 0.01, 5 epochs of batch 5 | 9.6e-08 | agrees |
| early stopping, patience 3, min delta 1e-06, last weights kept, 12 training and 40 validation rows | 3.0e-07 | agrees |
| early stopping, patience 3, min delta 1e-06, best weights restored, 12 training and 40 validation rows | 6.0e-08 | agrees |
| early stopping, patience 5, min delta 0.01, best weights restored, 14 training and 30 validation rows | 1.2e-07 | agrees |
| early stopping, patience 2, min delta 0, last weights kept, 10 training and 25 validation rows | 4.8e-07 | agrees |


### Action-value agent against a hand-written dueling double-Q step

Dueling network, double-estimate target, target network copied every few updates, Huber or squared loss, Adam; both networks compared after training. Note that Ice holds out 10% of the rows for validation by default (`validation.split_ratio`); the comparison sets it to 0.

**Table 11. Accuracy: Action-value agent against a hand-written dueling double-Q step, largest difference**

| case | largest difference | verdict |
|---|---|---|
| obs 4, 3 actions, hidden 8 x 2, discount 0.99, double=1, sync 1000, 1 epochs of batch 40, squared loss | 1.5e-08 | agrees |
| obs 4, 3 actions, hidden 8 x 2, discount 0.99, double=1, sync 1000, 1 epochs of batch 40, Huber loss | 1.5e-08 | agrees |
| obs 4, 3 actions, hidden 8 x 1, discount 0.99, double=1, sync 1000, 2 epochs of batch 40, squared loss | 1.5e-08 | agrees |
| obs 4, 3 actions, hidden 8 x 2, discount 0.99, double=1, sync 4, 3 epochs of batch 8, Huber loss | 6.0e-08 | agrees |
| obs 5, 2 actions, hidden 6 x 1, discount 0.9, double=0, sync 3, 4 epochs of batch 7, Huber loss | 6.0e-08 | agrees |
| obs 3, 4 actions, hidden 10 x 3, discount 0.95, double=1, sync 1, 2 epochs of batch 10, squared loss | 3.0e-08 | agrees |
| obs 6, 5 actions, hidden 12 x 2, discount 0.8, double=0, sync 50, 3 epochs of batch 16, squared loss | 1.3e-07 | agrees |
| obs 4, 3 actions, hidden 8 x 2, discount 0.99, double=1, sync 2, 6 epochs of batch 5, Huber loss | 3.0e-08 | agrees |


### Standardization, early stopping and save/load, on the Metal GPU

The cases of Table 10 with Ice training and predicting on the Metal GPU, against the same torch loop on the CPU. A GPU adds in another order, so the tolerance is 5e-4 instead of 5e-5, and the reloaded model (built on the CPU) may differ from the trained one by up to 1e-6; the number of epochs and the validation-loss sequence must still be the reference's.

**Table 12. Accuracy: standardization, early stopping and save/load on the Metal GPU, largest difference**

| case | largest difference | verdict |
|---|---|---|
| DataFrame standardization, 20 rows x 3 columns of scale 1, 4 epochs of batch 6 | 1.3e-07 | agrees |
| DataFrame standardization, 30 rows x 4 columns of scale 100, 3 epochs of batch 8 | 2.4e-07 | agrees |
| DataFrame standardization, 17 rows x 2 columns of scale 0.01, 5 epochs of batch 5 | 9.6e-08 | agrees |
| early stopping, patience 3, min delta 1e-06, last weights kept, 12 training and 40 validation rows | 2.4e-07 | agrees |
| early stopping, patience 3, min delta 1e-06, best weights restored, 12 training and 40 validation rows | 2.4e-07 | agrees |
| early stopping, patience 5, min delta 0.01, best weights restored, 14 training and 30 validation rows | 1.8e-07 | agrees |
| early stopping, patience 2, min delta 0, last weights kept, 10 training and 25 validation rows | 4.8e-07 | agrees |

### Standardization, early stopping and save/load, on the CUDA GPU (NVIDIA RTX PRO 6000 Blackwell)

The cases of Table 10 with Ice training and predicting on the CUDA GPU (NVIDIA RTX PRO 6000 Blackwell), against the same torch loop on the CPU. A GPU adds in another order, so the tolerance is 5e-4 instead of 5e-5, and the reloaded model (built on the CPU) may differ from the trained one by up to 1e-6; the number of epochs and the validation-loss sequence must still be the reference's.

**Table 13. Accuracy: standardization, early stopping and save/load on the CUDA GPU (NVIDIA RTX PRO 6000 Blackwell), largest difference**

| case | largest difference | verdict |
|---|---|---|
| DataFrame standardization, 20 rows x 3 columns of scale 1, 4 epochs of batch 6 | 1.2e-07 | agrees |
| DataFrame standardization, 30 rows x 4 columns of scale 100, 3 epochs of batch 8 | 2.4e-07 | agrees |
| DataFrame standardization, 17 rows x 2 columns of scale 0.01, 5 epochs of batch 5 | 9.6e-08 | agrees |
| early stopping, patience 3, min delta 1e-06, last weights kept, 12 training and 40 validation rows | 3.6e-07 | agrees |
| early stopping, patience 3, min delta 1e-06, best weights restored, 12 training and 40 validation rows | 1.2e-07 | agrees |
| early stopping, patience 5, min delta 0.01, best weights restored, 14 training and 30 validation rows | 1.8e-07 | agrees |
| early stopping, patience 2, min delta 0, last weights kept, 10 training and 25 validation rows | 4.8e-07 | agrees |

### Image, text, forecaster and agent models, on the Metal GPU

Every row runs Ice on the Metal GPU (the run is rejected unless the result lives there) and compares with the same reference as the CPU tables.

Image models (ResNet, ViT, U-Net): float32 on the GPU against the float64 torchvision / Pytorch-UNet reference on the CPU; the tolerance is 1e-3 of the largest value of the output, because float32 keeps its digits relative to the size of the activations, which random weights make large.

**Table 14. Accuracy: Image models (ResNet, ViT, U-Net) on the Metal GPU, largest difference**

| case | largest difference | verdict |
|---|---|---|
| ResNet-18 classes=10 channels=3 input=64x64 | 1.4e-06 | agrees |
| ResNet-18 classes=7 channels=1 input=48x48 | 2.0e-06 | agrees |
| ResNet-34 classes=10 channels=3 input=64x64 | 3.1e-06 | agrees |
| ResNet-34 classes=7 channels=1 input=48x48 | 2.2e-06 | agrees |
| ResNet-50 classes=10 channels=3 input=64x64 | 2.2e-06 | agrees |
| ResNet-50 classes=7 channels=1 input=48x48 | 1.9e-06 | agrees |
| ViT layers=2 width=16 heads=2 patch=8 image=32 | 4.4e-07 | agrees |
| ViT layers=3 width=24 heads=4 patch=4 image=16 | 3.0e-07 | agrees |
| ViT layers=1 width=8 heads=1 patch=16 image=32 | 5.9e-07 | agrees |
| UNet classes=2 channels=3 width=8 depth=2 input=32x32 | 7.0e-08 | agrees |
| UNet classes=5 channels=1 width=4 depth=3 input=32x32 | 6.1e-08 | agrees |
| UNet classes=3 channels=3 width=6 depth=1 input=24x24 | 2.3e-08 | agrees |

TextJudge: the cases of Table 8, trained on the GPU, against the same torch loop on the CPU, tolerance 2e-4 instead of 2e-5.

**Table 15. Accuracy: TextJudge on the Metal GPU, largest difference**

| case | largest difference | verdict |
|---|---|---|
| 2 labels, width 4, 12 documents, 1 steps at 0.01 | 7.2e-09 | agrees |
| 2 labels, width 8, 30 documents, 20 steps at 0.01 | 8.0e-07 | agrees |
| 3 labels, width 6, 25 documents, 10 steps at 0.05 | 1.7e-07 | agrees |
| 4 labels, width 16, 40 documents, 30 steps at 0.003 | 1.0e-06 | agrees |
| 3 labels, width 5, 9 documents, 50 steps at 0.02 | 1.1e-06 | agrees |

Autoregressive forecaster: the cases of Table 9, trained and forecasting on the GPU, tolerance 5e-4 instead of 5e-5.

**Table 16. Accuracy: Autoregressive forecaster on the Metal GPU, largest difference**

| case | largest difference | verdict |
|---|---|---|
| encoder 5 x 2, decoder 3 x 2, hidden 6 x 1, 1 epochs of batch 12 | 4.8e-07 | agrees |
| encoder 5 x 2, decoder 3 x 2, hidden 6 x 1, 5 epochs of batch 4 | 1.8e-07 | agrees |
| encoder 8 x 3, decoder 4 x 1, hidden 8 x 2, 4 epochs of batch 7 | 7.2e-07 | agrees |
| encoder 4 x 1, decoder 1 x 3, hidden 5 x 1, 6 epochs of batch 6 | 1.8e-07 | agrees |
| encoder 3 x 2, decoder 6 x 2, hidden 10 x 2, 3 epochs of batch 5 | 3.3e-07 | agrees |

Action-value agent: the cases of Table 11, trained on the GPU, tolerance 5e-4 instead of 5e-5.

**Table 17. Accuracy: Action-value agent on the Metal GPU, largest difference**

| case | largest difference | verdict |
|---|---|---|
| obs 4, 3 actions, hidden 8 x 2, discount 0.99, double=1, sync 1000, 1 epochs of batch 40, squared loss | 1.5e-08 | agrees |
| obs 4, 3 actions, hidden 8 x 2, discount 0.99, double=1, sync 1000, 1 epochs of batch 40, Huber loss | 1.5e-08 | agrees |
| obs 4, 3 actions, hidden 8 x 1, discount 0.99, double=1, sync 1000, 2 epochs of batch 40, squared loss | 6.0e-08 | agrees |
| obs 4, 3 actions, hidden 8 x 2, discount 0.99, double=1, sync 4, 3 epochs of batch 8, Huber loss | 6.0e-08 | agrees |
| obs 5, 2 actions, hidden 6 x 1, discount 0.9, double=0, sync 3, 4 epochs of batch 7, Huber loss | 3.0e-08 | agrees |
| obs 3, 4 actions, hidden 10 x 3, discount 0.95, double=1, sync 1, 2 epochs of batch 10, squared loss | 3.0e-08 | agrees |
| obs 6, 5 actions, hidden 12 x 2, discount 0.8, double=0, sync 50, 3 epochs of batch 16, squared loss | 8.9e-08 | agrees |
| obs 4, 3 actions, hidden 8 x 2, discount 0.99, double=1, sync 2, 6 epochs of batch 5, Huber loss | 3.0e-08 | agrees |

### Image, text, forecaster and agent models, on the CUDA GPU (NVIDIA RTX PRO 6000 Blackwell)

Every row runs Ice on the CUDA GPU (NVIDIA RTX PRO 6000 Blackwell) (the run is rejected unless the result lives there) and compares with the same reference as the CPU tables.

Image models (ResNet, ViT, U-Net): float32 on the GPU against the float64 torchvision / Pytorch-UNet reference on the CPU; the tolerance is 1e-3 of the largest value of the output, because float32 keeps its digits relative to the size of the activations, which random weights make large. CUDA runs float32 convolutions in TF32 by default, as torch does; with that default the six ResNets differ by 5e-4 to 1.7e-3 (the ViTs and U-Nets stay within 1e-6), so this table is run with TF32 off (`PLUSS_CUDA_ALLOW_TF32=0`).

**Table 18. Accuracy: Image models (ResNet, ViT, U-Net) on the CUDA GPU (NVIDIA RTX PRO 6000 Blackwell), largest difference**

| case | largest difference | verdict |
|---|---|---|
| ResNet-18 classes=10 channels=3 input=64x64 | 1.6e-06 | agrees |
| ResNet-18 classes=7 channels=1 input=48x48 | 1.8e-06 | agrees |
| ResNet-34 classes=10 channels=3 input=64x64 | 3.6e-06 | agrees |
| ResNet-34 classes=7 channels=1 input=48x48 | 2.6e-06 | agrees |
| ResNet-50 classes=10 channels=3 input=64x64 | 2.3e-06 | agrees |
| ResNet-50 classes=7 channels=1 input=48x48 | 2.2e-06 | agrees |
| ViT layers=2 width=16 heads=2 patch=8 image=32 | 2.7e-07 | agrees |
| ViT layers=3 width=24 heads=4 patch=4 image=16 | 2.9e-07 | agrees |
| ViT layers=1 width=8 heads=1 patch=16 image=32 | 1.5e-06 | agrees |
| UNet classes=2 channels=3 width=8 depth=2 input=32x32 | 9.4e-08 | agrees |
| UNet classes=5 channels=1 width=4 depth=3 input=32x32 | 6.6e-08 | agrees |
| UNet classes=3 channels=3 width=6 depth=1 input=24x24 | 4.2e-08 | agrees |

TextJudge: the cases of Table 8, trained on the GPU, against the same torch loop on the CPU, tolerance 2e-4 instead of 2e-5.

**Table 19. Accuracy: TextJudge on the CUDA GPU (NVIDIA RTX PRO 6000 Blackwell), largest difference**

| case | largest difference | verdict |
|---|---|---|
| 2 labels, width 4, 12 documents, 1 steps at 0.01 | 7.2e-09 | agrees |
| 2 labels, width 8, 30 documents, 20 steps at 0.01 | 1.2e-06 | agrees |
| 3 labels, width 6, 25 documents, 10 steps at 0.05 | 2.6e-07 | agrees |
| 4 labels, width 16, 40 documents, 30 steps at 0.003 | 4.7e-07 | agrees |
| 3 labels, width 5, 9 documents, 50 steps at 0.02 | 1.6e-06 | agrees |

Autoregressive forecaster: the cases of Table 9, trained and forecasting on the GPU, tolerance 5e-4 instead of 5e-5.

**Table 20. Accuracy: Autoregressive forecaster on the CUDA GPU (NVIDIA RTX PRO 6000 Blackwell), largest difference**

| case | largest difference | verdict |
|---|---|---|
| encoder 5 x 2, decoder 3 x 2, hidden 6 x 1, 1 epochs of batch 12 | 6.0e-08 | agrees |
| encoder 5 x 2, decoder 3 x 2, hidden 6 x 1, 5 epochs of batch 4 | 7.5e-08 | agrees |
| encoder 8 x 3, decoder 4 x 1, hidden 8 x 2, 4 epochs of batch 7 | 2.4e-07 | agrees |
| encoder 4 x 1, decoder 1 x 3, hidden 5 x 1, 6 epochs of batch 6 | 1.2e-07 | agrees |
| encoder 3 x 2, decoder 6 x 2, hidden 10 x 2, 3 epochs of batch 5 | 3.6e-07 | agrees |

Action-value agent: the cases of Table 11, trained on the GPU, tolerance 5e-4 instead of 5e-5.

**Table 21. Accuracy: Action-value agent on the CUDA GPU (NVIDIA RTX PRO 6000 Blackwell), largest difference**

| case | largest difference | verdict |
|---|---|---|
| obs 4, 3 actions, hidden 8 x 2, discount 0.99, double=1, sync 1000, 1 epochs of batch 40, squared loss | 1.5e-08 | agrees |
| obs 4, 3 actions, hidden 8 x 2, discount 0.99, double=1, sync 1000, 1 epochs of batch 40, Huber loss | 1.5e-08 | agrees |
| obs 4, 3 actions, hidden 8 x 1, discount 0.99, double=1, sync 1000, 2 epochs of batch 40, squared loss | 3.0e-08 | agrees |
| obs 4, 3 actions, hidden 8 x 2, discount 0.99, double=1, sync 4, 3 epochs of batch 8, Huber loss | 6.0e-08 | agrees |
| obs 5, 2 actions, hidden 6 x 1, discount 0.9, double=0, sync 3, 4 epochs of batch 7, Huber loss | 3.0e-08 | agrees |
| obs 3, 4 actions, hidden 10 x 3, discount 0.95, double=1, sync 1, 2 epochs of batch 10, squared loss | 3.0e-08 | agrees |
| obs 6, 5 actions, hidden 12 x 2, discount 0.8, double=0, sync 50, 3 epochs of batch 16, squared loss | 8.9e-08 | agrees |
| obs 4, 3 actions, hidden 8 x 2, discount 0.99, double=1, sync 2, 6 epochs of batch 5, Huber loss | 6.0e-08 | agrees |

### Temporal fusion transformer, whole model, judged on its results

Ice's model is built from the published design with its own variable-selection and attention blocks, so it is not compared weight by weight. A forecasting task is made whose true conditional quantiles are known exactly, and the results that a forecaster is for are measured on windows it has not seen. Every window has a static level, an encoder that shows the level with noise at each of 12 past steps, and a decoder that gives, for each of 6 future steps, its position and a regime flag; the target is the level plus half the position plus noise whose size is 0.1 or 0.5 by regime, so the true quantiles follow from the inputs. 3000 training windows, 600 for validation, 1500 for the test; both models get the same windows, hidden size 16, 2 attention heads, no dropout, batch 64, Adam at 1e-3, gradient clipping at 1 and 30 epochs, on the CPU; the numbers are the mean of 3 seeds. The program is [`tft_results.py`](../../PlussAI/Ice/parity/tft_results.py).

**Table 22. Accuracy: temporal fusion transformer, pinball loss on unseen windows (lower is better)**

| model | loss at 0.1 | loss at 0.5 | loss at 0.9 | mean | above the true quantiles |
|---|---|---|---|---|---|
| True conditional quantiles | 0.0527 | 0.1198 | 0.0520 | 0.0748 | +0.0% |
| Ice `TemporalFusionTransformer` | 0.0530 | 0.1207 | 0.0524 | 0.0754 | +0.8% |
| pytorch-forecasting `TemporalFusionTransformer` | 0.0530 | 0.1210 | 0.0528 | 0.0756 | +1.0% |
| No inputs (quantiles of the training targets) | 0.1184 | 0.2888 | 0.1168 | 0.1747 | +133.4% |

The loss of the true quantiles is the lowest any forecaster can reach on this task; the last column is how far above it a model is.

**Table 23. Accuracy: temporal fusion transformer, calibration and behaviour of the quantiles**

| model | share below the 0.1 quantile (ideal 0.10) | below the 0.5 quantile (0.50) | below the 0.9 quantile (0.90) | forecasts with crossing quantiles | median error against the true mean | width of the 0.1 to 0.9 band against the true width | correlation of band width with the noise |
|---|---|---|---|---|---|---|---|
| True conditional quantiles | 0.102 | 0.499 | 0.901 | 0.000 | 0.000 | 1.00 | 1.00 |
| Ice `TemporalFusionTransformer` | 0.116 | 0.516 | 0.896 | 0.000 | 0.026 | 0.98 | 1.00 |
| pytorch-forecasting `TemporalFusionTransformer` | 0.098 | 0.509 | 0.908 | 0.000 | 0.026 | 1.02 | 1.00 |
| No inputs (quantiles of the training targets) | 0.099 | 0.500 | 0.899 | 0.000 | 0.511 | 2.35 | -0.00 |

Table 22 says how close each model is to the best possible loss and Table 23 whether its quantiles can be trusted. The attention weights Ice returns sum to one over the positions attended to (largest deviation 3.6e-07).

### Temporal fusion transformer, whole model, judged on its results (Ice on Metal)

The same task, windows and settings as Table 22, with Ice training and forecasting on the Metal GPU (pytorch-forecasting and the true quantiles are unchanged); mean of 3 seeds.

**Table 24. Accuracy: temporal fusion transformer (Ice on Metal), pinball loss on unseen windows (lower is better)**

| model | loss at 0.1 | loss at 0.5 | loss at 0.9 | mean | above the true quantiles |
|---|---|---|---|---|---|
| True conditional quantiles | 0.0527 | 0.1198 | 0.0520 | 0.0748 | +0.0% |
| Ice `TemporalFusionTransformer` | 0.0532 | 0.1206 | 0.0525 | 0.0754 | +0.8% |
| pytorch-forecasting `TemporalFusionTransformer` | 0.0530 | 0.1210 | 0.0528 | 0.0756 | +1.0% |
| No inputs (quantiles of the training targets) | 0.1184 | 0.2888 | 0.1168 | 0.1747 | +133.4% |

The loss of the true quantiles is the lowest any forecaster can reach on this task; the last column is how far above it a model is.

**Table 25. Accuracy: temporal fusion transformer (Ice on Metal), calibration and behaviour of the quantiles**

| model | share below the 0.1 quantile (ideal 0.10) | below the 0.5 quantile (0.50) | below the 0.9 quantile (0.90) | forecasts with crossing quantiles | median error against the true mean | width of the 0.1 to 0.9 band against the true width | correlation of band width with the noise |
|---|---|---|---|---|---|---|---|
| True conditional quantiles | 0.102 | 0.499 | 0.901 | 0.000 | 0.000 | 1.00 | 1.00 |
| Ice `TemporalFusionTransformer` | 0.083 | 0.479 | 0.897 | 0.000 | 0.022 | 1.03 | 1.00 |
| pytorch-forecasting `TemporalFusionTransformer` | 0.098 | 0.509 | 0.908 | 0.000 | 0.026 | 1.02 | 1.00 |
| No inputs (quantiles of the training targets) | 0.099 | 0.500 | 0.899 | 0.000 | 0.511 | 2.35 | -0.00 |

Table 24 says how close each model is to the best possible loss and Table 25 whether its quantiles can be trusted. The attention weights Ice returns sum to one over the positions attended to (largest deviation 2.4e-07).

### Temporal fusion transformer, whole model, judged on its results (Ice on CUDA)

The same task, windows and settings as Table 22, with Ice training and forecasting on the CUDA, NVIDIA RTX PRO 6000 Blackwell GPU (pytorch-forecasting and the true quantiles are unchanged); mean of 3 seeds.

**Table 26. Accuracy: temporal fusion transformer (Ice on CUDA), pinball loss on unseen windows (lower is better)**

| model | loss at 0.1 | loss at 0.5 | loss at 0.9 | mean | above the true quantiles |
|---|---|---|---|---|---|
| True conditional quantiles | 0.0527 | 0.1198 | 0.0520 | 0.0748 | +0.0% |
| Ice `TemporalFusionTransformer` | 0.0532 | 0.1209 | 0.0525 | 0.0755 | +0.9% |
| pytorch-forecasting `TemporalFusionTransformer` | 0.0530 | 0.1210 | 0.0528 | 0.0756 | +1.0% |
| No inputs (quantiles of the training targets) | 0.1184 | 0.2888 | 0.1168 | 0.1747 | +133.4% |

The loss of the true quantiles is the lowest any forecaster can reach on this task; the last column is how far above it a model is.

**Table 27. Accuracy: temporal fusion transformer (Ice on CUDA), calibration and behaviour of the quantiles**

| model | share below the 0.1 quantile (ideal 0.10) | below the 0.5 quantile (0.50) | below the 0.9 quantile (0.90) | forecasts with crossing quantiles | median error against the true mean | width of the 0.1 to 0.9 band against the true width | correlation of band width with the noise |
|---|---|---|---|---|---|---|---|
| True conditional quantiles | 0.102 | 0.499 | 0.901 | 0.000 | 0.000 | 1.00 | 1.00 |
| Ice `TemporalFusionTransformer` | 0.086 | 0.468 | 0.878 | 0.000 | 0.024 | 1.00 | 1.00 |
| pytorch-forecasting `TemporalFusionTransformer` | 0.098 | 0.509 | 0.908 | 0.000 | 0.026 | 1.02 | 1.00 |
| No inputs (quantiles of the training targets) | 0.099 | 0.500 | 0.899 | 0.000 | 0.511 | 2.35 | -0.00 |

Table 26 says how close each model is to the best possible loss and Table 27 whether its quantiles can be trusted. The attention weights Ice returns sum to one over the positions attended to (largest deviation 2.4e-07).

## Performance

Tables in this part say how long Ice takes to train, not whether it is right. These tables were measured on an Apple laptop; Ice training on a Linux cluster node (used by that run alone, with no CPU BLAS linked in that build) is in Tables 4 and 5 of [SPEED_BENCHMARKS.md](SPEED_BENCHMARKS.md#on-a-cluster-node-linux-x86-64). The numbers are on one machine on the day they were taken (every library at its own default number of threads, TensorFlow's GPU hidden); the same model, data, batch size and optimizer are used in all three, and the time is the whole training run (Table 28). Layer-level timings are in [SPEED_BENCHMARKS.md](SPEED_BENCHMARKS.md).

**Table 28. Performance: training time of a two-layer network, in seconds**

| rows | features | width | batch | epochs | Ice (s) | torch loop (s) | Keras fit (s) | torch / Ice | Keras / Ice |
|---|---|---|---|---|---|---|---|---|---|
| 20000 | 32 | 128 | 256 | 5 | 0.272 | 0.235 | 0.674 | 0.86 | 2.47 |
| 20000 | 32 | 128 | 32 | 3 | 0.896 | 0.797 | 0.970 | 0.89 | 1.08 |
| 50000 | 64 | 256 | 512 | 3 | 0.649 | 0.443 | 0.972 | 0.68 | 1.50 |

A ratio above 1 means Ice took less time.

## Not covered yet

**Table 29. Coverage: what is not yet checked**

| what | how it will be checked |
|---|---|
| `ice::models::TemporalFusionTransformer`, weight for weight | its variable-selection and attention blocks are different designs from pytorch-forecasting's, so only the gating blocks and the loss are compared by value; the whole model is judged on its results |
| Callbacks other than early stopping, and `save`/`load` of the models other than `Outline` | covered by the existing Ice tests but not yet by a differential test; the `Outline` round trip is in the standardization and early-stopping part |
