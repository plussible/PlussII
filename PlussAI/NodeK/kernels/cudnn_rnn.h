#pragma once

#include <pluss/core.h>
#include "MSharp/RangeView.h"

#include <optional>
#include <string>
#include <tuple>
#include <vector>

#include "NodeK/models/rnn/utils_config.h"

namespace pluss::ai::kernels::cudnn {

bool rnn_route_enabled() noexcept;
bool rnn_route_strict() noexcept;
bool rnn_route_ready() noexcept;

bool supports_rnn(
    const Series& input,
    const Series& hx,
    pluss::msharp::RangeView::Of<::pluss::ai::rnn::NetWeight> params,
    const ::pluss::ai::rnn::NetConfig& cfg,
    bool require_backward,
    std::string* reason = nullptr) noexcept;

bool supports_gru(
    const Series& input,
    const Series& hx,
    pluss::msharp::RangeView::Of<::pluss::ai::rnn::NetWeight> params,
    const ::pluss::ai::rnn::NetConfig& cfg,
    bool require_backward,
    std::string* reason = nullptr) noexcept;

bool supports_lstm(
    const Series& input,
    const Series& hx,
    const Series& cx,
    pluss::msharp::RangeView::Of<::pluss::ai::rnn::NetWeight> params,
    const ::pluss::ai::rnn::NetConfig& cfg,
    bool require_backward,
    std::string* reason = nullptr) noexcept;

std::optional<std::tuple<Series, Series>> try_rnn(
    const Series& input,
    const Series& hx,
    pluss::msharp::RangeView::Of<::pluss::ai::rnn::NetWeight> params,
    const ::pluss::ai::rnn::NetConfig& cfg,
    bool require_backward);

std::optional<std::tuple<Series, Series>> try_gru(
    const Series& input,
    const Series& hx,
    pluss::msharp::RangeView::Of<::pluss::ai::rnn::NetWeight> params,
    const ::pluss::ai::rnn::NetConfig& cfg,
    bool require_backward);

std::optional<std::tuple<Series, std::tuple<Series, Series>>> try_lstm(
    const Series& input,
    const Series& hx,
    const Series& cx,
    pluss::msharp::RangeView::Of<::pluss::ai::rnn::NetWeight> params,
    const ::pluss::ai::rnn::NetConfig& cfg,
    bool require_backward);

// One unidirectional LSTM layer on a CUDA device through cuDNN's sequence API, forward and backward, as one tape operation:
// the same operands and results as the layer in models/rnn/lstm_cell_fused.h ({outputs [T,B,H], last hidden, last cell}).
// Returns nothing when the operands are not Float32/Float64 on one CUDA device, when the route is switched off
// (PLUSS_CUDA_NATIVE_CUDNN_RNN=0) or cuDNN's sequence API is missing; with PLUSS_CUDA_NATIVE_CUDNN_RNN_STRICT=1 a failure
// of the route is an error instead.
std::optional<std::tuple<Series, Series, Series>> lstm_layer_train(
    const Series& input,
    const Series& h0,
    const Series& c0,
    const Series& weight_ih,
    const Series& weight_hh,
    const Series& bias,
    const Series& bias_ih,
    const Series& bias_hh,
    bool split_bias);

} // namespace pluss::ai::kernels::cudnn
