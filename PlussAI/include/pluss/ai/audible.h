#pragma once

// Audio on Series: reading and writing sound files, resampling, and the spectral features models learn from.
//
// A waveform is a floating Series laid out as [channels, samples]; a batch adds a leading dimension, and a plain
// [samples] Series is one channel. The sample rate travels beside it. Loaded samples lie in -1..1.
//
// Everything computes where the waveform is and in its type, so move or convert it yourself with .to(). Filters,
// windows and other Series you hand in must be on the same platform as the waveform.

#include <pluss/ai/audible/augment.h>
#include <pluss/ai/audible/datasets.h>
#include <pluss/ai/audible/features.h>
#include <pluss/ai/audible/filters.h>
#include <pluss/ai/audible/io.h>
#include <pluss/ai/audible/metrics.h>
#include <pluss/ai/audible/synthesis.h>
#include <pluss/ai/audible/text.h>
#include <pluss/ai/audible/transforms.h>
