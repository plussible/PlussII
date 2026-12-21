"""Loss functions against torch and TensorFlow."""

import numpy as np
import torch
import torch.nn.functional as F
import tensorflow as tf

from framework import Case, NP_DTYPES

RED = {"none": lambda t: t, "mean": lambda t: t.mean(), "sum": lambda t: t.sum()}


def tf_huber(d, delta):
    a = tf.abs(d)
    return tf.where(a <= delta, 0.5 * d * d, delta * (a - 0.5 * delta))


def tf_reduce(v, red):
    return v if red == "none" else tf.reduce_mean(v) if red == "mean" else tf.reduce_sum(v)


def build():
    cases = []
    for dtype in ("float64", "float32"):
        npd = NP_DTYPES[dtype]
        rng = np.random.default_rng(11)
        pred = rng.standard_normal((6, 4)).astype(npd)
        target = rng.standard_normal((6, 4)).astype(npd)
        for red in ("mean", "sum", "none"):
            cases.append(Case("loss", f"mse reduction={red}", "loss.mse", {"red": red}, [pred, target],
                              torch=lambda p, t, r=red: F.mse_loss(p, t, reduction=r),
                              tf=lambda p, t, r=red: tf_reduce(tf.square(p - t), r), dtype=dtype))
            cases.append(Case("loss", f"l1 reduction={red}", "loss.l1", {"red": red}, [pred, target],
                              torch=lambda p, t, r=red: F.l1_loss(p, t, reduction=r),
                              tf=lambda p, t, r=red: tf_reduce(tf.abs(p - t), r), dtype=dtype))
        for delta in (1.0, 0.3, 2.5):
            for red in ("mean", "none"):
                cases.append(Case("loss", f"huber delta={delta} reduction={red}", "loss.huber", {"delta": delta, "red": red},
                                  [pred, target], torch=lambda p, t, d=delta, r=red: F.huber_loss(p, t, reduction=r, delta=d),
                                  tf=lambda p, t, d=delta, r=red: tf_reduce(tf_huber(p - t, d), r),
                                  dtype=dtype))
        for beta in (1.0, 0.5):
            for red in ("mean", "sum"):
                cases.append(Case("loss", f"smooth_l1 beta={beta} reduction={red}", "loss.smooth_l1", {"beta": beta, "red": red},
                                  [pred, target], torch=lambda p, t, b=beta, r=red: F.smooth_l1_loss(p, t, reduction=r, beta=b),
                                  dtype=dtype))
        # Binary cross entropy on logits.
        logits = (rng.standard_normal((5, 3)) * 3).astype(npd)
        labels = (rng.uniform(size=(5, 3)) > 0.5).astype(npd)
        weight = rng.uniform(0.5, 2.0, (5, 3)).astype(npd)
        pos = rng.uniform(0.5, 3.0, (3,)).astype(npd)
        for red in ("mean", "sum", "none"):
            cases.append(Case("loss", f"bce_with_logits reduction={red}", "loss.bce_logits", {"red": red}, [logits, labels],
                              torch=lambda x, y, r=red: F.binary_cross_entropy_with_logits(x, y, reduction=r),
                              tf=lambda x, y, r=red: tf_reduce(tf.nn.sigmoid_cross_entropy_with_logits(labels=y, logits=x), r), dtype=dtype))
        cases.append(Case("loss", "bce_with_logits weight", "loss.bce_logits", {"red": "mean", "weight": 1}, [logits, labels, weight],
                          constants=(2,), torch=lambda x, y, w: F.binary_cross_entropy_with_logits(x, y, weight=w),
                          tf=lambda x, y, w: tf.reduce_mean(tf.nn.sigmoid_cross_entropy_with_logits(labels=y, logits=x) * w), dtype=dtype))
        cases.append(Case("loss", "bce_with_logits positive-class weight", "loss.bce_logits", {"red": "mean", "pos_weight": 1},
                          [logits, labels, pos],
                          constants=(2,), torch=lambda x, y, pw: F.binary_cross_entropy_with_logits(x, y, pos_weight=pw),
                          tf=lambda x, y, pw: tf.reduce_mean(tf.nn.weighted_cross_entropy_with_logits(labels=y, logits=x, pos_weight=pw)),
                          dtype=dtype))
        extreme = np.array([[60.0, -60.0, 0.0], [-80.0, 80.0, 1e-3]], dtype=npd)
        ext_labels = np.array([[1, 0, 1], [1, 0, 0]], dtype=npd)
        cases.append(Case("loss", "bce_with_logits extreme logits (stability)", "loss.bce_logits", {"red": "none"}, [extreme, ext_labels],
                          torch=lambda x, y: F.binary_cross_entropy_with_logits(x, y, reduction="none"),
                          tf=lambda x, y: tf.nn.sigmoid_cross_entropy_with_logits(labels=y, logits=x), dtype=dtype))
        # Class-index losses.
        n, k = 7, 5
        scores = (rng.standard_normal((n, k)) * 2).astype(npd)
        classes = rng.integers(0, k, (n,)).astype(np.int64)
        cw = rng.uniform(0.5, 2.0, (k,)).astype(npd)
        logp = np.log(np.exp(scores) / np.exp(scores).sum(1, keepdims=True)).astype(npd)
        for red in ("mean", "sum", "none"):
            cases.append(Case("loss", f"cross_entropy reduction={red}", "loss.cross_entropy", {"red": red, "class_dim": 1}, [scores, classes],
                              torch=lambda x, y, r=red: F.cross_entropy(x, y, reduction=r),
                              tf=lambda x, y, r=red: tf_reduce(tf.nn.sparse_softmax_cross_entropy_with_logits(labels=y, logits=x), r), dtype=dtype))
            cases.append(Case("loss", f"nll reduction={red}", "loss.nll", {"red": red, "class_dim": 1}, [logp, classes],
                              torch=lambda x, y, r=red: F.nll_loss(x, y, reduction=r), dtype=dtype))
        cases.append(Case("loss", "cross_entropy class weights (mean)", "loss.cross_entropy", {"red": "mean", "class_dim": 1, "class_weight": 1},
                          [scores, classes, cw], constants=(2,), torch=lambda x, y, w: F.cross_entropy(x, y, weight=w), dtype=dtype))
        cases.append(Case("loss", "cross_entropy class weights (sum)", "loss.cross_entropy", {"red": "sum", "class_dim": 1, "class_weight": 1},
                          [scores, classes, cw], constants=(2,), torch=lambda x, y, w: F.cross_entropy(x, y, weight=w, reduction="sum"), dtype=dtype))
        cases.append(Case("loss", "nll class weights (mean)", "loss.nll", {"red": "mean", "class_dim": 1, "class_weight": 1},
                          [logp, classes, cw], constants=(2,), torch=lambda x, y, w: F.nll_loss(x, y, weight=w), dtype=dtype))
        for smoothing in (0.1, 0.4):
            cases.append(Case("loss", f"cross_entropy label_smoothing={smoothing}", "loss.cross_entropy",
                              {"red": "mean", "class_dim": 1, "smoothing": smoothing}, [scores, classes],
                              torch=lambda x, y, s=smoothing: F.cross_entropy(x, y, label_smoothing=s),
                              tf=lambda x, y, s=smoothing: tf.reduce_mean(-tf.reduce_sum((tf.one_hot(y, k, dtype=x.dtype) * (1 - s) + s / k) * tf.nn.log_softmax(x), axis=-1)), dtype=dtype))
        cases.append(Case("loss", "cross_entropy label_smoothing with class weights", "loss.cross_entropy",
                          {"red": "mean", "class_dim": 1, "smoothing": 0.2, "class_weight": 1}, [scores, classes, cw], constants=(2,),
                          torch=lambda x, y, w: F.cross_entropy(x, y, weight=w, label_smoothing=0.2), dtype=dtype))
        # Targets given as probabilities, with smoothing and class weights.
        soft = rng.dirichlet(np.ones(k), size=n).astype(npd)
        cases.append(Case("loss", "cross_entropy probability targets", "loss.cross_entropy", {"red": "mean", "class_dim": 1}, [scores, soft],
                          torch=lambda x, y: F.cross_entropy(x, y), dtype=dtype,
                          tf=lambda x, y: tf.reduce_mean(tf.nn.softmax_cross_entropy_with_logits(labels=y, logits=x))))
        cases.append(Case("loss", "cross_entropy probability targets, smoothing and class weights", "loss.cross_entropy",
                          {"red": "mean", "class_dim": 1, "smoothing": 0.2, "class_weight": 1}, [scores, soft, cw], constants=(2,),
                          torch=lambda x, y, w: F.cross_entropy(x, y, weight=w, label_smoothing=0.2), dtype=dtype))
        ignored = classes.copy()
        ignored[[1, 4]] = -100
        cases.append(Case("loss", "cross_entropy ignore_index", "loss.cross_entropy", {"red": "mean", "class_dim": 1, "ignore": -100},
                          [scores, ignored], torch=lambda x, y: F.cross_entropy(x, y, ignore_index=-100), dtype=dtype))
        cases.append(Case("loss", "nll ignore_index", "loss.nll", {"red": "mean", "class_dim": 1, "ignore": -100},
                          [logp, ignored], torch=lambda x, y: F.nll_loss(x, y, ignore_index=-100), dtype=dtype))
        # Class dimension in the middle: [N, C, L], as sequence models and segmentation use it.
        seq = (rng.standard_normal((3, k, 4)) * 2).astype(npd)
        seq_t = rng.integers(0, k, (3, 4)).astype(np.int64)
        cases.append(Case("loss", "cross_entropy class_dim=1 on [N, C, L]", "loss.cross_entropy", {"red": "mean", "class_dim": 1},
                          [seq, seq_t], torch=lambda x, y: F.cross_entropy(x, y),
                          tf=lambda x, y: tf.reduce_mean(tf.nn.sparse_softmax_cross_entropy_with_logits(labels=y, logits=tf.transpose(x, (0, 2, 1)))),
                          dtype=dtype))
        # Focal loss.
        fl = (rng.standard_normal((6, 3)) * 2).astype(npd)
        fy = (rng.uniform(size=(6, 3)) > 0.6).astype(npd)

        def torch_focal(x, y, alpha, gamma, red):
            p = torch.sigmoid(x)
            ce = F.binary_cross_entropy_with_logits(x, y, reduction="none")
            pt = p * y + (1 - p) * (1 - y)
            loss = ce * (1 - pt) ** gamma
            if alpha >= 0:
                loss = (alpha * y + (1 - alpha) * (1 - y)) * loss
            return RED[red](loss)

        def tf_focal(x, y, alpha, gamma, red):
            p = tf.sigmoid(x)
            ce = tf.nn.sigmoid_cross_entropy_with_logits(labels=y, logits=x)
            pt = p * y + (1 - p) * (1 - y)
            loss = ce * (1 - pt) ** gamma
            if alpha >= 0:
                loss = (alpha * y + (1 - alpha) * (1 - y)) * loss
            return tf_reduce(loss, red)

        for alpha, gamma, red in ((0.25, 2.0, "mean"), (0.5, 1.0, "sum"), (-1.0, 2.0, "none"), (0.75, 0.0, "mean")):
            cases.append(Case("loss", f"sigmoid_focal alpha={alpha} gamma={gamma} reduction={red}", "loss.sigmoid_focal",
                              {"alpha": alpha, "gamma": gamma, "red": red}, [fl, fy],
                              torch=lambda x, y, a=alpha, g=gamma, r=red: torch_focal(x, y, a, g, r),
                              tf=lambda x, y, a=alpha, g=gamma, r=red: tf_focal(x, y, a, g, r), dtype=dtype,
                              what="the focal formula of Lin et al., built from library primitives in each reference"))
        # CTC.
        T, N, C, S = 12, 3, 6, 4
        lp = np.log(np.random.default_rng(5).dirichlet(np.ones(C), size=(T, N))).astype(npd)
        tg = np.random.default_rng(6).integers(1, C, (N, S)).astype(np.int64)
        il = np.array([12, 10, 11], dtype=np.int64)
        tl = np.array([4, 3, 2], dtype=np.int64)
        for red in ("mean", "sum", "none"):
            cases.append(Case("loss", f"ctc reduction={red}", "loss.ctc", {"red": red, "blank": 0}, [lp, tg, il, tl],
                              torch=lambda a, b, c_, d, r=red: F.ctc_loss(F.log_softmax(a, dim=2), b, c_, d, blank=0, reduction=r),
                              tf=None if dtype == "float64" else lambda a, b, c_, d, r=red: (lambda v: v if r == "none" else tf.reduce_sum(v) if r == "sum"
                                                           else tf.reduce_mean(v / tf.cast(d, v.dtype)))(
                                  tf.nn.ctc_loss(labels=tf.cast(b, tf.int32), logits=a, label_length=tf.cast(d, tf.int32),
                                                 logit_length=tf.cast(c_, tf.int32), logits_time_major=True, blank_index=0)),
                              dtype=dtype, tf_forward_only=True, what="raw scores in; each library normalises them with its own log-softmax; TensorFlow runs float32 only and its gradient is not compared (it is NaN for rows shorter than the longest)"))
        # Dice has no library counterpart; compare with the formula written out.
        for smooth in (1.0, 1e-3):
            bl = (rng.standard_normal((3, 1, 4, 5)) * 2).astype(npd)
            bt = (rng.uniform(size=(3, 4, 5)) > 0.5).astype(npd)
            cases.append(Case("loss", f"dice binary smooth={smooth}", "loss.dice", {"smooth": smooth}, [bl, bt],
                              torch=lambda x, y, s=smooth: dice_torch(x, y, s), dtype=dtype,
                              what="no library counterpart: 1 - (2 sum(p y) + s) / (sum p + sum y + s), written out"))
            ml = (rng.standard_normal((3, 4, 5, 2)) * 2).astype(npd)
            mt = rng.integers(0, 4, (3, 5, 2)).astype(np.int64)
            cases.append(Case("loss", f"dice 4 classes smooth={smooth}", "loss.dice", {"smooth": smooth}, [ml, mt],
                              torch=lambda x, y, s=smooth: dice_multi_torch(x, y, s), dtype=dtype,
                              what="the same formula per class, averaged over the classes"))
    return cases


def dice_torch(x, y, s):
    p = torch.sigmoid(x[:, 0])
    return 1 - (2 * (p * y).sum() + s) / (p.sum() + y.sum() + s)


def dice_multi_torch(x, y, s):
    p = torch.softmax(x, dim=1)
    total = 0
    for k in range(x.shape[1]):
        w = (y == k).to(x.dtype)
        total = total + (2 * (p[:, k] * w).sum() + s) / (p[:, k].sum() + w.sum() + s)
    return 1 - total / x.shape[1]
