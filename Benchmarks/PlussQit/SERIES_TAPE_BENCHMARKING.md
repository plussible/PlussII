# Series gradient tape: cost per operation and use from several threads

Date: 2026-12-28. This report covers the reverse-mode tape behind every differentiated `Series` computation: how much one recorded operation costs on one thread, and whether taped work from many threads runs in parallel.

## Environment

University cluster (ARC), node `cn2` of partition `cpu2026-bf24`, taken whole with `sbatch --exclusive`: 2 sockets, 128 cores, 256 hardware threads, Intel Xeon 6760P, 1 TB, Linux 4.18 with glibc 2.28, gcc 13.2 (conda-forge), `pluss run --release`. The load average was 0.35 when the job started. Both builds were compiled and run on that node in the same job, interleaved, three rounds each. The Series library is the only code involved; no GPU.

The program is `PlussQit/examples/CodeM/series_tape_bench.cpp`. To repeat a run: `pluss run --project <checkout> --release PlussQit/examples/CodeM/series_tape_bench.cpp -- 800 30 32`.

## What was measured

The objective is the negative log-likelihood of an 800-step GARCH(1,1) recurrence, about 7,200 taped scalar operations per evaluation. Gradients come from the tape. "Before" is the tape at commit 86aacc02e, the last one before this work: a hash table of per-Series records behind one global lock. "After" is `main` with the record on the Series, direct calls in the reverse rules, no per-operation string copies, and 256 striped locks.

**Performance: one thread, 800-step GARCH, milliseconds per evaluation, minimum of 30 evaluations, range over 3 rounds**

| tape | forward | backward | forward plus backward |
|---|---|---|---|
| before | 29.7 to 30.7 | 76.1 to 81.0 | 105.8 to 111.6 |
| after | 14.5 to 14.6 | 35.1 to 35.7 | 49.6 to 50.3 |

Forward plus backward goes from about 109 ms to about 50 ms, 2.2 times faster. The gradients agree to the last bit: the loss and the three gradients printed by both builds are identical in all six runs.

**Performance: 32 GARCH-800 evaluations, serial and under `parfor` (256 threads available), milliseconds, minimum of 3 runs, range over 3 rounds**

| work | before: serial / `parfor` | after: serial / `parfor` |
|---|---|---|
| without the tape | 457 to 460 / 2342 to 2483 | 168 / 86 to 91 |
| taped, own leaves per evaluation | 3377 to 3459 / 19729 to 19857 | 1695 to 1763 / 3203 to 3307 |
| taped, leaves shared by all evaluations | 3359 to 3620 / 23077 to 26205 | 1628 to 1684 / 4121 to 4381 |

Serial taped work is 2.0 times faster than before. Under `parfor` it is about 6 times faster than before for separate leaves and 5 to 6 times for shared ones, but on this node it is still about 1.9 times slower than running the same 32 evaluations serially. The work without the tape shows the same pattern in the before column: 5 times slower under `parfor` than serial.

The cause is the memory allocator, not the tape locks. The same "after" program was rerun with the glibc allocator limited to 64 arenas (`MALLOC_ARENA_MAX=64`), everything else unchanged: taped work with own leaves then took 763 ms under `parfor` against 1683 ms serial (2.2 times faster), shared leaves 1280 against 1608 ms. With the default setting, with 256 arenas, and with a larger thread cache, the same program took 3.1 to 3.3 s under `parfor`. Every taped operation allocates small objects, so on a two-socket node the allocator decides how well taped work scales; this is a property of the allocator on this node, and the arena limit was not made a default. Runs restricted with `taskset` to 10 or 32 cores are not reported: the thread pool does not follow the restriction and still created 256 threads.

## Notes on reading these numbers

- One thread: a 2.2 times gain on a quiet node; the small spread between rounds (under 5%) is the noise of the measurement.
- `parfor`: the ratio between before and after (5 to 6 times) is reliable; whether `parfor` beats serial depends on the allocator setting, as shown above.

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
- The timing program is kept in the repository (see Environment). The cluster sources were uploaded for the run and deleted afterwards.
