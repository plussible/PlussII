"""Recurrent layers (RNN, GRU, LSTM) against torch and TensorFlow.

NodeK names a layer's weights layer<i>.weight_ih and so on, with i = layer * directions + direction. torch calls them
weight_ih_l<layer> (with a _reverse suffix for the backward direction). The weights are drawn here and handed to all three.
"""

import numpy as np
import torch
import tensorflow as tf

from framework import Case, NP_DTYPES

GATES = {"simple": 1, "gru": 3, "lstm": 4}


def weights(kind, input_size, hidden, layers, bidir, proj, dtype, seed):
    rng = np.random.default_rng(seed)
    dirs = 2 if bidir else 1
    out_size = proj if proj else hidden
    g = GATES[kind] * hidden
    params = {}
    for layer in range(layers):
        for d in range(dirs):
            i = layer * dirs + d
            in_l = input_size if layer == 0 else out_size * dirs
            scale = 1.0 / np.sqrt(hidden)
            params[f"layer{i}.weight_ih"] = rng.uniform(-scale, scale, (g, in_l)).astype(NP_DTYPES[dtype])
            params[f"layer{i}.weight_hh"] = rng.uniform(-scale, scale, (g, out_size)).astype(NP_DTYPES[dtype])
            params[f"layer{i}.bias_ih"] = rng.uniform(-scale, scale, (g,)).astype(NP_DTYPES[dtype])
            params[f"layer{i}.bias_hh"] = rng.uniform(-scale, scale, (g,)).astype(NP_DTYPES[dtype])
            if proj:
                params[f"layer{i}.weight_hr"] = rng.uniform(-scale, scale, (proj, hidden)).astype(NP_DTYPES[dtype])
    return params


def torch_names(layers, bidir, proj):
    dirs = 2 if bidir else 1
    names = {}
    for layer in range(layers):
        for d in range(dirs):
            i = layer * dirs + d
            suffix = f"_l{layer}" + ("_reverse" if d else "")
            for part in ("weight_ih", "weight_hh", "bias_ih", "bias_hh") + (("weight_hr",) if proj else ()):
                names[f"layer{i}.{part}"] = f"{part}{suffix}"
    return names


def torch_run(kind, hidden, layers, bidir, batch_first, proj, act, has_state):
    def run(x, *rest, **params):
        names = torch_names(layers, bidir, proj)
        torch_params = {names[k]: v for k, v in params.items()}
        input_size = x.shape[2]
        if kind == "simple":
            module = torch.nn.RNN(input_size, hidden, layers, nonlinearity=act, bias=True, batch_first=batch_first, bidirectional=bidir)
        elif kind == "gru":
            module = torch.nn.GRU(input_size, hidden, layers, bias=True, batch_first=batch_first, bidirectional=bidir)
        else:
            module = torch.nn.LSTM(input_size, hidden, layers, bias=True, batch_first=batch_first, bidirectional=bidir, proj_size=proj)
        module = module.to(x.dtype)
        state = None
        if has_state:
            state = tuple(rest) if kind == "lstm" else rest[0]
        out, final = torch.func.functional_call(module, torch_params, (x, state) if has_state else (x,))
        return (out, *final) if kind == "lstm" else (out, final)
    return run


def gate_order_torch_to_keras_gru(block, hidden):
    """torch orders a GRU's gates reset, update, new; Keras orders them update, reset, new."""
    r, z, n = block[..., :hidden], block[..., hidden:2 * hidden], block[..., 2 * hidden:]
    return np.concatenate([z, r, n], axis=-1)


def tf_run(kind, hidden, layers, bidir, batch_first, act, has_state):
    def run(x, *rest, **params):
        a = x if batch_first else tf.transpose(x, (1, 0, 2))
        dirs = 2 if bidir else 1
        out = a
        finals_h, finals_c = [], []
        for layer in range(layers):
            parts = []
            for d in range(dirs):
                i = layer * dirs + d
                w_ih = params[f"layer{i}.weight_ih"].numpy().T
                w_hh = params[f"layer{i}.weight_hh"].numpy().T
                b_ih = params[f"layer{i}.bias_ih"].numpy()
                b_hh = params[f"layer{i}.bias_hh"].numpy()
                if kind == "gru":
                    w_ih, w_hh = gate_order_torch_to_keras_gru(w_ih, hidden), gate_order_torch_to_keras_gru(w_hh, hidden)
                    bias = np.stack([gate_order_torch_to_keras_gru(b_ih, hidden), gate_order_torch_to_keras_gru(b_hh, hidden)])
                    weights = [w_ih, w_hh, bias]
                else:
                    weights = [w_ih, w_hh, b_ih + b_hh]
                dtype = out.dtype.name
                if kind == "simple":
                    cell = tf.keras.layers.SimpleRNN(hidden, activation=act, return_sequences=True, return_state=True, go_backwards=bool(d), dtype=dtype)
                elif kind == "gru":
                    cell = tf.keras.layers.GRU(hidden, reset_after=True, return_sequences=True, return_state=True, go_backwards=bool(d), dtype=dtype)
                else:
                    cell = tf.keras.layers.LSTM(hidden, return_sequences=True, return_state=True, go_backwards=bool(d), dtype=dtype)
                cell.build(out.shape)
                cell.set_weights(weights)
                state = None
                if has_state:
                    h0 = rest[0][i]
                    state = [h0, rest[1][i]] if kind == "lstm" else [h0]
                result = cell(out, initial_state=state)
                seq = result[0]
                if d:
                    seq = tf.reverse(seq, axis=[1])
                parts.append(seq)
                finals_h.append(result[1])
                if kind == "lstm":
                    finals_c.append(result[2])
            out = tf.concat(parts, axis=-1) if dirs == 2 else parts[0]
        y = out if batch_first else tf.transpose(out, (1, 0, 2))
        h = tf.stack(finals_h)
        return (y, h, tf.stack(finals_c)) if kind == "lstm" else (y, h)
    return run


def build():
    cases = []
    for dtype in ("float64", "float32"):
        npd = NP_DTYPES[dtype]
        for kind in ("simple", "gru", "lstm"):
            for layers, bidir, batch_first, proj, act, state in (
                    (1, False, False, 0, "tanh", False), (1, False, True, 0, "tanh", False), (2, False, False, 0, "tanh", False),
                    (1, True, False, 0, "tanh", False), (2, True, True, 0, "tanh", False), (1, False, False, 0, "tanh", True),
                    (2, True, False, 0, "tanh", True), (1, False, False, 0, "relu", False), (1, False, False, 3, "tanh", False),
                    (2, True, False, 3, "tanh", False)):
                if kind != "simple" and act == "relu":
                    continue
                if kind != "lstm" and proj:
                    continue
                if kind == "simple" and act != "relu" and (layers, bidir, batch_first, state) == (1, False, False, False) and False:
                    continue
                hidden, in_size, steps, batch = 5, 4, 6, 3
                params = weights(kind, in_size, hidden, layers, bidir, proj, dtype, 51)
                shape = (batch, steps, in_size) if batch_first else (steps, batch, in_size)
                x = np.random.default_rng(52).standard_normal(shape).astype(npd)
                dirs = 2 if bidir else 1
                inputs = [x]
                out_size = proj if proj else hidden
                if state:
                    inputs.append(np.random.default_rng(53).standard_normal((layers * dirs, batch, out_size)).astype(npd))
                    if kind == "lstm":
                        inputs.append(np.random.default_rng(54).standard_normal((layers * dirs, batch, hidden)).astype(npd))
                settings = {"hidden": hidden, "layers": layers, "bidir": int(bidir), "batch_first": int(batch_first)}
                if kind == "simple":
                    settings["act"] = act
                if proj:
                    settings["proj"] = proj
                label = (f"{kind} layers={layers} bidirectional={bidir} batch_first={batch_first}"
                         + (f" proj={proj}" if proj else "") + (f" act={act}" if kind == "simple" else "") + (" initial state" if state else ""))
                tf_ok = not proj
                cases.append(Case("recurrent", label, f"rnn.{kind}", settings, inputs, params,
                                  torch=torch_run(kind, hidden, layers, bidir, batch_first, proj, act, state),
                                  tf=tf_run(kind, hidden, layers, bidir, batch_first, act, state) if tf_ok else None,
                                  tf_params_not_differentiated=True, dtype=dtype,
                                  what="output, final hidden state" + (" and final cell state" if kind == "lstm" else "")
                                       + ", input and weight gradients against torch; TensorFlow: output, final states and input gradient"))
    return cases
