<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 61b53885b045 -->
# `pluss::ai::ice::data::DataSet::from_frame`

[Back to `pluss::ai::ice::data::DataSet`](../DataSet.md)

## Signature

```cpp
[[nodiscard]] static pluss::ai::ice::data::DataSet pluss::ai::ice::data::DataSet::from_frame(
    const pluss::table::DataFrame& df, const pluss::ai::ice::data::DataSpec& spec);
[[nodiscard]] static pluss::ai::ice::data::DataSet pluss::ai::ice::data::DataSet::from_frame(
    const pluss::table::DataFrame& df, const pluss::ai::ice::data::DataSpec& spec,
    const pluss::ai::ice::data::DataSet& vocabularies_from);
```

## What It Does

Builds a [`DataSet`](../DataSet.md) from `df` per `spec` -- extracting/
piling the fields [`spec.fields`](../DataSpec.md) names, fitting a
[`CategoricalVocabulary`](../CategoricalVocabulary.md) for each
`*Categorical`-role field (or reusing one from `vocabularies_from`'s
own already-fitted vocabularies, when given), and windowing into
batches for `Panel`/`TimeSeries` layout. The three-argument overload is
for a holdout/validation/test frame that must reuse the *exact* same
category-to-code mapping the training frame fitted -- fitting a fresh
vocabulary from the holdout's own values independently could assign
different codes to the same category name, or drop a category the
holdout never happens to contain.

## Parameters

`const pluss::table::DataFrame& df`
: The source frame.

`const DataSpec& spec`
: Layout, keys, target, field roles, and window sizing -- see
  [`DataSpec`](../DataSpec.md) field by field.

`const DataSet& vocabularies_from`
: An already-built `DataSet` (typically the training set) whose fitted
  vocabularies are reused instead of fitting fresh ones. A category
  value present in `df` but absent from the reused vocabulary encodes
  to the reserved unknown code.

## Returns

[`DataSet`](../DataSet.md).

## Errors

- Throws if `spec.fields` is empty for `CrossSection` layout, or
  contains a role `spec.layout` does not accept.
- Throws if `Panel`/`TimeSeries` layout is missing `time_key`/`target`/
  a positive `window`.
- Throws if no group has at least `window.lookback + window.horizon`
  contiguous rows (see
  [`DataSpec`'s own Gaps And Short Groups](../DataSpec.md#gaps-and-short-groups)).
- Throws for `Sequence`/`Trajectory` layout (not yet implemented).

## Practical Examples

Three examples: a basic `CrossSection` fit, reusing a fitted vocabulary
against a holdout frame with an unseen category value, and a windowed
`TimeSeries` fit.

### Example 1

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>
#include <pluss/mic.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;
  using pluss::ScalarType;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;

  const auto f32 = pluss::Config{}.with_dtype(ScalarType::Float32).with_platform(pluss::pCPU);
  const DataFrame df({
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({10.0, 7.0, 13.0, 9.0}, f32))},
      {"label", Shelf(pluss::make_series({1.0, 0.0, 1.0, 0.0}, f32))},
  });

  data::DataSpec spec{};
  spec.layout = data::Layout::CrossSection;
  spec.target = "label";
  spec.fields = {
      {"city", data::Role::FeatureCategorical},
      {"sales", data::Role::FeatureContinuous},
  };
  spec.cfg = f32;

  const auto dataset = data::DataSet::from_frame(df, spec);
  std::cout << "size() = " << dataset.size() << "\n";
  std::cout << "has(\"features\") = " << dataset.batch().has(data::field_names::features) << "\n";

  return 0;
}
```

Output

```text
size() = 4
has("features") = 1
```

### Example 2

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>
#include <pluss/mic.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;
  using pluss::ScalarType;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;

  const auto f32 = pluss::Config{}.with_dtype(ScalarType::Float32).with_platform(pluss::pCPU);
  const DataFrame train_df({
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({10.0, 7.0, 13.0, 9.0}, f32))},
      {"label", Shelf(pluss::make_series({1.0, 0.0, 1.0, 0.0}, f32))},
  });
  const DataFrame holdout_df({
      {"city", Shelf(pluss::make_note({"Kumasi", "Accra"}))},
      {"sales", Shelf(pluss::make_series({11.0, 8.0}, f32))},
      {"label", Shelf(pluss::make_series({0.0, 1.0}, f32))},
  });

  data::DataSpec spec{};
  spec.layout = data::Layout::CrossSection;
  spec.target = "label";
  spec.fields = {
      {"city", data::Role::FeatureCategorical},
      {"sales", data::Role::FeatureContinuous},
  };
  spec.cfg = f32;

  const auto train = data::DataSet::from_frame(train_df, spec);
  const auto holdout = data::DataSet::from_frame(holdout_df, spec, train);

  const auto encoded = holdout.batch()
                            .field(data::field_names::features)
                            .narrow_copy(1, 0, 1)
                            .to(pluss::pCPU, ScalarType::Float64)
                            .reshape({holdout.size()})
                            .to_vec<double>();
  std::cout << "\"Kumasi\" encodes as = " << encoded[0] << "\n";

  return 0;
}
```

Output

```text
"Kumasi" encodes as = 2
```

### Example 3

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>
#include <pluss/mic.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;
  using pluss::ScalarType;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;

  const auto f32 = pluss::Config{}.with_dtype(ScalarType::Float32).with_platform(pluss::pCPU);
  const DataFrame df({
      {"group", Shelf(pluss::make_note({"g0", "g0", "g0", "g0"}))},
      {"t", Shelf(pluss::make_series({0.0, 1.0, 2.0, 3.0}, f32))},
      {"y", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}, f32))},
  });

  data::DataSpec spec{};
  spec.layout = data::Layout::TimeSeries;
  spec.time_key = "t";
  spec.group_keys = {"group"};
  spec.target = "y";
  spec.window = {.lookback = 2, .horizon = 2};
  spec.cfg = f32;

  const auto dataset = data::DataSet::from_frame(df, spec);
  std::cout << "size() = " << dataset.size() << "\n";

  return 0;
}
```

Output

```text
size() = 1
```

## See Also

- [`DataSpec`](../DataSpec.md) -- every field this reads.
- [`from_batch`](from_batch.md) -- the alternative constructor for data
  already materialized as a [`data::Batch`](../Batch.md).
- [`CategoricalVocabulary`](../CategoricalVocabulary.md) -- what the
  three-argument overload reuses.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="from_batch.html">
    <span class="label">Previous</span>
    <span class="title">from_batch</span>
  </a>
  <a class="next-link" href="size.html">
    <span class="label">Next</span>
    <span class="title">size</span>
  </a>
</div>
<!-- apiref:nav:end -->
