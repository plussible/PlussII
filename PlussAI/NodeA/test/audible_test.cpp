// What the parity run does not cover: errors, shapes and the behaviours at the edges.

#include <pluss/ai/audible.h>
#include <pluss/ai/ice/audible.h>

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>

namespace audible = pluss::ai::audible;
using pluss::ScalarType;
using pluss::Series;

namespace {

std::string scratch(const std::string& name) {
  return (std::filesystem::temp_directory_path() / ("pluss_audible_" + name)).string();
}

bool refused(const std::function<void()>& call, const std::string& saying) {
  try {
    call();
  } catch (const pluss::Error& e) {
    return std::string(e.message()).find(saying) != std::string::npos;
  }
  return false;
}

}  // namespace

TEST_CASE("audible keeps the waveform's type and shape") {
  const Series x = pluss::series::randn({2, 3, 1600}, ScalarType::Float32, 3);
  for (const auto type : {ScalarType::Float16, ScalarType::Float32, ScalarType::Float64}) {
    const Series wave = x.to(type);
    CHECK(audible::spectrogram(wave).scalar_type() == type);
    CHECK(audible::mel_spectrogram(wave, 16000, {}, {.n_mels = 40}).scalar_type() == type);
    CHECK(audible::mfcc(wave, 16000, {.n_mfcc = 13}, {}, {.n_mels = 40}).scalar_type() == type);
    CHECK(audible::resample(wave, 16000, 8000).scalar_type() == type);
  }
  CHECK(audible::spectrogram(x).sizes()[0] == 2);
  CHECK(audible::spectrogram(x).size(-2) == 201);
  CHECK(audible::resample(x, 16000, 8000).size(-1) == 800);
  CHECK(audible::mfcc(x, 16000, {.n_mfcc = 13}, {}, {.n_mels = 40}).size(-2) == 13);
}

TEST_CASE("audible refuses what it cannot take") {
  const Series ints = pluss::series::arange(0.0, 800.0, ScalarType::Int16);
  CHECK(refused([&] { (void)audible::spectrogram(ints); }, "must be floating"));
  CHECK(refused([&] { (void)audible::resample(ints, 16000, 8000); }, "must be floating"));
  CHECK(refused([&] { (void)audible::load(scratch("missing.wav")); }, "cannot open"));
  const std::string junk = scratch("junk.wav");
  std::ofstream(junk) << "this is not a sound file at all";
  CHECK(refused([&] { (void)audible::load(junk); }, "not a WAV file"));
  std::filesystem::remove(junk);
}

TEST_CASE("audible WAV files keep what was written") {
  const std::string path = scratch("trip.wav");
  const Series wave = pluss::series::linspace(-1.5, 1.5, 301, ScalarType::Float32).reshape({1, 301});
  for (const auto encoding : {audible::Encoding::Pcm8, audible::Encoding::Pcm16, audible::Encoding::Pcm24,
                              audible::Encoding::Pcm32}) {
    audible::save(path, wave, 8000, encoding);
    const auto info = audible::info(path);
    CHECK(info.encoding == encoding);
    CHECK(info.samples == 301);
    CHECK(info.channels == 1);
    const auto back = audible::load(path);
    CHECK(back.sample_rate == 8000);
    // out-of-range values are held at the ends; the rest are within one step of the encoding
    const double step = encoding == audible::Encoding::Pcm8 ? 1.0 / 127.0 : 1.0 / 32000.0;
    CHECK((back.waveform - wave.clamp(-1.0, 1.0)).abs().max().item<float>() <= step);
  }
  audible::save(path, wave, 8000);
  CHECK((audible::load(path).waveform - wave).abs().max().item<float>() == 0.0f);
  CHECK(audible::load(path, true, 100, 50).waveform.size(-1) == 50);
  CHECK(audible::load(path, true, 290, 50).waveform.size(-1) == 11);
  std::filesystem::remove(path);
}

TEST_CASE("audible goes back to sound") {
  const Series wave = pluss::series::randn({2, 2048}, ScalarType::Float64, 7);
  audible::SpectrogramOptions options{.n_fft = 256, .hop_length = 64};
  options.power = std::nullopt;
  const Series back = audible::inverse_spectrogram(audible::spectrogram(wave, options), options, 2048);
  CHECK((back - wave).abs().max().item<double>() < 1e-10);

  options.power = 2.0;
  const Series energies = audible::spectrogram(wave, options);
  CHECK(refused([&] { (void)audible::inverse_spectrogram(energies, options); }, "complex spectrum"));
  const Series found = audible::griffin_lim(energies, options, {.iterations = 4, .length = 2048});
  CHECK(found.sizes()[0] == 2);
  CHECK(found.size(-1) == 2048);
  CHECK(found.scalar_type() == ScalarType::Float64);
  options.pad = 8;
  CHECK(refused([&] { (void)audible::griffin_lim(energies, options); }, "without padding"));
}

TEST_CASE("audible masks one band, the same for a seed") {
  const Series spectrogram = pluss::series::ones({3, 20, 50}, pluss::Config{}.with_dtype(ScalarType::Float32));
  const audible::MaskOptions options{.max_width = 8, .seed = 5};
  const Series once = audible::mask_time(spectrogram, options);
  CHECK((once - audible::mask_time(spectrogram, options)).abs().max().item<float>() == 0.0f);
  // a whole column is blanked or none of it
  const Series blanked = (once == 0.0).to(ScalarType::Float32).sum(-2);
  CHECK(((blanked == 0.0).logical_or(blanked == 20.0)).all().item<bool>());
  CHECK(blanked.sum().item<float>() <= 20.0f * 8.0f * 3.0f);
  const Series rows = (audible::mask_frequency(spectrogram, {.max_width = 8, .each = true, .seed = 9}) == 0.0)
                          .to(ScalarType::Float32)
                          .sum(-1);
  CHECK(((rows == 0.0).logical_or(rows == 50.0)).all().item<bool>());
  CHECK((audible::mask_time(spectrogram, {}) - spectrogram).abs().max().item<float>() == 0.0f);
  CHECK(refused([&] { (void)audible::mask_time(spectrogram, {.max_width = 51}); }, "max_width"));
}

TEST_CASE("audible augmentations keep shape and type") {
  const Series wave = pluss::series::randn({2, 4000}, ScalarType::Float32, 3);
  CHECK(audible::pitch_shift(wave, 16000, 2).sizes() == wave.sizes());
  CHECK(audible::speed(wave, 16000, 2.0).size(-1) == 2000);
  CHECK(audible::fft_convolve(wave, wave, audible::ConvolveMode::Same).sizes() == wave.sizes());
  CHECK(audible::gain(wave.to(ScalarType::Float16), 3.0).scalar_type() == ScalarType::Float16);
  CHECK(refused([&] { (void)audible::add_noise(wave, wave.slice(-1, 0, 10), 5.0); }, "waveform's shape"));
  CHECK(refused([&] { (void)audible::fade(wave, {.in_samples = 5000}); }, "between 0"));
}

TEST_CASE("audible filters match the recursion they stand for") {
  const Series x = pluss::series::randn({1000}, ScalarType::Float64, 11);
  const Series got = audible::lfilter(x, {1.0, -1.8, 0.81}, {0.5, 0.0, 0.25});
  const auto in = x.items<double>();
  const auto out = got.items<double>();
  double y1 = 0, y2 = 0, worst = 0;
  for (std::size_t t = 0; t < in.size(); ++t) {
    const double y = 0.5 * in[t] + 0.25 * (t >= 2 ? in[t - 2] : 0.0) + 1.8 * y1 - 0.81 * y2;
    worst = std::max(worst, std::abs(y - out[t]) / std::max(1.0, std::abs(y)));
    y2 = y1;
    y1 = y;
  }
  CHECK(worst < 1e-9);
  CHECK((audible::deemphasis(audible::preemphasis(x)) - x).abs().max().item<double>() < 1e-10);
  CHECK(refused([&] { (void)audible::lfilter(x, {0.0, 1.0}, {1.0, 0.0}); }, "a[0]"));
  CHECK(refused([&] { (void)audible::lowpass(x, 8000, 5000.0); }, "half the sample rate"));
}

TEST_CASE("audible reads a folder of classes in batches") {
  namespace fs = std::filesystem;
  const fs::path root = fs::path(scratch("folder"));
  fs::remove_all(root);
  fs::create_directories(root / "high");
  fs::create_directories(root / "low");
  const Series stereo = pluss::series::randn({2, 800}, ScalarType::Float32, 1) * 0.1;
  audible::save((root / "high" / "a.wav").string(), stereo, 8000);
  audible::save((root / "low" / "b.wav").string(), stereo.slice(0, 0, 1).slice(1, 0, 300), 8000);

  const audible::AudioFolder folder(root.string(), {.samples = 500});
  CHECK(folder.size() == 2);
  CHECK(folder.sample_rate() == 8000);
  CHECK(folder.classes() == std::vector<std::string>{"high", "low"});
  for (std::int64_t i = 0; i < folder.size(); ++i) {
    const auto sample = folder.get(i);
    CHECK(sample.at(0).sizes()[1] == 1);
    CHECK(sample.at(0).size(-1) == 500);
    CHECK(sample.at(1).items<std::int64_t>().front() == i);
  }
  CHECK(folder.get(1).at(0).slice(-1, 300, 500).abs().max().item<float>() == 0.0f);

  audible::save((root / "low" / "c.wav").string(), stereo, 16000);
  CHECK(refused([&] { (void)audible::AudioFolder(root.string()); }, "set options.sample_rate"));
  CHECK(audible::AudioFolder(root.string(), {.sample_rate = 8000}).get(2).at(0).size(-1) == 400);
  fs::remove_all(root);
}

TEST_CASE("audible text: letters, CTC decoding and error rates") {
  const audible::Alphabet alphabet;
  CHECK(alphabet.decode(alphabet.encode("Don't stop")) == "don't stop");
  CHECK(refused([&] { (void)alphabet.encode("a1"); }, "is not one of the letters"));
  // frames saying: blank a a blank a b b
  const std::vector<std::int64_t> said{0, 1, 1, 0, 1, 2, 2};
  const Series classes = pluss::series::arange(0, 3, pluss::Config{}.with_dtype(ScalarType::Int64));
  const Series picked = pluss::make_series(said, {1, 7, 1}).eq(classes).to(ScalarType::Float32);
  CHECK(audible::ctc_decode(picked).front() == std::vector<std::int64_t>{1, 1, 2});
  CHECK(audible::ctc_decode(picked, pluss::make_series(std::vector<std::int64_t>{3}, {1})).front() ==
        std::vector<std::int64_t>{1});
  CHECK(audible::char_errors({"abc"}, {"abd"}) == 1.0 / 3.0);
  CHECK(audible::word_errors({"the cat sat"}, {"the cat sat down"}) == 0.25);
}

TEST_CASE("ice audio models learn to tell tones apart and to spell them") {
  namespace fs = std::filesystem;
  namespace models = pluss::ai::ice::models;
  const fs::path root = fs::path(scratch("models"));
  fs::remove_all(root);
  const std::int64_t rate = 8000, samples = 4000;
  const Series time = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(ScalarType::Float32)) / static_cast<float>(rate);
  const auto tone = [&](double hertz, std::uint64_t seed) {
    return ((time * (2.0 * 3.14159265358979323846 * hertz)).sin() * 0.5 +
            pluss::series::randn({samples}, ScalarType::Float32, seed) * 0.02)
        .reshape({1, samples});
  };
  fs::create_directories(root / "classes" / "high");
  fs::create_directories(root / "classes" / "low");
  fs::create_directories(root / "speech");
  for (int i = 0; i < 8; ++i) {
    const bool high = i % 2 == 0;
    const std::string name = std::to_string(i) + ".wav";
    audible::save((root / "classes" / (high ? "high" : "low") / name).string(), tone(high ? 2000 : 300, i + 1), rate);
    // each letter has its own sound, one after the other
    const Series first = tone(high ? 2000 : 300, i + 20);
    const Series second = tone(high ? 800 : 1200, i + 40);
    audible::save((root / "speech" / name).string(), first.unite({second}, 1, true), rate);
    std::ofstream((root / "speech" / (std::to_string(i) + ".txt")).string()) << (high ? "hi" : "lo");
  }
  const models::FrontEndOptions front{.sample_rate = rate, .n_fft = 256, .hop_length = 128, .n_mels = 32};

  const audible::AudioFolder sounds((root / "classes").string());
  models::AudioClassifier classifier({.classes = 2, .front = front});
  pluss::ai::ice::TrainOptions train;
  train.execution.max_epochs = 6;
  train.loss = pluss::ai::ice::LossKind::CrossEntropy;
  train.batch_size = 4;
  train.learning_rate = 1e-3;
  classifier.learn(sounds, sounds, train);
  classifier.eval();
  for (std::int64_t i = 0; i < sounds.size(); ++i) {
    const auto sample = sounds.get(i);
    CHECK(classifier.infer(sample.at(0)).argmax(1).items<std::int64_t>() == sample.at(1).items<std::int64_t>());
  }

  const audible::SpeechFolder speech((root / "speech").string(), {.sample_rate = rate});
  models::SpeechRecognizer recognizer({.front = front, .hidden = 32, .layers = 1});
  train.execution.max_epochs = 120;
  train.learning_rate = 5e-3;
  recognizer.learn(speech, speech, train);
  recognizer.eval();
  const auto result = recognizer.evaluate(speech);
  CHECK(result.char_errors < 0.25);
  fs::remove_all(root);
}
