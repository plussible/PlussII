# Series gradient tape: cost per operation and use from several threads

Date: 2026-12-22. This report covers the reverse-mode tape behind every differentiated `Series` computation: how much one recorded operation costs on one thread, and whether taped work from many threads runs in parallel.

## Environment

Apple M1 Pro, 10 cores, 16 GB, macOS, built with `pluss`. The machine was shared with other sessions throughout: the load average was between 20 and 90 on 10 cores. Ratios under about 3 between whole runs are noise on this machine; the before and after columns below were taken in the same session, interleaved, to reduce that.

## What was measured

The objective is the negative log-likelihood of an 800-step GARCH(1,1) recurrence, about 7,200 taped scalar operations per evaluation. Gradients come from the tape (`value_and_grad`). "Before" is the tape as it stood at the start of this work, a hash table of per-Series records behind one global lock; "after" is the tape with the record on the Series, direct calls in the reverse rules, no per-operation string copies, and 256 striped locks.

**Performance: one thread, 800-step GARCH, milliseconds per evaluation**

| tape | forward | backward | forward plus backward |
|---|---|---|---|
| before | 20 | 46 to 90 | 66 to 111 |
| after, record on the Series | 12 | 22 | 33 to 36 |
| after, one closure per binary rule | 7.8 | 13.6 | 21 |
| before the lock change (same session, interleaved) | 7.8 to 8.0 | 15.4 to 16.3 | 23.3 to 24.2 |
| after the lock change | 7.3 to 7.6 | 15.1 to 15.9 | 22.6 to 23.3 |

Forward plus backward goes from 70 ms to 26 ms on the same machine and load, about 2.7 times. Through `value_and_grad` the gain is about 2 times, because part of its time is not tape time. Where the rest goes (sampling profile): about 15% constructing and copying 400-byte `Series` values, about 15% allocation from rule closures and links, then the sweep that avoids visiting a node twice, then the lock.

**Performance: 32 GARCH-800 evaluations, serial and under `parfor` (10 threads), minimum of 2 runs**

| work | before: serial / `parfor` | after: serial / `parfor` |
|---|---|---|
| without the tape | 95 / 35 ms | 94 / 35 ms |
| taped, own leaves per evaluation | 0.92 s / 2.2 s | 0.87 s / 0.26 s |
| taped, leaves shared by all evaluations | 0.85 s / 2.2 s | 0.83 s / 0.27 s |

Before the lock change, taped work under `parfor` was about 2.5 times slower than serial, because every thread waited on the one lock. After it, it is about 3.3 times faster than serial; the work without the tape did not change, which shows the machine state was comparable.

An independent run on the current `main` (load 21 to 44) gave the same picture: 32 taped gradients took 1328, 1364 and 1331 ms serial and 491, 414 and 372 ms under `parfor`, 2.7, 3.3 and 3.6 times faster.

## Accuracy

**Accuracy: gradients before and after**

| check | result |
|---|---|
| 43 operations, first and second order, compared bit for bit | identical at every step |
| 39 documentation examples that print a gradient or Hessian | byte-identical output |
| test groups for autodiff, optimizers, lymph, nn, ice, convolution, attention, recurrent layers, procedure and calculus (102 tests) | all pass |
| concurrent use: 96 threads with their own tapes, a leaf shared by all of them, reversing while destroying graphs of one leaf, Hessians under `parfor` | passes |

Bit-for-bit comparisons use leaves that are not shared between threads. When several threads add into one shared leaf, the order of the additions is not fixed (the same holds for other autograd engines), so those tests use integer multipliers whose sum is exact in any order. No claim is made about a fixed summation order for shared leaves.

## Notes

- A memory test that failed before this work (18 live records after an LSTM forward pass, 14 expected) was a real leak: the recurrent layer's reverse rule kept the packed output, which held the rule through its own link. It is fixed and the test passes.
- Not done: per-call gradient buffers of the kind used by other engines. The striped locks were enough for separate graphs to scale, and keeping sensitivities on the nodes keeps the accumulation order unchanged.
- The timing programs are small scratch programs and are not kept in the repository.
