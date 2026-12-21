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

The test is [`ice_nodek_equivalence_test.cpp`](../test/ice_nodek_equivalence_test.cpp); the model comparison is
[`model_parity.py`](../Ice/parity/model_parity.py) with its runner [`runner.cpp`](../Ice/parity/runner.cpp).
Measured on one machine (Apple silicon, CPU), against torch 2.13 and torchvision 0.21.


## Summary

| what | cases | agree |
|---|---|---|
| Training against the hand-written NodeK loop | 35 | 35 / 35 |
| Resuming from a checkpoint against the uninterrupted run | 8 | 8 / 8 |
| Image models against torchvision | 9 | 9 / 9 |
| U-Net against the Pytorch-UNet layout written in torch | 3 | 3 / 3 |

## What the audit found and fixed

| # | where | what differed | resolution |
|---|---|---|---|
| 1 | `Coach::learn` with `accumulation_steps` > 1 | When the number of batches in an epoch was not a multiple of `accumulation_steps`, the batches of the last, shorter window after the first were divided by the number of batches left in the epoch instead of by the size of the window. With 5 batches and `accumulation_steps` 3 the last two batches were weighted 1/2 and 1 instead of 1/2 and 1/2. | Every window is the average of its own batches. Covered by "accumulation 3, 4, 5, 7". |
| 2 | `TensorSource`, `DataSetSource` with `shuffle` | The rows were shuffled once, so every epoch visited them in the same order. `loader::DataLoader` (and the usual convention) reshuffles each epoch. | Epoch `e` is shuffled with `seed + e`, in both sources. Covered by "shuffle, 4 epochs" and the resume cases. |
| 3 | `val_loss` and `assess` with `l1_penalty` / `l2_penalty` | The penalties on the weights were added to the validation loss during training, but not to the loss `assess` reports, so the same model on the same data had two different "losses". The early-stopping monitor also saw the penalty. | The penalties belong to the training objective only; validation and test losses are the loss alone. Covered by "validation loss with penalties". |

The optimizers and losses Ice calls are the NodeK ones; the differences found in them (SGD dampening on the first step, `amsgrad`, the leaky-ReLU gradient at 0, cross-entropy label smoothing with class weights) are in the table of [the NodeK report](NODEK_PARITY.md).

## Training against the hand-written NodeK loop

Each row is one run of 3 to 12 epochs on 23 rows (batches of 5, so the last batch is short) with a small two-layer network. The columns are the largest absolute difference over all weights, over the training loss of every epoch, and over the validation loss of every epoch.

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

## Resuming from a checkpoint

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

## Image models against torchvision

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

## U-Net

`ice::models::UNet` has no counterpart in torch or torchvision, so the oracle is the widely used Pytorch-UNet layout written out in torch: two 3x3 convolutions (no bias) each followed by batch norm and ReLU at every level, 2x2 max-pooling down, a 2x2 stride-2 transposed convolution up, the skipped feature map concatenated in front of the upsampled one, and a 1x1 convolution at the end. The weights are copied by name, evaluation mode, float64, input 2 x channels x size x size.

| model | output | verdict |
|---|---|---|
| UNet classes=2 channels=3 width=8 depth=2 input=32x32 | 1.9e-16 | agrees |
| UNet classes=5 channels=1 width=4 depth=3 input=32x32 | 1.1e-16 | agrees |
| UNet classes=3 channels=3 width=6 depth=1 input=24x24 | 1.1e-16 | agrees |

## Not covered yet

| what | how it will be checked |
|---|---|
| `ice::models::TextJudge` | to be compared with NodeB's own text model |
| `ice::models::ActionValueAgent` | the target, loss and update of one learning step, to be recomputed by hand |
| `ice::models::AutoregressiveForecaster`, `TemporalFusionTransformer` | the forward pass against a composition of NodeK recurrent, attention and gating modules |
| Callbacks other than early stopping, `save`/`load` round trips of every model, `DataFrame` standardization | covered by the existing Ice tests but not yet by a differential test |
| Training on a GPU | this report is a CPU report; the Metal and CUDA runs are reported with the GPU work |
