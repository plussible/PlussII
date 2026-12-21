"""Multi-head attention, the transformer layers and stacks, and the linear layer against torch and TensorFlow.

NodeK keeps a layer's attention weights as q_weight, k_weight, v_weight and out_weight; torch stacks the first three as
in_proj_weight. The weights are drawn once here, handed to NodeK by name, and to torch after the same re-arrangement, so a
difference in the answer is a difference in the computation.

TensorFlow has no transformer layer in the core library, so its reference is built from its own MultiHeadAttention,
LayerNormalization and Dense layers; it checks the output and the input gradients (the layers are built from the values, so
parameter gradients are compared against torch only).
"""

import re

import numpy as np
import torch
import torch.nn.functional as F
import tensorflow as tf

from framework import Case, NP_DTYPES

E, H, FF, T, S, B = 8, 2, 16, 5, 6, 3
GELU_NOTE = "TensorFlow's float64 erf, used by the exact GELU, is good to about 1e-8 only (the torch ~ TF column shows the two references disagree by the same amount); NodeK equals torch"


def draw(seed, shape, dtype, scale=0.4):
    return (np.random.default_rng(seed).standard_normal(shape) * scale).astype(NP_DTYPES[dtype])


def attention_params(prefix, dtype, seed, bias=True):
    p = {}
    for i, name in enumerate(("q", "k", "v", "out")):
        p[f"{prefix}{name}_weight"] = draw(seed + i, (E, E), dtype)
        if bias:
            p[f"{prefix}{name}_bias"] = draw(seed + 10 + i, (E,), dtype, 0.2)
    return p


def block_params(kind, dtype, seed, bias=True):
    """The parameters of one encoder or decoder layer, with the names NodeK gives them."""
    p = attention_params("self_attn.", dtype, seed, bias)
    if kind == "decoder":
        p.update(attention_params("cross_attn.", dtype, seed + 100, bias))
    p["linear1.weight"] = draw(seed + 200, (FF, E), dtype)
    p["linear2.weight"] = draw(seed + 201, (E, FF), dtype)
    if bias:
        p["linear1.bias"] = draw(seed + 202, (FF,), dtype, 0.2)
        p["linear2.bias"] = draw(seed + 203, (E,), dtype, 0.2)
    for n in range(1, 4 if kind == "decoder" else 3):
        p[f"norm{n}_weight"] = (1.0 + draw(seed + 210 + n, (E,), dtype, 0.2)).astype(NP_DTYPES[dtype])
        if bias:
            p[f"norm{n}_bias"] = draw(seed + 220 + n, (E,), dtype, 0.2)
    return p


def stack_params(kind, layers, dtype, seed, bias=True, prefix="", final_norm=True):
    p = {}
    for i in range(layers):
        for k, v in block_params(kind, dtype, seed + 1000 * i, bias).items():
            p[f"{prefix}layer{i}.{k}"] = v
    if final_norm:
        p[f"{prefix}norm_weight"] = (1.0 + draw(seed + 5000, (E,), dtype, 0.2)).astype(NP_DTYPES[dtype])
        if bias:
            p[f"{prefix}norm_bias"] = draw(seed + 5001, (E,), dtype, 0.2)
    return p


def to_torch(params):
    """NodeK parameter names and layout -> torch's, building in_proj_weight from the three projections."""
    out = {}
    done = set()
    for name in params:
        if name.endswith("q_weight"):
            prefix = name[:-len("q_weight")]
            torch_prefix = prefix.replace("cross_attn.", "multihead_attn.")
            out[torch_prefix + "in_proj_weight"] = torch.cat([params[prefix + "q_weight"], params[prefix + "k_weight"], params[prefix + "v_weight"]])
            if prefix + "q_bias" in params:
                out[torch_prefix + "in_proj_bias"] = torch.cat([params[prefix + "q_bias"], params[prefix + "k_bias"], params[prefix + "v_bias"]])
                out[torch_prefix + "out_proj.bias"] = params[prefix + "out_bias"]
            out[torch_prefix + "out_proj.weight"] = params[prefix + "out_weight"]
            done.update(prefix + part for part in ("q_weight", "k_weight", "v_weight", "out_weight", "q_bias", "k_bias", "v_bias", "out_bias"))
    for name, value in params.items():
        if name not in done:
            out[name] = value
    renamed = {}
    for name, value in out.items():
        name = re.sub(r"layer(\d+)\.", r"layers.\1.", name)
        name = re.sub(r"(?<![a-z])(norm\d?)_(weight|bias)", r"\1.\2", name)
        renamed[name] = value
    return renamed


def torch_activation(act):
    return F.gelu if act == "gelu" else F.relu


def torch_mha(embed_batch_first, bias, avg):
    def run(q, k, v, *masks, **params):
        module = torch.nn.MultiheadAttention(E, H, dropout=0.0, bias=bias, batch_first=embed_batch_first).to(q.dtype)
        kwargs = {}
        names = iter(masks)
        return module, names
    return run


def run_torch_mha(batch_first, bias, avg, mask, kpm, causal):
    def run(q, k, v, *extra, **params):
        module = torch.nn.MultiheadAttention(E, H, dropout=0.0, bias=bias, batch_first=batch_first).to(q.dtype)
        extra = list(extra)
        attn_mask = extra.pop(0) if mask else None
        padding = extra.pop(0) if kpm else None
        if causal:
            attn_mask = torch.triu(torch.ones(q.shape[1 if batch_first else 0], k.shape[1 if batch_first else 0], dtype=torch.bool), 1)
        out, weights = torch.func.functional_call(module, to_torch(params), (q, k, v), {
            "attn_mask": attn_mask, "key_padding_mask": padding, "need_weights": True, "average_attn_weights": avg})
        return out, weights
    return run


def keras_mha(a_q, a_k, a_v, params, prefix, allowed=None, dtype="float64"):
    layer = tf.keras.layers.MultiHeadAttention(num_heads=H, key_dim=E // H, use_bias=(prefix + "q_bias") in params, dtype=dtype)
    layer.build(a_q.shape, a_v.shape, a_k.shape)
    d = E // H
    weights = []
    for name in ("q", "k", "v"):
        weights.append(params[f"{prefix}{name}_weight"].numpy().T.reshape(E, H, d))
        if f"{prefix}{name}_bias" in params:
            weights.append(params[f"{prefix}{name}_bias"].numpy().reshape(H, d))
    weights.append(params[f"{prefix}out_weight"].numpy().T.reshape(H, d, E))
    if f"{prefix}out_bias" in params:
        weights.append(params[f"{prefix}out_bias"].numpy())
    layer.set_weights(weights)
    out, scores = layer(a_q, a_v, key=a_k, attention_mask=allowed, return_attention_scores=True)
    return out, scores


def tf_mha(batch_first, avg, mask, kpm, causal, dtype):
    def run(q, k, v, *extra, **params):
        if not batch_first:
            q, k, v = (tf.transpose(t, (1, 0, 2)) for t in (q, k, v))
        extra = list(extra)
        tq, sk = q.shape[1], k.shape[1]
        allowed = None
        if mask:
            blocked = extra.pop(0)
            allowed = tf.broadcast_to(tf.logical_not(blocked)[None], (q.shape[0], tq, sk))
        if kpm:
            padding = extra.pop(0)
            keep = tf.broadcast_to(tf.logical_not(padding)[:, None, :], (q.shape[0], tq, sk))
            allowed = keep if allowed is None else tf.logical_and(allowed, keep)
        if causal:
            tri = tf.linalg.band_part(tf.ones((tq, sk), dtype=tf.bool), -1, 0)
            tri = tf.broadcast_to(tri[None], (q.shape[0], tq, sk))
            allowed = tri if allowed is None else tf.logical_and(allowed, tri)
        out, scores = keras_mha(q, k, v, params, "", allowed, dtype)
        if avg:
            scores = tf.reduce_mean(scores, axis=1)
        return (out if batch_first else tf.transpose(out, (1, 0, 2))), scores
    return run


def torch_layer_module(kind, act, norm_first, bias, batch_first):
    cls = torch.nn.TransformerEncoderLayer if kind == "encoder" else torch.nn.TransformerDecoderLayer
    return cls(E, H, FF, dropout=0.0, activation=torch_activation(act), layer_norm_eps=1e-5, batch_first=batch_first,
               norm_first=norm_first, bias=bias)


def run_torch_layer(kind, act, norm_first, bias, batch_first, mask):
    def run(*args, **params):
        module = torch_layer_module(kind, act, norm_first, bias, batch_first).to(args[0].dtype)
        if kind == "encoder":
            call = (args[0],) + ((args[1],) if mask else ())
            kwargs = {"src_mask": args[1]} if mask else {}
            return torch.func.functional_call(module, to_torch(params), (args[0],), kwargs)
        kwargs = {"tgt_mask": args[2]} if mask else {}
        return torch.func.functional_call(module, to_torch(params), (args[0], args[1]), kwargs)
    return run


def tf_block(kind, x, memory, params, prefix, act, norm_first, mask_allowed, dtype):
    def norm(a, name):
        w, b = params.get(f"{prefix}{name}_weight"), params.get(f"{prefix}{name}_bias")
        mean, var = tf.nn.moments(a, axes=[-1], keepdims=True)
        y = (a - mean) / tf.sqrt(var + 1e-5) * w
        return y + b if b is not None else y

    def attn(q, kv, sub, allowed):
        out, _ = keras_mha(q, kv, kv, {k[len(prefix):]: v for k, v in params.items() if k.startswith(prefix)}, sub, allowed, dtype)
        return out

    def ffn(a):
        y = tf.matmul(a, tf.transpose(params[f"{prefix}linear1.weight"])) + params.get(f"{prefix}linear1.bias", 0.0)
        y = tf.nn.gelu(y, approximate=False) if act == "gelu" else tf.nn.relu(y)
        return tf.matmul(y, tf.transpose(params[f"{prefix}linear2.weight"])) + params.get(f"{prefix}linear2.bias", 0.0)

    if norm_first:
        x = x + attn(norm(x, "norm1"), norm(x, "norm1"), "self_attn.", mask_allowed)
        if kind == "decoder":
            x = x + attn(norm(x, "norm2"), memory, "cross_attn.", None)
            return x + ffn(norm(x, "norm3"))
        return x + ffn(norm(x, "norm2"))
    x = norm(x + attn(x, x, "self_attn.", mask_allowed), "norm1")
    if kind == "decoder":
        x = norm(x + attn(x, memory, "cross_attn.", None), "norm2")
        return norm(x + ffn(x), "norm3")
    return norm(x + ffn(x), "norm2")


def run_tf_layer(kind, act, norm_first, batch_first, mask, dtype):
    def run(*args, **params):
        x = args[0] if batch_first else tf.transpose(args[0], (1, 0, 2))
        memory = None
        if kind == "decoder":
            memory = args[1] if batch_first else tf.transpose(args[1], (1, 0, 2))
        allowed = None
        if mask:
            blocked = args[2] if kind == "decoder" else args[1]
            allowed = tf.broadcast_to(tf.logical_not(blocked)[None], (x.shape[0],) + tuple(blocked.shape))
        y = tf_block(kind, x, memory, params, "", act, norm_first, allowed, dtype)
        return y if batch_first else tf.transpose(y, (1, 0, 2))
    return run


def run_torch_stack(kind, layers, act, norm_first, bias, batch_first, final_norm, mask):
    def run(*args, **params):
        dt = args[0].dtype
        layer = torch_layer_module(kind, act, norm_first, bias, batch_first)
        norm = torch.nn.LayerNorm(E, eps=1e-5, bias=bias) if final_norm else None
        cls = torch.nn.TransformerEncoder if kind == "encoder" else torch.nn.TransformerDecoder
        module = (cls(layer, layers, norm, enable_nested_tensor=False) if kind == "encoder" else cls(layer, layers, norm)).to(dt)
        mapped = to_torch(params)
        if kind == "encoder":
            return torch.func.functional_call(module, mapped, (args[0],), {"mask": args[1]} if mask else {})
        return torch.func.functional_call(module, mapped, (args[0], args[1]), {"tgt_mask": args[2]} if mask else {})
    return run


def run_tf_stack(kind, layers, act, norm_first, batch_first, final_norm, mask, dtype):
    def run(*args, **params):
        x = args[0] if batch_first else tf.transpose(args[0], (1, 0, 2))
        memory = None
        if kind == "decoder":
            memory = args[1] if batch_first else tf.transpose(args[1], (1, 0, 2))
        allowed = None
        if mask:
            blocked = args[2] if kind == "decoder" else args[1]
            allowed = tf.broadcast_to(tf.logical_not(blocked)[None], (x.shape[0],) + tuple(blocked.shape))
        for i in range(layers):
            x = tf_block(kind, x, memory, params, f"layer{i}.", act, norm_first, allowed, dtype)
        if final_norm:
            mean, var = tf.nn.moments(x, axes=[-1], keepdims=True)
            x = (x - mean) / tf.sqrt(var + 1e-5) * params["norm_weight"] + params.get("norm_bias", 0.0)
        return x if batch_first else tf.transpose(x, (1, 0, 2))
    return run


def run_torch_transformer(act, norm_first, bias, batch_first):
    def run(src, tgt, **params):
        module = torch.nn.Transformer(E, H, 1, 1, FF, 0.0, torch_activation(act), None, None, 1e-5, batch_first, norm_first, bias).to(src.dtype)
        return torch.func.functional_call(module, to_torch(params), (src, tgt))
    return run


def build():
    cases = []
    for dtype in ("float64", "float32"):
        npd = NP_DTYPES[dtype]
        rng = np.random.default_rng(61)
        # Multi-head attention.
        for batch_first in (False, True):
            for bias in (True, False):
                for avg in (True, False):
                    shape = lambda n: (B, n, E) if batch_first else (n, B, E)
                    q, k, v = (rng.standard_normal(shape(n)).astype(npd) for n in (T, S, S))
                    params = attention_params("", dtype, 71, bias)
                    label = f"multihead_attention batch_first={batch_first} bias={bias} average_weights={avg}"
                    cases.append(Case("attention", label, "attn.mha",
                                      {"embed": E, "heads": H, "batch_first": int(batch_first), "nobias": int(not bias), "avg": int(avg)},
                                      [q, k, v], params, torch=run_torch_mha(batch_first, bias, avg, False, False, False),
                                      tf=tf_mha(batch_first, avg, False, False, False, dtype) if bias else None,
                                      tf_params_not_differentiated=True, dtype=dtype, what="output and attention weights"))
        q, k, v = (rng.standard_normal((B, n, E)).astype(npd) for n in (T, S, S))
        params = attention_params("", dtype, 72)
        bool_mask = np.triu(np.ones((T, S), dtype=bool), 1)
        padding = np.zeros((B, S), dtype=bool)
        padding[0, -2:] = True
        padding[2, -1] = True
        cases.append(Case("attention", "multihead_attention with an attention mask", "attn.mha",
                          {"embed": E, "heads": H, "batch_first": 1, "mask": 1}, [q, k, v, bool_mask], params,
                          torch=run_torch_mha(True, True, True, True, False, False), tf=tf_mha(True, True, True, False, False, dtype),
                          tf_params_not_differentiated=True, dtype=dtype))
        cases.append(Case("attention", "multihead_attention with a key padding mask", "attn.mha",
                          {"embed": E, "heads": H, "batch_first": 1, "kpm": 1}, [q, k, v, padding], params,
                          torch=run_torch_mha(True, True, True, False, True, False), tf=tf_mha(True, True, False, True, False, dtype),
                          tf_params_not_differentiated=True, dtype=dtype))
        cases.append(Case("attention", "multihead_attention with both masks", "attn.mha",
                          {"embed": E, "heads": H, "batch_first": 1, "mask": 1, "kpm": 1}, [q, k, v, bool_mask[:, :], padding], params,
                          torch=run_torch_mha(True, True, True, True, True, False), tf=tf_mha(True, True, True, True, False, dtype),
                          tf_params_not_differentiated=True, dtype=dtype))
        qs = rng.standard_normal((B, T, E)).astype(npd)
        cases.append(Case("attention", "multihead_attention causal", "attn.mha", {"embed": E, "heads": H, "batch_first": 1, "causal": 1},
                          [qs, qs, qs], params, torch=run_torch_mha(True, True, True, False, False, True),
                          tf=tf_mha(True, True, False, False, True, dtype), tf_params_not_differentiated=True, dtype=dtype))
        # Linear layer.
        for bias in (True, False):
            x = rng.standard_normal((4, 3, 6)).astype(npd)
            params = {"weight": draw(81, (5, 6), dtype)}
            if bias:
                params["bias"] = draw(82, (5,), dtype)
            cases.append(Case("attention", f"linear layer (Fusion) bias={bias}", "layer.fusion", {"width": 5, "nobias": int(not bias)}, [x], params,
                              torch=lambda a, weight, bias=None: F.linear(a, weight, bias),
                              tf=lambda a, weight, bias=None: tf.matmul(a, tf.transpose(weight)) + (bias if bias is not None else 0.0), dtype=dtype))
        # Encoder and decoder layers, stacks, whole transformer.
        for act in ("relu", "gelu"):
            for norm_first in (False, True):
                for batch_first in (False, True):
                    shape = (B, T, E) if batch_first else (T, B, E)
                    mem_shape = (B, S, E) if batch_first else (S, B, E)
                    x = rng.standard_normal(shape).astype(npd)
                    memory = rng.standard_normal(mem_shape).astype(npd)
                    tag = f"act={act} norm_first={norm_first} batch_first={batch_first}"
                    base = {"d_model": E, "heads": H, "ff": FF, "act": act, "norm_first": int(norm_first), "batch_first": int(batch_first)}
                    cases.append(Case("transformer", f"encoder_layer {tag}", "attn.encoder_layer", base, [x], block_params("encoder", dtype, 91),
                                      torch=run_torch_layer("encoder", act, norm_first, True, batch_first, False),
                                      tf=run_tf_layer("encoder", act, norm_first, batch_first, False, dtype), tf_params_not_differentiated=True, dtype=dtype,
                                      tf_convention=GELU_NOTE if act == "gelu" else ""))
                    cases.append(Case("transformer", f"decoder_layer {tag}", "attn.decoder_layer", base, [x, memory], block_params("decoder", dtype, 92),
                                      torch=run_torch_layer("decoder", act, norm_first, True, batch_first, False),
                                      tf=run_tf_layer("decoder", act, norm_first, batch_first, False, dtype), tf_params_not_differentiated=True, dtype=dtype,
                                      tf_convention=GELU_NOTE if act == "gelu" else ""))
        x = rng.standard_normal((T, B, E)).astype(npd)
        memory = rng.standard_normal((S, B, E)).astype(npd)
        causal = np.triu(np.ones((T, T), dtype=bool), 1)
        cases.append(Case("transformer", "encoder_layer with a causal mask", "attn.encoder_layer", {"d_model": E, "heads": H, "ff": FF}, [x, causal],
                          block_params("encoder", dtype, 93), torch=run_torch_layer("encoder", "relu", False, True, False, True),
                          tf=run_tf_layer("encoder", "relu", False, False, True, dtype), tf_params_not_differentiated=True, dtype=dtype))
        cases.append(Case("transformer", "decoder_layer with a causal mask", "attn.decoder_layer", {"d_model": E, "heads": H, "ff": FF}, [x, memory, causal],
                          block_params("decoder", dtype, 94), torch=run_torch_layer("decoder", "relu", False, True, False, True),
                          tf=run_tf_layer("decoder", "relu", False, False, True, dtype), tf_params_not_differentiated=True, dtype=dtype))
        cases.append(Case("transformer", "encoder_layer without biases", "attn.encoder_layer", {"d_model": E, "heads": H, "ff": FF, "nobias": 1}, [x],
                          block_params("encoder", dtype, 95, bias=False), torch=run_torch_layer("encoder", "relu", False, False, False, False), dtype=dtype))
        for final_norm in (True, False):
            for layers in (1, 3):
                cases.append(Case("transformer", f"encoder layers={layers} final_norm={final_norm}", "attn.encoder",
                                  {"d_model": E, "heads": H, "ff": FF, "layers": layers, "final_norm": int(final_norm)}, [x],
                                  stack_params("encoder", layers, dtype, 96, final_norm=final_norm),
                                  torch=run_torch_stack("encoder", layers, "relu", False, True, False, final_norm, False),
                                  tf=run_tf_stack("encoder", layers, "relu", False, False, final_norm, False, dtype), tf_params_not_differentiated=True, dtype=dtype))
                cases.append(Case("transformer", f"decoder layers={layers} final_norm={final_norm}", "attn.decoder",
                                  {"d_model": E, "heads": H, "ff": FF, "layers": layers, "final_norm": int(final_norm)}, [x, memory],
                                  stack_params("decoder", layers, dtype, 97, final_norm=final_norm),
                                  torch=run_torch_stack("decoder", layers, "relu", False, True, False, final_norm, False),
                                  tf=run_tf_stack("decoder", layers, "relu", False, False, final_norm, False, dtype), tf_params_not_differentiated=True, dtype=dtype))
        cases.append(Case("transformer", "encoder with a causal mask", "attn.encoder", {"d_model": E, "heads": H, "ff": FF, "layers": 2}, [x, causal],
                          stack_params("encoder", 2, dtype, 98), torch=run_torch_stack("encoder", 2, "relu", False, True, False, True, True), dtype=dtype))
        # The whole transformer: one encoder layer, one decoder layer, a final norm on each.
        for norm_first in (False, True):
            params = {**stack_params("encoder", 1, dtype, 99, prefix="encoder."), **stack_params("decoder", 1, dtype, 199, prefix="decoder.")}
            cases.append(Case("transformer", f"transformer 1 + 1 layers norm_first={norm_first}", "attn.transformer",
                              {"d_model": E, "heads": H, "ff": FF, "layers": 1, "dec_layers": 1, "norm_first": int(norm_first)}, [x, memory[:T] if S >= T else x],
                              params, torch=run_torch_transformer("relu", norm_first, True, False), dtype=dtype))
    return cases
