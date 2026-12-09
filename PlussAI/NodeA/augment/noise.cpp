#include "pluss/ai/audible/augment/noise.h"

#include "../core/waveform.h"

namespace pluss::ai::audible {

Series add_noise(const Series& waveform, const Series& noise, const Series& snr_db) {
  const ScalarType type = detail::working_type(waveform, "audible::add_noise");
  PLUSS_CHECK(noise.defined() && noise.sizes() == waveform.sizes(),
              "audible::add_noise: the noise must have the waveform's shape [..., samples]; cut or repeat it first.");
  PLUSS_CHECK(noise.platform() == waveform.platform() && snr_db.platform() == waveform.platform(),
              "audible::add_noise: waveform, noise and snr_db must be on one platform; move them with .to().");
  PLUSS_CHECK(snr_db.dim() == 0 || snr_db.dim() == waveform.dim() - 1,
              "audible::add_noise: snr_db is one number or shaped like the waveform's leading dimensions.");
  const Series x = waveform.to(type);
  const Series n = noise.to(type);
  const Series ratio = x.square().sum(-1) / n.square().sum(-1);
  // amplitude is the square root of energy
  Series scale = ratio.sqrt() * (snr_db.to(type) * (-std::log(10.0) / 20.0)).exp();
  return (x + scale.unsqueeze(-1) * n).to(result_type(waveform.scalar_type(), type));
}

Series add_noise(const Series& waveform, const Series& noise, double snr_db) {
  const ScalarType type = detail::working_type(waveform, "audible::add_noise");
  return add_noise(waveform, noise,
                   pluss::series::full({}, snr_db, Config{}.with_dtype(type).with_platform(waveform.platform())));
}

}  // namespace pluss::ai::audible
