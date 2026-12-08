# `pluss::ai::classic::DataFrameBatchOptions`

`DataFrameBatchOptions` tells
[`feature_batch_from_dataframe`](feature_batch_from_dataframe.md) /
[`labeled_batch_from_dataframe`](labeled_batch_from_dataframe.md) which
columns of a `DataFrame` are the features, which (if any) is the label, which
(if any) is a sample-weight column, and how to turn text columns into
numbers. It is the one place `classic` bridges "a table with named columns"
into "a numeric matrix an estimator can fit".

## Fields

### `feature_names`

`std::vector<std::string> feature_names{}`

The `DataFrame` columns to use as features, in order — this order becomes the
feature axis's order in the resulting `FeatureBatch`. An empty list (the
default) is rejected: you must name at least one feature column.

### `label_feature`

`std::optional<std::string> label_feature{std::nullopt}`

The column holding the target. `std::nullopt` (the default) for an
unsupervised or inference-only call. `labeled_batch_from_dataframe` requires
this to name a real column; `feature_batch_from_dataframe` ignores it
entirely (it never reads a label).

### `sample_weight_feature`

`std::optional<std::string> sample_weight_feature{std::nullopt}`

An optional column of per-row weights, folded into the resulting batch's
`sample_weights` (via `labeled_batch_from_dataframe`). `std::nullopt` (the
default) means no weight column — every row weighted equally.

### `layout`

`ObservationLayout layout{ObservationLayout::Rows}`

The `layout` stamped onto the resulting `FeatureBatch`. Always leave this at
the default `Rows` for a `DataFrame` source — a `DataFrame`'s rows are always
samples, so there is no reason to ask for `Columns` here (unlike
`FeatureBatch` built by hand from an already-transposed `Series`).

### `shelf_policy`

`DataShelfPolicy shelf_policy{DataShelfPolicy::CastTemporalToSeries}`

How a temporal column (a `Timeline` / date-like `Shelf`) named in
`feature_names` is turned into a feature value. `CastTemporalToSeries` (the
default) casts it to a numeric `Series` (an epoch-like scale) so it can sit in
the feature matrix like any other column. `SeriesOnly` instead rejects any
column that is not already a plain numeric `Series` — use this when a
temporal column slipping into the feature matrix unconverted would be a bug
you want caught, not silently handled.

### `note_policy`

`DataNotePolicy note_policy{DataNotePolicy::Reject}`

How a `Note` (text/categorical) column named in `feature_names` is handled.
`Reject` (the default) fails the call outright — a text column must be
excluded from `feature_names` or handled by a
[`prep` encoder](../prep/encoding.md) stage first. `Drop` silently excludes
any text column from the resulting matrix (the remaining numeric columns still
build a batch). `Hash` maps each category to a numeric hash, stateless — no
category table is kept, so the same category always hashes the same way but
two different categories can (rarely) collide. `Factorize` assigns each
distinct category an integer code and — this is the policy with real
lifecycle implications — fits (or reuses) a [`CategoryMap`](CategoryMap.md)
per column; see `existing_categories` / `fitted_categories_out` on
[`feature_batch_from_dataframe`](feature_batch_from_dataframe.md) for how to
carry that map from training to inference.

### `note_hash_seed`

`std::uint64_t note_hash_seed{1469598103934665603ULL}`

The seed for `note_policy == Hash`. Two calls with the same seed hash the same
category to the same value; changing the seed changes every hash. Ignored for
every other `note_policy`.

### `factorize_unknown_categorical`

`UnknownCategoryPolicy factorize_unknown_categorical{UnknownCategoryPolicy::MissingBucket}`

Only consulted for `note_policy == Factorize`, and only when reusing an
`existing_categories` map that does not already contain a category this call
encounters (a fresh fit can never hit this — every category it sees gets a
code by construction). `MissingBucket` (the default) routes the unseen
category to the reserved code (`categories.size()` — see
[`CategoryMap`](CategoryMap.md)). `Error` fails the call outright. `Ignore`
does **not** fall back to the reserved bucket — verified behavior is that the
cell comes back `NaN`, distinct from both a real code and the reserved
unknown code, so a caller can tell the two "unseen" outcomes apart downstream
if it matters.

## Guidance

The one field combination worth internalizing is `note_policy = Factorize`
together with `existing_categories` / `fitted_categories_out` on the
`*_from_dataframe` functions: fit fresh at training time (capture the map into
`fitted_categories_out`), then pass that exact map back in as
`existing_categories` on every later inference call. Skipping this and
re-fitting fresh at inference time is a real correctness bug waiting to
happen — a category that appeared in position 2 during training could land in
position 5 at inference if the two fits saw the data in a different order or
a different set of categories, silently corrupting every downstream
prediction. See [`feature_batch_from_dataframe`](feature_batch_from_dataframe.md#example-2)
for the full round trip.

## Practical Example

The field set in one realistic call: features, a label, and a sample-weight
column, all named at once.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const pluss::Config f64 =
      pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

  const DataFrame frame({
      {"income", Shelf(pluss::make_series({1.0, 1.5, 2.0, 2.5}, {4}, f64))},
      {"balance", Shelf(pluss::make_series({0.4, 0.6, 0.8, 1.0}, {4}, f64))},
      {"default", Shelf(pluss::make_series({0.0, 0.0, 1.0, 1.0}, {4}, f64))},
      {"importance", Shelf(pluss::make_series({1.0, 2.0, 1.0, 1.0}, {4}, f64))},
  });

  cls::DataFrameBatchOptions options{};
  options.feature_names = {"income", "balance"};
  options.label_feature = "default";
  options.sample_weight_feature = "importance";

  const cls::StatusOr<cls::LabeledBatch> made = cls::labeled_batch_from_dataframe(frame, options);
  std::cout << "made.ok() = " << std::boolalpha << made.ok() << "\n";
  std::cout << "has_labels()  = " << made.value().has_labels() << "\n";
  std::cout << "has_weights() = " << made.value().has_weights() << "\n";

  return 0;
}
```

Output

```text
made.ok() = true
has_labels()  = true
has_weights() = true
```

## Changelog

- **0.1** — column selection (`feature_names`/`label_feature`/
  `sample_weight_feature`), layout, temporal and text-column handling.

## See Also

- [`feature_batch_from_dataframe`](feature_batch_from_dataframe.md) /
  [`labeled_batch_from_dataframe`](labeled_batch_from_dataframe.md) — the two
  functions this configures.
- [`CategoryMap`](CategoryMap.md) — what `note_policy = Factorize` fits and
  reuses.
- [`prep::encoding`](../prep/encoding.md) — dedicated encoder stages, for when
  a one-shot `Factorize`/`Hash` is not enough (multiple representations,
  target-aware encoding, overflow policies).

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->
