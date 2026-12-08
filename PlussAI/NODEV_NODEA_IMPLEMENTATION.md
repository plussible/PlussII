# NodeV and NodeA Implementation Plan

Status: accepted architecture; NodeV implementation started 2026-12-07.

## Decision

Computer vision and audio should not be placed wholly inside either NodeK or
Ice. They are domain families with their own input formats, transformations,
datasets, evaluation measures, and model catalogs. NodeK supplies their
differentiable foundations, while Ice supplies domain-independent training and
evaluation orchestration.

The implementation modules are:

- **NodeV**, exposed publicly as `pluss::ai::vision`
- **NodeA**, exposed publicly as `pluss::ai::audio`

`NodeV` and `NodeA` are repository and implementation names. They must not leak
into ordinary user code or public diagnostics.

## Ownership Boundaries

| Layer | Responsibility | Counterpart |
|---|---|---|
| `Series` | Numeric storage, devices, dtypes, shape operations, autodiff graph, and general mathematical primitives. | ATen tensors |
| NodeK | Raw building blocks shared across domains: convolution, pooling, interpolation, padding, normalization, grid sampling, FFT/STFT primitives, and accelerated backend dispatch. | `torch.nn`, `torch.nn.functional` |
| NodeV | Vision functionality: image and video codecs, transforms, augmentations, box and mask operations, vision metrics, loadable datasets, and model architectures. The user writes the training loop. | `torchvision` |
| NodeA | Waveform codecs, resampling, spectrograms, mel filter banks, MFCCs, augmentations, audio metrics, and audio architectures. | `torchaudio` |
| Ice | Higher-level training semantics (training, validation, inference, callbacks, checkpointing, progress, batching) plus ready-to-use pretrained models. Its dataset types wrap data the user already has; it ships no datasets to load. | Lightning with a model hub |

Placement runs downward: what any domain could use goes in NodeK so NodeV and
NodeA inherit it; what is specific to vision goes in NodeV so Ice can use it;
training and pretrained weights go in Ice. Datasets that can be
loaded by name (MNIST, CIFAR, image folders) go in NodeV, as in torchvision, and
Ice adapts them for its training. A change to an Ice contract
made for one domain must not change what Ice already does for the others (NLP,
time series, reinforcement learning).

Ice must not decode JPEG files, parse media containers, read waveform formats,
or implement spectrogram algorithms. Conversely, NodeV and NodeA must not grow
their own optimizer loops, checkpoint engines, callback systems, or progress
reporters. A vision or audio model should use the same Ice machinery as an NLP,
forecasting, reinforcement-learning, or user-defined NodeK model.

## Public Surface

The domain entry points are independent public headers and namespaces:

```cpp
#include <pluss/ai/vision.h>
#include <pluss/ai/audio.h>
#include <pluss/ai/ice.h>

auto image = pluss::ai::vision::load("cat.jpg");
auto model = pluss::ai::vision::models::resnet18(...);  // a NodeK module; train it with your own loop
// or, for the higher level: an Ice model built on it, with pretrained weights

auto waveform = pluss::ai::audio::load("speech.wav");
auto mel = pluss::ai::audio::mel_spectrogram(waveform, ...);
auto recognizer = pluss::ai::audio::models::conformer(...);
recognizer.learn(dataset, ice_options);
```

Factories, options, result types, and diagnostics follow the public namespace,
not the internal module name. For example, diagnostics say
`vision::load: unsupported image encoding`, never `NodeV::load`.

## Dependency Direction

```text
Series
  |
  v
NodeK
  |
  v
NodeV / NodeA
  |
  v
Ice training orchestration
```

This diagram describes capability layering, not ownership inversion. Ice may
consume a NodeV or NodeA dataset/model adapter, but NodeV and NodeA must expose
their domain objects without requiring Ice. Users must remain able to run the
same model directly through NodeK when they need a custom loop.

The dependency graph must therefore avoid cycles:

- NodeK does not depend on NodeV, NodeA, or Ice.
- NodeV and NodeA depend on `Series` and NodeK, but not on each other.
- Shared media-neutral utilities belong below the domain modules rather than
  creating a NodeV-to-NodeA or NodeA-to-NodeV dependency.
- Ice integrates with public domain contracts through adapters; domain kernels
  do not call Ice.

## Placement Rules

Use the following test when deciding where a new operation belongs:

1. If it is useful for arbitrary differentiable tensors, it belongs in
   `Series` or NodeK. Examples include convolution, padding, interpolation,
   FFT/STFT kernels, and differentiable resampling.
2. If it understands pixels, color spaces, image/video encodings, bounding
   boxes, masks, or vision-specific evaluation, it belongs in NodeV.
3. If it understands sample rates, channels, waveform encodings, spectrogram
   conventions, acoustic features, or audio-specific evaluation, it belongs
   in NodeA.
4. If it coordinates epochs, optimizers, callbacks, checkpoints, metrics,
   logging, or deployment, it belongs in Ice.

Domain transforms may compose NodeK primitives while remaining owned by their
domain. For example, NodeK owns differentiable interpolation; NodeV owns a
random resized crop that chooses image-space parameters and then invokes that
interpolation. NodeK owns FFT/STFT math; NodeA owns mel-scale projection and
audio-specific defaults.

## Existing Foundation

NodeK already provides part of the required vision foundation through its
convolution modules and accelerated `conv2d`/`conv3d` kernels, exposed through
[`include/pluss/ai/nn.h`](include/pluss/ai/nn.h). Those kernels remain in
NodeK; NodeV builds image-domain transforms and architectures over them.

Ice is already defined as a domain-independent convenience and training layer
over NodeK. Its architecture explicitly requires the core trainer to remain as
usable for image models as it is for text, forecasting, and other domains; see
[`Ice/ICE_BLUEPRINT.md`](Ice/ICE_BLUEPRINT.md).

## Initial Implementation Order

1. Create optional NodeV and NodeA CMake targets, public umbrella headers, and
   namespace-level smoke tests without adding codec dependencies to the base
   PlussAI target.
2. Complete and test the missing NodeK primitives required by both domains,
   including backward rules and CPU/backend parity.
3. Establish canonical media value contracts: image layout, color metadata,
   waveform layout, sample-rate metadata, dtype conversion, device transfer,
   and batch shape.
4. Add CPU-first codecs and deterministic transformations, keeping optional
   third-party codec support isolated behind build features.
5. Add augmentation policies, domain metrics and loadable datasets (lazy,
   decoded as they are read) in NodeV; let Ice read them batch by batch.
6. Add small reference architectures before large catalogs: one classifier
   and detector path for NodeV, and one classifier and spectrogram-based model
   for NodeA.
7. Integrate those models with Ice through shared dataset/model adapters and
   prove that direct NodeK loops remain possible.
8. Add pretrained-weight manifests (in Ice), versioning, checksum validation,
   examples, benchmarks, and complete API references only after the underlying
   contracts are stable.

Correctness and a stable ownership boundary take precedence over catalog size.
The first releases should prefer a few end-to-end, verified workflows over a
wide surface of thin wrappers.

## Audit against the code, 2026-12-07

- NodeK `conv2d` has no CPU kernel (it is `unfold` + `matmul`), and on MPS it
  copies to the CPU by default. Measured on CPU against torch 2.6, forward:
  4-5x slower, depthwise about 35x; forward values agree to float rounding.
- NodeK lacks: pooling (including adaptive), interpolation, `grid_sample` and
  `affine_grid`, batch/group/instance norm, transposed convolution, pixel
  shuffle, and non-zero padding modes.
- Ice `Source` returns all batches as a ready-made list, so there is no lazy
  decoding, per-epoch reshuffle or augmentation; a 1-D CrossSection target is
  reshaped to `[n, 1]`, and there is no image layout.
- Usable as is: custom gradients (`series_tape::bind_source_link`), module
  buffers, `pluss::tils` parallel loops.
- References: pytorch (checkout), pytorch/vision v0.21.0, keras-hub, and the
  image parts of tensorflow, all under the thesis `Codes/` directory; `cpp_env`
  has torch 2.6.0, torchvision 0.21.0 and libjpeg-turbo, libpng, libwebp.

## Progress, 2026-12-07

Built and compared with torch 2.6 / torchvision 0.21 on an Apple GPU and CPU:

- NodeK: `pluss::ai::interpolate` (nearest, nearest-exact, bilinear, bicubic,
  align_corners, antialias; Float32/Float64/UInt8) and `pluss::ai::pad`
  (constant, reflect, replicate, circular), both differentiable. All compute is
  one pass along an axis (`NodeK/kernels/axis_pass.h`) with CPU, Metal and CUDA
  versions.
- NodeV (`pluss::ai::vision`, target `pluss_vision`): JPEG/PNG/WebP decoding,
  JPEG/PNG encoding; resize, crop, center_crop, resized_crop, hflip, vflip,
  to_dtype, normalize, grayscale.
- Each layer is compared and timed beside its own code, on `--device cpu|mps|cuda`: `NodeK/parity/` against torch,
  `NodeV/parity/` against torchvision, sharing `tools/parity/`.

Not verified: **the CUDA kernels (`NodeK/kernels/cuda/axis_pass.cu`) have never
been compiled or run**, for lack of an NVIDIA machine. On one: configure with
`PLUSSQIT_ENABLE_CUDA=ON` and `PLUSS_CUDA_DEVICE_STORAGE=1`, then run both
scripts with `--device cuda`.

Deliberate differences from torch and torchvision: grey requests on WebP return
grey; Float32 1.0 converts to UInt16 65535; circular padding that would wrap
more than once is an error.

Open: `pluss_vision` is not yet part of the SDK install; area interpolation,
codec batching on threads, random augmentations, datasets, then conv2d, pooling
and batch norm in NodeK.
