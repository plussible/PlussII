# External Reference Parity Record

Date: February 26, 2026

This file snapshots the last external-reference parity run before removing vendor folders.

## Reference Revisions

- `nomad-master` HEAD: `c528012f317a443c537f8e1c4c9d903961765309`
- `optim-master` HEAD: `c528012f317a443c537f8e1c4c9d903961765309`

## External Parity Run

Command:

```bash
./build/PlussMa/Math/Numerical/optimization/test/external_reference_parity_test
```

Observed output:

```text
[SKIP] optim-master external parity is unavailable (missing include/BaseMatrixOps submodule content)
nomad_ref_obj=-1995.84 pluss_obj=-2000 abs_diff=4.16
external_reference_parity_test: all checks passed
```

## In-Tree NOMAD Parity Run

Command:

```bash
./build/PlussMa/Math/Numerical/optimization/test/mads_nomad_parity_test
```

Observed output:

```text
orthomads_quartic f=0 evals=100
mads_nomad_parity_test: all checks passed
ltmads_quartic f=0 evals=100
```
