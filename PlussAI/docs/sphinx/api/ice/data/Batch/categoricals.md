<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4a7837ec91eb -->
# `pluss::ai::ice::data::Batch::categoricals`

[Back to `pluss::ai::ice::data::Batch`](../Batch.md)

## Signature

```cpp
[[nodiscard]] const std::vector<pluss::ai::ice::data::CategoricalVariable>&
pluss::ai::ice::data::Batch::categoricals(std::string_view name) const;
```

## What It Does

Returns which variable slots within field `name`'s own last axis are
categorical, and each one's cardinality -- the piled-together
companion to [`field`](field.md): the field itself is one dense
tensor, and `categoricals` is the metadata saying which columns of its
last axis need an embedding lookup rather than being read as a plain
continuous value.

## Parameters

`std::string_view name`
: The field to look up -- same name [`field`](field.md) would take.

## Returns

`const std::vector<CategoricalVariable>&` -- empty if `name`'s field
has no categorical columns at all.

## Errors

Throws if no field named `name` exists -- same contract as
[`field`](field.md).

## Practical Examples

Three examples: empty for a field set by hand with no categoricals
argument, a `CrossSection` `"features"` field with one categorical
column among several, and reading cardinality back to size an
embedding table.

### Example 1

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;

  data::Batch batch(data::Layout::CrossSection);
  batch.set("x", pluss::make_series({1.0f, 2.0f, 3.0f}, {3}));
  std::cout << "categoricals(\"x\").empty() = " << batch.categoricals("x").empty() << "\n";

  return 0;
}
```

Output

```text
categoricals("x").empty() = 1
```

### Example 2

`"city"` is slot `0` within `"features"` (it comes first in
`DataSpec::fields`), with cardinality `3` -- two real cities plus the
reserved unknown slot.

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
  const auto cats = dataset.batch().categoricals(data::field_names::features);
  std::cout << "categoricals.size() = " << cats.size() << "\n";
  std::cout << "variable_index = " << cats[0].variable_index << ", cardinality = " << cats[0].cardinality << "\n";

  return 0;
}
```

Output

```text
categoricals.size() = 1
variable_index = 0, cardinality = 3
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
  for (const auto& entry : dataset.batch().categoricals(data::field_names::features)) {
    std::cout << "embedding table for slot " << entry.variable_index
               << " needs " << entry.cardinality << " rows\n";
  }

  return 0;
}
```

Output

```text
embedding table for slot 0 needs 3 rows
```

## See Also

- [`CategoricalVariable`](../CategoricalVariable.md) -- the element
  type of the returned list.
- [`field`](field.md) -- the dense tensor this metadata describes.
- [`CategoricalVocabulary`](../CategoricalVocabulary.md) -- what
  `cardinality` is derived from.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="Introduction.html">
    <span class="label">Previous</span>
    <span class="title">Introduction</span>
  </a>
  <a class="next-link" href="feature_width.html">
    <span class="label">Next</span>
    <span class="title">feature_width</span>
  </a>
</div>
<!-- apiref:nav:end -->
