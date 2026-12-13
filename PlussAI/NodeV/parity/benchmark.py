#!/usr/bin/env python
"""Time NodeV against torchvision on the same inputs.

    python benchmark.py <build directory>/PlussAI/NodeV/parity/insight_parity_runner
"""

import io
import sys
from pathlib import Path

import torch
from PIL import Image
from torchvision.io import decode_image, encode_jpeg
from torchvision.transforms.v2 import functional as TF

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools" / "parity"))
from harness import benchmark, random_image  # noqa: E402
from run_parity import picture  # noqa: E402


def cases(device):
    place = lambda tensor: tensor.to(device)
    photo = torch.from_numpy(picture(375, 500)).permute(2, 0, 1).contiguous()
    buffer = io.BytesIO()
    Image.fromarray(picture(375, 500)).save(buffer, "JPEG", quality=90)
    jpeg = torch.frombuffer(bytearray(buffer.getvalue()), dtype=torch.uint8)
    photo = place(photo)
    floats = TF.to_dtype(photo, torch.float32, scale=True)
    batch = place(random_image((32, 3, 224, 224), torch.float32, 1))
    large = place(random_image((3, 1080, 1920), torch.uint8, 2))
    mean, std = [0.485, 0.456, 0.406], [0.229, 0.224, 0.225]
    triple = lambda values: ",".join(map(str, values))
    bicubic = TF.InterpolationMode.BICUBIC

    yield "decode jpeg 375x500", "decode", jpeg, lambda: decode_image(jpeg), {"mode": "UNCHANGED"}
    yield "encode jpeg 375x500", "encode_jpeg", photo, lambda: encode_jpeg(photo), {"quality": 75}
    yield ("resize uint8 375x500 -> 256 edge", "resize_edge", photo,
           lambda: TF.resize(photo, [256], antialias=True), {"size": 256, "mode": "bilinear", "aa": 1})
    yield ("resize uint8 bicubic 375x500 -> 224", "resize", photo,
           lambda: TF.resize(photo, [224, 224], interpolation=bicubic, antialias=True),
           {"size": "224,224", "mode": "bicubic", "aa": 1})
    yield ("resize uint8 1080p -> 224", "resize", large, lambda: TF.resize(large, [224, 224], antialias=True),
           {"size": "224,224", "mode": "bilinear", "aa": 1})
    yield ("resize float 375x500 -> 224", "resize", floats, lambda: TF.resize(floats, [224, 224], antialias=True),
           {"size": "224,224", "mode": "bilinear", "aa": 1})
    yield ("center crop 224", "center_crop", photo, lambda: TF.center_crop(photo, [224, 224]).contiguous(),
           {"size": "224,224"})
    yield "hflip 1080p", "hflip", large, lambda: TF.horizontal_flip(large), {}
    yield "to_dtype uint8 -> float32 1080p", "to_dtype", large, lambda: TF.to_dtype(large, torch.float32, scale=True), {
        "dtype": "float32", "scale": 1}
    yield ("normalize batch", "normalize", batch, lambda: TF.normalize(batch, mean, std),
           {"mean": triple(mean), "std": triple(std)})
    # torch 2.6 aborts the process on this one on mps (it multiplies a float graph tensor by a uint8 one).
    reference = None if device == "mps" else lambda: TF.rgb_to_grayscale(large)
    yield "grayscale 1080p", "grayscale", large, reference, {"channels": 1}


if __name__ == "__main__":
    benchmark(__doc__, cases, host_ops=("decode", "encode_jpeg"))
