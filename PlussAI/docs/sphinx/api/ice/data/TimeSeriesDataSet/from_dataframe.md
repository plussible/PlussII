<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6a91cf66b1e2 -->
# `pluss::ai::ice::data::TimeSeriesDataSet::from_dataframe`

[Back to `pluss::ai::ice::data::TimeSeriesDataSet`](../TimeSeriesDataSet.md)

## Signature

```cpp
[[nodiscard]] static pluss::ai::ice::data::TimeSeriesDataSet pluss::ai::ice::data::TimeSeriesDataSet::from_dataframe(
    const pluss::table::DataFrame& df, const pluss::ai::ice::data::TimeSeriesDataSetOptions& options);
[[nodiscard]] static pluss::ai::ice::data::TimeSeriesDataSet pluss::ai::ice::data::TimeSeriesDataSet::from_dataframe(
    const pluss::table::DataFrame& df, const pluss::ai::ice::data::TimeSeriesDataSetOptions& options,
    const pluss::ai::ice::data::TimeSeriesDataSet& vocabularies_from);
```

## What It Does

Translates `options` into a [`DataSpec`](../DataSpec.md) (`layout`
becomes `Panel` if `options.group_ids` is non-empty, `TimeSeries`
otherwise), builds the wrapped [`DataSet`](../DataSet.md) via
[`DataSet::from_frame`](../DataSet/from_frame.md), and derives this
`TimeSeriesDataSet`'s typed [`batch()`](batch.md) and
[`vocabularies()`](vocabularies.md) from it -- every fact documented
for [`DataSet::from_frame`](../DataSet/from_frame.md) applies
unchanged, including the gap-splitting/short-group-dropping windowing
rule and the three-argument overload's vocabulary-reuse semantics.

## Parameters

`const pluss::table::DataFrame& df`
: The source frame, one row per timestep per group.

`const TimeSeriesDataSetOptions& options`
: Time index, group keys, target, per-variable roles, and encoder/
  decoder lengths -- see
  [`TimeSeriesDataSetOptions`](../TimeSeriesDataSetOptions.md) field
  by field.

`const TimeSeriesDataSet& vocabularies_from`
: An already-built `TimeSeriesDataSet` (typically the training set)
  whose fitted vocabularies are reused instead of fitting fresh ones.
  A category value present in `df` but absent from the reused
  vocabulary encodes to the reserved unknown code.

## Returns

[`TimeSeriesDataSet`](../TimeSeriesDataSet.md).

## Errors

Same as [`DataSet::from_frame`](../DataSet/from_frame.md):

- Throws if missing `time_idx`/`target`, or a non-positive
  `encoder_length`/`decoder_length`.
- Throws if no group has at least
  `encoder_length + decoder_length` contiguous rows (see
  [`DataSpec`'s own Gaps And Short Groups](../DataSpec.md#gaps-and-short-groups)).

## Practical Examples

Three examples: the sliding-window fit's row count and per-slot
widths for a two-group panel, reusing a training set's vocabulary
against a holdout frame that introduces a never-seen category value,
and the gap/short-group windowing rule dropping windows that would
otherwise straddle a time gap or come from too short a group.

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
      {"group", Shelf(pluss::make_note({"g0", "g0", "g0", "g0", "g1", "g1", "g1", "g1"}))},
      {"region", Shelf(pluss::make_note({"north", "north", "north", "north", "south", "south", "south", "south"}))},
      {"t", Shelf(pluss::make_series({0.0, 1.0, 2.0, 3.0, 0.0, 1.0, 2.0, 3.0}, f32))},
      {"position", Shelf(pluss::make_series({0.0, 0.33, 0.67, 1.0, 0.0, 0.33, 0.67, 1.0}, f32))},
      {"y", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0}, f32))},
  });

  data::TimeSeriesDataSetOptions options{};
  options.time_idx = "t";
  options.group_ids = {"group"};
  options.target = "y";
  options.variables = {
      {"region", data::VariableKind::StaticCategorical},
      {"position", data::VariableKind::KnownContinuous},
  };
  options.encoder_length = 2;
  options.decoder_length = 1;
  options.cfg = f32;

  const auto dataset = data::TimeSeriesDataSet::from_dataframe(df, options);
  std::cout << "size() = " << dataset.size() << "\n";
  std::cout << "batch().static_size = " << dataset.batch().static_size << "\n";
  std::cout << "batch().encoder_size = " << dataset.batch().encoder_size << "\n";
  std::cout << "batch().decoder_size = " << dataset.batch().decoder_size << "\n";
  std::cout << "static_categoricals[0].cardinality = " << dataset.batch().static_categoricals[0].cardinality << "\n";

  return 0;
}
```

Output

```text
size() = 4
batch().static_size = 1
batch().encoder_size = 1
batch().decoder_size = 1
static_categoricals[0].cardinality = 3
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
      {"group", Shelf(pluss::make_note({"g0", "g0", "g0", "g0", "g1", "g1", "g1", "g1"}))},
      {"region", Shelf(pluss::make_note({"north", "north", "north", "north", "south", "south", "south", "south"}))},
      {"t", Shelf(pluss::make_series({0.0, 1.0, 2.0, 3.0, 0.0, 1.0, 2.0, 3.0}, f32))},
      {"y", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0}, f32))},
  });

  data::TimeSeriesDataSetOptions options{};
  options.time_idx = "t";
  options.group_ids = {"group"};
  options.target = "y";
  options.variables = {{"region", data::VariableKind::StaticCategorical}};
  options.encoder_length = 2;
  options.decoder_length = 1;
  options.cfg = f32;

  const auto train = data::TimeSeriesDataSet::from_dataframe(train_df, options);

  // "east" was never seen during training.
  const DataFrame holdout_df({
      {"group", Shelf(pluss::make_note({"g2", "g2", "g2", "g2"}))},
      {"region", Shelf(pluss::make_note({"east", "east", "east", "east"}))},
      {"t", Shelf(pluss::make_series({0.0, 1.0, 2.0, 3.0}, f32))},
      {"y", Shelf(pluss::make_series({9.0, 10.0, 11.0, 12.0}, f32))},
  });

  const auto holdout = data::TimeSeriesDataSet::from_dataframe(holdout_df, options, train);

  const auto unknown_code = static_cast<double>(train.vocabularies().front().categories.size() - 1);
  const auto encoded = holdout.batch()
                            .static_inputs.to(pluss::pCPU, ScalarType::Float64)
                            .reshape({holdout.size()})
                            .to_vec<double>();
  std::cout << "unknown_code = " << unknown_code << "\n";
  std::cout << "\"east\" encodes as = " << encoded[0] << "\n";

  return 0;
}
```

Output

```text
unknown_code = 2
"east" encodes as = 2
```

### Example 3

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>
#include <pluss/mic.h>

#include <iostream>
#include <string>
#include <vector>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;
  using pluss::ScalarType;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;

  const auto f32 = pluss::Config{}.with_dtype(ScalarType::Float32).with_platform(pluss::pCPU);

  // "gapped": t=0..3 then a gap to t=8..9 -- two runs of length 4 and 2.
  // "clean":  t=0..5, one contiguous run of length 6.
  // window_length = encoder_length + decoder_length = 2 + 1 = 3.
  std::vector<std::string> group_col{};
  std::vector<float> t_col{};
  std::vector<float> y_col{};
  const auto push = [&](const std::string& group, double t) {
    group_col.push_back(group);
    t_col.push_back(static_cast<float>(t));
    y_col.push_back(static_cast<float>(t));
  };
  for (double t = 0; t <= 3; ++t) push("gapped", t);
  for (double t = 8; t <= 9; ++t) push("gapped", t);
  for (double t = 0; t <= 5; ++t) push("clean", t);

  const DataFrame df({
      {"group", Shelf(pluss::make_note(group_col))},
      {"t", Shelf(pluss::make_series(t_col, {static_cast<std::int64_t>(t_col.size())}, f32))},
      {"y", Shelf(pluss::make_series(y_col, {static_cast<std::int64_t>(y_col.size())}, f32))},
  });

  data::TimeSeriesDataSetOptions options{};
  options.time_idx = "t";
  options.group_ids = {"group"};
  options.target = "y";
  options.encoder_length = 2;
  options.decoder_length = 1;
  options.cfg = f32;

  const auto dataset = data::TimeSeriesDataSet::from_dataframe(df, options);
  // "gapped": run of 4 (>=3, 2 windows) + run of 2 (<3, 0 windows) = 2.
  // "clean": run of 6 (>=3, 4 windows).
  // total = 6.
  std::cout << "size() = " << dataset.size() << "\n";

  return 0;
}
```

Output

```text
size() = 6
```

## See Also

- [`TimeSeriesDataSetOptions`](../TimeSeriesDataSetOptions.md) --
  every field this reads.
- [`DataSet::from_frame`](../DataSet/from_frame.md) -- what this
  delegates to internally.
- [`from_series`](from_series.md) -- the alternative constructor for
  data the caller has already windowed by hand.
- [`CategoricalVocabulary`](../CategoricalVocabulary.md) -- what the
  three-argument overload reuses.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="data.html">
    <span class="label">Previous</span>
    <span class="title">data</span>
  </a>
  <a class="next-link" href="from_series.html">
    <span class="label">Next</span>
    <span class="title">from_series</span>
  </a>
</div>
<!-- apiref:nav:end -->
