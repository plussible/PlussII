#!/usr/bin/env python
"""Compare NodeA with torchaudio, value for value (and WAV files with scipy.io.wavfile).

    python run_parity.py <build directory>/PlussAI/NodeA/parity/audible_parity_runner [--device mps|cuda]

Run it with an interpreter that has torch, torchaudio, numpy and scipy. Exit code 0 means every case agreed.
"""

import atexit
import shutil
import struct
import sys
import tempfile
from pathlib import Path

import numpy as np
import math

import torch
import torchaudio.functional as F
import torchaudio.transforms as T
from scipy.io import wavfile

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools" / "parity"))
from harness import compare  # noqa: E402

# torchaudio builds its filters and cosine transform in the default dtype; the reference should not lose digits there.
torch.set_default_dtype(torch.float64)

# A cepstral coefficient is what is left after large decibel values cancel, so both libraries round visibly. Ours may be
# at most this many times further from the float64 answer than torchaudio's own float32 result is.
ROUNDING_ALLOWANCE = 2.0

FILES = Path(tempfile.mkdtemp())
atexit.register(shutil.rmtree, FILES, ignore_errors=True)


def tone(shape, dtype, seed=3):
    """Two sines and some noise per row, well inside -1..1."""
    generator = torch.Generator().manual_seed(seed)
    t = torch.arange(shape[-1], dtype=torch.float64) / 16000
    wave = 0.4 * torch.sin(2 * np.pi * 440 * t) + 0.2 * torch.sin(2 * np.pi * 3100 * t)
    return (wave + 0.1 * (torch.rand(shape, dtype=torch.float64, generator=generator) - 0.5)).to(dtype)


def spectrum_settings(n_fft=400, win=0, hop=0, pad=0, window="hann", power=2.0, norm="none", center=True, edges="reflect"):
    win = win or n_fft
    return dict(n_fft=n_fft, win=win, hop=hop or win // 2, pad=pad, window=window, power=power or 0, norm=norm,
                center=int(center), edges=edges)


def torch_spectrogram(x, s):
    window = (torch.hamming_window if s["window"] == "hamming" else torch.hann_window)(s["win"], dtype=x.dtype)
    normalized = {"none": False, "window": "window", "frame": "frame_length"}[s["norm"]]
    return F.spectrogram(x, s["pad"], window, s["n_fft"], s["hop"], s["win"], s["power"] or None, normalized,
                         center=bool(s["center"]), pad_mode=s["edges"])


def with_gradient(x, function):
    leaf = x.clone().requires_grad_()
    out = function(leaf)
    sensitivity = tone(out.shape, out.dtype, seed=11) if out.dim() else torch.ones((), dtype=out.dtype)
    (out * sensitivity).sum().backward()
    return out.detach(), (sensitivity, leaf.grad)


def spectrogram_cases(cases):
    variants = [dict(), dict(n_fft=512, win=400, hop=160), dict(window="hamming", power=1.0), dict(norm="window"),
                dict(norm="frame"), dict(center=False), dict(edges="constant"), dict(pad=37),
                dict(n_fft=97, win=64, hop=17, power=3.0)]
    for dtype in (torch.float32, torch.float64):
        for shape in ((4000,), (2, 4000), (3, 2, 1999)):
            for variant in variants:
                s = spectrum_settings(**variant)
                x = tone(shape, dtype)
                cases.add(f"{dtype} {shape} {variant}", "spectrogram", x, torch_spectrogram(x, s), **s)
    s = spectrum_settings(n_fft=128, hop=32)
    for dtype in (torch.float32, torch.float64):
        x = tone((2, 600), dtype)
        out, gradient = with_gradient(x, lambda v: torch_spectrogram(v, s))
        cases.add(f"gradient {dtype}", "spectrogram", x, out, gradient=gradient, **s)


def mel_cases(cases):
    for dtype in (torch.float32, torch.float64):
        for scale in ("htk", "slaney"):
            for norm in ("none", "slaney"):
                for n_freqs, rate, n_mels, f_min, f_max in ((201, 16000, 40, 0.0, 0.0), (513, 44100, 128, 50.0, 12000.0)):
                    mel = dict(n_mels=n_mels, f_min=f_min, f_max=f_max, scale=scale, mel_norm=norm)
                    bank = F.melscale_fbanks(n_freqs, f_min, f_max or rate // 2, n_mels, rate,
                                             None if norm == "none" else norm, scale).to(dtype)
                    cases.add(f"{dtype} {scale} {norm} {n_freqs}", "mel_filters", torch.zeros(1, dtype=dtype), bank,
                              n_freqs=n_freqs, rate=rate, **mel)
        for shape in ((8000,), (2, 8000)):
            s = spectrum_settings(n_fft=512, win=400, hop=160)
            mel = dict(n_mels=64, f_min=20.0, f_max=7600.0, scale="slaney", mel_norm="slaney")
            x = tone(shape, dtype)
            transform = T.MelSpectrogram(16000, 512, 400, 160, 20.0, 7600.0, n_mels=64, norm="slaney",
                                         mel_scale="slaney").to(dtype)
            cases.add(f"{dtype} {shape}", "mel_spectrogram", x, transform(x), rate=16000, **s, **mel)
        s = spectrum_settings()
        mel = dict(n_mels=128, f_min=0.0, f_max=0.0, scale="htk", mel_norm="none")
        for log_mels in (False, True):
            for ortho in (True, False):
                x = tone((2, 8000), dtype)
                make = lambda t: T.MFCC(16000, 40, log_mels=log_mels, norm="ortho" if ortho else None).to(t)
                exact = make(torch.float64)(x.double())
                theirs = make(dtype)(x)
                own = float(((theirs.double() - exact).abs() / exact.abs().clamp(min=1)).max())
                floor = {torch.float32: 2e-5, torch.float64: 1e-11}[dtype]
                cases.add(f"{dtype} log_mels={log_mels} ortho={ortho}", "mfcc", x, exact.to(dtype),
                          tolerance=max(floor, ROUNDING_ALLOWANCE * own), rate=16000, n_mfcc=40, log_mels=int(log_mels),
                          ortho=int(ortho), **s, **mel)
        for shape in ((201, 40), (2, 201, 40), (3, 2, 201, 40)):
            x = tone(shape, dtype).abs() ** 2 * 3
            for power in (2.0, 1.0):
                for top in (-1.0, 30.0):
                    expected = F.amplitude_to_DB(x, 10.0 if power == 2.0 else 20.0, 1e-10, 0.0,
                                                 None if top < 0 else top)
                    cases.add(f"{dtype} {shape} power={power} top={top}", "to_db", x, expected, power=power, top=top)


def resample_cases(cases):
    for dtype in (torch.float32, torch.float64):
        for source, target in ((16000, 8000), (8000, 16000), (44100, 16000), (16000, 22050), (48000, 48000), (7, 3)):
            for shape in ((1000,), (2, 3, 777)):
                x = tone(shape, dtype)
                cases.add(f"{dtype} {source}->{target} {shape}", "resample", x, F.resample(x, source, target),
                          **{"from": source, "to": target}, width=6, rolloff=0.99)
        x = tone((2, 500), dtype)
        out, gradient = with_gradient(x, lambda v: F.resample(v, 16000, 12000, lowpass_filter_width=16, rolloff=0.9))
        cases.add(f"gradient {dtype}", "resample", x, out, gradient=gradient, **{"from": 16000, "to": 12000},
                  width=16, rolloff=0.9)


def synthesis_cases(cases):
    for dtype in (torch.float32, torch.float64):
        for variant in (dict(), dict(n_fft=512, win=400, hop=160), dict(norm="window"), dict(norm="frame"),
                        dict(window="hamming", pad=40), dict(center=False, window="hamming")):
            s = spectrum_settings(power=None, **variant)
            x = tone((2, 3000), dtype)
            spectrum = torch_spectrogram(x, s)
            window = (torch.hamming_window if s["window"] == "hamming" else torch.hann_window)(s["win"], dtype=dtype)
            normalized = {"none": False, "window": "window", "frame": "frame_length"}[s["norm"]]
            for length in (-1, 2500):
                if not s["center"] and length > 0:
                    continue
                expected = F.inverse_spectrogram(spectrum, None if length < 0 else length, s["pad"], window, s["n_fft"],
                                                 s["hop"], s["win"], normalized, center=bool(s["center"]))
                cases.add(f"{dtype} {variant} length={length}", "inverse_spectrogram", torch.view_as_real(spectrum),
                          expected, length=length, **s)
        # phase reconstruction repeats the transforms many times, so float32 rounding builds up in both libraries
        loose = {torch.float32: 2e-3, torch.float64: 1e-8}[dtype]
        for power, iterations, momentum, length in ((2.0, 0, 0.99, -1), (2.0, 8, 0.99, -1), (1.0, 8, 0.0, -1), (1.0, 0, 0.0, 2000)):
            s = spectrum_settings(n_fft=256, hop=64, power=power)
            magnitudes = torch_spectrogram(tone((2, 2048), dtype), s)
            expected = F.griffinlim(magnitudes, torch.hann_window(256, dtype=dtype), 256, 64, 256, power, iterations,
                                    momentum, None if length < 0 else length, False)
            cases.add(f"{dtype} power={power} iterations={iterations} momentum={momentum}", "griffin_lim", magnitudes,
                      expected, tolerance=loose, iterations=iterations, momentum=momentum, length=length, **s)
        for scale in ("htk", "slaney"):
            mel = dict(n_mels=40, f_min=0.0, f_max=0.0, scale=scale, mel_norm="none")
            x = tone((2, 40, 12), dtype).abs() * 4
            expected = T.InverseMelScale(201, 40, 16000, mel_scale=scale).to(dtype)(x)
            cases.add(f"{dtype} {scale}", "inverse_mel", x, expected,
                      tolerance={torch.float32: 2e-4, torch.float64: 1e-9}[dtype], n_freqs=201, rate=16000, **mel)


def augment_cases(cases):
    for dtype in (torch.float32, torch.float64):
        x = tone((2, 3, 1200), dtype)
        for db in (-12.0, 0.0, 7.5):
            cases.add(f"{dtype} {db}", "gain", x, F.gain(x, db), db=db)
        for shape in ("linear", "exponential", "logarithmic", "quarter_sine", "half_sine"):
            for ins, outs in ((0, 0), (100, 0), (0, 250), (300, 1200)):
                expected = T.Fade(ins, outs, shape)(x.double()).to(dtype)
                cases.add(f"{dtype} {shape} {ins} {outs}", "fade", x, expected, shape=shape, in_samples=ins,
                          out_samples=outs)
        pair = torch.stack([tone((3, 900), dtype, seed=1), tone((3, 900), dtype, seed=2) * 0.3])
        for snr in (-3.0, 10.0):
            expected = F.add_noise(pair[0], pair[1], torch.full((3,), snr, dtype=dtype))
            cases.add(f"{dtype} {snr}", "add_noise", pair, expected, snr=snr)
        for samples, taps in ((1000, 65), (64, 200), (300, 300)):
            both = tone((2, samples + taps), dtype)
            for mode in ("full", "same", "valid"):
                expected = F.fftconvolve(both[..., :samples], both[..., samples:], mode)
                cases.add(f"{dtype} {samples} {taps} {mode}", "fft_convolve", both, expected, taps=taps, mode=mode)
        for factor in (0.8, 1.25):
            wave = tone((2, 4000), dtype)
            cases.add(f"{dtype} {factor}", "speed", wave, F.speed(wave, 16000, factor)[0], rate=16000, factor=factor)
        s = spectrum_settings(n_fft=256, hop=64, power=None)
        spectrum = torch_spectrogram(tone((2, 3000), dtype), s)
        advance = torch.linspace(0, np.pi * 64, 129, dtype=dtype)[..., None]
        for factor in (0.7, 1.0, 1.6):
            # computed in double: torchaudio's own float32 phases drift
            exact = F.phase_vocoder(spectrum.to(torch.complex128), factor, advance.double())
            expected = torch.view_as_real(exact).to(dtype)
            cases.add(f"{dtype} {factor}", "time_stretch", torch.view_as_real(spectrum), expected,
                      # float32: a loud bin may have a small real or imaginary part, so this is about 1e-4 of the peak
                      tolerance={torch.float32: 3e-3, torch.float64: 1e-10}[dtype], factor=factor, hop=64)
        for steps in (-3, 4):
            wave = tone((2, 4000), dtype)
            torch.set_default_dtype(dtype)  # torchaudio's pitch_shift mixes types otherwise
            expected = F.pitch_shift(wave, 16000, steps, window=torch.hann_window(512, dtype=dtype))
            torch.set_default_dtype(torch.float64)
            cases.add(f"{dtype} {steps}", "pitch_shift", wave, expected,
                      tolerance={torch.float32: 1e-3, torch.float64: 1e-9}[dtype], rate=16000, steps=steps)


def filter_cases(cases):
    sixth = ([1.0, -2.1, 2.4, -1.7, 0.8, -0.25, 0.04], [0.1, 0.2, 0.0, -0.1, 0.05, 0.0, 0.02])
    for dtype in (torch.float32, torch.float64):
        # the library filters in float64 and is compared there: torchaudio's recursion and ours round differently
        slack = {torch.float32: 3e-4, torch.float64: 1e-9}[dtype]
        for samples in (1, 2, 511, 512, 4000):
            x = tone((2, samples), dtype) * 0.4
            exact = x.double()
            designs = {
                "lowpass": (1000.0, lambda v: F.lowpass_biquad(v, 16000, 1000.0)),
                "highpass": (38.0, lambda v: F.highpass_biquad(v, 16000, 38.0)),
                "bandpass": (700.0, lambda v: F.bandpass_biquad(v, 16000, 700.0)),
                "bandreject": (700.0, lambda v: F.bandreject_biquad(v, 16000, 700.0)),
                "treble": (3000.0, lambda v: F.treble_biquad(v, 16000, 4.0, 3000.0)),
                "bass": (100.0, lambda v: F.bass_biquad(v, 16000, -6.0, 100.0)),
                "deemphasis": (0.0, lambda v: F.lfilter(v, torch.tensor([1.0, -0.97], dtype=v.dtype),
                                                         torch.tensor([1.0, 0.0], dtype=v.dtype), clamp=False)),
                "preemphasis": (0.0, F.preemphasis),
                "sixth": (0.0, lambda v: F.lfilter(v, torch.tensor(sixth[0], dtype=v.dtype),
                                                    torch.tensor(sixth[1], dtype=v.dtype))),
            }
            for kind, (f, theirs) in designs.items():
                cases.add(f"{dtype} {kind} {samples}", "lfilter", x, theirs(exact).to(dtype), tolerance=slack,
                          kind=kind, rate=16000, f=f)
        x = tone((2, 300), dtype)
        out, gradient = with_gradient(x * 0.4, lambda v: F.lowpass_biquad(v, 8000, 900.0))
        cases.add(f"{dtype} gradient", "lfilter", x * 0.4, out, gradient=gradient, tolerance=slack, kind="lowpass",
                  rate=8000, f=900.0)

        for window in (3, 5, 9):
            features = tone((2, 13, 40), dtype)
            cases.add(f"{dtype} {window}", "deltas", features, F.compute_deltas(features, window), window=window)
        for log in (False, True):
            x = tone((2, 8000), dtype)
            make = lambda t: T.LFCC(16000, log_lf=log).to(t)
            exact = make(torch.float64)(x.double())
            own = float(((make(dtype)(x).double() - exact).abs() / exact.abs().clamp(min=1)).max())
            floor = {torch.float32: 2e-5, torch.float64: 1e-11}[dtype]
            cases.add(f"{dtype} log={log}", "lfcc", x, exact.to(dtype), tolerance=max(floor, ROUNDING_ALLOWANCE * own),
                      rate=16000, log=int(log))
        voice = tone((2, 16000), dtype)
        cases.add(f"{dtype}", "detect_pitch", voice, F.detect_pitch_frequency(voice, 16000).to(dtype),
                  tolerance=1e-5, rate=16000)
        for channels in (1, 2, 5):
            x = tone((channels, 24000), dtype) * 0.3
            x[..., 8000:14000] *= 1e-5  # a stretch the gates must leave out
            cases.add(f"{dtype} {channels}", "loudness", x, F.loudness(x.double(), 16000).to(dtype),
                      tolerance={torch.float32: 2e-4, torch.float64: 1e-9}[dtype], rate=16000)
        x = tone((2, 500), dtype)
        cases.add(f"{dtype}", "mulaw_encode", x, F.mu_law_encoding(x, 256))
    codes = torch.arange(256, dtype=torch.int64)
    cases.add("all codes", "mulaw_decode", codes, F.mu_law_decoding(codes.to(torch.float32), 256))


def metric_cases(cases):
    def decibels(wanted, rest):
        return 10 * torch.log10(wanted.pow(2).sum(-1) / rest.pow(2).sum(-1))

    for dtype in (torch.float32, torch.float64):
        truth = tone((3, 2000), dtype, seed=1)
        estimate = 0.7 * truth + 0.05 * tone((3, 2000), dtype, seed=2)
        pair = torch.stack([estimate, truth])
        cases.add(f"{dtype}", "snr", pair, decibels(truth, truth - estimate), tolerance={torch.float32: 2e-4, torch.float64: 1e-11}[dtype])
        along = truth * ((estimate * truth).sum(-1) / truth.pow(2).sum(-1)).unsqueeze(-1)
        cases.add(f"{dtype}", "si_sdr", pair, decibels(along, estimate - along),
                  tolerance={torch.float32: 2e-4, torch.float64: 1e-11}[dtype])


def voice_cases(cases):
    def speech_like(rate, lead, channels, dtype, seed):
        # quiet noise, then a buzz with harmonics like a voice
        gen = torch.Generator().manual_seed(seed)
        t = torch.arange(int(rate * 1.2), dtype=torch.float64) / rate
        buzz = sum(torch.sin(2 * math.pi * 180 * k * t) / k for k in range(1, 12)) * 0.25
        x = torch.cat([torch.zeros(int(rate * lead), dtype=torch.float64), buzz])
        x = x + 0.002 * torch.randn((channels, x.numel()), generator=gen, dtype=torch.float64)
        return x.to(dtype)

    for dtype in (torch.float32, torch.float64):
        for rate in (8000, 16000):
            for lead in (0.7, 2.3):
                for channels in (1, 2):
                    x = speech_like(rate, lead, channels, dtype, seed=int(lead * 10) + channels)
                    for keep in (0.0, 0.1):
                        theirs = F.vad(x.float(), rate, pre_trigger_time=keep)
                        cases.add(f"{dtype} {rate} {lead} {channels} {keep}", "trim_silence", x,
                                  x[..., x.shape[-1] - theirs.shape[-1]:], rate=rate, lead=keep)
        x = torch.zeros((1, 20000), dtype=dtype)
        cases.add(f"{dtype} silence", "trim_silence", x, F.vad(x.float(), 8000).to(dtype), rate=8000, lead=0.0)


def ctc_cases(cases):
    def rows(t):
        return "_".join(".".join(str(int(v)) for v in row) for row in t)

    for dtype in (torch.float32, torch.float64):
        for seed, (frames, n, classes, longest) in enumerate([(12, 1, 5, 4), (40, 3, 8, 11), (9, 4, 3, 3), (150, 2, 29, 40)]):
            gen = torch.Generator().manual_seed(seed)
            logits = torch.randn((frames, n, classes), generator=gen, dtype=dtype)
            targets = torch.randint(1, classes, (n, longest), generator=gen)
            heard = torch.randint(frames * 3 // 4, frames + 1, (n,), generator=gen)
            wanted = torch.randint(0, min(longest, frames // 2) + 1, (n,), generator=gen)
            loss = lambda v: torch.nn.functional.ctc_loss(v.log_softmax(2), targets, heard, wanted)
            out, gradient = with_gradient(logits, loss)
            cases.add(f"{dtype} {seed}", "ctc", logits, out, gradient=gradient,
                      tolerance={torch.float32: 3e-5, torch.float64: 1e-11}[dtype], targets=rows(targets),
                      heard=".".join(map(str, heard.tolist())), wanted=".".join(map(str, wanted.tolist())), zero=0)
        # a transcript longer than the frames can hold counts as zero when asked
        logits = torch.randn((3, 2, 4), generator=torch.Generator().manual_seed(9), dtype=dtype)
        targets = torch.tensor([[1, 2, 3, 1, 2], [1, 2, 0, 0, 0]])
        loss = lambda v: torch.nn.functional.ctc_loss(v.log_softmax(2), targets, torch.tensor([3, 3]),
                                                      torch.tensor([5, 2]), zero_infinity=True)
        out, gradient = with_gradient(logits, loss)
        cases.add(f"{dtype} impossible", "ctc", logits, out, gradient=gradient,
                  tolerance={torch.float32: 3e-5, torch.float64: 1e-11}[dtype], targets=rows(targets), heard="3.3",
                  wanted="5.2", zero=1)


def wav_cases(cases):
    rng = np.random.default_rng(5)
    samples = {
        "uint8": rng.integers(0, 256, (501, 2), dtype=np.uint8),
        "int16": rng.integers(-32768, 32768, (501, 2), dtype=np.int16),
        "int32": rng.integers(-2**31, 2**31, (501, 1), dtype=np.int32),
        "float32": (rng.random((501, 3), dtype=np.float32) - 0.5),
        "float64": (rng.random((501, 2)) - 0.5),
    }
    scale = {"uint8": (128.0, 128.0), "int16": (0.0, 32768.0), "int32": (0.0, 2.0**31)}
    for name, values in samples.items():
        path = FILES / f"{name}.wav"
        wavfile.write(path, 16000, values)
        raw = torch.from_numpy(np.ascontiguousarray(values.T.copy()))
        empty = torch.zeros(1)
        if name in ("int16", "int32"):  # the harness has no tensor file form for these; compare them as numbers
            normalised = (raw.double() / scale[name][1]).float()
            cases.add(f"{name} normalised", "load", empty, normalised, path=path, normalize=1)
        else:
            if name in scale:
                zero, full = scale[name]
                cases.add(f"{name} normalised", "load", empty, ((raw.float() - zero) / full), path=path, normalize=1)
            cases.add(f"{name} raw", "load", empty, raw, path=path, normalize=0)
        if name in ("uint8", "float32", "float64"):
            cases.add(f"{name} round trip", "save", raw, raw, path=FILES / f"{name}.out.wav")
    # 24-bit: three bytes a sample, read into the upper bytes of 32
    values = rng.integers(-2**23, 2**23, (300, 2))
    data = b"".join(int(v).to_bytes(3, "little", signed=True) for v in values.reshape(-1))
    header = struct.pack("<4sI4s4sIHHIIHH4sI", b"RIFF", 36 + len(data), b"WAVE", b"fmt ", 16, 1, 2, 22050,
                         22050 * 6, 6, 24, b"data", len(data))
    path = FILES / "pcm24.wav"
    path.write_bytes(header + data)
    expected = (torch.from_numpy(values.T.copy()).double() / 2**23).float()
    cases.add("pcm24 normalised", "load", torch.zeros(1), expected, path=path, normalize=1)


if __name__ == "__main__":
    # wav_cases read and write files on the host, so they are left out of the GPU runs
    sys.exit(compare(__doc__, [spectrogram_cases, mel_cases, resample_cases, synthesis_cases, augment_cases, filter_cases, metric_cases, voice_cases, ctc_cases, wav_cases], host_ops=("load", "save")))
