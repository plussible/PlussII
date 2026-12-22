// Attention and transformer modules, and the linear layer ("Fusion"). All run with dropout 0.
//   attn.mha            in: query, key, value, [attn_mask], [key_padding_mask]; extra output 1: the attention weights
//   attn.encoder_layer  in: src, [src_mask], [src_key_padding_mask]
//   attn.encoder        in: src, [src_mask], [src_key_padding_mask]
//   attn.decoder_layer  in: tgt, memory, [tgt_mask], [memory_mask]
//   attn.decoder        in: tgt, memory, [tgt_mask], [memory_mask]
//   attn.transformer    in: src, tgt, [src_mask], [tgt_mask], [memory_mask]
//   layer.fusion        in: x (the linear layer: weight [out, in] and bias)
//   names.<module>      writes the parameter names and shapes of the module to <out>.names
namespace modparity {

inline Series opt(const Case& c, std::size_t at) { return c.in.size() > at ? c.in[at] : pluss::series::undefined(); }

static nn::TransformerActivation activation(const Settings& s) {
  return text(s, "act", "relu") == "gelu" ? nn::TransformerActivation::GELU : nn::TransformerActivation::ReLU;
}

static nn::MultiheadAttention make_mha(const Case& c) {
  nn::MultiheadAttentionOptions o;
  o.embed_dim = integer(c.s, "embed", 8);
  o.num_heads = integer(c.s, "heads", 2);
  o.dropout = 0.0;
  o.bias = !flag(c.s, "nobias");
  o.batch_first = flag(c.s, "batch_first");
  o.average_weights = integer(c.s, "avg", 1) != 0;
  o.scale = number(c.s, "scale", 0.0);
  o.cfg = config_of(c.in[0]);
  o.training = false;
  return nn::MultiheadAttention(o);
}

static const Register r_mha("attn.mha", [](const Case& c) {
  nn::MultiheadAttention m = make_mha(c);
  load_weights(m, c.weights);
  std::size_t at = 3;
  const Series attn_mask = flag(c.s, "mask") ? c.in.at(at++) : pluss::series::undefined();
  const Series padding = flag(c.s, "kpm") ? c.in.at(at++) : pluss::series::undefined();
  const auto [y, w] = m->forward(c.in[0], c.in[1], c.in[2], attn_mask, padding, flag(c.s, "causal"));
  Built b = finish(m, y);
  b.extra = {w};
  return b;
});

template <class O>
void common_transformer(O& o, const Case& c) {
  o.d_model = integer(c.s, "d_model", 8);
  o.nhead = integer(c.s, "heads", 2);
  o.dim_feedforward = integer(c.s, "ff", 16);
  o.dropout = 0.0;
  o.activation = activation(c.s);
  o.layer_norm_eps = number(c.s, "eps", 1e-5);
  o.batch_first = flag(c.s, "batch_first");
  o.norm_first = flag(c.s, "norm_first");
  o.bias = !flag(c.s, "nobias");
  o.cfg = config_of(c.in[0]);
  o.training = false;
}

static const Register r_enc_layer("attn.encoder_layer", [](const Case& c) {
  nn::TransformerEncoderLayerOptions o;
  common_transformer(o, c);
  nn::TransformerEncoderLayer m(o);
  load_weights(m, c.weights);
  return finish(m, m->forward(c.in[0], opt(c, 1), opt(c, 2), flag(c.s, "causal")));
});
static const Register r_enc("attn.encoder", [](const Case& c) {
  nn::TransformerEncoderOptions o;
  common_transformer(o, c);
  o.num_layers = integer(c.s, "layers", 2);
  o.final_norm = integer(c.s, "final_norm", 1) != 0;
  nn::TransformerEncoder m(o);
  load_weights(m, c.weights);
  return finish(m, m->forward(c.in[0], opt(c, 1), opt(c, 2), flag(c.s, "causal")));
});
static const Register r_dec_layer("attn.decoder_layer", [](const Case& c) {
  nn::TransformerDecoderLayerOptions o;
  common_transformer(o, c);
  nn::TransformerDecoderLayer m(o);
  load_weights(m, c.weights);
  return finish(m, m->forward(c.in[0], c.in[1], opt(c, 2), opt(c, 3)));
});
static const Register r_dec("attn.decoder", [](const Case& c) {
  nn::TransformerDecoderOptions o;
  common_transformer(o, c);
  o.num_layers = integer(c.s, "layers", 2);
  o.final_norm = integer(c.s, "final_norm", 1) != 0;
  nn::TransformerDecoder m(o);
  load_weights(m, c.weights);
  return finish(m, m->forward(c.in[0], c.in[1], opt(c, 2), opt(c, 3)));
});
static const Register r_transformer("attn.transformer", [](const Case& c) {
  nn::TransformerOptions o;
  common_transformer(o, c);
  o.num_encoder_layers = integer(c.s, "layers", 2);
  o.num_decoder_layers = integer(c.s, "dec_layers", 2);
  nn::Transformer m(o);
  load_weights(m, c.weights);
  return finish(m, m->forward(c.in[0], c.in[1], opt(c, 2), opt(c, 3), opt(c, 4)));
});

static const Register r_fusion("layer.fusion", [](const Case& c) {
  nn::Fusion m(nn::FusionOptions{c.in[0].size(-1), integer(c.s, "width", 1), !flag(c.s, "nobias"), config_of(c.in[0]), 0});
  load_weights(m, c.weights);
  return finish(m, m->forward(c.in[0]));
});

template <class M>
void write_names(const std::string& out, M& m) {
  std::ofstream file(out + ".names");
  for (auto& ref : m->named_parameters()) {
    file << ref.name;
    for (const std::int64_t d : ref.series->sizes()) file << ' ' << d;
    file << '\n';
  }
}
static const Register r_names("names.all", [](const Case& c) {
  const std::string out = c.s.at("out");
  const Series like = pluss::series::zeros({1}, pluss::Config{}.with_dtype(c.in[0].platform() == pluss::pCPU ? pluss::ScalarType::Float64 : pluss::ScalarType::Float32).with_platform(c.in[0].platform()));
  Case k{c.s, const_cast<std::vector<Series>&>(c.in), const_cast<std::map<std::string, Series>&>(c.weights)};
  nn::TransformerEncoderLayerOptions el; el.d_model = 8; el.nhead = 2; el.dim_feedforward = 16; el.dropout = 0.0; el.cfg = config_of(like);
  { nn::TransformerEncoderLayer m(el); write_names(out + ".encoder_layer", m); }
  nn::TransformerDecoderLayerOptions dl; dl.d_model = 8; dl.nhead = 2; dl.dim_feedforward = 16; dl.dropout = 0.0; dl.cfg = config_of(like);
  { nn::TransformerDecoderLayer m(dl); write_names(out + ".decoder_layer", m); }
  nn::TransformerEncoderOptions eo; eo.d_model = 8; eo.nhead = 2; eo.num_layers = 2; eo.dim_feedforward = 16; eo.dropout = 0.0; eo.cfg = config_of(like);
  { nn::TransformerEncoder m(eo); write_names(out + ".encoder", m); }
  nn::TransformerOptions to; to.d_model = 8; to.nhead = 2; to.num_encoder_layers = 1; to.num_decoder_layers = 1; to.dim_feedforward = 16; to.dropout = 0.0; to.cfg = config_of(like);
  { nn::Transformer m(to); write_names(out + ".transformer", m); }
  Built b;
  b.y = like;
  return b;
});

}  // namespace modparity
