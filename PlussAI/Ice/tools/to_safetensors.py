"""Turns a PyTorch weights file (a state dict, e.g. torchvision's resnet18-*.pth) into the .safetensors file that
ice::models::ResNet::load_pretrained reads.

    python to_safetensors.py resnet18.pth resnet18.safetensors
"""
import json
import struct
import sys

import torch

NAMES = {torch.float32: "F32", torch.float64: "F64", torch.float16: "F16",
         torch.int64: "I64", torch.int32: "I32", torch.uint8: "U8"}


def write(state, path):
    header, blobs, at = {}, [], 0
    for name, value in state.items():
        blob = value.detach().cpu().contiguous().numpy().tobytes()
        header[name] = {"dtype": NAMES[value.dtype], "shape": list(value.shape), "data_offsets": [at, at + len(blob)]}
        blobs.append(blob)
        at += len(blob)
    text = json.dumps(header).encode()
    with open(path, "wb") as out:
        out.write(struct.pack("<Q", len(text)))
        out.write(text)
        for blob in blobs:
            out.write(blob)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    # weights_only: a weights file must not be able to run code.
    write(torch.load(sys.argv[1], map_location="cpu", weights_only=True), sys.argv[2])
