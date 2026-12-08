# `pluss::ai::ice::data::CategoricalVocabulary`

A fitted variable-name-to-category-strings mapping, including a
trailing unknown-category slot -- returned by
[`DataSet::vocabularies()`](DataSet/vocabularies.md)/
[`TimeSeriesDataSet::vocabularies()`](TimeSeriesDataSet/vocabularies.md),
never hand-constructed. One of these is fitted the first time a
`*Categorical`-role [`FieldSpec`](FieldSpec.md) is seen; pass the
`DataSet`/`TimeSeriesDataSet` that fitted it as the `vocabularies_from`
argument to a later `from_frame`/`from_dataframe` call to reuse it
exactly, rather than re-fitting a possibly-different vocabulary from a
holdout frame's own category values.

## Signature

```cpp
pluss::ai::ice::data::CategoricalVocabulary::CategoricalVocabulary() = default;
```

A plain aggregate -- `variable_name` and `categories` are both empty by
default.

## State

### `variable_name`

`std::string variable_name = {}`
: The [`FieldSpec::name`](FieldSpec.md) this vocabulary was fitted for.

### `categories`

`std::vector<std::string> categories = {}`
: Every distinct value seen while fitting, in first-seen order, plus
  one final, reserved `"__unknown__"` entry appended after fitting --
  every vocabulary has at least this one entry, even if nothing was
  ever categorical. A value's position in this list is its own
  category *code*; the reserved last entry's position
  (`categories.size() - 1`) is what any value unseen during fitting
  encodes to on reuse.

## Methods

None -- `CategoricalVocabulary` is a plain read-only result value; see
`## State` above.

## Practical Examples

Three examples: the trailing unknown-category slot after fitting,
reusing a fitted vocabulary against a holdout frame with a never-seen
value, and the same shape returned by
[`TimeSeriesDataSet::vocabularies`](TimeSeriesDataSet/vocabularies.md).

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
  const auto& vocab = dataset.vocabularies().front();
  std::cout << "variable_name = " << vocab.variable_name << "\n";
  std::cout << "categories.size() = " << vocab.categories.size() << "\n";
  for (const auto& category : vocab.categories) {
    std::cout << "  \"" << category << "\"\n";
  }

  return 0;
}
```

Output

```text
variable_name = city
categories.size() = 3
  "Accra"
  "Tema"
  "__unknown__"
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
  // Reusing train's own fitted vocabulary -- "Kumasi" was never seen
  // during fitting, so it encodes as the reserved unknown code (2).
  const auto holdout = data::DataSet::from_frame(holdout_df, spec, train);

  const auto encoded = holdout.batch()
                            .field(data::field_names::features)
                            .narrow_copy(1, 0, 1)
                            .to(pluss::pCPU, ScalarType::Float64)
                            .reshape({holdout.size()})
                            .to_vec<double>();
  std::cout << "\"Kumasi\" encodes as = " << encoded[0] << "\n";
  std::cout << "\"Accra\" encodes as = " << encoded[1] << "\n";

  return 0;
}
```

Output

```text
"Kumasi" encodes as = 2
"Accra" encodes as = 0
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
  const auto& vocab = dataset.vocabularies().front();
  std::cout << "variable_name = " << vocab.variable_name << "\n";
  std::cout << "categories.size() = " << vocab.categories.size() << "\n";

  return 0;
}
```

Output

```text
variable_name = region
categories.size() = 3
```

## Changelog

- **0.1** -- `CategoricalVocabulary`: `variable_name`/`categories`,
  including the reserved trailing unknown-category entry.

## See Also

- [`DataSet::vocabularies`](DataSet/vocabularies.md) /
  [`TimeSeriesDataSet::vocabularies`](TimeSeriesDataSet/vocabularies.md)
  -- what returns these.
- [`CategoricalVariable::cardinality`](CategoricalVariable.md) --
  `categories.size()`, read back off the materialized batch.
- [`DataSet::from_frame`](DataSet/from_frame.md) -- the
  `vocabularies_from` parameter that reuses one of these.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->
