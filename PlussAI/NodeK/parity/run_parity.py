#!/usr/bin/env python
"""Compare NodeK primitives with torch, value for value and gradient for gradient.

    python run_parity.py <build directory>/PlussAI/NodeK/parity/nodek_parity_runner [--device mps|cuda]

Run it with an interpreter that has torch and numpy. Exit code 0 means every case agreed.
"""

import sys
from pathlib import Path

import torch
import torch.nn.functional as F

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools" / "parity"))
from harness import compare, random_image  # noqa: E402


# (input height, width) -> (output height, width): down, up, mixed, doubling, unchanged, single pixels, large shrink.
SIZES = [((37, 53), (16, 24)), ((16, 24), (37, 53)), ((31, 17), (11, 40)), ((12, 15), (24, 30)), ((9, 9), (9, 21)),
         ((5, 7), (1, 1)), ((1, 1), (4, 6)), ((257, 301), (24, 32)), ((20, 20), (7, 13))]


def interpolate_cases(cases):
    seed = 0
    for source, target in SIZES:
        for mode in ("nearest", "nearest-exact", "bilinear", "bicubic"):
            filtered = mode in ("bilinear", "bicubic")
            for align in ([False, True] if filtered else [False]):
                for antialias in ([False, True] if filtered else [False]):
                    for dtype in (torch.float32, torch.float64, torch.uint8):
                        seed += 1
                        x = random_image((2, 3, *source), dtype, seed)
                        keywords = dict(size=target, mode=mode, antialias=antialias)
                        if filtered:
                            keywords["align_corners"] = align
                        leaf = x.clone().requires_grad_(dtype != torch.uint8)
                        try:
                            expected = F.interpolate(leaf, **keywords)
                        except (RuntimeError, ValueError, NotImplementedError):
                            continue  # torch has no such kernel
                        gradient = None
                        if dtype != torch.uint8:
                            sensitivity = random_image(expected.shape, dtype, seed + 1000)
                            (expected * sensitivity).sum().backward()
                            gradient = (sensitivity, leaf.grad)
                        cases.add(f"{mode} align={align} aa={antialias} {dtype} {source}->{target}", "interpolate", x,
                                  expected.detach(), gradient, size=f"{target[0]},{target[1]}", mode=mode,
                                  align=int(align), aa=int(antialias))


def pad_cases(cases):
    paddings = [(1, 2, 3, 0), (0, 0, 0, 0), (3, 3, 2, 2), (-1, 2, -2, 1), (3, -3, 0, -1)]
    for seed, padding in enumerate(paddings):
        for mode in ("constant", "reflect", "replicate", "circular"):
            for dtype in (torch.float32, torch.float64, torch.uint8):
                x = random_image((2, 3, 5, 6), dtype, 500 + seed)
                leaf = x.clone().requires_grad_(dtype != torch.uint8)
                value = 7 if mode == "constant" else 0
                try:
                    expected = F.pad(leaf, padding, mode=mode, **({"value": value} if mode == "constant" else {}))
                except (RuntimeError, ValueError, NotImplementedError):
                    continue
                gradient = None
                if dtype != torch.uint8:
                    sensitivity = random_image(expected.shape, dtype, 900 + seed)
                    (expected * sensitivity).sum().backward()
                    gradient = (sensitivity, leaf.grad)
                cases.add(f"{mode} {padding} {dtype}", "pad", x, expected.detach(), gradient,
                          padding=",".join(map(str, padding)), mode=mode, value=value)


def pooled(cases, label, op, x, call, seed, **settings):
    """One pooling case with its gradient; call(leaf) is the torch result."""
    leaf = x.clone().requires_grad_(True)
    try:
        expected = call(leaf)
    except (RuntimeError, ValueError):
        return  # torch rejects these settings
    sensitivity = random_image(expected.shape, x.dtype, seed + 4000)
    (expected * sensitivity).sum().backward()
    cases.add(label, op, x, expected.detach(), (sensitivity, leaf.grad), **settings)


def pooling_cases(cases):
    seed = 0
    pair = lambda v: f"{v[0]},{v[1]}"
    # (kernel, stride, padding, dilation): plain, overlapping, padded, uneven, dilated, global, window past the end.
    windows = [((2, 2), (2, 2), (0, 0), (1, 1)), ((3, 3), (2, 2), (1, 1), (1, 1)), ((3, 3), (1, 1), (1, 1), (1, 1)),
               ((2, 4), (3, 1), (1, 2), (1, 1)), ((3, 2), (2, 2), (1, 1), (2, 3)), ((7, 9), (7, 9), (0, 0), (1, 1)),
               ((4, 4), (3, 3), (2, 2), (1, 1))]
    for shape in ((2, 3, 7, 9), (1, 2, 16, 11)):
        for dtype in (torch.float32, torch.float64):
            seed += 1
            noise = random_image(shape, dtype, seed) - 0.5
            ties = torch.floor(random_image(shape, dtype, seed + 50) * 3.0)  # many equal maxima
            for kernel, stride, padding, dilation in windows:
                for ceil in (False, True):
                    label = f"k={kernel} s={stride} p={padding} d={dilation} ceil={ceil} {dtype} {shape}"
                    common = dict(kernel=pair(kernel), stride=pair(stride), padding=pair(padding), ceil=int(ceil))
                    for what, x in (("noise", noise), ("ties", ties)):
                        pooled(cases, f"{label} {what}", "max_pool", x,
                               lambda v: F.max_pool2d(v, kernel, stride, padding, dilation, ceil), seed,
                               dilation=pair(dilation), **common)
                    if dilation != (1, 1):
                        continue
                    for include, divisor in ((True, None), (False, None), (True, 5)):
                        extra = {} if divisor is None else {"divisor": divisor}
                        pooled(cases, f"{label} include={include} divisor={divisor}", "avg_pool", noise,
                               lambda v: F.avg_pool2d(v, kernel, stride, padding, ceil, include, divisor), seed,
                               include=int(include), **extra, **common)
            for size in ((1, 1), (3, 4), (7, 9), (5, 13), (20, 2)):
                pooled(cases, f"avg {size} {dtype} {shape}", "adaptive_pool", noise,
                       lambda v: F.adaptive_avg_pool2d(v, size), seed, size=pair(size), mode="avg")
                for what, x in (("noise", noise), ("ties", ties)):
                    pooled(cases, f"max {size} {dtype} {shape} {what}", "adaptive_pool", x,
                           lambda v: F.adaptive_max_pool2d(v, size), seed, size=pair(size), mode="max")


def large_window_cases(cases):
    # Windows past kGroupedWindow, which MPS gives to a thread group: global and nearly global pooling.
    pair = lambda v: f"{v[0]},{v[1]}"
    for seed, shape in enumerate(((2, 3, 24, 31), (1, 2, 56, 57))):
        noise = random_image(shape, torch.float32, 8000 + seed) - 0.5
        ties = torch.floor(random_image(shape, torch.float32, 8100 + seed) * 3.0)
        for size in ((1, 1), (2, 1), (1, 2)):
            pooled(cases, f"avg large {size} {shape}", "adaptive_pool", noise,
                   lambda v: F.adaptive_avg_pool2d(v, size), seed, size=pair(size), mode="avg")
            for what, x in (("noise", noise), ("ties", ties)):
                pooled(cases, f"max large {size} {shape} {what}", "adaptive_pool", x,
                       lambda v: F.adaptive_max_pool2d(v, size), seed, size=pair(size), mode="max")


def conv_cases(cases):
    pair = lambda v: f"{v[0]},{v[1]}"
    # (input shape, out channels, kernel, stride, padding, dilation, groups): plain, uneven, dilated, grouped,
    # depthwise, depthwise with a multiplier, 1x1, large enough for several bands, a window wider than the input,
    # a stride wider than the window, and more padding than window.
    shapes = [((2, 3, 9, 11), 5, (3, 3), (1, 1), (1, 1), (1, 1), 1), ((2, 3, 11, 13), 4, (5, 3), (2, 3), (2, 1), (1, 1), 1),
              ((2, 3, 11, 12), 4, (3, 3), (1, 1), (2, 2), (2, 2), 1), ((2, 8, 9, 7), 12, (3, 3), (2, 2), (1, 1), (1, 1), 4),
              ((3, 8, 10, 9), 8, (3, 3), (1, 1), (1, 1), (1, 1), 8), ((2, 6, 9, 9), 12, (3, 3), (2, 2), (1, 1), (1, 1), 6),
              ((2, 5, 6, 7), 9, (1, 1), (1, 1), (0, 0), (1, 1), 1), ((2, 8, 56, 70), 24, (3, 3), (1, 1), (1, 1), (1, 1), 1),
              ((1, 2, 2, 2), 3, (5, 5), (1, 1), (2, 2), (1, 1), 1), ((1, 2, 12, 12), 3, (2, 2), (3, 4), (0, 0), (1, 1), 1),
              ((1, 4, 5, 5), 4, (2, 2), (2, 2), (3, 3), (1, 1), 2)]
    seed = 7000
    for shape, out, kernel, stride, padding, dilation, groups in shapes:
        for dtype in (torch.float32, torch.float64):
            for biased in (True, False):
                seed += 1
                x = random_image(shape, dtype, seed) - 0.5
                w = random_image((out, shape[1] // groups, *kernel), dtype, seed + 1) - 0.5
                b = random_image((out,), dtype, seed + 2) - 0.5 if biased else None
                leaves = [v.clone().requires_grad_(True) if v is not None else None for v in (x, w, b)]
                expected = F.conv2d(*leaves, stride, padding, dilation, groups)
                sensitivity = (random_image(expected.shape, dtype, seed + 3) - 0.5) / 4
                (expected * sensitivity).sum().backward()
                label = f"{shape}->{out} k={kernel} s={stride} p={padding} d={dilation} g={groups} bias={biased} {dtype}"
                settings = dict(stride=pair(stride), padding=pair(padding), dilation=pair(dilation), groups=groups)
                named = {"input": x, "weight": w, "bias": b}
                for op, wrt, leaf in zip(("conv", "conv_weight", "conv_bias"), named, leaves):
                    if leaf is None:
                        continue
                    others = {name: cases.tensor(v) for name, v in named.items() if v is not None and name != wrt}
                    cases.add(label, op, named[wrt], expected.detach(), (sensitivity, leaf.grad), **settings, **others)


def grid_cases(cases):
    # (input shape, output size): the same size, smaller, larger, and a single pixel.
    shapes = [((2, 3, 7, 9), (7, 9)), ((1, 2, 12, 10), (5, 4)), ((3, 1, 5, 6), (11, 13)), ((1, 4, 1, 1), (3, 3))]
    seed = 12000
    for shape, size in shapes:
        for dtype in (torch.float32, torch.float64):
            for mode in ("bilinear", "nearest"):
                for outside in ("zeros", "border"):
                    for align in (False, True):
                        seed += 1
                        x = random_image(shape, dtype, seed) - 0.5
                        # Positions inside the image and well outside it.
                        grid = (random_image((shape[0], *size, 2), dtype, seed + 1) - 0.5) * 2.8
                        leaves = [v.clone().requires_grad_(True) for v in (x, grid)]
                        expected = F.grid_sample(*leaves, mode=mode, padding_mode=outside, align_corners=align)
                        sensitivity = random_image(expected.shape, dtype, seed + 2) - 0.5
                        (expected * sensitivity).sum().backward()
                        label = f"{shape}->{size} {mode} {outside} align={align} {dtype}"
                        settings = dict(mode=mode, outside=outside, align=int(align))
                        cases.add(label, "grid_sample", x, expected.detach(), (sensitivity, leaves[0].grad),
                                  grid=cases.tensor(grid), **settings)
                        if mode == "bilinear":  # nearest does not change with the positions
                            cases.add(label, "grid_points", grid, expected.detach(), (sensitivity, leaves[1].grad),
                                      input=cases.tensor(x), **settings)


def transpose_cases(cases):
    pair = lambda v: f"{v[0]},{v[1]}"
    # (input shape, out channels, kernel, stride, padding, output padding, dilation, groups): plain, the doubling of a
    # decoder, uneven with extra rows, dilated, grouped, depthwise, 1x1, large enough for several bands.
    shapes = [((2, 5, 6, 7), 3, (3, 3), (1, 1), (0, 0), (0, 0), (1, 1), 1),
              ((2, 4, 8, 9), 3, (4, 4), (2, 2), (1, 1), (0, 0), (1, 1), 1),
              ((2, 4, 5, 6), 5, (3, 5), (3, 2), (1, 2), (2, 1), (1, 1), 1),
              ((2, 3, 7, 6), 4, (3, 3), (2, 2), (2, 2), (1, 1), (2, 2), 1),
              ((2, 8, 5, 7), 12, (3, 3), (2, 2), (1, 1), (1, 1), (1, 1), 4),
              ((3, 6, 5, 5), 6, (3, 3), (2, 2), (1, 1), (0, 0), (1, 1), 6),
              ((2, 5, 6, 7), 9, (1, 1), (1, 1), (0, 0), (0, 0), (1, 1), 1),
              ((2, 24, 28, 35), 8, (3, 3), (2, 2), (1, 1), (1, 1), (1, 1), 1)]
    seed = 9000
    for shape, out, kernel, stride, padding, extra, dilation, groups in shapes:
        for dtype in (torch.float32, torch.float64):
            for biased in (True, False):
                seed += 1
                x = random_image(shape, dtype, seed) - 0.5
                w = random_image((shape[1], out // groups, *kernel), dtype, seed + 1) - 0.5
                b = random_image((out,), dtype, seed + 2) - 0.5 if biased else None
                leaves = [v.clone().requires_grad_(True) if v is not None else None for v in (x, w, b)]
                expected = F.conv_transpose2d(*leaves, stride, padding, extra, groups, dilation)
                sensitivity = (random_image(expected.shape, dtype, seed + 3) - 0.5) / 4
                (expected * sensitivity).sum().backward()
                label = (f"{shape}->{out} k={kernel} s={stride} p={padding} op={extra} d={dilation} g={groups} "
                         f"bias={biased} {dtype}")
                settings = dict(stride=pair(stride), padding=pair(padding), extra=pair(extra), dilation=pair(dilation),
                                groups=groups)
                named = {"input": x, "weight": w, "bias": b}
                for op, wrt, leaf in zip(("transpose", "transpose_weight"), named, leaves):
                    others = {name: cases.tensor(v) for name, v in named.items() if v is not None and name != wrt}
                    cases.add(label, op, named[wrt], expected.detach(), (sensitivity, leaf.grad), **settings, **others)


def norm_cases(cases):
    seed = 9500
    # [N,C], [N,C,L] and images; groups of one, several and every channel.
    for shape, groups in (((5, 6), (1, 2, 3)), ((3, 4, 11), (1, 2, 4)), ((4, 6, 7, 9), (1, 3, 6)), ((2, 32, 24, 24), (8,))):
        for dtype in (torch.float32, torch.float64):
            seed += 1
            channels = shape[1]
            x = random_image(shape, dtype, seed) * 3 - 1
            weight = random_image((channels,), dtype, seed + 1) + 0.5
            bias = random_image((channels,), dtype, seed + 2) - 0.5
            mean = random_image((channels,), dtype, seed + 3) - 0.5
            variance = random_image((channels,), dtype, seed + 4) + 0.2
            sensitivity = random_image(shape, dtype, seed + 5) - 0.5
            given = dict(weight=cases.tensor(weight), bias=cases.tensor(bias))
            running = dict(mean=cases.tensor(mean), variance=cases.tensor(variance), **given)

            def one(label, op, call, **settings):
                leaf = x.clone().requires_grad_(True)
                expected = call(leaf)
                (expected * sensitivity).sum().backward()
                cases.add(f"{label} {shape} {dtype}", op, x, expected.detach(), (sensitivity, leaf.grad), **settings)

            for g in groups:
                values = channels // g * x[0, 0].numel()  # per group
                # One value cannot be normalized. Two always come out as -1 and 1, so their gradient is almost nothing
                # and, in Float32, mostly rounding.
                if values == 1 or (values == 2 and dtype == torch.float32):
                    continue
                one(f"groups={g}", "group_norm", lambda v: F.group_norm(v, g, weight, bias), groups=g, **given)
            one("training", "batch_norm",
                lambda v: F.batch_norm(v, mean.clone(), variance.clone(), weight, bias, True), **running)
            one("eval", "batch_eval",
                lambda v: F.batch_norm(v, mean.clone(), variance.clone(), weight, bias, False), **running)


def tf_same(x, kernel, stride, dilation, value=0.0):
    """x padded as TensorFlow's "SAME" pads it for this window."""
    around = []
    for axis in (1, 0):  # F.pad takes the last dimension first
        size = x.shape[2 + axis]
        out = -(-size // stride[axis])
        extra = max((out - 1) * stride[axis] + dilation[axis] * (kernel[axis] - 1) + 1 - size, 0)
        around += [extra // 2, extra - extra // 2]
    return F.pad(x, around, value=value)


def same_cases(cases):
    """TensorFlow's "SAME" padding. TensorFlow is not needed: torch pads by its rule, then works without padding."""
    pair = lambda v: f"{v[0]},{v[1]}"
    one = (1, 1)

    def average(v, kernel, stride):  # padded places count neither in the sum nor in the divisor
        inside = tf_same(torch.ones_like(v), kernel, stride, one)
        return F.avg_pool2d(tf_same(v, kernel, stride, one), kernel, stride) / F.avg_pool2d(inside, kernel, stride)

    seed = 9000
    for shape in ((2, 3, 7, 10), (1, 2, 8, 8)):
        for kernel, stride in (((2, 2), (2, 2)), ((3, 3), (2, 2)), ((3, 3), (1, 1)), ((4, 2), (3, 3)), ((2, 2), (1, 1))):
            for dtype in (torch.float32, torch.float64):
                seed += 1
                x = random_image(shape, dtype, seed) - 0.5
                label = f"same k={kernel} s={stride} {dtype} {shape}"
                common = dict(kernel=pair(kernel), stride=pair(stride), padding="0,0", ceil=0, same=1)
                pooled(cases, label, "max_pool", x,
                       lambda v: F.max_pool2d(tf_same(v, kernel, stride, one, float("-inf")), kernel, stride), seed,
                       dilation="1,1", **common)
                pooled(cases, label, "avg_pool", x, lambda v: average(v, kernel, stride), seed, include=1, **common)
                dilation = (2, 2) if stride == (1, 1) else one
                w = random_image((4, shape[1], *kernel), dtype, seed + 1) - 0.5
                leaf = x.clone().requires_grad_(True)
                expected = F.conv2d(tf_same(leaf, kernel, stride, dilation), w, None, stride, 0, dilation)
                sensitivity = (random_image(expected.shape, dtype, seed + 2) - 0.5) / 4
                (expected * sensitivity).sum().backward()
                cases.add(f"{label} d={dilation}", "conv", x, expected.detach(), (sensitivity, leaf.grad), same=1,
                          stride=pair(stride), padding="0,0", dilation=pair(dilation), groups=1,
                          weight=cases.tensor(w))


if __name__ == "__main__":
    sys.exit(compare(__doc__, (interpolate_cases, pad_cases, pooling_cases, large_window_cases, conv_cases, same_cases,
                      transpose_cases, norm_cases, grid_cases)))
