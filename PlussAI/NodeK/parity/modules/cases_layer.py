"""Normalisation, embedding, dropout, shuffle, pooling, flatten and convolution modules against torch and TensorFlow."""

import numpy as np
import torch
import torch.nn.functional as F
import tensorflow as tf

from framework import Case, NP_DTYPES


def rnd(shape, seed, dtype, scale=1.0, shift=0.0):
    return (np.random.default_rng(seed).standard_normal(shape) * scale + shift).astype(NP_DTYPES[dtype])


def nhwc(x):
    return tf.transpose(x, (0, 2, 3, 1))


def nchw(x):
    return tf.transpose(x, (0, 3, 1, 2))


def norms(dtype):
    cases = []
    x4 = rnd((4, 6, 5, 3), 1, dtype, 2.0, 0.5)
    x2 = rnd((5, 6), 2, dtype, 2.0, 0.5)
    w = rnd((6,), 3, dtype, 0.5, 1.0)
    b = rnd((6,), 4, dtype, 0.5)
    # Layer norm over the last dimension.
    for shape_name, x in (("[N, D]", x2), ("[N, T, D]", rnd((3, 4, 6), 5, dtype, 2.0, 0.5))):
        for eps in (1e-5, 1e-2):
            cases.append(Case("normalization", f"layer_norm {shape_name} eps={eps}", "norm.layer", {"eps": eps}, [x], {"weight": w, "bias": b},
                              torch=lambda a, weight, bias, e=eps: F.layer_norm(a, (6,), weight, bias, e),
                              tf=lambda a, weight, bias, e=eps: (lambda m, v: (a - m) / tf.sqrt(v + e) * weight + bias)(
                                  *tf.nn.moments(a, axes=[-1], keepdims=True)), dtype=dtype))
    # Batch norm: training (batch statistics, running values updated) and evaluation (running values used).
    run_mean = rnd((6,), 6, dtype, 0.3)
    run_var = np.abs(rnd((6,), 7, dtype, 0.3, 1.0))
    for momentum in (0.1, 0.4):
        for affine in (True, False):
            params = {"weight": w, "bias": b} if affine else {}
            params = {**params, "running_mean": run_mean, "running_var": run_var}

            def torch_bn(a, momentum=momentum, affine=affine, **p):
                rm, rv = p["running_mean"].detach().clone(), p["running_var"].detach().clone()
                y = F.batch_norm(a, rm, rv, p.get("weight"), p.get("bias"), True, momentum, 1e-5)
                return y, rm, rv

            def tf_bn(a, momentum=momentum, affine=affine, **p):
                layer = tf.keras.layers.BatchNormalization(axis=1, momentum=1 - momentum, epsilon=1e-5, center=affine, scale=affine, dtype=a.dtype.name)
                layer.build(a.shape)
                values = ([p["weight"], p["bias"]] if affine else []) + [p["running_mean"], p["running_var"]]
                layer.set_weights([np.asarray(v) for v in values])
                y = layer(a, training=True)
                mean, var = layer.moving_mean, layer.moving_variance
                return y, tf.convert_to_tensor(mean), tf.convert_to_tensor(var)

            cases.append(Case("normalization", f"batch_norm training momentum={momentum} affine={affine}", "norm.batch",
                              {"momentum": momentum, "mode": "train", "plain": 0 if affine else 1}, [x4], params,
                              torch=lambda a, m=momentum, af=affine, **p: torch_bn(a, m, af, **p), tf=lambda a, m=momentum, af=affine, **p: tf_bn(a, m, af, **p), dtype=dtype,
                              constant_params=("running_mean", "running_var"),
                              tf_convention="after a training step the running variance is updated with the unbiased batch variance in torch and NodeK (divide by n - 1) and with the biased one in TensorFlow (divide by n); output and gradients agree",
                              what="output, input gradient, weight and bias gradients, and the running mean and variance after one step"))
    cases.append(Case("normalization", "batch_norm evaluation", "norm.batch", {"mode": "eval"}, [x4],
                      {"weight": w, "bias": b, "running_mean": run_mean, "running_var": run_var},
                      torch=lambda a, weight, bias, running_mean, running_var: (
                          F.batch_norm(a, running_mean, running_var, weight, bias, False, 0.1, 1e-5), running_mean, running_var),
                      tf=lambda a, weight, bias, running_mean, running_var: (
                          tf.nn.batch_normalization(a, running_mean[None, :, None, None], running_var[None, :, None, None],
                                                    bias[None, :, None, None], weight[None, :, None, None], 1e-5),
                          running_mean, running_var), dtype=dtype,
                      constant_params=("running_mean", "running_var"), what="running statistics unchanged"))
    # Group norm.
    for groups in (1, 2, 3, 6):
        cases.append(Case("normalization", f"group_norm groups={groups}", "norm.group", {"groups": groups}, [x4], {"weight": w, "bias": b},
                          torch=lambda a, weight, bias, g=groups: F.group_norm(a, g, weight, bias, 1e-5),
                          tf=lambda a, weight, bias, g=groups: nchw(tf.keras.layers.GroupNormalization(
                              groups=g, axis=-1, epsilon=1e-5, dtype=a.dtype.name, gamma_initializer=tf.constant_initializer(np.asarray(weight)),
                              beta_initializer=tf.constant_initializer(np.asarray(bias)))(nhwc(a))), dtype=dtype))
    cases.append(Case("normalization", "group_norm without affine", "norm.group", {"groups": 2, "plain": 1}, [x4],
                      torch=lambda a: F.group_norm(a, 2, None, None, 1e-5), dtype=dtype))
    # Instance norm.
    for affine in (False, True):
        params = {"weight": w, "bias": b} if affine else {}
        cases.append(Case("normalization", f"instance_norm affine={affine}", "norm.instance", {"affine": int(affine)}, [x4], params,
                          torch=lambda a, **p: F.instance_norm(a, weight=p.get("weight"), bias=p.get("bias"), eps=1e-5),
                          tf=lambda a, **p: (lambda m, v: (a - m) / tf.sqrt(v + 1e-5) * (p["weight"][None, :, None, None] if "weight" in p else 1.0)
                                             + (p["bias"][None, :, None, None] if "bias" in p else 0.0))(
                              *tf.nn.moments(a, axes=[2, 3], keepdims=True)), dtype=dtype))
    return cases


def shuffles(dtype):
    cases = []
    x = rnd((2, 8, 3, 4), 11, dtype)
    for factor in (2,):
        cases.append(Case("layers", f"pixel_shuffle factor={factor}", "shuffle.pixel", {"factor": factor}, [x],
                          torch=lambda a, f=factor: F.pixel_shuffle(a, f), dtype=dtype))
    y = rnd((2, 3, 6, 4), 12, dtype)
    for factor in (2,):
        cases.append(Case("layers", f"pixel_unshuffle factor={factor}", "shuffle.pixel_un", {"factor": factor}, [y],
                          torch=lambda a, f=factor: F.pixel_unshuffle(a, f), dtype=dtype))
    z = rnd((3, 4, 5, 2), 13, dtype)
    for first in (1, 2):
        cases.append(Case("layers", f"flatten from dim {first}", "layer.flatten", {"first": first}, [z],
                          torch=lambda a, f=first: torch.flatten(a, f),
                          tf=lambda a, f=first: tf.reshape(a, list(a.shape[:f]) + [-1]), dtype=dtype))
    # Embedding.
    table = rnd((10, 4), 14, dtype)
    for name, idx in (("[N]", np.array([3, 0, 9, 3, 3, 1], dtype=np.int64)),
                      ("[N, T]", np.random.default_rng(15).integers(0, 10, (3, 5)).astype(np.int64))):
        cases.append(Case("layers", f"embedding {name} (repeated indices accumulate gradient)", "layer.embedding",
                          {"cardinality": 10, "hidden": 4}, [idx], {"weight": table},
                          torch=lambda i, weight: F.embedding(i, weight), tf=lambda i, weight: tf.gather(weight, i), dtype=dtype))
    # Dropout in evaluation mode is the identity; in training it keeps the expectation.
    d = rnd((6, 7), 16, dtype)
    cases.append(Case("layers", "dropout in evaluation mode", "layer.dropout_eval", {"p": 0.5}, [d],
                      torch=lambda a: F.dropout(a, 0.5, training=False), tf=lambda a: tf.nn.dropout(a, 0.0) if False else a * 1.0, dtype=dtype))
    big = rnd((200, 200), 17, dtype, 1.0, 3.0)

    def dropout_property(p):
        def check(y, gx, inputs, sens):
            x = inputs[0]
            dropped = float(np.mean(y == 0))
            kept = y != 0
            scale_ok = np.allclose(y[kept], x[kept] / (1 - p), rtol=1e-5)
            grad_ok = gx is not None and np.allclose(gx[kept], sens[kept] / (1 - p), rtol=1e-5) and np.all(gx[~kept] == 0)
            ok = abs(dropped - p) < 0.01 and scale_ok and grad_ok
            return bool(ok), f"dropped {dropped:.4f} (p={p}); kept values scaled by 1/(1-p): {scale_ok}; gradient follows the mask: {grad_ok}"
        return check

    for p in (0.1, 0.5):
        cases.append(Case("layers", f"dropout p={p} in training mode (property check)", "layer.dropout_train", {"p": p, "seed": 5}, [big],
                          dtype=dtype, prop=dropout_property(p), prop_shape=big.shape,
                          what="random, so not compared value for value: the fraction dropped, the 1/(1-p) scale of the kept values and the gradient mask are checked"))
    return cases


def pools(dtype):
    cases = []
    x = rnd((2, 3, 9, 8), 21, dtype)
    for kernel, stride, padding, ceil in ((2, 2, 0, 0), (3, 2, 1, 0), (3, 1, 0, 0), (2, 2, 0, 1), (3, 2, 1, 1)):
        base = {"kernel": kernel, "stride": stride, "padding": padding, "ceil": ceil}
        cases.append(Case("pooling", f"max_pool k={kernel} stride={stride} pad={padding} ceil={ceil}", "pool.max", base, [x],
                          torch=lambda a, k=kernel, s=stride, p=padding, c=ceil: F.max_pool2d(a, k, s, p, ceil_mode=bool(c)),
                          tf=(lambda a, k=kernel, s=stride: nchw(tf.nn.max_pool2d(nhwc(a), k, s, "VALID"))) if (padding, ceil) == (0, 0) else None,
                          dtype=dtype))
        for include in (1, 0):
            cases.append(Case("pooling", f"avg_pool k={kernel} stride={stride} pad={padding} ceil={ceil} include_pad={include}", "pool.avg",
                              {**base, "include": include}, [x],
                              torch=lambda a, k=kernel, s=stride, p=padding, c=ceil, i=include: F.avg_pool2d(
                                  a, k, s, p, ceil_mode=bool(c), count_include_pad=bool(i)),
                              tf=(lambda a, k=kernel, s=stride: nchw(tf.nn.avg_pool2d(nhwc(a), k, s, "VALID"))) if (padding, ceil) == (0, 0) else None,
                              dtype=dtype))
    cases.append(Case("pooling", "max_pool dilation=2", "pool.max", {"kernel": 2, "stride": 1, "dilation": 2}, [x],
                      torch=lambda a: F.max_pool2d(a, 2, 1, 0, dilation=2), dtype=dtype))
    cases.append(Case("pooling", "avg_pool divisor_override=4", "pool.avg", {"kernel": 3, "stride": 2, "divisor": 4}, [x],
                      torch=lambda a: F.avg_pool2d(a, 3, 2, 0, divisor_override=4), dtype=dtype))
    for kernel, stride in ((3, 2), (2, 2), (3, 3)):
        cases.append(Case("pooling", f"max_pool SAME k={kernel} stride={stride}", "pool.max", {"kernel": kernel, "stride": stride, "same": 1}, [x],
                          tf=lambda a, k=kernel, s=stride: nchw(tf.nn.max_pool2d(nhwc(a), k, s, "SAME")), dtype=dtype))
        cases.append(Case("pooling", f"avg_pool SAME k={kernel} stride={stride}", "pool.avg", {"kernel": kernel, "stride": stride, "same": 1}, [x],
                          tf=lambda a, k=kernel, s=stride: nchw(tf.nn.avg_pool2d(nhwc(a), k, s, "SAME")), dtype=dtype))
    for size in ((1, 1), (3, 3), (4, 5), (9, 8)):
        cases.append(Case("pooling", f"adaptive_avg_pool size={size}", "pool.adaptive_avg", {"size": f"{size[0]},{size[1]}"}, [x],
                          torch=lambda a, s=size: F.adaptive_avg_pool2d(a, s),
                          tf=(lambda a: tf.reduce_mean(a, axis=[2, 3], keepdims=True)) if size == (1, 1) else None, dtype=dtype))
        cases.append(Case("pooling", f"adaptive_max_pool size={size}", "pool.adaptive_max", {"size": f"{size[0]},{size[1]}"}, [x],
                          torch=lambda a, s=size: F.adaptive_max_pool2d(a, s),
                          tf=(lambda a: tf.reduce_max(a, axis=[2, 3], keepdims=True)) if size == (1, 1) else None, dtype=dtype))
    return cases


def convs(dtype):
    cases = []
    x = rnd((2, 4, 9, 8), 31, dtype)
    for cout, k, stride, padding, dilation, groups, bias in (
            (6, 3, 1, 0, 1, 1, True), (6, 3, 1, 1, 1, 1, True), (6, 3, 2, 1, 1, 1, False), (8, 3, 1, 2, 2, 1, True),
            (4, 3, 1, 1, 1, 4, True), (4, 3, 2, 1, 1, 2, True), (5, 1, 1, 0, 1, 1, True), (6, (3, 5), (1, 2), (1, 2), 1, 1, True)):
        kk = (k, k) if isinstance(k, int) else k
        ss = (stride, stride) if isinstance(stride, int) else stride
        pp = (padding, padding) if isinstance(padding, int) else padding
        weight = rnd((cout, 4 // groups, *kk), 32, dtype, 0.4)
        params = {"weight": weight, **({"bias": rnd((cout,), 33, dtype)} if bias else {})}
        settings = {"cout": cout, "k": f"{kk[0]},{kk[1]}", "stride": f"{ss[0]},{ss[1]}", "padding": f"{pp[0]},{pp[1]}",
                    "dilation": dilation, "groups": groups, "nobias": 0 if bias else 1}
        label = f"conv2d out={cout} k={kk} stride={ss} pad={pp} dilation={dilation} groups={groups} bias={bias}"

        def tf_conv(a, weight, bias=None, ss=ss, pp=pp, dilation=dilation):
            y = tf.nn.conv2d(nhwc(a), tf.transpose(weight, (2, 3, 1, 0)), strides=list(ss), dilations=[dilation, dilation],
                             padding=[[0, 0], [pp[0], pp[0]], [pp[1], pp[1]], [0, 0]])
            return nchw(y + bias if bias is not None else y)

        cases.append(Case("convolution", label, "conv.2d", settings, [x], params,
                          torch=lambda a, weight, bias=None, ss=ss, pp=pp, d=dilation, g=groups: F.conv2d(a, weight, bias, ss, pp, d, g),
                          tf=tf_conv if groups == 1 and dilation == 1 else None, dtype=dtype,
                          what="TensorFlow has no CPU backward for dilated convolution, so those cases run against torch only" if dilation > 1 else ""))
    # TensorFlow "SAME" padding.
    for stride in (1, 2):
        weight = rnd((5, 4, 3, 3), 34, dtype, 0.4)
        cases.append(Case("convolution", f"conv2d SAME stride={stride}", "conv.2d",
                          {"cout": 5, "k": "3,3", "stride": f"{stride},{stride}", "same": 1, "nobias": 1}, [x], {"weight": weight},
                          tf=lambda a, weight, s=stride: nchw(tf.nn.conv2d(nhwc(a), tf.transpose(weight, (2, 3, 1, 0)), strides=[s, s], padding="SAME")),
                          dtype=dtype))
    # 1-D.
    x1 = rnd((3, 4, 11), 35, dtype)
    for cout, k, stride, padding, dilation, groups in ((6, 3, 1, 0, 1, 1), (6, 3, 2, 1, 1, 1), (4, 3, 1, 2, 2, 2), (5, 5, 1, 2, 1, 1)):
        weight = rnd((cout, 4 // groups, k), 36, dtype, 0.4)
        bias = rnd((cout,), 37, dtype)
        cases.append(Case("convolution", f"conv1d out={cout} k={k} stride={stride} pad={padding} dilation={dilation} groups={groups}", "conv.1d",
                          {"cout": cout, "k": k, "stride": stride, "padding": padding, "dilation": dilation, "groups": groups}, [x1],
                          {"weight": weight, "bias": bias},
                          torch=lambda a, weight, bias, s=stride, p=padding, d=dilation, g=groups: F.conv1d(a, weight, bias, s, p, d, g),
                          tf=(lambda a, weight, bias, s=stride, p=padding, d=dilation: tf.transpose(tf.nn.conv1d(
                              tf.pad(tf.transpose(a, (0, 2, 1)), [[0, 0], [p, p], [0, 0]]), tf.transpose(weight, (2, 1, 0)), stride=s, padding="VALID",
                              dilations=d) + bias, (0, 2, 1))) if groups == 1 and dilation == 1 else None, dtype=dtype))
    # 3-D.
    x3 = rnd((2, 3, 5, 6, 4), 38, dtype)
    for cout, k, stride, padding in ((4, 3, 1, 0), (4, 3, 2, 1), (3, 2, 1, 1)):
        weight = rnd((cout, 3, k, k, k), 39, dtype, 0.4)
        bias = rnd((cout,), 40, dtype)
        cases.append(Case("convolution", f"conv3d out={cout} k={k} stride={stride} pad={padding}", "conv.3d",
                          {"cout": cout, "k": k, "stride": stride, "padding": padding}, [x3], {"weight": weight, "bias": bias},
                          torch=lambda a, weight, bias, s=stride, p=padding: F.conv3d(a, weight, bias, s, p),
                          tf=lambda a, weight, bias, s=stride, p=padding: tf.transpose(tf.nn.conv3d(
                              tf.pad(tf.transpose(a, (0, 2, 3, 4, 1)), [[0, 0], [p, p], [p, p], [p, p], [0, 0]]), tf.transpose(weight, (2, 3, 4, 1, 0)),
                              strides=[1, s, s, s, 1], padding="VALID") + bias, (0, 4, 1, 2, 3)), dtype=dtype))
    # Transposed convolution.
    xt = rnd((2, 4, 5, 6), 41, dtype)
    for cout, k, stride, padding, extra, dilation, groups in ((6, 3, 1, 0, 0, 1, 1), (6, 3, 2, 1, 1, 1, 1), (4, 4, 2, 1, 0, 1, 1),
                                                              (6, 3, 2, 0, 0, 2, 1), (4, 3, 2, 1, 1, 1, 2)):
        weight = rnd((4, cout // groups, k, k), 42, dtype, 0.4)
        bias = rnd((cout,), 43, dtype)

        def tf_t(a, weight, bias, s=stride, p=padding, e=extra, d=dilation, k=k):
            n, c, h, w_ = a.shape
            oh = (h - 1) * s + d * (k - 1) + 1
            ow = (w_ - 1) * s + d * (k - 1) + 1
            y = tf.nn.conv2d_transpose(nhwc(a), tf.transpose(weight, (2, 3, 1, 0)), output_shape=[n, oh, ow, weight.shape[1]],
                                       strides=s, padding="VALID", dilations=d)
            keep = min(e, p)  # output padding first gives back the cropped border, then adds zeros
            y = y[:, p:oh - p + keep, p:ow - p + keep, :]
            if e - keep:
                y = tf.pad(y, [[0, 0], [0, e - keep], [0, e - keep], [0, 0]])
            return nchw(y + bias)

        cases.append(Case("convolution", f"conv_transpose2d out={cout} k={k} stride={stride} pad={padding} extra={extra} dilation={dilation} groups={groups}",
                          "conv.transpose2d", {"cout": cout, "k": f"{k},{k}", "stride": f"{stride},{stride}", "padding": f"{padding},{padding}",
                                               "extra": f"{extra},{extra}", "dilation": dilation, "groups": groups},
                          [xt], {"weight": weight, "bias": bias},
                          torch=lambda a, weight, bias, s=stride, p=padding, e=extra, d=dilation, g=groups: F.conv_transpose2d(a, weight, bias, s, p, e, g, d),
                          tf=tf_t if groups == 1 and dilation == 1 else None, dtype=dtype,
                          what="TensorFlow has no padding or output padding for transposed convolution: the full result is cropped and padded by hand"))
    return cases


def build():
    cases = []
    for dtype in ("float64", "float32"):
        cases += norms(dtype) + shuffles(dtype) + pools(dtype) + convs(dtype)
    return cases
