// Loss functions: loss.<name>, inputs are the prediction (or logits) and the target, then any extra the loss takes.
namespace modparity {

namespace L = nn::losses;

static const Register r_mse("loss.mse", [](const Case& c) {
  Built b;
  b.y = L::MSE(c.in[0], c.in[1], L::MSEOptions{reduction(c.s)});
  return b;
});
static const Register r_l1("loss.l1", [](const Case& c) {
  Built b;
  b.y = L::L1(c.in[0], c.in[1], L::L1Options{reduction(c.s)});
  return b;
});
static const Register r_huber("loss.huber", [](const Case& c) {
  Built b;
  b.y = L::Huber(c.in[0], c.in[1], L::HuberOptions{number(c.s, "delta", 1.0), reduction(c.s)});
  return b;
});
static const Register r_smooth("loss.smooth_l1", [](const Case& c) {
  Built b;
  b.y = L::SmoothL1(c.in[0], c.in[1], L::SmoothL1Options{number(c.s, "beta", 1.0), reduction(c.s)});
  return b;
});
static const Register r_bce("loss.bce_logits", [](const Case& c) {
  L::BCEWithLogitsOptions o;
  o.reduction = reduction(c.s);
  if (c.s.count("weight")) o.weight = c.in.at(2);
  if (c.s.count("pos_weight")) o.positive_class_weight = c.in.at(c.s.count("weight") ? 3 : 2);
  Built b;
  b.y = L::BCEWithLogits(c.in[0], c.in[1], o);
  return b;
});
static const Register r_nll("loss.nll", [](const Case& c) {
  L::NLLOptions o;
  o.reduction = reduction(c.s);
  o.class_dim = integer(c.s, "class_dim", -1);
  if (c.s.count("class_weight")) o.class_weight = c.in.at(2);
  if (c.s.count("ignore")) { o.use_ignore_index = true; o.ignore_index = integer(c.s, "ignore", -100); }
  Built b;
  b.y = L::NLL(c.in[0], c.in[1], o);
  return b;
});
static const Register r_ce("loss.cross_entropy", [](const Case& c) {
  L::CrossEntropyOptions o;
  o.reduction = reduction(c.s);
  o.class_dim = integer(c.s, "class_dim", -1);
  o.label_smoothing = number(c.s, "smoothing", 0.0);
  if (c.s.count("class_weight")) o.class_weight = c.in.at(2);
  if (c.s.count("ignore")) { o.use_ignore_index = true; o.ignore_index = integer(c.s, "ignore", -100); }
  Built b;
  b.y = L::CrossEntropy(c.in[0], c.in[1], o);
  return b;
});
static const Register r_focal("loss.sigmoid_focal", [](const Case& c) {
  Built b;
  b.y = L::SigmoidFocal(c.in[0], c.in[1], L::SigmoidFocalOptions{number(c.s, "alpha", 0.25), number(c.s, "gamma", 2.0), reduction(c.s)});
  return b;
});
static const Register r_dice("loss.dice", [](const Case& c) {
  Built b;
  b.y = L::Dice(c.in[0], c.in[1], L::DiceOptions{number(c.s, "smooth", 1.0)});
  return b;
});
static const Register r_ctc("loss.ctc", [](const Case& c) {
  Built b;
  // The input is the network's raw scores [frames, N, classes]; the loss wants log-probabilities, so they are normalised first.
  b.y = L::CTC(nn::LogSoftmax(nn::LogSoftmaxOptions{2})->forward(c.in[0]), c.in[1], c.in[2], c.in[3], L::CTCOptions{integer(c.s, "blank", 0), reduction(c.s), flag(c.s, "zero_inf")});
  return b;
});

}  // namespace modparity
