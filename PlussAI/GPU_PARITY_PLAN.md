# PlussAI: CPU and GPU parity

Written 2026-12-07. Follow this as written.

## Sequence

1. **Make CUDA work first** (Series through PlussAI, on Kaggle). CUDA has never been built or tested.
2. **Then the parity work below**, in order, tested on CPU, MPS and CUDA.
3. **Then continue the vision work** (`NODEV_NODEA_IMPLEMENTATION.md`).

## Rules

- Everything in PlussAI runs on CPU and GPU. For NodeJ, Lymph, NodeB, NodeK and NodeV, the platform the user puts
  their tensors on runs the estimation and the inference. No silent trip through the host.
- **Float64:** CUDA supports it, so keep it there and on the CPU. MPS does not: a Float64 request on MPS raises
  `pluss::Error` that says to move to CPU or CUDA, or reduce to Float32. Float32 data on MPS is computed in Float32;
  library code must not upcast it to Float64 internally.
- **Ice keeps its option** (`execution.platform = CPU | GPU | Auto`, default CPU). Do not make it follow the data.
  The only Ice work is clear `pluss::Error`s: GPU asked for with no CUDA or MPS, Float64 with MPS, and the like.
  With no GPU on the machine: `GPU` raises; `Auto` warns and trains on the CPU. (Today `GPU` warns and `Auto` is
  silent, so both change, and so do the comments on `TrainPlatform` in `include/pluss/ai/ice/platform.h`.)
- **Replacing host loops with Series operations:**
  1. Write the Series version next to the existing one. Do not delete anything yet.
  2. Compare numbers with the existing version on the same data (several shapes, weights, ties, edge cases).
  3. Benchmark both.
  4. Only when the numbers match and it is faster, delete the host loops. If it matches but is slower, or the
     numbers differ, report it to the user before deleting or changing anything.

## CUDA: what may be claimed (user, 2026-12-07)

An operation with no GPU kernel runs on the CPU and warns once. **That is a stopgap, not CUDA support**: CUDA is not
claimed to users until the work really runs on the GPU. The CPU must never pass as a GPU run.

- CUDA data lives in unified memory; GPU code uses `SeriesBase::device_data()`, any host access goes through
  `raw_data()` and is reported (`native/cuda/CUDARuntime.h`).
- `PLUSS_CUDA_ALLOW_CPU_BRIDGE=0` makes every fallback an error.
- Proof of a GPU run: the operation passes with that set **and** `PLUSS_CUDA_FORBID_CPU_MATERIALIZATION=1` (many internal
  paths still copy to the CPU explicitly). Passing only by using the CPU without a warning is a bug.

## Work, in order

1. **Ice errors** — DONE 2026-12-07 (`Ice/core/device_checks.h`; MPS Float64 test in `test/ice_model_test.cpp`). `Ice/core/platform.cpp`, `Ice/core/coach.cpp` (`resolve_precision_`).
2. **Linear, Bayes, kernel, neighbour, k-means, PCA, online learners, metrics** (also split slicing, balancing,
   spatial index, variance pruning, feature ranking). Mostly Series operations already; they force Float64
   (`to_dense_rows` in `NodeJ/classifiers/family_classifier.cpp` and the like). Apply the Float64 rule.
3. **NodeB device setting.** Remove the fixed `pCPU` configs in `NodeB/embed/embedder.cpp`,
   `NodeB/embed/contextual_embedder.cpp`, `NodeB/tasks/textcat/textcat.cpp`,
   `NodeB/tasks/deep/token_classifier.cpp`, `NodeB/tasks/deep/sequence_heads.cpp`. `SequenceRuntime` already has
   `cfg` (`include/pluss/ai/nodeb/runtime.h`); check it really runs on a GPU.
4. **Preprocessing and encoders** (`NodeJ/prep/prep.cpp`, `to_dense` / `from_dense`), including BaseN, Hashing,
   Target and WOE, which fail on MPS today. Series-replacement rule.
5. **Trees, ensembles, isolation forest.** Series-replacement rule. They refuse GPU data today.
6. **2D convolution on MPS** (today bridged to the CPU, `PLUSS_MPS_CONV_CPU_BRIDGE`, `NodeK/models/cnn/convNd.h`).

## Where things stood on MPS, 2026-12-07

| Area | Result |
|---|---|
| NodeJ / Lymph models | 26 of 27 fail: `float64 is unsupported on MPS` |
| Isolation detector | Succeeds, computes on the CPU |
| 15 preprocessing steps and encoders | Succeed, but copy to the CPU and back |
| BaseN, Hashing, Target, WOE encoders | Fail |
| Online learners, metrics, split slicing, balancing, spatial index, variance pruning | Fail |
| Feature ranking | Succeeds on the CPU |
| NodeK linear layer training | Runs on the GPU |
| Ice | GPU only when asked for (intended) |
| NodeB (read, not run) | Fixed to the CPU apart from `SequenceRuntime` |

Not run: Lymph workflow, search and validation, NodeJ text mappers and tuning.

## Probes

`tools/gpu_probe/classic.cpp` runs each classic-ML surface and takes `cpu`, `mps` or `cuda` as its argument.
`tools/gpu_probe/deep.cpp` checks a NodeK layer and Ice on MPS. Neither is part of the CMake build; compile with the
flags of any PlussAI test.

## CUDA notes for step 1

- When fixing CUDA bugs, use torch's CUDA implementation as the guide:
  `/Users/yawasante/Documents/Doctrate/Thesis/Python/second_project/Codes/pytorch/aten/src/ATen/native/cuda`.
- Series stay in host memory on CUDA unless `PLUSS_CUDA_DEVICE_STORAGE=1`. Check where work really runs, with CPU
  fallbacks off.
- Order: build with CUDA, confirm where work runs, compare with CPU and torch, then PlussAI, then benchmarks.
- `NodeK/kernels/cuda/axis_pass.cu` (resize and padding) has never been compiled.
- `pluss` cannot do a CUDA build without CMake yet (both sessions agree, 2026-12-07; read, not run): `pluss run`
  does not map `CUDA::cudart`, and `pluss build` has no `.cu` / nvcc step. The user wants no CMake at all. The `pluss`
  code belongs to the "Catalog bundle namespace design" session; give it the working CUDA flags once CUDA runs.
- Before the first Kaggle job, show the user what will be uploaded and get their OK. Never open their token file.
