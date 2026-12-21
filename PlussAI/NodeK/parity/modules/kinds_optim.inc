// Optimizers. Inputs: p0, p1 (two parameters), g0, g1 (gradients for every step, with a leading step dimension).
// The gradients are handed to Optimizer::step directly, so the update rule is tested apart from autograd.
// Output y: the first parameter after every step [steps, ...]; extra output 1: the second parameter after every step.
namespace modparity {

static nn::optim::GradientClipOptions clip_of(const Settings& s) {
  nn::optim::GradientClipOptions clip;
  const std::string mode = text(s, "clip", "none");
  clip.mode = mode == "value" ? nn::optim::GradientClipMode::ByValue
              : mode == "norm" ? nn::optim::GradientClipMode::ByNorm : nn::optim::GradientClipMode::None;
  clip.threshold = number(s, "clip_at", 0.0);
  return clip;
}

inline Series with_step_axis(const Series& p) {
  std::vector<std::int64_t> shape{1};
  for (const std::int64_t d : p.sizes()) shape.push_back(d);
  return p.clone().reshape(shape);
}

template <class Opt, class Make>
Built run_optimizer(const Case& c, Make make) {
  Series p0 = c.in[0].clone(), p1 = c.in[1].clone();
  p0.tracks_slope_(true);
  p1.tracks_slope_(true);
  std::vector<Series*> params{&p0, &p1};
  Opt opt = make(params);
  const std::int64_t steps = c.in[2].size(0);
  std::vector<Series> t0, t1;
  for (std::int64_t i = 0; i < steps; ++i) {
    std::vector<Series> grads{c.in[2].select(0, i).contiguous(), c.in[3].select(0, i).contiguous()};
    opt.step(grads);
    t0.push_back(with_step_axis(p0));
    t1.push_back(with_step_axis(p1));
  }
  Built b;
  b.y = pluss::series::unite(t0, 0);
  b.extra = {pluss::series::unite(t1, 0)};
  return b;
}

static const Register r_sgd("opt.sgd", [](const Case& c) {
  return run_optimizer<nn::optim::SGD>(c, [&](std::vector<Series*>& p) {
    nn::optim::SGDOptions o;
    o.learning_rate = number(c.s, "lr", 0.1);
    o.momentum = number(c.s, "momentum", 0.0);
    o.dampening = number(c.s, "dampening", 0.0);
    o.weight_decay = number(c.s, "wd", 0.0);
    o.nesterov = flag(c.s, "nesterov");
    o.maximize = flag(c.s, "maximize");
    o.clip = clip_of(c.s);
    return nn::optim::SGD(p, o);
  });
});
static const Register r_adagrad("opt.adagrad", [](const Case& c) {
  return run_optimizer<nn::optim::Adagrad>(c, [&](std::vector<Series*>& p) {
    nn::optim::AdagradOptions o;
    o.learning_rate = number(c.s, "lr", 0.1);
    o.lr_decay = number(c.s, "lr_decay", 0.0);
    o.weight_decay = number(c.s, "wd", 0.0);
    o.epsilon = number(c.s, "eps", 1e-10);
    o.initial_accumulator_value = number(c.s, "init_acc", 0.0);
    o.maximize = flag(c.s, "maximize");
    o.clip = clip_of(c.s);
    return nn::optim::Adagrad(p, o);
  });
});
static const Register r_adam("opt.adam", [](const Case& c) {
  return run_optimizer<nn::optim::Adam>(c, [&](std::vector<Series*>& p) {
    nn::optim::AdamOptions o;
    o.learning_rate = number(c.s, "lr", 0.01);
    o.beta1 = number(c.s, "beta1", 0.9);
    o.beta2 = number(c.s, "beta2", 0.999);
    o.epsilon = number(c.s, "eps", 1e-8);
    o.weight_decay = number(c.s, "wd", 0.0);
    o.amsgrad = flag(c.s, "amsgrad");
    o.maximize = flag(c.s, "maximize");
    o.clip = clip_of(c.s);
    return nn::optim::Adam(p, o);
  });
});
static const Register r_adamw("opt.adamw", [](const Case& c) {
  return run_optimizer<nn::optim::AdamW>(c, [&](std::vector<Series*>& p) {
    nn::optim::AdamWOptions o;
    o.learning_rate = number(c.s, "lr", 0.01);
    o.beta1 = number(c.s, "beta1", 0.9);
    o.beta2 = number(c.s, "beta2", 0.999);
    o.epsilon = number(c.s, "eps", 1e-8);
    o.weight_decay = number(c.s, "wd", 0.01);
    o.amsgrad = flag(c.s, "amsgrad");
    o.maximize = flag(c.s, "maximize");
    o.clip = clip_of(c.s);
    return nn::optim::AdamW(p, o);
  });
});
static const Register r_nadam("opt.nadam", [](const Case& c) {
  return run_optimizer<nn::optim::NAdam>(c, [&](std::vector<Series*>& p) {
    nn::optim::NAdamOptions o;
    o.learning_rate = number(c.s, "lr", 0.01);
    o.beta1 = number(c.s, "beta1", 0.9);
    o.beta2 = number(c.s, "beta2", 0.999);
    o.epsilon = number(c.s, "eps", 1e-8);
    o.weight_decay = number(c.s, "wd", 0.0);
    o.momentum_decay = number(c.s, "momentum_decay", 4e-3);
    o.decoupled_weight_decay = flag(c.s, "decoupled");
    o.maximize = flag(c.s, "maximize");
    o.clip = clip_of(c.s);
    return nn::optim::NAdam(p, o);
  });
});
static const Register r_rmsprop("opt.rmsprop", [](const Case& c) {
  return run_optimizer<nn::optim::RMSprop>(c, [&](std::vector<Series*>& p) {
    nn::optim::RMSpropOptions o;
    o.learning_rate = number(c.s, "lr", 0.01);
    o.alpha = number(c.s, "alpha", 0.99);
    o.epsilon = number(c.s, "eps", 1e-8);
    o.momentum = number(c.s, "momentum", 0.0);
    o.weight_decay = number(c.s, "wd", 0.0);
    o.centered = flag(c.s, "centered");
    o.maximize = flag(c.s, "maximize");
    o.clip = clip_of(c.s);
    return nn::optim::RMSprop(p, o);
  });
});

}  // namespace modparity
