// Reading a recording, looking at it, changing it and writing it back.
#include <pluss/ai/audible.h>
#include <pluss/pluss.h>

#include <iostream>

#include "sound_data.h"

namespace audible = pluss::ai::audible;

int main() {
  pluss::rng_seed(7);
  audible::save("tour.wav", sounds::tone(440.0, 1.0, 1), sounds::kRate);  // your own recording goes here

  const audible::Audio audio = audible::load("tour.wav");
  const pluss::Series wave = audio.waveform;  // [channels, samples], -1..1
  std::cout << "samples " << wave.size(-1) << " at " << audio.sample_rate << " Hz\n";

  const pluss::Series mel = audible::mel_spectrogram(wave, audio.sample_rate, {.n_fft = 256}, {.n_mels = 40});
  const pluss::Series mfcc = audible::mfcc(wave, audio.sample_rate, {.n_mfcc = 13}, {.n_fft = 256}, {.n_mels = 40});
  std::cout << "mel " << mel.size(-2) << "x" << mel.size(-1) << ", mfcc " << mfcc.size(-2) << "x" << mfcc.size(-1)
            << "\n";

  const pluss::Series noisy = audible::add_noise(wave, pluss::series::randn(wave.sizes(), wave.scalar_type(), 3), 10.0);
  std::cout << "signal to noise " << audible::snr(noisy, wave).mean().item<float>() << " dB\n";

  const pluss::Series cleaner = audible::lowpass(noisy, audio.sample_rate, 800.0);
  std::cout << "after a low-pass " << audible::snr(cleaner, wave).mean().item<float>() << " dB\n";

  const pluss::Series higher = audible::pitch_shift(wave, audio.sample_rate, 4);
  std::cout << "pitch " << audible::detect_pitch(higher, audio.sample_rate).mean().item<float>() << " Hz\n";
  audible::save("tour_higher.wav", higher, audio.sample_rate);
}
