<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 09e8060cc94f -->

# `lymph::workflow::Policy::kept`

[Back to `lymph::workflow::Policy`](../Policy.md)

`kept` says which rows of a frame [`apply`](apply.md) admits. A `Workflow`
whose policy rejects rows predicts only for the admitted rows, so its output
is shorter than the frame it was given; `kept` names the rows those
predictions belong to.

## Signature

```cpp
pluss::Series lymph::workflow::Policy::kept(const pluss::table::DataFrame& frame) const;
```

## What It Does

`kept` runs the same contract as [`apply`](apply.md) on the frame and returns,
instead of the admitted frame, the position in `frame` of every row that was
admitted. Use it when the rows a policy rejects matter to the caller: the
`k`-th value a workflow returns for `frame` belongs to row `kept(frame)[k]`.
With an empty policy every row is kept.

## Parameters

`const pluss::table::DataFrame& frame`
: The raw frame, as it is passed to the workflow. It is not changed.

## Returns

An `Int64` `Series` of the original row positions that pass the policy, in
increasing order. Its length equals the number of rows `apply(frame)` returns.

## Errors

- Everything [`apply`](apply.md#errors) can raise: a required or named column
  that is absent, or a forbidden column that is present.
- A frame that already has a column named `__policy_row__`, which `kept` uses
  to follow the rows.

## Practical Examples

### Example 1

The rows a policy keeps, and the count `apply` returns for the same frame.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/lymph.h>

#include <iostream>
#include <limits>

// kept(frame): the original positions of the rows apply() admits.
int main() {
  namespace lymph = pluss::ai::lymph;
  namespace workflow = lymph::workflow;
  using pluss::ScalarType;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;

  const pluss::Config f64 = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
  const double nan_val = std::numeric_limits<double>::quiet_NaN();
  const DataFrame raw({
      {"income", Shelf(pluss::make_series({1.0, nan_val, 1.8, 2.2, nan_val, 4.2}, {6}, f64))},
      {"balance", Shelf(pluss::make_series({0.2, 0.4, 0.6, 0.9, 1.8, 2.1}, {6}, f64))},
  });

  workflow::Policy policy{};
  policy.reject({"income"});

  std::cout << "kept = " << policy.kept(raw) << "\n";
  std::cout << "rows admitted by apply = " << policy.apply(raw).ncases() << "\n";
  return 0;
}
```

Output

```text
kept = pluss::Series(shape=[4], strides=[1], dtype=int64, platform=cpu, numel=4, contiguous=true)
data=[0, 2, 3, 5]
rows admitted by apply = 4
```


### Example 2

A workflow that rejects rows predicts for fewer rows than the frame has;
`kept` says which ones.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/lymph.h>

#include <iostream>
#include <limits>

// A workflow whose policy rejects rows predicts for fewer rows than the frame
// has; kept() says which ones, so each prediction can be put back beside its row.
int main() {
  namespace lymph = pluss::ai::lymph;
  namespace workflow = lymph::workflow;
  using pluss::ScalarType;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;

  const pluss::Config f64 = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
  const double nan_val = std::numeric_limits<double>::quiet_NaN();
  const DataFrame train({
      {"a", Shelf(pluss::make_series({0.1, 0.2, 0.3, 0.4, 0.6, 0.7, 0.8, 0.9}, {8}, f64))},
      {"y", Shelf(pluss::make_series({0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 1.0}, {8}, f64))},
  });
  const DataFrame fresh({
      {"a", Shelf(pluss::make_series({0.15, nan_val, 0.85, 0.65}, {4}, f64))},
  });

  workflow::Policy policy{};
  policy.reject({"a"});
  workflow::Workflow flow = workflow::make(lymph::models::logistic_regression(), policy);
  flow.learn_(train, lymph::DataFrameBatchOptions{.label_feature = "y"});

  const pluss::Series predicted = flow.infer(fresh);
  const pluss::Series rows = policy.kept(fresh);
  std::cout << "predictions = " << predicted << "\n";
  std::cout << "belong to rows = " << rows << "\n";
  return 0;
}
```

Output

```text
predictions = pluss::Series(shape=[3], strides=[1], dtype=float64, platform=cpu, numel=3, contiguous=true)
data=[0, 1, 1]
belong to rows = pluss::Series(shape=[3], strides=[1], dtype=int64, platform=cpu, numel=3, contiguous=true)
data=[0, 2, 3]
```


### Example 3

An empty policy keeps every row, and a policy that names a missing column is
refused.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/lymph.h>

#include <iostream>

// An empty policy keeps every row; a policy naming a missing column is refused.
int main() {
  namespace lymph = pluss::ai::lymph;
  namespace workflow = lymph::workflow;
  using pluss::ScalarType;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;

  const pluss::Config f64 = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
  const DataFrame raw({
      {"a", Shelf(pluss::make_series({1.0, 2.0, 3.0}, {3}, f64))},
  });

  std::cout << "empty policy keeps = " << workflow::Policy{}.kept(raw) << "\n";

  workflow::Policy strict{};
  strict.require({"b"});
  try {
    (void)strict.kept(raw);
  } catch (const pluss::Error& e) {
    std::cout << "error: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
empty policy keeps = pluss::Series(shape=[3], strides=[1], dtype=int64, platform=cpu, numel=3, contiguous=true)
data=[0, 1, 2]
error: lymph::workflow::Policy::apply: missing required raw column "b".
```


## See Also

- [`apply`](apply.md) — the admitted frame itself.
- [`rows`](rows.md) — the rules that reject rows.
- [`Workflow`](../Workflow.md) — predicts for the admitted rows only.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="columns.html">
    <span class="label">Previous</span>
    <span class="title">columns</span>
  </a>
  <a class="next-link" href="rows.html">
    <span class="label">Next</span>
    <span class="title">rows</span>
  </a>
</div>
<!-- apiref:nav:end -->
