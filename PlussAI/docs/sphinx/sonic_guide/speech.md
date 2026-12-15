# Datasets for classification and speech

You have folders of recordings and want to train or test on them: sounds sorted by class, or speech with transcripts. This page loads both, and scores what a recogniser writes.

## How it works

A dataset reads a file only when a sample is asked for, and a `pluss::loader::DataLoader` stacks samples into batches. `AudioFolder` takes its labels from subfolder names. `SpeechFolder` pairs each `.wav` with a `.txt` and turns the text into class numbers through an `Alphabet`, keeping class 0 free as the blank that the CTC loss needs.

## Worked tour

### Batch a folder of classes

Two folders of three clips each, shuffled into batches.

<!-- example: NodeA/guide/speech_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numbers>
#include <string>
#include <vector>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

// Three recordings of a low hum and three of a high whistle, one folder each, of slightly different pitch.
void make_sounds() {
  for (const auto& [name, hertz] : {std::pair{"hum", 200.0}, std::pair{"whistle", 2500.0}}) {
    std::filesystem::create_directories(std::string("sounds/") + name);
    for (int i = 0; i < 3; ++i) {
      sonic::save(std::string("sounds/") + name + "/" + std::to_string(i) + ".wav",
                  tone(hertz * (1.0 + 0.03 * i), 4000).reshape({1, 4000}), 8000);
    }
  }
}

int main() {
  make_sounds();
  const sonic::AudioFolder folder("sounds", {.samples = 4000});

  std::cout << folder.size() << " clips, " << folder.classes().size() << " classes, " << folder.sample_rate() << " Hz\n";
  pluss::loader::DataLoader loader(folder, {.batch_size = 4, .shuffle = true, .seed = 2});
  for (const auto& batch : loader) {
    std::cout << "clips " << shape(batch.at(0)) << " labels " << shape(batch.at(1)) << "\n";
  }
}
```

Output

```text
6 clips, 2 classes, 8000 Hz
clips [4, 1, 4000] labels [4]
clips [2, 1, 4000] labels [2]
```
<!-- /example -->

Six clips make one batch of four and one of two, each with a label per clip.

### Classify with what you loaded

A small complete classifier: the average mel spectrum of each class, and the nearest one for a new clip. The new clip goes through `read_input` so that it is prepared as the training clips were.

<!-- example: NodeA/guide/speech_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numbers>
#include <string>
#include <vector>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

// Three recordings of a low hum and three of a high whistle, one folder each, of slightly different pitch.
void make_sounds() {
  for (const auto& [name, hertz] : {std::pair{"hum", 200.0}, std::pair{"whistle", 2500.0}}) {
    std::filesystem::create_directories(std::string("sounds/") + name);
    for (int i = 0; i < 3; ++i) {
      sonic::save(std::string("sounds/") + name + "/" + std::to_string(i) + ".wav",
                  tone(hertz * (1.0 + 0.03 * i), 4000).reshape({1, 4000}), 8000);
    }
  }
}

int main() {
  // Tell the classes apart: the average mel spectrum of each, then the nearest one for a new clip.
  make_sounds();
  const auto features = [](const pluss::Series& clip) {
    return sonic::to_db(sonic::mel_spectrogram(clip, 8000, {.n_fft = 256}, {.n_mels = 32})).mean(-1).flatten();
  };
  const sonic::AudioFolder folder("sounds", {.samples = 4000});
  std::vector<pluss::Series> sums(folder.classes().size());
  for (std::int64_t i = 0; i < folder.size(); ++i) {
    const auto sample = folder.get(i);
    const auto label = sample.at(1).items<std::int64_t>()[0];
    const pluss::Series f = features(sample.at(0));
    sums[label] = sums[label].defined() ? sums[label] + f : f;
  }

  for (const double hertz : {215.0, 2400.0}) {
    sonic::save("new.wav", tone(hertz, 6000).reshape({1, 6000}), 8000);
    const pluss::Series f = features(sonic::read_input("new.wav", {.sample_rate = 8000, .samples = 4000}));
    const float to_hum = (f - sums[0] / 3.0f).square().mean().item<float>();
    const float to_whistle = (f - sums[1] / 3.0f).square().mean().item<float>();
    std::cout << hertz << " Hz is a " << folder.classes()[to_hum < to_whistle ? 0 : 1] << "\n";
  }
}
```

Output

```text
215 Hz is a hum
2400 Hz is a whistle
```
<!-- /example -->

Both new pitches, which were not in the folder, go to the right class.

### Load speech

The fields of a training batch, and the transcript recovered from them.

<!-- example: NodeA/guide/speech_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numbers>
#include <string>
#include <vector>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

// Two recordings, each with what is said in it.
void make_speech() {
  std::filesystem::create_directories("speech");
  sonic::save("speech/1.wav", tone(300.0, 8000).reshape({1, 8000}), 8000);
  std::ofstream("speech/1.txt") << "go left\n";
  sonic::save("speech/2.wav", tone(500.0, 4800).reshape({1, 4800}), 8000);
  std::ofstream("speech/2.txt") << "stop\n";
}

int main() {
  // What a recogniser is given for training: clips, letters and both lengths.
  make_speech();
  const sonic::SpeechFolder folder("speech", {.sample_rate = 8000});
  pluss::loader::DataLoader loader(folder, {.batch_size = 2});
  const sonic::Alphabet alphabet;

  for (const auto& batch : loader) {
    std::cout << "clips " << shape(batch.at(0)) << " letters " << shape(batch.at(1)) << "\n";
    for (std::int64_t i = 0; i < batch.at(0).size(0); ++i) {
      const auto count = batch.at(3).select(0, i).item<std::int64_t>();
      const auto letters = batch.at(1).select(0, i).slice(0, 0, count).items<std::int64_t>();
      std::cout << batch.at(2).select(0, i).item<std::int64_t>() << " samples say \"" << alphabet.decode(letters) << "\"\n";
    }
  }
}
```

Output

```text
clips [2, 1, 8000] letters [2, 7]
8000 samples say "go left"
4800 samples say "stop"
```
<!-- /example -->

The shorter clip and transcript are padded; the two lengths say how much of each is real.

### Score a recogniser

Frame scores become text, and the text is compared with the truth.

<!-- example: NodeA/guide/speech_4.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numbers>
#include <string>
#include <vector>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

// Two recordings, each with what is said in it.
void make_speech() {
  std::filesystem::create_directories("speech");
  sonic::save("speech/1.wav", tone(300.0, 8000).reshape({1, 8000}), 8000);
  std::ofstream("speech/1.txt") << "go left\n";
  sonic::save("speech/2.wav", tone(500.0, 4800).reshape({1, 4800}), 8000);
  std::ofstream("speech/2.txt") << "stop\n";
}

int main() {
  // From a model's frame scores to text, and how wrong it is. Here the scores are written by hand: a path of
  // classes with blanks (0) between letters, with one letter of the first command wrong.
  make_speech();
  const sonic::SpeechFolder folder("speech", {.sample_rate = 8000});
  const sonic::Alphabet alphabet;

  std::vector<std::string> heard;
  for (const std::string said : {"go lift", "stop"}) {
    std::vector<std::int64_t> path;
    for (const std::int64_t c : alphabet.encode(said)) path.insert(path.end(), {c, c, 0});
    const auto frames = static_cast<std::int64_t>(path.size());
    const auto classes = pluss::series::arange(0, alphabet.classes(), pluss::Config{}.with_dtype(pluss::ScalarType::Int64));
    const pluss::Series scores = pluss::make_series(path, {1, frames, 1}).eq(classes).to(pluss::ScalarType::Float32);
    heard.push_back(alphabet.decode(sonic::ctc_decode(scores)[0]));
  }

  for (std::size_t i = 0; i < heard.size(); ++i) std::cout << "heard \"" << heard[i] << "\", said \"" << folder.texts()[i] << "\"\n";
  std::cout << "characters wrong " << sonic::char_errors(heard, folder.texts()) << "\n";
  std::cout << "words wrong " << sonic::word_errors(heard, folder.texts()) << "\n";
}
```

Output

```text
heard "go lift", said "go left"
heard "stop", said "stop"
characters wrong 0.0909091
words wrong 0.333333
```
<!-- /example -->

One wrong letter is a small share of the characters and a whole word of the three.

## Decisions

- **Clip length.** Set `samples` so that clips batch. For speech, leaving it 0 pads to the longest clip.
- **Rate.** Set `sample_rate` to what your features are made for, rather than relying on the files.
- **Which error rate.** Character errors show small progress early in training; word errors show what a reader would notice.

## Pitfalls

### A character the alphabet lacks

The folder refuses to open, naming the transcript.

<!-- example: NodeA/guide/speech_5.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numbers>
#include <string>
#include <vector>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

// Two recordings, each with what is said in it.
void make_speech() {
  std::filesystem::create_directories("speech");
  sonic::save("speech/1.wav", tone(300.0, 8000).reshape({1, 8000}), 8000);
  std::ofstream("speech/1.txt") << "go left\n";
  sonic::save("speech/2.wav", tone(500.0, 4800).reshape({1, 4800}), 8000);
  std::ofstream("speech/2.txt") << "stop\n";
}

int main() {
  // Pitfall: a transcript with a character the alphabet lacks stops the folder from opening.
  make_speech();
  std::ofstream("speech/2.txt") << "go 2 the left\n";
  try {
    const sonic::SpeechFolder folder("speech", {.sample_rate = 8000});
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  const sonic::SpeechFolder folder("speech", {.sample_rate = 8000, .alphabet = sonic::Alphabet("abcdefghijklmnopqrstuvwxyz '2")});
  std::cout << folder.texts()[1] << ": read\n";
}
```

Output

```text
sonic::Alphabet: '2' in "go 2 the left" is not one of the letters "abcdefghijklmnopqrstuvwxyz '". Give an alphabet that has it, or clean the transcripts.
go 2 the left: read
```
<!-- /example -->

Either clean the transcripts or give an alphabet that has every character in them.

### Forgetting the speech rate default

`SpeechFolder` resamples to 16000 unless told otherwise, whatever the files hold.

<!-- example: NodeA/guide/speech_6.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numbers>
#include <string>
#include <vector>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

// Two recordings, each with what is said in it.
void make_speech() {
  std::filesystem::create_directories("speech");
  sonic::save("speech/1.wav", tone(300.0, 8000).reshape({1, 8000}), 8000);
  std::ofstream("speech/1.txt") << "go left\n";
  sonic::save("speech/2.wav", tone(500.0, 4800).reshape({1, 4800}), 8000);
  std::ofstream("speech/2.txt") << "stop\n";
}

int main() {
  // Pitfall: the rate defaults to 16000. Features built for 8000 then read every pitch wrong.
  make_speech();
  for (const std::int64_t rate : {16000, 8000}) {
    const sonic::SpeechFolder folder("speech", rate == 16000 ? sonic::SpeechFolderOptions{} : sonic::SpeechFolderOptions{.sample_rate = rate});
    const pluss::Series clip = folder.get(0).at(0);
    const auto bin = sonic::spectrogram(clip, {.n_fft = 4096}).mean(-1).argmax().item<std::int64_t>();
    std::cout << clip.size(-1) << " samples; read as 8000 Hz the tone is " << bin * 8000.0 / 4096 << " Hz\n";
  }
}
```

Output

```text
16000 samples; read as 8000 Hz the tone is 150.391 Hz
8000 samples; read as 8000 Hz the tone is 300.781 Hz
```
<!-- /example -->

Features built for 8000 Hz read the 300 Hz tone as half that when the clips arrive at 16000.

## Where next

- [`AudioFolder`](../api/sonic/datasets/AudioFolder.md), [`AudioFolderOptions`](../api/sonic/datasets/AudioFolderOptions.md), [`read_input`](../api/sonic/datasets/read_input.md), [`SpeechFolder`](../api/sonic/datasets/SpeechFolder.md), [`SpeechFolderOptions`](../api/sonic/datasets/SpeechFolderOptions.md), [`Alphabet`](../api/sonic/text/Alphabet.md), [`ctc_decode`](../api/sonic/text/ctc_decode.md), [`char_errors`](../api/sonic/text/char_errors.md), [`word_errors`](../api/sonic/text/word_errors.md), [`mel_spectrogram`](../api/sonic/features/mel_spectrogram.md), [`to_db`](../api/sonic/features/to_db.md), [`spectrogram`](../api/sonic/features/spectrogram.md), [`save`](../api/sonic/io/save.md)
- Previous guide: [Varying data and rebuilding sound](variation.md)
