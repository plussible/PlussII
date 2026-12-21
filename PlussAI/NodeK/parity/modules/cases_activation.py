"""Activation modules against torch and TensorFlow."""

import numpy as np
import torch
import torch.nn.functional as F
import tensorflow as tf

from framework import Case, NP_DTYPES


def data(dtype, shape, seed, scale=2.0):
    return (np.random.default_rng(seed).standard_normal(shape) * scale).astype(NP_DTYPES[dtype])


def edge(dtype):
    """Values that stress the formulas: zeros, both signs, large magnitudes, the softplus threshold."""
    return np.array([[0.0, 1e-8, -1e-8, 0.5, -0.5, 1.0, -1.0], [19.9, 20.1, -19.9, -20.1, 35.0, -35.0, 3.0]], dtype=NP_DTYPES[dtype])


def build():
    cases = []
    for dtype in ("float64", "float32"):
        x = data(dtype, (4, 6), 1)
        wide = data(dtype, (3, 4, 5), 2)
        e = edge(dtype)

        def add(name, kind, settings, torch_fn, tf_fn, arrays=None, what="", **kw):
            for label, arrays_ in (("", arrays or [x]), (" (edge values)", [e]) if arrays is None else (None, None)):
                if label is None:
                    continue
                cases.append(Case("activation", name + label, kind, settings, arrays_, torch=torch_fn, tf=tf_fn, dtype=dtype, what=what, **kw))

        add("relu", "act.relu", {}, torch.relu, tf.nn.relu)
        add("sigmoid", "act.sigmoid", {}, torch.sigmoid, tf.math.sigmoid)
        add("tanh", "act.tanh", {}, torch.tanh, tf.math.tanh)
        add("silu", "act.silu", {}, F.silu, tf.nn.silu)
        add("identity", "act.identity", {}, lambda a: a * 1.0, lambda a: a * 1.0)
        for beta, threshold in ((1.0, 20.0), (2.5, 20.0), (1.0, 3.0)):
            add(f"softplus beta={beta} threshold={threshold}", "act.softplus", {"beta": beta, "threshold": threshold},
                lambda a, b=beta, t=threshold: F.softplus(a, beta=b, threshold=t),
                (lambda a: tf.math.softplus(a)) if (beta, threshold) == (1.0, 20.0) else None)
        for slope in (0.01, 0.2):
            add(f"leaky_relu slope={slope}", "act.leaky_relu", {"slope": slope},
                lambda a, s=slope: F.leaky_relu(a, s), lambda a, s=slope: tf.where(a > 0, a, a * s), what="TensorFlow's leaky_relu stores the slope as float32, so its reference is written out")
        for alpha in (1.0, 0.4):
            add(f"elu alpha={alpha}", "act.elu", {"alpha": alpha},
                lambda a, al=alpha: F.elu(a, alpha=al), lambda a, al=alpha: tf.keras.activations.elu(a, alpha=al))
        add("gelu (exact)", "act.gelu", {"tanh": 0}, lambda a: F.gelu(a), lambda a: tf.nn.gelu(a, approximate=False))
        add("gelu (tanh approximation)", "act.gelu", {"tanh": 1},
            lambda a: F.gelu(a, approximate="tanh"), lambda a: tf.nn.gelu(a, approximate=True),
            tf_convention="TensorFlow's float32 gradient of the tanh approximation is only good to about 1e-3 at inputs of 35 (the torch ~ TF column shows the two references disagree by the same amount); NodeK equals torch")
        for lambd in (0.5, 1.5):
            add(f"hardshrink lambd={lambd}", "act.hardshrink", {"lambd": lambd},
                lambda a, l=lambd: F.hardshrink(a, l), lambda a, l=lambd: tf.where(tf.abs(a) > l, a, tf.zeros_like(a)))
        for dim in (-1, 0, 1):
            add(f"softmax dim={dim} (rank 3)", "act.softmax", {"dim": dim},
                lambda a, d=dim: F.softmax(a, dim=d), lambda a, d=dim: tf.nn.softmax(a, axis=d), arrays=[wide])
            add(f"log_softmax dim={dim} (rank 3)", "act.log_softmax", {"dim": dim},
                lambda a, d=dim: F.log_softmax(a, dim=d), lambda a, d=dim: tf.nn.log_softmax(a, axis=d), arrays=[wide])
        big = (np.random.default_rng(3).standard_normal((3, 5)) * 40).astype(NP_DTYPES[dtype])
        add("softmax large logits (stability)", "act.softmax", {"dim": -1}, lambda a: F.softmax(a, dim=-1),
            lambda a: tf.nn.softmax(a, axis=-1), arrays=[big])
        add("log_softmax large logits (stability)", "act.log_softmax", {"dim": -1}, lambda a: F.log_softmax(a, dim=-1),
            lambda a: tf.nn.log_softmax(a, axis=-1), arrays=[big])
        # PReLU has a parameter whose gradient is compared too.
        for n in (1, 6):
            weight = (np.random.default_rng(4).uniform(0.05, 0.6, (n,))).astype(NP_DTYPES[dtype])
            cases.append(Case("activation", f"prelu num_parameters={n}", "act.prelu", {"n": n}, [x], {"weight": weight},
                              torch=lambda a, weight: F.prelu(a, weight),
                              tf=lambda a, weight: tf.where(a > 0, a, a * weight), dtype=dtype))
    return cases
