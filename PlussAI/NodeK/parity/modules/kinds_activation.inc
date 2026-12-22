// Activation modules: act.<name>, one input, the module's options as settings.
namespace modparity {

static const Register r_relu("act.relu", [](const Case& c) { Built b; b.y = nn::ReLU()->forward(c.in[0]); return b; });
static const Register r_sigmoid("act.sigmoid", [](const Case& c) { Built b; b.y = nn::Sigmoid()->forward(c.in[0]); return b; });
static const Register r_tanh("act.tanh", [](const Case& c) { Built b; b.y = nn::Tanh()->forward(c.in[0]); return b; });
static const Register r_silu("act.silu", [](const Case& c) { Built b; b.y = nn::SiLU()->forward(c.in[0]); return b; });
static const Register r_ident("act.identity", [](const Case& c) { Built b; b.y = nn::Identity()->forward(c.in[0]); return b; });
static const Register r_softplus("act.softplus", [](const Case& c) {
  Built b;
  b.y = nn::Softplus(nn::SoftplusOptions{number(c.s, "beta", 1.0), number(c.s, "threshold", 20.0)})->forward(c.in[0]);
  return b;
});
static const Register r_leaky("act.leaky_relu", [](const Case& c) {
  Built b;
  b.y = nn::LeakyReLU(nn::LeakyReLUOptions{number(c.s, "slope", 0.01)})->forward(c.in[0]);
  return b;
});
static const Register r_elu("act.elu", [](const Case& c) {
  Built b;
  b.y = nn::Elu(nn::EluOptions{number(c.s, "alpha", 1.0)})->forward(c.in[0]);
  return b;
});
static const Register r_gelu("act.gelu", [](const Case& c) {
  Built b;
  b.y = nn::GELU(nn::GELUOptions{flag(c.s, "tanh")})->forward(c.in[0]);
  return b;
});
static const Register r_hard("act.hardshrink", [](const Case& c) {
  Built b;
  b.y = nn::Hardshrink(nn::HardshrinkOptions{number(c.s, "lambd", 0.5)})->forward(c.in[0]);
  return b;
});
static const Register r_softmax("act.softmax", [](const Case& c) {
  Built b;
  b.y = nn::Softmax(nn::SoftmaxOptions{integer(c.s, "dim", -1)})->forward(c.in[0]);
  return b;
});
static const Register r_logsoftmax("act.log_softmax", [](const Case& c) {
  Built b;
  b.y = nn::LogSoftmax(nn::LogSoftmaxOptions{integer(c.s, "dim", -1)})->forward(c.in[0]);
  return b;
});
static const Register r_prelu("act.prelu", [](const Case& c) {
  nn::PReLU m(nn::PReLUOptions{integer(c.s, "n", 1), 0.25, pluss::Config{}.with_dtype(c.in[0].scalar_type()).with_platform(c.in[0].platform())});
  load_weights(m, c.weights);
  Built b;
  b.y = m->forward(c.in[0]);
  b.params = parameter_list(m);
  b.keep = std::make_shared<nn::PReLU>(m);
  return b;
});

}  // namespace modparity
