#!/usr/bin/env python
"""Time NodeK primitives against torch on the same inputs.

    python benchmark.py <build directory>/PlussAI/NodeK/parity/nodek_parity_runner [--device mps|cuda]
"""

import sys
import tempfile
from pathlib import Path

import torch.nn.functional as F
import torch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools" / "parity"))
from harness import benchmark, random_image, write_tensor  # noqa: E402


def cases(device):
    folder = Path(tempfile.mkdtemp())
    batch = random_image((32, 3, 224, 224), torch.float32, 1).to(device)
    maps = random_image((32, 64, 112, 112), torch.float32, 2).to(device)
    yield ("interpolate 32x3x224 -> 448", "interpolate", batch,
           lambda: F.interpolate(batch, size=(448, 448), mode="bilinear"),
           {"size": "448,448", "mode": "bilinear", "align": 0, "aa": 0})
    yield ("pad reflect 3", "pad", batch, lambda: F.pad(batch, (3, 3, 3, 3), mode="reflect"),
           {"padding": "3,3,3,3", "mode": "reflect", "value": 0})
    window = {"kernel": "3,3", "stride": "2,2", "padding": "1,1", "ceil": 0}
    yield ("max_pool 32x64x112, 3x3 stride 2", "max_pool", maps, lambda: F.max_pool2d(maps, 3, 2, 1),
           {**window, "dilation": "1,1"})
    yield ("avg_pool 32x64x112, 3x3 stride 2", "avg_pool", maps, lambda: F.avg_pool2d(maps, 3, 2, 1),
           {**window, "include": 1})
    yield ("adaptive avg to 1x1", "adaptive_pool", maps, lambda: F.adaptive_avg_pool2d(maps, 1),
           {"size": "1,1", "mode": "avg"})
    plain = {"stride": "1,1", "padding": "1,1", "dilation": "1,1"}
    features = random_image((8, 64, 56, 56), torch.float32, 3).to(device)
    for name, out, kernel, groups, padding in (("conv 3x3 64->64", 64, 3, 1, "1,1"), ("conv 3x3 depthwise 64", 64, 3, 64, "1,1"),
                                               ("conv 1x1 64->128", 128, 1, 1, "0,0")):
        weight = (random_image((out, 64 // groups, kernel, kernel), torch.float32, 4) - 0.5).to(device)
        path = folder / f"weight{out}_{kernel}_{groups}.bin"
        write_tensor(path, weight)
        yield (f"{name}, 8x56x56", "conv", features,
               lambda w=weight, g=groups, k=kernel: F.conv2d(features, w, None, 1, k // 2, 1, g),
               {**plain, "padding": padding, "groups": groups, "weight": path})


if __name__ == "__main__":
    benchmark(__doc__, cases)
