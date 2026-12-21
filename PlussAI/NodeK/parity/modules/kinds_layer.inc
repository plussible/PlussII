// Layers: norm.*, embedding, dropout, shuffle.*, pool.*, flatten, conv.*
namespace modparity {

template <class M>
Built finish(M& m, Series y) {
  Built b;
  b.y = std::move(y);
  b.params = parameter_list(m);
  b.keep = std::make_shared<M>(m);
  return b;
}

static const Register r_layer_norm("norm.layer", [](const Case& c) {
  nn::LayerNorm m(nn::LayerNormOptions{c.in[0].size(-1), number(c.s, "eps", 1e-5), config_of(c.in[0])});
  load_weights(m, c.weights);
  return finish(m, m->forward(c.in[0]));
});

static const Register r_batch_norm("norm.batch", [](const Case& c) {
  nn::BatchNorm m(nn::BatchNormOptions{c.in[0].size(1), number(c.s, "eps", 1e-5), number(c.s, "momentum", 0.1), !flag(c.s, "plain"),
                                       config_of(c.in[0])});
  load_weights(m, c.weights);
  if (text(c.s, "mode", "train") == "eval") m->eval();
  Built b = finish(m, m->forward(c.in[0]));
  b.extra = {m->running_mean().detach().clone(), m->running_var().detach().clone()};
  return b;
});

static const Register r_group_norm("norm.group", [](const Case& c) {
  nn::GroupNorm m(nn::GroupNormOptions{integer(c.s, "groups", 1), c.in[0].size(1), number(c.s, "eps", 1e-5), !flag(c.s, "plain"),
                                       config_of(c.in[0])});
  load_weights(m, c.weights);
  return finish(m, m->forward(c.in[0]));
});

static const Register r_instance_norm("norm.instance", [](const Case& c) {
  nn::InstanceNorm m(nn::InstanceNormOptions{c.in[0].size(1), number(c.s, "eps", 1e-5), flag(c.s, "affine"), config_of(c.in[0])});
  load_weights(m, c.weights);
  return finish(m, m->forward(c.in[0]));
});

static const Register r_embedding("layer.embedding", [](const Case& c) {
  nn::Embedding m(nn::EmbeddingOptions{integer(c.s, "cardinality", 1), integer(c.s, "hidden", 1), config_of(c.weights.at("weight")), 0});
  load_weights(m, c.weights);
  return finish(m, m->forward(c.in[0]));
});

static const Register r_dropout_eval("layer.dropout_eval", [](const Case& c) {
  nn::Dropout m(number(c.s, "p", 0.5), 7);
  m->eval();
  Built b;
  b.y = m->forward(c.in[0]);
  return b;
});

// Training-mode dropout is random, so it is not compared value for value: the runner returns the output and the python
// side checks the fraction dropped, the scale of the kept values, and that the gradient follows the same mask.
static const Register r_dropout_train("layer.dropout_train", [](const Case& c) {
  nn::Dropout m(number(c.s, "p", 0.5), static_cast<std::uint64_t>(integer(c.s, "seed", 7)));
  Built b;
  b.y = m->forward(c.in[0]);
  return b;
});

static const Register r_pixel_shuffle("shuffle.pixel", [](const Case& c) {
  Built b;
  b.y = nn::PixelShuffle(integer(c.s, "factor", 2))->forward(c.in[0]);
  return b;
});
static const Register r_pixel_unshuffle("shuffle.pixel_un", [](const Case& c) {
  Built b;
  b.y = nn::PixelUnshuffle(integer(c.s, "factor", 2))->forward(c.in[0]);
  return b;
});

static const Register r_flatten("layer.flatten", [](const Case& c) {
  Built b;
  b.y = nn::Flatten(integer(c.s, "first", 1))->forward(c.in[0]);
  return b;
});

static pluss::ai::PoolOptions pool_options(const Settings& s, bool max) {
  pluss::ai::PoolOptions o;
  o.kernel = fixed<2>(s, "kernel", 2);
  o.stride = fixed<2>(s, "stride", 0);
  o.padding = fixed<2>(s, "padding", 0);
  if (max) o.dilation = fixed<2>(s, "dilation", 1);
  o.ceil_mode = flag(s, "ceil");
  o.count_include_pad = integer(s, "include", 1) != 0;
  if (s.count("divisor")) o.divisor_override = integer(s, "divisor", 0);
  o.same = flag(s, "same");
  return o;
}
static const Register r_max_pool("pool.max", [](const Case& c) {
  Built b;
  b.y = nn::MaxPool2d(pool_options(c.s, true))->forward(c.in[0]);
  return b;
});
static const Register r_avg_pool("pool.avg", [](const Case& c) {
  Built b;
  b.y = nn::AvgPool2d(pool_options(c.s, false))->forward(c.in[0]);
  return b;
});
static const Register r_adaptive_avg("pool.adaptive_avg", [](const Case& c) {
  Built b;
  b.y = nn::AdaptiveAvgPool2d(fixed<2>(c.s, "size", 1))->forward(c.in[0]);
  return b;
});
static const Register r_adaptive_max("pool.adaptive_max", [](const Case& c) {
  Built b;
  b.y = nn::AdaptiveMaxPool2d(fixed<2>(c.s, "size", 1))->forward(c.in[0]);
  return b;
});

static const Register r_conv2d("conv.2d", [](const Case& c) {
  nn::ConvOptions o;
  o.in_channels = c.in[0].size(1);
  o.out_channels = integer(c.s, "cout", 1);
  o.kernel_size = fixed<2>(c.s, "k", 3);
  o.stride = fixed<2>(c.s, "stride", 1);
  o.padding = fixed<2>(c.s, "padding", 0);
  o.dilation = fixed<2>(c.s, "dilation", 1);
  o.groups = integer(c.s, "groups", 1);
  o.bias = !flag(c.s, "nobias");
  o.same = flag(c.s, "same");
  o.cfg = config_of(c.in[0]);
  nn::Conv m(o);
  load_weights(m, c.weights);
  return finish(m, m->forward(c.in[0]));
});
static const Register r_conv1d("conv.1d", [](const Case& c) {
  nn::Conv1dOptions o;
  o.in_channels = c.in[0].size(1);
  o.out_channels = integer(c.s, "cout", 1);
  o.kernel_size = integer(c.s, "k", 3);
  o.stride = integer(c.s, "stride", 1);
  o.padding = integer(c.s, "padding", 0);
  o.dilation = integer(c.s, "dilation", 1);
  o.groups = integer(c.s, "groups", 1);
  o.bias = !flag(c.s, "nobias");
  o.cfg = config_of(c.in[0]);
  nn::Conv1d m(o);
  load_weights(m, c.weights);
  return finish(m, m->forward(c.in[0]));
});
static const Register r_conv3d("conv.3d", [](const Case& c) {
  nn::Conv3dOptions o;
  o.in_channels = c.in[0].size(1);
  o.out_channels = integer(c.s, "cout", 1);
  o.kernel_size = fixed<3>(c.s, "k", 3);
  o.stride = fixed<3>(c.s, "stride", 1);
  o.padding = fixed<3>(c.s, "padding", 0);
  o.dilation = fixed<3>(c.s, "dilation", 1);
  o.groups = integer(c.s, "groups", 1);
  o.bias = !flag(c.s, "nobias");
  o.cfg = config_of(c.in[0]);
  nn::Conv3d m(o);
  load_weights(m, c.weights);
  return finish(m, m->forward(c.in[0]));
});
static const Register r_conv_t("conv.transpose2d", [](const Case& c) {
  nn::ConvTransposeOptions o;
  o.in_channels = c.in[0].size(1);
  o.out_channels = integer(c.s, "cout", 1);
  o.kernel_size = fixed<2>(c.s, "k", 3);
  o.stride = fixed<2>(c.s, "stride", 1);
  o.padding = fixed<2>(c.s, "padding", 0);
  o.output_padding = fixed<2>(c.s, "extra", 0);
  o.dilation = fixed<2>(c.s, "dilation", 1);
  o.groups = integer(c.s, "groups", 1);
  o.bias = !flag(c.s, "nobias");
  o.cfg = config_of(c.in[0]);
  nn::ConvTranspose m(o);
  load_weights(m, c.weights);
  return finish(m, m->forward(c.in[0]));
});

}  // namespace modparity
