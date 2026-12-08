<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 400c53617988 -->
# `pluss::ai::ice::data::DataSet::vocabularies`

[Back to `pluss::ai::ice::data::DataSet`](../DataSet.md)

## Signature

```cpp
[[nodiscard]] const std::vector<pluss::ai::ice::data::CategoricalVocabulary>&
pluss::ai::ice::data::DataSet::vocabularies() const noexcept;
```

## What It Does

Returns every [`CategoricalVocabulary`](../CategoricalVocabulary.md)
fitted while building this `DataSet` -- one per `*Categorical`-role
[`FieldSpec`](../FieldSpec.md) in the
[`from_frame`](from_frame.md) call that built it, or whatever was
passed to [`from_batch`](from_batch.md)'s own `vocabularies` parameter.
Pass this `DataSet` itself as the `vocabularies_from` argument to a
later [`from_frame`](from_frame.md) call to reuse these exactly,
against a holdout/validation frame.

## Parameters

None.

## Returns

`const std::vector<CategoricalVocabulary>&` -- empty if no
`*Categorical`-role field was fitted (or none was passed to
[`from_batch`](from_batch.md)).

## Errors

None.

## Practical Examples

Three examples: one fitted vocabulary from a single categorical field,
empty when the spec has none, and this exact `DataSet` reused as a
later `from_frame` call's `vocabularies_from` argument.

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
  std::cout << "vocabularies().size() = " << dataset.vocabularies().size() << "\n";
  std::cout << "vocabularies().front().variable_name = " << dataset.vocabularies().front().variable_name << "\n";

  return 0;
}
```

Output

```text
vocabularies().size() = 1
vocabularies().front().variable_name = city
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
  const DataFrame df({
      {"sales", Shelf(pluss::make_series({10.0, 7.0, 13.0, 9.0}, f32))},
      {"label", Shelf(pluss::make_series({1.0, 0.0, 1.0, 0.0}, f32))},
  });
  data::DataSpec spec{};
  spec.layout = data::Layout::CrossSection;
  spec.target = "label";
  spec.fields = {{"sales", data::Role::FeatureContinuous}};
  spec.cfg = f32;

  const auto dataset = data::DataSet::from_frame(df, spec);
  std::cout << "vocabularies().empty() = " << dataset.vocabularies().empty() << "\n";

  return 0;
}
```

Output

```text
vocabularies().empty() = 1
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
  std::cout << "holdout.vocabularies()[0].categories == train's: "
             << (holdout.vocabularies()[0].categories == train.vocabularies()[0].categories) << "\n";

  return 0;
}
```

Output

```text
holdout.vocabularies()[0].categories == train's: 1
```

## See Also

- [`CategoricalVocabulary`](../CategoricalVocabulary.md) -- the
  element type.
- [`from_frame`](from_frame.md) -- the `vocabularies_from` parameter
  this feeds.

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
