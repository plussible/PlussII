<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8e5bec0b1fa8 -->
# `pluss::ai::ice::data::TimeSeriesDataSet::vocabularies`

[Back to `pluss::ai::ice::data::TimeSeriesDataSet`](../TimeSeriesDataSet.md)

## Signature

```cpp
[[nodiscard]] const std::vector<pluss::ai::ice::data::CategoricalVocabulary>&
pluss::ai::ice::data::TimeSeriesDataSet::vocabularies() const noexcept;
```

## What It Does

Returns this `TimeSeriesDataSet`'s own copy of every fitted
[`CategoricalVocabulary`](../CategoricalVocabulary.md), one per
`*Categorical`-role variable in
[`TimeSeriesDataSetOptions::variables`](../TimeSeriesDataSetOptions.md).
Populated at construction from [`data().vocabularies()`](data.md) --
identical content, kept as its own copy on `TimeSeriesDataSet` for
convenient access without going through [`data()`](data.md). For the
three-argument [`from_dataframe`](from_dataframe.md) overload (reusing
a training set's vocabularies against a holdout frame), this reports
the *reused* vocabulary's content, not a freshly-fit one.

## Parameters

None.

## Returns

`const std::vector<CategoricalVocabulary>&` -- empty if
`variables`/the `TimeSeriesBatch` passed to
[`from_series`](from_series.md) named no categorical variable at all.

## Errors

None.

## Practical Examples

Three examples: the single fitted vocabulary for one static
categorical variable, a holdout set built via the vocabulary-reuse
overload reporting the identical category count as its training set,
and an all-continuous fit reporting no vocabularies at all.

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

  const auto dataset = data::TimeSeriesDataSet::from_dataframe(df, options);
  std::cout << "vocabularies().size() = " << dataset.vocabularies().size() << "\n";
  std::cout << "vocabularies().front().variable_name = " << dataset.vocabularies().front().variable_name << "\n";
  std::cout << "vocabularies().front().categories.size() = " << dataset.vocabularies().front().categories.size()
            << "\n";

  return 0;
}
```

Output

```text
vocabularies().size() = 1
vocabularies().front().variable_name = region
vocabularies().front().categories.size() = 3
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

  const DataFrame holdout_df({
      {"group", Shelf(pluss::make_note({"g2", "g2", "g2", "g2"}))},
      {"region", Shelf(pluss::make_note({"north", "north", "north", "north"}))},
      {"t", Shelf(pluss::make_series({0.0, 1.0, 2.0, 3.0}, f32))},
      {"y", Shelf(pluss::make_series({9.0, 10.0, 11.0, 12.0}, f32))},
  });
  const auto holdout = data::TimeSeriesDataSet::from_dataframe(holdout_df, options, train);

  std::cout << "holdout reused categories.size() == train's: "
            << (holdout.vocabularies().front().categories.size() == train.vocabularies().front().categories.size())
            << "\n";

  return 0;
}
```

Output

```text
holdout reused categories.size() == train's: 1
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
  // No categorical variables at all -- nothing to fit a vocabulary for.
  const DataFrame df({
      {"group", Shelf(pluss::make_note({"g0", "g0", "g0", "g0"}))},
      {"t", Shelf(pluss::make_series({0.0, 1.0, 2.0, 3.0}, f32))},
      {"y", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}, f32))},
  });

  data::TimeSeriesDataSetOptions options{};
  options.time_idx = "t";
  options.group_ids = {"group"};
  options.target = "y";
  options.encoder_length = 2;
  options.decoder_length = 1;
  options.cfg = f32;

  const auto dataset = data::TimeSeriesDataSet::from_dataframe(df, options);
  std::cout << "vocabularies().empty() = " << dataset.vocabularies().empty() << "\n";

  return 0;
}
```

Output

```text
vocabularies().empty() = 1
```

## See Also

- [`CategoricalVocabulary`](../CategoricalVocabulary.md) -- the
  element type.
- [`from_dataframe`](from_dataframe.md) -- the three-argument overload
  that reuses another set's vocabularies.
- [`data`](data.md) -- where this is originally populated from.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="source.html">
    <span class="label">Previous</span>
    <span class="title">source</span>
  </a>
</div>
<!-- apiref:nav:end -->
