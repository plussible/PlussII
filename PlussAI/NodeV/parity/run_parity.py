#!/usr/bin/env python
"""Compare NodeV with torchvision, value for value.

    python run_parity.py <build directory>/PlussAI/NodeV/parity/insight_parity_runner [--device mps|cuda]

Run it with an interpreter that has torch, torchvision, numpy and Pillow. Exit code 0 means every case agreed.
"""

import io
import sys
from pathlib import Path

import numpy as np
import torch
import torch.nn.functional as F
from PIL import Image
from scipy import ndimage
from torchvision import ops, tv_tensors
from torchvision.models.detection import _utils as det_utils
from torchvision.models.detection.anchor_utils import AnchorGenerator
from torchvision.io import ImageReadMode, decode_image, encode_jpeg, encode_png
from torchvision.transforms.v2 import functional as TF

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools" / "parity"))
from harness import compare, random_image  # noqa: E402


def picture(height=48, width=64, channels=3):
    """A picture with smooth gradients, edges and noise, so that codecs have something to do."""
    rng = np.random.default_rng(7)
    y, x = np.mgrid[0:height, 0:width]
    planes = [(x * 4) % 256, (y * 5) % 256, ((x // 8 + y // 8) % 2) * 220, (x + y) % 256]
    array = np.stack(planes[:channels], axis=-1).astype(np.int16) + rng.integers(-12, 13, (height, width, channels))
    return np.clip(array, 0, 255).astype(np.uint8)


def encoded_files():
    rgb, rgba, grey = picture(), picture(channels=4), picture(channels=1)[..., 0]

    def saved(image, kind, **options):
        buffer = io.BytesIO()
        image.save(buffer, kind, **options)
        return torch.frombuffer(bytearray(buffer.getvalue()), dtype=torch.uint8)

    yield "jpeg rgb", saved(Image.fromarray(rgb), "JPEG", quality=90)
    yield "jpeg rgb progressive", saved(Image.fromarray(rgb), "JPEG", quality=70, progressive=True)
    yield "jpeg grey", saved(Image.fromarray(grey), "JPEG")
    yield "jpeg cmyk", saved(Image.fromarray(rgb).convert("CMYK"), "JPEG", quality=95)
    yield "png rgb", saved(Image.fromarray(rgb), "PNG")
    yield "png rgba", saved(Image.fromarray(rgba), "PNG")
    yield "png grey", saved(Image.fromarray(grey), "PNG")
    yield "png grey alpha", saved(Image.fromarray(rgba[..., :2], "LA"), "PNG")
    yield "png palette", saved(Image.fromarray(rgb).quantize(64), "PNG")
    yield "png one bit", saved(Image.fromarray(grey).convert("1"), "PNG")
    yield "png sixteen bit", saved(Image.fromarray(grey.astype(np.uint16) * 257), "PNG")
    yield "webp rgb", saved(Image.fromarray(rgb), "WEBP", quality=80)
    yield "webp rgba", saved(Image.fromarray(rgba), "WEBP", lossless=True)


def codec_cases(cases):
    modes = ["UNCHANGED", "GRAY", "GRAY_ALPHA", "RGB", "RGB_ALPHA"]
    for name, data in encoded_files():
        for mode in modes:
            # torchvision garbles these two: it neither unpacks nor adds the alpha it promises.
            if name == "png palette" and mode in ("GRAY_ALPHA", "RGB_ALPHA"):
                continue
            if name == "png one bit" and mode in ("GRAY_ALPHA", "RGB_ALPHA"):
                continue
            # torchvision ignores a grey request for WebP and returns colour; insight::decode returns grey.
            if name.startswith("webp") and mode in ("GRAY", "GRAY_ALPHA"):
                continue
            try:
                expected = decode_image(data, getattr(ImageReadMode, mode))
            except RuntimeError:
                continue
            cases.add(f"{name} {mode}", "decode", data, expected, mode=mode)
    for channels in (1, 3):
        x = torch.from_numpy(picture(channels=channels)).permute(2, 0, 1).contiguous()
        for quality in (30, 75, 95):
            cases.add(f"{channels} channels q{quality}", "encode_jpeg", x, encode_jpeg(x, quality=quality), quality=quality)
        for level in (1, 6):
            cases.add(f"{channels} channels level {level}", "encode_png", x, encode_png(x, compression_level=level),
                      level=level)


def bytes_through_float(x, size, antialias):
    """torchvision's bilinear resize of 8-bit pictures on a GPU, and on processors without AVX2: through float, then
    rounded. With AVX2 it uses other arithmetic and differs by one in places, so the reference is built here rather than
    taken from TF.resize, whose answer depends on the machine. `ties` marks values exactly between two integers, which
    can round either way."""
    batch = x.reshape(-1, *x.shape[-3:])
    options = {"size": list(size), "mode": "bilinear", "align_corners": False, "antialias": antialias}
    shape = (*x.shape[:-2], *size)
    expected = F.interpolate(batch.float(), **options).round().to(torch.uint8).reshape(shape)
    exact = F.interpolate(batch.double(), **options)
    return expected, ((exact - exact.floor() - 0.5).abs() < 1e-4).reshape(shape)


def some_boxes(count, seed, size=200.0):
    generator = torch.Generator().manual_seed(seed)
    corner = torch.rand(count, 2, generator=generator) * size
    extent = torch.rand(count, 2, generator=generator) * size * 0.4 + 1
    return torch.cat([corner, corner + extent], 1)


def with_gradient(function, x, seed=3):
    leaf = x.clone().requires_grad_(True)
    out = function(leaf)
    sensitivity = torch.rand(out.shape, dtype=out.dtype, generator=torch.Generator().manual_seed(seed))
    (out * sensitivity).sum().backward()
    return out.detach(), (sensitivity, leaf.grad)


def box_cases(cases):
    a, b = some_boxes(23, 1), some_boxes(17, 2)
    for source in ("xyxy", "xywh", "cxcywh"):
        for target in ("xyxy", "xywh", "cxcywh"):
            given = ops.box_convert(a, "xyxy", source)
            cases.add(f"{source} {target}", "box_convert", given, ops.box_convert(given, source, target),
                      **{"from": source, "to": target})
    cases.add("23", "box_area", a, ops.box_area(a))
    pairwise = {"iou": ops.box_iou, "giou": ops.generalized_box_iou, "diou": ops.distance_box_iou,
                "ciou": ops.complete_box_iou}
    for kind, function in pairwise.items():
        cases.add(kind, "box_iou", torch.cat([a, b]), function(a, b), n=len(a), kind=kind)
    losses = {"giou": ops.generalized_box_iou_loss, "diou": ops.distance_box_iou_loss,
              "ciou": ops.complete_box_iou_loss}
    predicted, target = some_boxes(40, 3, 60.0), some_boxes(40, 4, 60.0)
    for kind, function in losses.items():
        both = torch.cat([predicted, target])
        expected, gradient = with_gradient(lambda x: function(x[:40], x[40:], reduction="none"), both)
        cases.add(kind, "box_loss", both, expected, gradient=gradient, n=40, kind=kind)
    wide = some_boxes(30, 5) - 40
    cases.add("30", "clip_boxes", wide, ops.clip_boxes_to_image(wide, (120, 90)), height=120, width=90)

    coder = det_utils.BoxCoder((10.0, 10.0, 5.0, 5.0))
    boxes, anchors = some_boxes(25, 6), some_boxes(25, 7)
    offsets = coder.encode_single(boxes, anchors)
    cases.add("25", "encode_boxes", torch.cat([boxes, anchors]), offsets, n=25, weights="10,10,5,5")
    cases.add("25", "decode_boxes", torch.cat([offsets, anchors]), coder.decode_single(offsets, anchors), n=25,
              weights="10,10,5,5")

    for count, threshold, seed in ((1, 0.5, 8), (60, 0.5, 9), (500, 0.3, 10), (3000, 0.7, 11), (5000, 0.5, 12)):
        boxes = some_boxes(count, seed, 300.0)
        # Distinct scores: the order of equal ones is anyone's choice.
        scores = torch.randperm(count, generator=torch.Generator().manual_seed(seed + 100)).float() / count
        scored = torch.cat([boxes, scores[:, None]], 1)
        cases.add(f"{count} {threshold}", "nms", scored, ops.nms(boxes, scores, threshold), threshold=threshold)
        groups = torch.randint(0, 4, (count,), generator=torch.Generator().manual_seed(seed + 200))
        cases.add(f"{count} {threshold}", "batched_nms", torch.cat([scored, groups[:, None].float()], 1),
                  ops.batched_nms(boxes, scores, groups, threshold), threshold=threshold)

    for rows, columns, stride, sizes, ratios in ((3, 4, 16, (32,), (0.5, 1.0, 2.0)), (5, 5, 8, (32, 40, 51), (1.0,))):
        maker = AnchorGenerator(sizes=(sizes,), aspect_ratios=(ratios,))
        maker.set_cell_anchors(torch.float32, torch.device("cpu"))
        grid = maker.grid_anchors([[rows, columns]], [[torch.tensor(stride), torch.tensor(stride)]])[0]
        cases.add(f"{rows}x{columns}", "grid_anchors", torch.zeros(1), grid, rows=rows, columns=columns,
                  stride=stride, sizes=",".join(map(str, sizes)), ratios=",".join(map(str, ratios)))

    overlaps = ops.box_iou(some_boxes(6, 13, 60.0), some_boxes(300, 14, 60.0))
    for high, low, best in ((0.5, 0.4, True), (0.7, 0.3, False), (0.6, 0.6, True)):
        matcher = det_utils.Matcher(high, low, allow_low_quality_matches=best)
        cases.add(f"{high} {low} {best}", "match_boxes", overlaps, matcher(overlaps), high=high, low=low,
                  best=int(best))

    generator = torch.Generator().manual_seed(15)
    masks = torch.rand(5, 31, 47, generator=generator) > 0.995
    masks[:, 3, 4] = True
    cases.add("5", "mask_boxes", masks, ops.masks_to_boxes(masks))

    spiral = np.zeros((41, 41), bool)
    for ring in range(0, 20, 2):
        spiral[ring, ring:41 - ring] = spiral[40 - ring, ring:41 - ring] = True
        spiral[ring:41 - ring, 40 - ring] = spiral[ring + 2:41 - ring, ring] = True
        spiral[ring + 2, ring:ring + 2] = True
    shapes = {"spiral": spiral, "empty": np.zeros((9, 7), bool), "full": np.ones((12, 30), bool)}
    for density, seed in ((0.2, 1), (0.45, 2), (0.6, 3), (0.8, 4)):
        shapes[f"noise {density}"] = np.random.default_rng(seed).random((64, 83)) < density
    for name, mask in shapes.items():
        for diagonal in (False, True):
            labels, _ = ndimage.label(mask, structure=ndimage.generate_binary_structure(2, 2 if diagonal else 1))
            cases.add(f"{name} diagonal={diagonal}", "components", torch.from_numpy(mask),
                      torch.from_numpy(labels.astype(np.int64)), diagonal=int(diagonal))


def loss_cases(cases):
    generator = torch.Generator().manual_seed(21)
    logits = torch.randn(40, 7, generator=generator) * 3
    targets = (torch.rand(40, 7, generator=generator) > 0.8).float()
    both = torch.cat([logits, targets])
    for alpha, gamma in ((0.25, 2.0), (-1.0, 2.0), (0.6, 0.0)):
        expected, gradient = with_gradient(
            lambda x: ops.sigmoid_focal_loss(x[:40], x[40:].detach(), alpha, gamma, reduction="mean"), both)
        # The targets are not something to learn: their gradient is left out of the comparison.
        gradient[1][40:] = 0
        cases.add(f"{alpha} {gamma}", "focal", both, expected, n=40, alpha=alpha, gamma=gamma)
    for classes in (1, 4):
        scores = torch.randn(3, classes, 9, 11, generator=generator)
        wanted = torch.randint(0, max(classes, 2), (3, 9, 11), generator=generator)
        probability = scores.sigmoid() if classes == 1 else scores.softmax(1)
        total = 0
        for c in range(classes):
            truth = (wanted if classes == 1 else (wanted == c)).float()
            shared = (probability[:, c] * truth).sum()
            total = total + (2 * shared + 1) / (probability[:, c].sum() + truth.sum() + 1)
        cases.add(f"{classes} classes", "dice", torch.cat([scores, wanted[:, None].float()], 1), 1 - total / classes)


def ssim_by_hand(x, y, peak, window=11, sigma=1.5):
    """Wang et al.'s formula with the whole 2D window at once, one number per picture."""
    line = torch.exp(-(torch.arange(window, dtype=torch.float32) - (window - 1) / 2) ** 2 / (2 * sigma ** 2))
    line /= line.sum()
    channels = x.shape[-3]
    kernel = torch.outer(line, line).expand(channels, 1, window, window).to(x.dtype)
    mean = lambda v: F.conv2d(v, kernel, groups=channels)
    mx, my = mean(x), mean(y)
    vx, vy, vxy = mean(x * x) - mx * mx, mean(y * y) - my * my, mean(x * y) - mx * my
    c1, c2 = (0.01 * peak) ** 2, (0.03 * peak) ** 2
    return (((2 * mx * my + c1) * (2 * vxy + c2)) / ((mx * mx + my * my + c1) * (vx + vy + c2))).mean((1, 2, 3))


def restoration_cases(cases):
    generator = torch.Generator().manual_seed(31)
    for factor in (2, 3):
        x = torch.randn(2, 2 * factor * factor, 4, 5, generator=generator)
        cases.add(f"by {factor}", "pixel_shuffle", x, F.pixel_shuffle(x, factor), factor=factor)
        wide = torch.randn(2, 3, 4 * factor, 2 * factor, generator=generator)
        cases.add(f"by {factor}", "pixel_unshuffle", wide, F.pixel_unshuffle(wide, factor), factor=factor)
    for peak in (1.0, 255.0):
        truth = torch.rand(2, 3, 24, 31, generator=generator) * peak
        noisy = (truth + torch.randn(truth.shape, generator=generator) * 0.1 * peak).clamp(0, peak)
        both = torch.stack([noisy, truth])
        error = ((noisy - truth) ** 2).mean((1, 2, 3))
        cases.add(f"peak {peak}", "psnr", both, 10 * torch.log10(peak ** 2 / error), peak=peak)
        cases.add(f"peak {peak}", "ssim", both, ssim_by_hand(noisy, truth, peak), peak=peak)


def moved_box_cases(cases):
    height, width = 120, 160
    boxes = tv_tensors.BoundingBoxes(ops.clip_boxes_to_image(some_boxes(30, 22, 130.0), (height, width)),
                                     format="XYXY", canvas_size=(height, width))

    def add(label, op, expected, **settings):
        cases.add(label, f"moved_{op}", boxes.as_subclass(torch.Tensor), expected.as_subclass(torch.Tensor),
                  height=height, width=width, **settings)

    def listed(*values):
        return ",".join(map(str, values))

    add("30", "hflip", TF.horizontal_flip(boxes))
    add("30", "vflip", TF.vertical_flip(boxes))
    add("up", "resize", TF.resize(boxes, [200, 300]), values=listed(200, 300))
    add("down", "resize", TF.resize(boxes, [33, 41]), values=listed(33, 41))
    for window in ((10, 20, 60, 70), (-5, -9, 150, 200)):
        add(str(window), "crop", TF.crop(boxes, *window), values=listed(*window))
    for angle in (17.0, -48.0, 90.0, 180.0, 233.0):
        for expand in (False, True):
            turned = TF.rotate(boxes, angle, expand=expand)
            expected = turned.as_subclass(torch.Tensor).clone()
            if expand:
                # torchvision sets the boxes against the exact outline of the turned picture; the picture itself sits in
                # the middle of a canvas of whole pixels, and NodeV puts the boxes where the pixels are.
                c, s = abs(np.cos(np.radians(angle))), abs(np.sin(np.radians(angle)))
                # (The canvas torchvision records for the boxes is at some angles a pixel off the turned picture's size.)
                new_height, new_width = TF.rotate(torch.zeros(1, height, width), angle, expand=True).shape[-2:]
                across = (new_width - (width * c + height * s)) / 2
                down = (new_height - (width * s + height * c)) / 2
                expected += torch.tensor([across, down, across, down], dtype=expected.dtype)
            add(f"{angle} {expand}", "rotate", expected, values=listed(angle), expand=int(expand))
    for angle, move, scale, shear in ((20, (5, -7), 1.2, (0, 0)), (-35, (0, 0), 0.7, (10, 5)), (0, (30, 12), 1, (-12, 0))):
        add(f"{angle} {move} {scale} {shear}", "affine", TF.affine(boxes, angle, list(move), scale, list(shear)),
            values=listed(angle, *move, scale, *shear))


def transform_cases(cases):
    interpolation = {"nearest": TF.InterpolationMode.NEAREST, "nearest-exact": TF.InterpolationMode.NEAREST_EXACT,
                     "bilinear": TF.InterpolationMode.BILINEAR, "bicubic": TF.InterpolationMode.BICUBIC}
    images = [((3, 57, 83), torch.uint8), ((3, 57, 83), torch.float32), ((2, 3, 40, 31), torch.uint8),
              ((1, 64, 48), torch.float64)]
    for index, (shape, dtype) in enumerate(images):
        x = random_image(shape, dtype, 40 + index)
        label = f"{shape} {dtype}"
        for mode, enum in interpolation.items():
            for antialias in (True, False):
                for size in ((24, 32), (90, 100)):
                    if dtype == torch.uint8 and mode == "bilinear":
                        expected, ties = bytes_through_float(x, size, antialias)
                    else:
                        expected = TF.resize(x, list(size), interpolation=enum, antialias=antialias)
                        ties = None
                    cases.add(f"{label} {mode} aa={antialias} {size}", "resize", x, expected, ties=ties,
                              size=f"{size[0]},{size[1]}", mode=mode, aa=int(antialias))
        for size, longest in ((20, None), (45, 50), (100, None)):
            expected = TF.resize(x, [size], max_size=longest, antialias=True)
            ties = None
            if dtype == torch.uint8:
                expected, ties = bytes_through_float(x, expected.shape[-2:], True)
            extra = {} if longest is None else {"max": longest}
            cases.add(f"{label} edge {size} max {longest}", "resize_edge", x, expected, ties=ties, size=size,
                      mode="bilinear", aa=1, **extra)
        for top, left, height, width in ((5, 7, 20, 30), (-4, -6, 30, 40), (30, 20, 50, 90), (100, 100, 5, 5)):
            cases.add(f"{label} {(top, left, height, width)}", "crop", x, TF.crop(x, top, left, height, width),
                      top=top, left=left, height=height, width=width)
        for size in ((20, 20), (21, 30), (70, 100), (61, 20), (18, 91)):
            cases.add(f"{label} {size}", "center_crop", x, TF.center_crop(x, list(size)), size=f"{size[0]},{size[1]}")
        cases.add(label, "hflip", x, TF.horizontal_flip(x))
        cases.add(label, "vflip", x, TF.vertical_flip(x))
        if shape[-3] in (1, 3):
            for channels in (1, 3):
                expected = TF.rgb_to_grayscale(x, channels)
                cases.add(f"{label} {channels}", "grayscale", x, expected, channels=channels)
        if dtype.is_floating_point:
            mean, std = [0.485, 0.456, 0.406][:shape[-3]], [0.229, 0.224, 0.225][:shape[-3]]
            cases.add(label, "normalize", x, TF.normalize(x, mean, std), mean=",".join(map(str, mean)),
                      std=",".join(map(str, std)))
    types = {"uint8": torch.uint8, "uint16": torch.uint16, "float32": torch.float32, "float64": torch.float64}
    for source_name, source in types.items():
        x = random_image((3, 20, 30), source, 77)
        if source.is_floating_point:
            x.flatten()[:4] = torch.tensor([0.0, 1.0, 0.5, 1.0 / 255.0], dtype=source)
        for target_name, target in types.items():
            for scale in (False, True):
                if source.is_floating_point and not target.is_floating_point and not scale:
                    continue  # truncating values in 0..1 says nothing
                if source == torch.uint16 and target == torch.uint8 and not scale:
                    continue  # out of range without scaling
                expected = TF.to_dtype(x, target, scale=scale)
                if source == torch.float32 and target == torch.uint16 and scale:
                    # torchvision's factor rounds to 65536 in float32 and 1.0 wraps to 0; insight::to_dtype gives 65535.
                    expected = torch.from_numpy(np.where(x.numpy() == 1.0, 65535, expected.numpy()).astype(np.uint16))
                cases.add(f"{source_name}->{target_name} scale={scale}", "to_dtype", x, expected, dtype=target_name,
                          scale=int(scale))


IMAGES = [((3, 37, 53), torch.uint8), ((3, 37, 53), torch.float32), ((2, 3, 24, 24), torch.uint8),
          ((1, 31, 20), torch.float64), ((3, 20, 41), torch.uint16)]


def color_cases(cases):
    adjustments = {"brightness": (TF.adjust_brightness, (0.0, 0.4, 1.0, 1.7)),
                   "contrast": (TF.adjust_contrast, (0.0, 0.4, 1.0, 1.7)),
                   "saturation": (TF.adjust_saturation, (0.0, 0.4, 1.0, 1.7)),
                   "hue": (TF.adjust_hue, (-0.5, -0.2, 0.0, 0.1, 0.5))}
    for index, (shape, dtype) in enumerate(IMAGES):
        x = random_image(shape, dtype, 60 + index)
        if shape[-3] == 3:
            # Grey, black, white and the pure colours, where the hue formulas have their corners.
            corners = torch.tensor([[0, 0, 0], [1, 1, 1], [.5, .5, .5], [1, 0, 0], [0, 1, 0], [0, 0, 1], [1, 1, 0]])
            limit = 1 if dtype.is_floating_point else torch.iinfo(dtype).max
            x.reshape(-1, *shape[-3:])[0, :, 0, :len(corners)] = (corners.T.double() * limit).to(dtype)
        for name, (function, factors) in adjustments.items():
            for factor in factors:
                expected = function(x, factor)
                if name == "hue" and dtype == torch.uint16:
                    # torchvision's way back to 16 bits wraps 1.0 to 0, as in to_dtype below; adjust_hue gives 65535.
                    full = function(TF.to_dtype(x, torch.float32, scale=True), factor) == 1.0
                    expected = torch.from_numpy(np.where(full.numpy(), 65535, expected.numpy()).astype(np.uint16))
                ties = None
                if name == "hue" and dtype == torch.uint16 and cases.device != "cpu":
                    ties = torch.ones(x.shape, dtype=torch.bool)  # one level of 65535: the device's float rounding
                if name == "saturation" and dtype == torch.uint8:
                    # An exact integer that torchvision's rounding leaves just short of, and so truncates one lower.
                    exact = x.double() * factor + TF.rgb_to_grayscale(x, 1).double() * (1 - factor)
                    ties = (exact - exact.round()).abs() < 1e-3
                cases.add(f"{shape} {dtype} {factor}", name, x, expected, ties=ties, factor=factor)


def halves(function, x):
    """Where a warped integer image's exact value lies between two integers: either rounding of it is right."""
    if x.dtype.is_floating_point:
        return None
    exact = function(x.double())
    return (exact - exact.floor() - 0.5).abs() < 1e-3


def warp_cases(cases):
    modes = {"nearest": TF.InterpolationMode.NEAREST, "bilinear": TF.InterpolationMode.BILINEAR}
    text = lambda values: ",".join(map(str, values))
    for index, (shape, dtype) in enumerate(IMAGES):
        if dtype == torch.uint16:
            continue  # torch cannot sample 16-bit images
        x = random_image(shape, dtype, 80 + index)
        fill = [0.2, 0.5, 0.7][:shape[-3]] if dtype.is_floating_point else [30, 120, 200][:shape[-3]]
        for mode, enum in modes.items():
            for angle in (0.0, 17.0, 90.0, 133.5, 180.0, -90.0, 271.0):
                for expand in (False, True):
                    if (mode == "nearest" and not expand and angle % 180 == 90 and (shape[-1] - shape[-2]) % 2):
                        continue  # every position is exactly between two pixels: either one is right
                    turn = lambda v: TF.rotate(v, angle, interpolation=enum, expand=expand)
                    cases.add(f"{shape} {dtype} {mode} {angle} expand={expand}", "rotate", x, turn(x),
                              ties=halves(turn, x), angle=angle, mode=mode, expand=int(expand))
            for filled, center in ((fill, None), (None, (3.0, 7.0)), (fill[:1], (10.0, 2.0))):
                extra = {} if filled is None else {"fill": text(filled)}
                if center is not None:
                    extra["center"] = text(center)
                turn = lambda v: TF.rotate(v, 31.0, interpolation=enum, fill=filled,
                                           center=None if center is None else list(center))
                cases.add(f"{shape} {dtype} {mode} fill={filled} center={center}", "rotate", x, turn(x),
                          ties=halves(turn, x), angle=31.0, mode=mode, expand=0, **extra)
            for angle, move, scale, shear in ((0.0, (3, -2), 1.0, (0.0, 0.0)), (25.0, (0, 0), 1.3, (0.0, 0.0)),
                                              (-40.0, (5, 4), 0.7, (12.0, 0.0)), (10.0, (-3, 1), 1.1, (-8.0, 15.0))):
                for filled in (None, fill):
                    extra = {} if filled is None else {"fill": text(filled)}
                    warped = lambda v: TF.affine(v, angle, list(move), scale, list(shear), interpolation=enum,
                                                 fill=filled)
                    cases.add(f"{shape} {dtype} {mode} {angle} {move} {scale} {shear} fill={filled}", "affine", x,
                              warped(x), ties=halves(warped, x), angle=angle, translate=text(move), scale=scale,
                              shear=text(shear), mode=mode, **extra)


if __name__ == "__main__":
    sys.exit(compare(__doc__, (codec_cases, transform_cases, box_cases, loss_cases, moved_box_cases, color_cases, warp_cases, restoration_cases), host_ops=("decode", "encode_jpeg", "encode_png")))
