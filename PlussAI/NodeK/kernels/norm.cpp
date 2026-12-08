#include <pluss/ai/norm.h>

#include <string>
#include <vector>

namespace pluss::ai {
namespace {

using ::pluss::Series;

void check_input(const Series& input, std::int64_t rank, double eps, const char* what) {
  const std::string name = std::string("pluss::ai::") + what;
  PLUSS_CHECK(input.defined() && input.dim() >= rank, name + ": expected an input shaped [N,C,...]");
  PLUSS_CHECK(::pluss::codem::dtype_of(input.scalar_type()).is_floating(), name + ": the input must be floating point");
  PLUSS_CHECK(eps >= 0.0, name + ": eps must not be negative");
}

// One value per channel, shaped to broadcast against [N,C,...].
Series per_channel(const Series& values, const Series& input, const char* what) {
  PLUSS_CHECK(values.dim() == 1 && values.size(0) == input.size(1),
              std::string("pluss::ai::") + what + ": expected one value per channel");
  std::vector<std::int64_t> shape(static_cast<std::size_t>(input.dim()), 1);
  shape[1] = input.size(1);
  return values.reshape(shape);
}

Series scale_shift(Series output, const Series& weight, const Series& bias, const char* what) {
  if (weight.defined()) output = output.mul(per_channel(weight, output, what));
  if (bias.defined()) output = output.add(per_channel(bias, output, what));
  return output;
}

}  // namespace

Series batch_norm(const Series& input, Series& running_mean, Series& running_var, const Series& weight, const Series& bias,
                  bool training, double momentum, double eps) {
  check_input(input, 2, eps, "batch_norm");
  const std::int64_t channels = input.size(1);
  if (!training) {
    PLUSS_CHECK(running_mean.defined() && running_var.defined(),
                "pluss::ai::batch_norm: outside training, running_mean and running_var are needed");
    const Series centred = input.sub(per_channel(running_mean, input, "batch_norm"));
    const Series output = centred.mul(per_channel(running_var, input, "batch_norm").add(eps).rsqrt());
    return scale_shift(output, weight, bias, "batch_norm");
  }

  const std::int64_t count = channels == 0 ? 0 : input.numel() / channels;
  PLUSS_CHECK(count > 1, "pluss::ai::batch_norm: training needs more than one value per channel");
  std::vector<std::int64_t> dims;
  for (std::int64_t d = 0; d < input.dim(); ++d) {
    if (d != 1) dims.push_back(d);
  }
  const Series mean = input.mean(dims, true);
  const Series centred = input.sub(mean);
  const Series variance = centred.mul(centred).mean(dims, true);
  {
    const ::pluss::DisableGrad no_grad;
    const auto move = [&](Series& running, const Series& batch) {
      if (!running.defined()) return;
      PLUSS_CHECK(running.dim() == 1 && running.size(0) == channels,
                  "pluss::ai::batch_norm: expected one running value per channel");
      running.copy_(running.mul(1.0 - momentum).add(batch.reshape({channels}).mul(momentum)));
    };
    move(running_mean, mean);
    // The running variance is the unbiased one; the batch is normalized by its own, biased one.
    move(running_var, variance.mul(static_cast<double>(count) / static_cast<double>(count - 1)));
  }
  return scale_shift(centred.mul(variance.add(eps).rsqrt()), weight, bias, "batch_norm");
}

Series group_norm(const Series& input, std::int64_t groups, const Series& weight, const Series& bias, double eps) {
  check_input(input, 2, eps, "group_norm");
  PLUSS_CHECK(groups > 0 && input.size(1) % groups == 0,
              "pluss::ai::group_norm: the channels must divide evenly into the groups");
  const std::vector<std::int64_t> shape(input.sizes().begin(), input.sizes().end());
  if (input.numel() == 0) return scale_shift(input, weight, bias, "group_norm");
  // A layer norm over each group; the affine is per channel, so it is applied afterwards.
  const std::int64_t length = input.numel() / (shape[0] * groups);
  const Series flat = input.reshape({shape[0], groups, length});
  const Series normalized = flat.layer_norm({length}, ::pluss::series::undefined(), ::pluss::series::undefined(), eps);
  return scale_shift(normalized.reshape(shape), weight, bias, "group_norm");
}

Series instance_norm(const Series& input, const Series& weight, const Series& bias, double eps) {
  check_input(input, 3, eps, "instance_norm");
  return group_norm(input, input.size(1), weight, bias, eps);
}

}  // namespace pluss::ai
