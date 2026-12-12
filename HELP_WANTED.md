# Help wanted

PlussII is an open source C++20 ecosystem for numerical computing, data
analytics, and machine learning. These are tasks where an outside contributor
can make a real difference. Each one is scoped, so you can tell when it is done.

Before you start, read [`CONTRIBUTING.md`](CONTRIBUTING.md) and
[`PROJECT_STATUS.md`](PROJECT_STATUS.md). If you want to take a task, say so in
an issue first so two people do not do the same work.

## You have an NVIDIA GPU

The CUDA backend has been run on real NVIDIA hardware by the maintainers
(V100, L40, H100 and RTX 6000 cards): classic machine learning, Lymph, vision,
text models, Ice, linear algebra and audio all run on the GPU with no fallback
to the CPU. What we lack is the variety of machines people actually have.

- Run the CUDA test suite with `tools/run_codem_cuda_cluster_hardware.sh`
  (see `docs/CODEM_CUDA_CLUSTER_HARDWARE_TESTS.md`) on a card, driver or CUDA
  toolkit we have not listed, and open an issue with the four summary files it
  produces. `tools/kaggle_codem_cuda_first_run.ipynb` is a notebook version for
  a hosted GPU.
- Done when: we have a log from that GPU host, with the GPU model, driver, and
  CUDA toolkit version, and every failure is an issue.

## You use Linux, Windows, or an unusual setup

Builds are checked on macOS, Linux, and Windows. We want to hear about
configurations we do not test.

- Build from source on your distribution, compiler version, or architecture and
  report the first command that fails.
- Done when: the failure is an issue with the exact commands, the compiler and
  version, and the error text.

## You know a field well

The numerical modules implement published methods: finance (stochastic
volatility and option pricing), actuarial valuation, econometrics and time
series, optimization, and engineering models.

- Pick one guide chapter in your field, work through it with a reference you
  trust, and report any formula, convention, or result that disagrees.
- Done when: each discrepancy is an issue with the page, the line, the
  reference, and the numbers on both sides.

## You can write documentation or teach

- Follow a guide as a first-time reader, from install to a working program.
  Report every step that was unclear, wrong, or missing.
- Done when: your notes are filed as issues, one per problem, each saying what
  you expected to read.

## You like writing tests

- Add a test where the expected values come from an independent source: a
  closed-form result, a published table, or another library's output with the
  version noted.
- Done when: the test builds, runs, passes, and names its source of truth in a
  comment.

## You want to build something

Small, self-contained requests are welcome as issues labelled
`good first issue`. If you have an idea for a larger feature or an API change,
open a feature request first so the design can be discussed before you write
code.
