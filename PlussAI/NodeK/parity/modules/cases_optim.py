"""Optimizers against torch.optim and the TensorFlow (Keras) optimizers, step by step.

Every case starts two parameters (a vector and a matrix) from the same values and applies the same sequence of 12 gradients,
handed to the optimizer directly so that the update rule is tested apart from automatic differentiation. The numbers compared
are the parameters after every step, so a difference at step 1 and one at step 12 are both visible.

Keras differs from torch in places the options cannot reach (where epsilon enters, the accumulator's starting value, the
momentum schedule of Nadam); those cases are marked as conventions and, where the difference is a pure re-arrangement, the
Keras reference is written out so the comparison is still exact.
"""

import numpy as np
import torch
import tensorflow as tf

from framework import Case, NP_DTYPES

STEPS = 12


def data(dtype, seed=3):
    rng = np.random.default_rng(seed)
    npd = NP_DTYPES[dtype]
    p0 = rng.standard_normal(7).astype(npd)
    p1 = rng.standard_normal((2, 3)).astype(npd)
    g0 = (rng.standard_normal((STEPS, 7)) * 2.0).astype(npd)
    g1 = (rng.standard_normal((STEPS, 2, 3)) * 2.0).astype(npd)
    return [p0, p1, g0, g1]


def torch_trajectory(make, clip=None, clip_at=0.0):
    def run(p0, p1, g0, g1):
        a = p0.detach().clone().requires_grad_(True)
        b = p1.detach().clone().requires_grad_(True)
        opt = make([a, b])
        ta, tb = [], []
        for i in range(g0.shape[0]):
            a.grad, b.grad = g0[i].clone(), g1[i].clone()
            if clip == "value":
                torch.nn.utils.clip_grad_value_([a, b], clip_at)
            elif clip == "norm":  # NodeK clips each parameter's gradient by its own norm, as Keras' clipnorm does
                for t in (a, b):  # torch's own function adds 1e-6 to the norm; NodeK's clip epsilon is 1e-12
                    t.grad.mul_(torch.clamp(clip_at / (t.grad.norm() + 1e-12), max=1.0))
            opt.step()
            ta.append(a.detach().clone())
            tb.append(b.detach().clone())
        return torch.stack(ta), torch.stack(tb)
    return run


def tf_trajectory(make):
    def run(p0, p1, g0, g1):
        a, b = tf.Variable(p0), tf.Variable(p1)
        opt = make()
        ta, tb = [], []
        for i in range(g0.shape[0]):
            opt.apply_gradients([(g0[i], a), (g1[i], b)])
            ta.append(tf.identity(a))
            tb.append(tf.identity(b))
        return tf.stack(ta), tf.stack(tb)
    return run


def case(name, kind, settings, dtype, make_torch, make_tf=None, convention="", clip=None, clip_at=0.0, what=""):
    s = dict(settings)
    if clip:
        s["clip"], s["clip_at"] = clip, clip_at
    return Case("optimizer", name, kind, s, data(dtype), {}, torch=torch_trajectory(make_torch, clip, clip_at),
                tf=tf_trajectory(make_tf) if make_tf else None, dtype=dtype, backward=False,
                tf_convention=(convention + "; " if convention else "") + KERAS_NOTE,
                tolerance=None, what=what or "parameters after each of 12 steps")


def build():
    cases = []
    O = torch.optim
    K = tf.keras.optimizers
    for dtype in ("float64", "float32"):
        # SGD
        for tag, opts in (("plain", {}), ("momentum 0.9", {"momentum": 0.9}), ("momentum 0.9 dampening 0.3", {"momentum": 0.9, "dampening": 0.3}),
                          ("nesterov", {"momentum": 0.9, "nesterov": 1}), ("weight decay", {"wd": 0.05}),
                          ("momentum and weight decay", {"momentum": 0.8, "wd": 0.05}), ("maximize", {"maximize": 1, "momentum": 0.5})):
            kw = dict(lr=0.1, momentum=opts.get("momentum", 0.0), dampening=opts.get("dampening", 0.0), weight_decay=opts.get("wd", 0.0),
                      nesterov=bool(opts.get("nesterov", 0)), maximize=bool(opts.get("maximize", 0)))
            keras_ok = not kw["dampening"] and not kw["weight_decay"] and not kw["maximize"]
            cases.append(case(f"SGD {tag}", "opt.sgd", {"lr": 0.1, **opts}, dtype, lambda p, kw=kw: O.SGD(p, **kw),
                              (lambda m=opts.get("momentum", 0.0), n=bool(opts.get("nesterov", 0)): K.SGD(0.1, momentum=m, nesterov=n)) if keras_ok else None))
        for mode, at in (("value", 0.7), ("norm", 1.5)):
            cases.append(case(f"SGD momentum with gradient clipping by {mode}", "opt.sgd", {"lr": 0.1, "momentum": 0.9}, dtype,
                              lambda p: O.SGD(p, lr=0.1, momentum=0.9), clip=mode, clip_at=at))
        # Adagrad
        for tag, opts in (("plain", {}), ("lr_decay 0.1", {"lr_decay": 0.1}), ("weight decay", {"wd": 0.05}),
                          ("initial accumulator 0.5", {"init_acc": 0.5}), ("maximize", {"maximize": 1})):
            kw = dict(lr=0.1, lr_decay=opts.get("lr_decay", 0.0), weight_decay=opts.get("wd", 0.0), initial_accumulator_value=opts.get("init_acc", 0.0),
                      eps=1e-10, maximize=bool(opts.get("maximize", 0)))
            cases.append(case(f"Adagrad {tag}", "opt.adagrad", {"lr": 0.1, **opts}, dtype, lambda p, kw=kw: O.Adagrad(p, **kw)))
        # Adam, AdamW
        for tag, opts in (("plain", {}), ("amsgrad", {"amsgrad": 1}), ("weight decay", {"wd": 0.05}), ("beta1 0.5 beta2 0.9", {"beta1": 0.5, "beta2": 0.9}),
                          ("maximize", {"maximize": 1}), ("eps 1e-3", {"eps": 1e-3})):
            kw = dict(lr=0.01, betas=(opts.get("beta1", 0.9), opts.get("beta2", 0.999)), eps=opts.get("eps", 1e-8), weight_decay=opts.get("wd", 0.0),
                      amsgrad=bool(opts.get("amsgrad", 0)), maximize=bool(opts.get("maximize", 0)))
            keras = (lambda o=opts: K.Adam(0.01, beta_1=o.get("beta1", 0.9), beta_2=o.get("beta2", 0.999), epsilon=o.get("eps", 1e-8),
                                           amsgrad=bool(o.get("amsgrad", 0)))) if not opts.get("wd") and not opts.get("maximize") else None
            cases.append(case(f"Adam {tag}", "opt.adam", {"lr": 0.01, **opts}, dtype, lambda p, kw=kw: O.Adam(p, **kw), keras,
                              convention=ADAM_NOTE))
        for tag, opts in (("plain", {}), ("weight decay 0.1", {"wd": 0.1}), ("amsgrad", {"amsgrad": 1}), ("maximize", {"maximize": 1})):
            kw = dict(lr=0.01, betas=(0.9, 0.999), eps=1e-8, weight_decay=opts.get("wd", 0.01), amsgrad=bool(opts.get("amsgrad", 0)),
                      maximize=bool(opts.get("maximize", 0)))
            keras = (lambda o=opts: K.AdamW(0.01, weight_decay=o.get("wd", 0.01), amsgrad=bool(o.get("amsgrad", 0)))) if not opts.get("maximize") else None
            cases.append(case(f"AdamW {tag}", "opt.adamw", {"lr": 0.01, **opts}, dtype, lambda p, kw=kw: O.AdamW(p, **kw), keras, convention=ADAM_NOTE))
        for mode, at in (("value", 0.7), ("norm", 1.5)):
            cases.append(case(f"Adam with gradient clipping by {mode}", "opt.adam", {"lr": 0.01}, dtype, lambda p: O.Adam(p, lr=0.01),
                              clip=mode, clip_at=at))
        # NAdam
        for tag, opts in (("plain", {}), ("weight decay", {"wd": 0.05}), ("decoupled weight decay", {"wd": 0.05, "decoupled": 1}),
                          ("momentum_decay 0.01", {"momentum_decay": 0.01}), ("maximize", {"maximize": 1})):
            kw = dict(lr=0.01, weight_decay=opts.get("wd", 0.0), momentum_decay=opts.get("momentum_decay", 4e-3),
                      decoupled_weight_decay=bool(opts.get("decoupled", 0)), maximize=bool(opts.get("maximize", 0)))
            keras = (lambda: K.Nadam(0.01)) if not opts else None
            cases.append(case(f"NAdam {tag}", "opt.nadam", {"lr": 0.01, **opts}, dtype, lambda p, kw=kw: O.NAdam(p, **kw), keras,
                              convention="Keras folds epsilon into the bias correction and starts its momentum schedule one step later than torch and NodeK; the two update rules differ from the first step"))
        # RMSprop
        for tag, opts in (("plain", {}), ("momentum 0.5", {"momentum": 0.5}), ("centered", {"centered": 1}), ("centered with momentum", {"centered": 1, "momentum": 0.5}),
                          ("weight decay", {"wd": 0.05}), ("alpha 0.9", {"alpha": 0.9}), ("maximize", {"maximize": 1})):
            kw = dict(lr=0.01, alpha=opts.get("alpha", 0.99), eps=1e-8, weight_decay=opts.get("wd", 0.0), momentum=opts.get("momentum", 0.0),
                      centered=bool(opts.get("centered", 0)), maximize=bool(opts.get("maximize", 0)))
            keras = (lambda o=opts: K.RMSprop(0.01, rho=o.get("alpha", 0.99), momentum=o.get("momentum", 0.0), epsilon=1e-8, centered=bool(o.get("centered", 0)))) \
                if not opts.get("wd") and not opts.get("maximize") else None
            cases.append(case(f"RMSprop {tag}", "opt.rmsprop", {"lr": 0.01, **opts}, dtype, lambda p, kw=kw: O.RMSprop(p, **kw), keras,
                              convention=RMS_NOTE))
    return cases


KERAS_NOTE = "Keras holds the learning rate and the momentum constants as float32, so a float64 run differs by about 1e-7 from the first step (the torch ~ TF column shows the same)"
ADAM_NOTE = "Keras applies epsilon to the bias-corrected-free second moment (epsilon-hat), torch and NodeK to the corrected one; the difference is of the order of epsilon times the gradient scale"
RMS_NOTE = "Keras and torch place epsilon differently around the square root of the running average; the difference shows only while the averages are small"
