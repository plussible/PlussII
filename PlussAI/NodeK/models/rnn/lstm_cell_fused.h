#pragma once

// The gate arithmetic of one LSTM step as a single pass on the CPU, with its own gradient.
//
// Given the summed gate pre-activations [batch, 4*hidden] (input, forget, cell, output) and the previous cell state
// [batch, hidden], it returns the next hidden state and the next cell state. The composed expression makes about fifteen
// tape operations per step; this makes one, which is what the time of a recurrent layer is mostly spent on.
//
// Only plain float32/float64 CPU tensors are taken; the caller falls back to the composed expression otherwise, and
// when the gradient has to be differentiable again (the backward pass recorded).

#include <NodeK/kernels/plane.h>
#include <NodeK/kernels/cudnn_rnn.h>

#include <pluss/pluss.h>

#include <cmath>
#include <cstring>
#include <memory>
#include <tuple>
#include <optional>
#include <utility>

namespace pluss::ai::rnn::detail {

template <typename T>
inline void lstm_cell_forward_(const T* gates, const T* cell, T* packed, std::int64_t batch, std::int64_t hidden) {
  pluss::msharp::parallel_for(0, batch, std::max<std::int64_t>(1, 4096 / std::max<std::int64_t>(hidden, 1)),
                              [&](std::int64_t begin, std::int64_t end) {
    for (std::int64_t b = begin; b < end; ++b) {
      const T* row = gates + b * 4 * hidden;
      T* out = packed + b * 2 * hidden;
      for (std::int64_t j = 0; j < hidden; ++j) {
        const T i = T(1) / (T(1) + std::exp(-row[j]));
        const T f = T(1) / (T(1) + std::exp(-row[hidden + j]));
        const T g = std::tanh(row[2 * hidden + j]);
        const T o = T(1) / (T(1) + std::exp(-row[3 * hidden + j]));
        const T c = f * cell[b * hidden + j] + i * g;
        out[j] = o * std::tanh(c);
        out[hidden + j] = c;
      }
    }
  });
}

template <typename T>
inline void lstm_cell_backward_(const T* gates, const T* cell, const T* grad, T* grad_gates, T* grad_cell,
                                std::int64_t batch, std::int64_t hidden) {
  pluss::msharp::parallel_for(0, batch, std::max<std::int64_t>(1, 4096 / std::max<std::int64_t>(hidden, 1)),
                              [&](std::int64_t begin, std::int64_t end) {
    for (std::int64_t b = begin; b < end; ++b) {
      const T* row = gates + b * 4 * hidden;
      const T* up = grad + b * 2 * hidden;
      T* gg = grad_gates + b * 4 * hidden;
      for (std::int64_t j = 0; j < hidden; ++j) {
        const T i = T(1) / (T(1) + std::exp(-row[j]));
        const T f = T(1) / (T(1) + std::exp(-row[hidden + j]));
        const T g = std::tanh(row[2 * hidden + j]);
        const T o = T(1) / (T(1) + std::exp(-row[3 * hidden + j]));
        const T c_prev = cell[b * hidden + j];
        const T c = f * c_prev + i * g;
        const T tc = std::tanh(c);
        const T dh = up[j];
        const T dc = up[hidden + j] + dh * o * (T(1) - tc * tc);
        gg[j] = dc * g * i * (T(1) - i);
        gg[hidden + j] = dc * c_prev * f * (T(1) - f);
        gg[2 * hidden + j] = dc * i * (T(1) - g * g);
        gg[3 * hidden + j] = dh * tc * o * (T(1) - o);
        grad_cell[b * hidden + j] = dc * f;
      }
    }
  });
}

// Returns {next_hidden, next_cell}, or nothing when the fused path does not apply.
inline std::optional<std::pair<Series, Series>> lstm_cell_fused(const Series& gates, const Series& cell) {
  namespace tape = ::pluss::codem::series_tape;
  if (!gates.defined() || !cell.defined() || gates.dim() != 2 || cell.dim() != 2) return std::nullopt;
  if (gates.platform() != Platform::CPU || cell.platform() != Platform::CPU) return std::nullopt;
  const ScalarType type = gates.scalar_type();
  if ((type != ScalarType::Float32 && type != ScalarType::Float64) || cell.scalar_type() != type) return std::nullopt;
  const std::int64_t batch = gates.sizes()[0];
  const std::int64_t hidden = gates.sizes()[1] / 4;
  if (hidden <= 0 || gates.sizes()[1] != 4 * hidden || cell.sizes()[0] != batch || cell.sizes()[1] != hidden) return std::nullopt;

  const Series gc = gates.contiguous();
  const Series cc = cell.contiguous();
  Series packed = pluss::codem::factory::empty(std::vector<std::int64_t>{batch, 2 * hidden}, type, Platform::CPU);
  if (type == ScalarType::Float32) {
    lstm_cell_forward_(reinterpret_cast<const float*>(gc.raw_data()), reinterpret_cast<const float*>(cc.raw_data()),
                       reinterpret_cast<float*>(packed.raw_data()), batch, hidden);
  } else {
    lstm_cell_forward_(reinterpret_cast<const double*>(gc.raw_data()), reinterpret_cast<const double*>(cc.raw_data()),
                       reinterpret_cast<double*>(packed.raw_data()), batch, hidden);
  }
  if (tape::recording_enabled() && (tape::tracks_slope(gates) || tape::tracks_slope(cell))) {
    auto link = std::make_shared<tape::SourceLink>();
    link->op_name = "lstm_cell";
    link->parents = {gates, cell};
    link->higher_order_support = tape::HigherOrderSupport::Unsupported;
    link->propagate = [gates, cell, type, batch, hidden](const Series& arriving) {
      const Series gc2 = gates.contiguous();
      const Series cc2 = cell.contiguous();
      const Series up = arriving.contiguous();
      Series grad_gates = pluss::codem::factory::empty(gates.sizes(), type, Platform::CPU);
      Series grad_cell = pluss::codem::factory::empty(cell.sizes(), type, Platform::CPU);
      if (type == ScalarType::Float32) {
        lstm_cell_backward_(reinterpret_cast<const float*>(gc2.raw_data()), reinterpret_cast<const float*>(cc2.raw_data()),
                            reinterpret_cast<const float*>(up.raw_data()), reinterpret_cast<float*>(grad_gates.raw_data()),
                            reinterpret_cast<float*>(grad_cell.raw_data()), batch, hidden);
      } else {
        lstm_cell_backward_(reinterpret_cast<const double*>(gc2.raw_data()), reinterpret_cast<const double*>(cc2.raw_data()),
                            reinterpret_cast<const double*>(up.raw_data()), reinterpret_cast<double*>(grad_gates.raw_data()),
                            reinterpret_cast<double*>(grad_cell.raw_data()), batch, hidden);
      }
      if (tape::tracks_slope(gates)) tape::accumulate_sensitivity(gates, grad_gates);
      if (tape::tracks_slope(cell)) tape::accumulate_sensitivity(cell, grad_cell);
    };
    tape::bind_source_link(packed, std::move(link));
  }
  const Series next_hidden = ::pluss::detail::nn::narrow_dim_(packed, 1, 0, hidden);
  const Series next_cell = ::pluss::detail::nn::narrow_dim_(packed, 1, hidden, hidden);
  return std::make_pair(next_hidden, next_cell);
}

// The same layer on a CUDA device: each step is one matrix product and one kernel for the gates (and the same backward),
// so a layer of T steps launches about 2T kernels where the composed expression launches about 15T. Returns nothing when
// the operands are not Float32 or Float64 on one CUDA device, in which case the composed expression runs on the device.
inline std::optional<std::tuple<Series, Series, Series>> lstm_layer_fused_cuda(
    const Series& input, const Series& h0, const Series& c0, const Series& weight_ih, const Series& weight_hh,
    const Series& bias, const Series& bias_ih, const Series& bias_hh, bool split_bias) {
  namespace tape = ::pluss::codem::series_tape;
  if (!input.defined() || input.dim() != 3 || h0.dim() != 2 || c0.dim() != 2) return std::nullopt;
  // cuDNN's sequence API first, as the reference frameworks do; the step kernels below take what it declines.
  if (auto routed = ::pluss::ai::kernels::cudnn::lstm_layer_train(input, h0, c0, weight_ih, weight_hh, bias, bias_ih, bias_hh, split_bias)) {
    return routed;
  }
  const ScalarType type = input.scalar_type();
  if (type != ScalarType::Float32 && type != ScalarType::Float64) return std::nullopt;
  for (const Series* t : {&input, &h0, &c0, &weight_ih, &weight_hh}) {
    if (t->platform() != Platform::CUDA || t->scalar_type() != type || t->device_index() != input.device_index()) return std::nullopt;
  }
  const std::int64_t steps = input.sizes()[0], batch = input.sizes()[1], width = input.sizes()[2];
  const std::int64_t hidden = h0.sizes()[1];
  if (steps <= 0 || batch <= 0 || hidden <= 0 || weight_ih.sizes()[0] != 4 * hidden || weight_hh.sizes()[0] != 4 * hidden ||
      weight_ih.sizes()[1] != width || weight_hh.sizes()[1] != hidden || h0.sizes()[0] != batch || c0.sizes()[0] != batch ||
      c0.sizes()[1] != hidden) return std::nullopt;

  Series total_bias = pluss::series::undefined();
  {
    tape::DisableGrad no_grad;
    if (split_bias) {
      if (bias_ih.defined() && bias_hh.defined()) total_bias = bias_ih.add(bias_hh);
      else if (bias_ih.defined()) total_bias = bias_ih;
      else if (bias_hh.defined()) total_bias = bias_hh;
    } else {
      total_bias = bias;
    }
    if (total_bias.defined() && (total_bias.platform() != Platform::CUDA || total_bias.scalar_type() != type)) return std::nullopt;
  }

  const Series x_flat = input.contiguous().reshape({steps * batch, width});
  Series packed = pluss::codem::factory::empty(std::vector<std::int64_t>{steps, batch, 2 * hidden}, type, Platform::CUDA);
  Series saved = pluss::codem::factory::empty(std::vector<std::int64_t>{steps, batch, 4 * hidden}, type, Platform::CUDA);
  const Series w_hh_t = weight_hh.contiguous().t().contiguous();  // [H, 4H]
  {
    tape::DisableGrad no_grad;
    Series gi = x_flat.matmul(weight_ih.contiguous().t().contiguous());  // [T*B, 4H]
    if (total_bias.defined()) gi = gi.add(total_bias);
    gi = gi.contiguous().reshape({steps, batch, 4 * hidden});
    Series h = h0.contiguous();
    const Series c0c = c0.contiguous();
    for (std::int64_t t = 0; t < steps; ++t) {
      const Series mm = h.matmul(w_hh_t).contiguous();  // [B, 4H]
      Series h_next = pluss::codem::factory::empty(std::vector<std::int64_t>{batch, hidden}, type, Platform::CUDA);
      const Series c_prev = t == 0 ? c0c : ::pluss::detail::nn::narrow_dim_(packed.select(0, t - 1), 1, hidden, hidden);
      Series packed_t = packed.select(0, t);
      Series saved_t = saved.select(0, t);
      PLUSS_CHECK(pluss::codem::cuda_lstm_step(gi.select(0, t), mm, c_prev, packed_t, h_next, saved_t),
                  "lstm: the CUDA step kernel does not take these operands");
      h = h_next;
    }
  }

  const bool tracked = tape::recording_enabled() &&
                       (tape::tracks_slope(input) || tape::tracks_slope(h0) || tape::tracks_slope(c0) ||
                        tape::tracks_slope(weight_ih) || tape::tracks_slope(weight_hh) ||
                        (bias.defined() && tape::tracks_slope(bias)) || (bias_ih.defined() && tape::tracks_slope(bias_ih)) ||
                        (bias_hh.defined() && tape::tracks_slope(bias_hh)));
  if (tracked) {
    auto link = std::make_shared<tape::SourceLink>();
    link->op_name = "lstm_layer";
    link->parents = {input, h0, c0, weight_ih, weight_hh};
    for (const Series* b : {&bias, &bias_ih, &bias_hh}) if (b->defined()) link->parents.push_back(*b);
    link->higher_order_support = tape::HigherOrderSupport::Unsupported;
    const Series packed_values = tape::separate(packed);
    link->propagate = [=](const Series& arriving) {
      tape::DisableGrad no_grad;
      const Series up = arriving.contiguous();  // [T, B, 2H]
      const Series w_hh_c = weight_hh.contiguous();  // [4H, H]
      const Series c0c = c0.contiguous();
      Series dgates = pluss::codem::factory::empty(std::vector<std::int64_t>{steps, batch, 4 * hidden}, type, Platform::CUDA);
      const Config zeros_config = Config{}.with_dtype(type).with_platform(pluss::pCUDA);
      Series dh = pluss::series::zeros({batch, hidden}, zeros_config);
      Series dc = pluss::series::zeros({batch, hidden}, zeros_config);
      for (std::int64_t t = steps - 1; t >= 0; --t) {
        const Series c_prev = t == 0 ? c0c : ::pluss::detail::nn::narrow_dim_(packed_values.select(0, t - 1), 1, hidden, hidden);
        Series dg = dgates.select(0, t);
        Series dcp = pluss::codem::factory::empty(std::vector<std::int64_t>{batch, hidden}, type, Platform::CUDA);
        PLUSS_CHECK(pluss::codem::cuda_lstm_step_backward(saved.select(0, t), c_prev, up.select(0, t), dh, dc, dg, dcp),
                    "lstm: the CUDA step backward kernel does not take these operands");
        dh = dg.matmul(w_hh_c);  // [B, H]
        dc = dcp;
      }
      const Series dgates_all = dgates.reshape({steps * batch, 4 * hidden});
      const Series dgt = dgates_all.t().contiguous();  // [4H, T*B]
      if (tape::tracks_slope(weight_ih)) tape::accumulate_sensitivity(weight_ih, dgt.matmul(x_flat));
      if (tape::tracks_slope(weight_hh)) {
        // previous hidden rows: h0 then the first T-1 hidden outputs
        Series prev = h0.contiguous();
        if (steps > 1) {
          const Series hs = ::pluss::detail::nn::narrow_dim_(packed_values, 2, 0, hidden).contiguous();  // [T,B,H]
          prev = prev.unite({::pluss::detail::nn::narrow_dim_(hs, 0, 0, steps - 1).contiguous().reshape({(steps - 1) * batch, hidden})}, 0, true);
        }
        tape::accumulate_sensitivity(weight_hh, dgt.matmul(prev));
      }
      const Series db = dgates_all.sum(0, false);
      if (bias.defined() && tape::tracks_slope(bias)) tape::accumulate_sensitivity(bias, db);
      if (bias_ih.defined() && tape::tracks_slope(bias_ih)) tape::accumulate_sensitivity(bias_ih, db);
      if (bias_hh.defined() && tape::tracks_slope(bias_hh)) tape::accumulate_sensitivity(bias_hh, db);
      if (tape::tracks_slope(input)) tape::accumulate_sensitivity(input, dgates_all.matmul(weight_ih.contiguous()).reshape({steps, batch, width}));
      if (tape::tracks_slope(h0)) tape::accumulate_sensitivity(h0, dh);
      if (tape::tracks_slope(c0)) tape::accumulate_sensitivity(c0, dc);
    };
    tape::bind_source_link(packed, std::move(link));
  }
  const Series outputs = ::pluss::detail::nn::narrow_dim_(packed, 2, 0, hidden);
  const Series last = ::pluss::detail::nn::narrow_dim_(packed, 0, steps - 1, 1);
  const Series last_hidden = ::pluss::detail::nn::narrow_dim_(last, 2, 0, hidden).reshape({batch, hidden});
  const Series last_cell = ::pluss::detail::nn::narrow_dim_(last, 2, hidden, hidden).reshape({batch, hidden});
  return std::make_tuple(outputs, last_hidden, last_cell);
}

// A whole unidirectional LSTM layer as one tape operation. The step loop and the backward pass through time run without the
// tape; the weights' gradients are each one matrix product over all steps. Returns {outputs [T,B,H], last hidden, last cell},
// or nothing when the fused path does not apply (not CPU float32/float64, projection weights, rank other than 3).
//
// `bias_total` is the sum of the input-side and hidden-side biases (or the single bias), undefined for none.
inline std::optional<std::tuple<Series, Series, Series>> lstm_layer_fused(
    const Series& input, const Series& h0, const Series& c0, const Series& weight_ih, const Series& weight_hh,
    const Series& bias, const Series& bias_ih, const Series& bias_hh, bool split_bias) {
  namespace tape = ::pluss::codem::series_tape;
  if (input.defined() && input.platform() == Platform::CUDA) {
    return lstm_layer_fused_cuda(input, h0, c0, weight_ih, weight_hh, bias, bias_ih, bias_hh, split_bias);
  }
  if (!input.defined() || input.dim() != 3 || h0.dim() != 2 || c0.dim() != 2) return std::nullopt;
  if (input.platform() != Platform::CPU || h0.platform() != Platform::CPU || c0.platform() != Platform::CPU ||
      weight_ih.platform() != Platform::CPU || weight_hh.platform() != Platform::CPU) return std::nullopt;
  const ScalarType type = input.scalar_type();
  if (type != ScalarType::Float32 && type != ScalarType::Float64) return std::nullopt;
  for (const Series* t : {&h0, &c0, &weight_ih, &weight_hh}) if (t->scalar_type() != type) return std::nullopt;
  const std::int64_t steps = input.sizes()[0], batch = input.sizes()[1], width = input.sizes()[2];
  const std::int64_t hidden = h0.sizes()[1];
  if (steps <= 0 || batch <= 0 || hidden <= 0 || weight_ih.sizes()[0] != 4 * hidden || weight_hh.sizes()[0] != 4 * hidden ||
      weight_ih.sizes()[1] != width || weight_hh.sizes()[1] != hidden || h0.sizes()[0] != batch || c0.sizes()[0] != batch ||
      c0.sizes()[1] != hidden) return std::nullopt;

  Series total_bias = pluss::series::undefined();
  {
    tape::DisableGrad no_grad;
    if (split_bias) {
      if (bias_ih.defined() && bias_hh.defined()) total_bias = bias_ih.add(bias_hh);
      else if (bias_ih.defined()) total_bias = bias_ih;
      else if (bias_hh.defined()) total_bias = bias_hh;
    } else {
      total_bias = bias;
    }
    if (total_bias.defined() && (total_bias.platform() != Platform::CPU || total_bias.scalar_type() != type)) return std::nullopt;
  }

  const Series x_flat = input.contiguous().reshape({steps * batch, width});
  Series packed = pluss::codem::factory::empty(std::vector<std::int64_t>{steps, batch, 2 * hidden}, type, Platform::CPU);
  Series saved = pluss::codem::factory::empty(std::vector<std::int64_t>{steps, batch, 4 * hidden}, type, Platform::CPU);
  const Series w_hh_t = weight_hh.contiguous().t().contiguous();  // [H, 4H]
  {
    tape::DisableGrad no_grad;
    Series gi = x_flat.matmul(weight_ih.contiguous().t().contiguous());  // [T*B, 4H]
    if (total_bias.defined()) gi = gi.add(total_bias);
    gi = gi.contiguous();
    Series h = h0.contiguous();
    Series c = c0.contiguous();
    const auto run = [&](auto tag) {
      using T = decltype(tag);
      for (std::int64_t t = 0; t < steps; ++t) {
        const Series mm = h.matmul(w_hh_t).contiguous();  // [B, 4H]
        T* g = reinterpret_cast<T*>(saved.raw_data()) + t * batch * 4 * hidden;
        const T* gi_t = reinterpret_cast<const T*>(gi.raw_data()) + t * batch * 4 * hidden;
        const T* mm_p = reinterpret_cast<const T*>(mm.raw_data());
        const std::int64_t total = batch * 4 * hidden;
        for (std::int64_t k = 0; k < total; ++k) g[k] = gi_t[k] + mm_p[k];
        T* out_t = reinterpret_cast<T*>(packed.raw_data()) + t * batch * 2 * hidden;
        // the fused pass reads this step's gates and the previous cell state and writes the [h | c] rows
        const T* c_prev = reinterpret_cast<const T*>(c.raw_data());
        lstm_cell_forward_(g, c_prev, out_t, batch, hidden);
        h = pluss::codem::factory::empty(std::vector<std::int64_t>{batch, hidden}, type, Platform::CPU);
        c = pluss::codem::factory::empty(std::vector<std::int64_t>{batch, hidden}, type, Platform::CPU);
        T* hp = reinterpret_cast<T*>(h.raw_data());
        T* cp = reinterpret_cast<T*>(c.raw_data());
        for (std::int64_t r = 0; r < batch; ++r) {
          std::memcpy(hp + r * hidden, out_t + r * 2 * hidden, static_cast<std::size_t>(hidden) * sizeof(T));
          std::memcpy(cp + r * hidden, out_t + r * 2 * hidden + hidden, static_cast<std::size_t>(hidden) * sizeof(T));
        }
      }
    };
    if (type == ScalarType::Float32) run(float{}); else run(double{});
  }

  const bool tracked = tape::recording_enabled() &&
                       (tape::tracks_slope(input) || tape::tracks_slope(h0) || tape::tracks_slope(c0) ||
                        tape::tracks_slope(weight_ih) || tape::tracks_slope(weight_hh) ||
                        (bias.defined() && tape::tracks_slope(bias)) || (bias_ih.defined() && tape::tracks_slope(bias_ih)) ||
                        (bias_hh.defined() && tape::tracks_slope(bias_hh)));
  if (tracked) {
    auto link = std::make_shared<tape::SourceLink>();
    link->op_name = "lstm_layer";
    link->parents = {input, h0, c0, weight_ih, weight_hh};
    for (const Series* b : {&bias, &bias_ih, &bias_hh}) if (b->defined()) link->parents.push_back(*b);
    link->higher_order_support = tape::HigherOrderSupport::Unsupported;
    // The rule is held by packed's own link, so it keeps the values alone: holding packed would make a cycle that is never freed.
    const Series packed_values = tape::separate(packed);
    link->propagate = [=](const Series& arriving) {
      tape::DisableGrad no_grad;
      const Series up = arriving.contiguous();  // [T, B, 2H]: gradient of the hidden rows and of the cell rows
      const Series w_hh_c = weight_hh.contiguous();  // [4H, H]
      Series dgates_all = pluss::codem::factory::empty(std::vector<std::int64_t>{steps * batch, 4 * hidden}, type, Platform::CPU);
      Series dh = pluss::series::zeros({batch, hidden}, type);
      Series dc = pluss::series::zeros({batch, hidden}, type);
      const auto run = [&](auto tag) {
        using T = decltype(tag);
        for (std::int64_t t = steps - 1; t >= 0; --t) {
          std::vector<T> c_prev(static_cast<std::size_t>(batch * hidden));
          if (t == 0) {
            std::memcpy(c_prev.data(), c0.contiguous().raw_data(), c_prev.size() * sizeof(T));
          } else {
            const T* prev = reinterpret_cast<const T*>(packed_values.raw_data()) + (t - 1) * batch * 2 * hidden;
            for (std::int64_t r = 0; r < batch; ++r)
              std::memcpy(c_prev.data() + r * hidden, prev + r * 2 * hidden + hidden, static_cast<std::size_t>(hidden) * sizeof(T));
          }
          const T* gates_t = reinterpret_cast<const T*>(saved.raw_data()) + t * batch * 4 * hidden;
          const T* u = reinterpret_cast<const T*>(up.raw_data()) + t * batch * 2 * hidden;
          const Series dh_c = dh.contiguous();
          const Series dc_c = dc.contiguous();
          const T* a = reinterpret_cast<const T*>(dh_c.raw_data());
          const T* b = reinterpret_cast<const T*>(dc_c.raw_data());
          std::vector<T> cell_up(static_cast<std::size_t>(batch * 2 * hidden));
          for (std::int64_t r = 0; r < batch; ++r)
            for (std::int64_t j = 0; j < hidden; ++j) {
              cell_up[static_cast<std::size_t>(r * 2 * hidden + j)] = u[r * 2 * hidden + j] + a[r * hidden + j];
              cell_up[static_cast<std::size_t>(r * 2 * hidden + hidden + j)] = u[r * 2 * hidden + hidden + j] + b[r * hidden + j];
            }
          Series dg = pluss::codem::factory::empty(std::vector<std::int64_t>{batch, 4 * hidden}, type, Platform::CPU);
          Series dcp = pluss::codem::factory::empty(std::vector<std::int64_t>{batch, hidden}, type, Platform::CPU);
          lstm_cell_backward_(gates_t, c_prev.data(), cell_up.data(), reinterpret_cast<T*>(dg.raw_data()),
                              reinterpret_cast<T*>(dcp.raw_data()), batch, hidden);
          std::memcpy(reinterpret_cast<T*>(dgates_all.raw_data()) + t * batch * 4 * hidden, dg.raw_data(),
                      static_cast<std::size_t>(batch * 4 * hidden) * sizeof(T));
          dh = dg.matmul(w_hh_c);  // [B, H]
          dc = dcp;
        }
      };
      if (type == ScalarType::Float32) run(float{}); else run(double{});

      const Series dgt = dgates_all.t().contiguous();  // [4H, T*B]
      if (tape::tracks_slope(weight_ih)) tape::accumulate_sensitivity(weight_ih, dgt.matmul(x_flat));
      if (tape::tracks_slope(weight_hh)) {
        // previous hidden rows: h0 then the first T-1 hidden outputs
        Series prev = pluss::codem::factory::empty(std::vector<std::int64_t>{steps * batch, hidden}, type, Platform::CPU);
        const Series hs = ::pluss::detail::nn::narrow_dim_(packed_values, 2, 0, hidden).contiguous();  // [T,B,H]
        const auto fill = [&](auto tag) {
          using T = decltype(tag);
          T* d = reinterpret_cast<T*>(prev.raw_data());
          std::memcpy(d, h0.contiguous().raw_data(), static_cast<std::size_t>(batch * hidden) * sizeof(T));
          if (steps > 1) std::memcpy(d + batch * hidden, hs.raw_data(), static_cast<std::size_t>((steps - 1) * batch * hidden) * sizeof(T));
        };
        if (type == ScalarType::Float32) fill(float{}); else fill(double{});
        tape::accumulate_sensitivity(weight_hh, dgt.matmul(prev));
      }
      const Series db = dgates_all.sum(0, false);
      if (bias.defined() && tape::tracks_slope(bias)) tape::accumulate_sensitivity(bias, db);
      if (bias_ih.defined() && tape::tracks_slope(bias_ih)) tape::accumulate_sensitivity(bias_ih, db);
      if (bias_hh.defined() && tape::tracks_slope(bias_hh)) tape::accumulate_sensitivity(bias_hh, db);
      if (tape::tracks_slope(input)) tape::accumulate_sensitivity(input, dgates_all.matmul(weight_ih.contiguous()).reshape({steps, batch, width}));
      if (tape::tracks_slope(h0)) tape::accumulate_sensitivity(h0, dh);
      if (tape::tracks_slope(c0)) tape::accumulate_sensitivity(c0, dc);
    };
    tape::bind_source_link(packed, std::move(link));
  }
  const Series outputs = ::pluss::detail::nn::narrow_dim_(packed, 2, 0, hidden);
  const Series last = ::pluss::detail::nn::narrow_dim_(packed, 0, steps - 1, 1);
  const Series last_hidden = ::pluss::detail::nn::narrow_dim_(last, 2, 0, hidden).reshape({batch, hidden});
  const Series last_cell = ::pluss::detail::nn::narrow_dim_(last, 2, hidden, hidden).reshape({batch, hidden});
  return std::make_tuple(outputs, last_hidden, last_cell);
}

}  // namespace pluss::ai::rnn::detail
