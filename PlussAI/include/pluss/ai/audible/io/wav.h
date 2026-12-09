#pragma once

// Reading and writing WAV files.

#include <pluss/ai/audible/io/audio.h>

#include <string>

namespace pluss::ai::audible {

// Reads a WAV file onto the CPU. Normalised, the samples are floating and lie in -1..1: Float64 for a Float64 file,
// Float32 for every other. Otherwise they keep the file's own values (UInt8, Int16, Int32 with 24-bit samples in the
// upper bits, Float32 or Float64). `start` and `count` pick a stretch of samples; count -1 reads to the end.
Audio load(const std::string& path, bool normalize = true, std::int64_t start = 0, std::int64_t count = -1);

AudioInfo info(const std::string& path);

// Writes [channels, samples] or [samples] to a WAV file. Floating samples written to a PCM encoding are scaled from
// -1..1, and values outside that range are held at its ends.
void save(const std::string& path, const ::pluss::Series& waveform, std::int64_t sample_rate,
          Encoding encoding = Encoding::Same);

}  // namespace pluss::ai::audible
