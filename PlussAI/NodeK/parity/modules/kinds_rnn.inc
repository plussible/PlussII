// Recurrent layers: rnn.simple, rnn.gru, rnn.lstm. Inputs: x, then optional h0 (and c0 for the LSTM).
// Parameters are named layer<i>.weight_ih, weight_hh, bias_ih, bias_hh (and weight_hr), with i = layer * directions + direction.
namespace modparity {

template <class Options>
void common_rnn(Options& o, const Case& c) {
  o.input_size = c.in[0].size(2);
  o.hidden_size = integer(c.s, "hidden", 1);
  o.num_layers = integer(c.s, "layers", 1);
  o.bias = !flag(c.s, "nobias");
  o.batch_first = flag(c.s, "batch_first");
  o.bidirectional = flag(c.s, "bidir");
  o.split_bias = true;
  o.cfg = config_of(c.in[0]);
}

static const Register r_rnn("rnn.simple", [](const Case& c) {
  nn::RNNOptions o;
  common_rnn(o, c);
  o.nonlinearity = text(c.s, "act", "tanh");
  nn::RNN m(o);
  load_weights(m, c.weights);
  const auto [y, h] = m->forward(c.in[0], c.in.size() > 1 ? c.in[1] : pluss::series::undefined());
  Built b = finish(m, y);
  b.extra = {h};
  return b;
});
static const Register r_gru("rnn.gru", [](const Case& c) {
  nn::GRUOptions o;
  common_rnn(o, c);
  nn::GRU m(o);
  load_weights(m, c.weights);
  const auto [y, h] = m->forward(c.in[0], c.in.size() > 1 ? c.in[1] : pluss::series::undefined());
  Built b = finish(m, y);
  b.extra = {h};
  return b;
});
static const Register r_lstm("rnn.lstm", [](const Case& c) {
  nn::LSTMOptions o;
  common_rnn(o, c);
  o.proj_size = integer(c.s, "proj", 0);
  nn::LSTM m(o);
  load_weights(m, c.weights);
  const auto [y, state] = c.in.size() > 2 ? m->forward(c.in[0], std::make_tuple(c.in[1], c.in[2])) : m->forward(c.in[0]);
  Built b = finish(m, y);
  b.extra = {std::get<0>(state), std::get<1>(state)};
  return b;
});

}  // namespace modparity
