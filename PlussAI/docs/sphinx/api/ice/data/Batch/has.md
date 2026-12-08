<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c0f73fbd9f2a -->
# `pluss::ai::ice::data::Batch::has`

[Back to `pluss::ai::ice::data::Batch`](../Batch.md)

## Signature

```cpp
[[nodiscard]] bool pluss::ai::ice::data::Batch::has(std::string_view name) const noexcept;
```

## What It Does

Reports whether a field named `name` has been [`set`](set.md) on this
batch. On a `DataSet::from_frame`-materialized batch, which fields
exist depends entirely on which [`FieldSpec::role`](../FieldSpec.md)s
were present in the spec -- a `CrossSection` batch always has
`"features"`; a `Panel`/`TimeSeries` batch only has `"decoder_inputs"`
(for example) if at least one `Known*`-role field was specified (see
Example 3).

## Parameters

`std::string_view name`
: The field name to check.

## Returns

`bool`.

## Errors

None.

## Practical Examples

Three examples: `false` before a field is set and `true` after on a
hand-built batch, `"features"` always present on a `CrossSection`
batch, and `"decoder_inputs"` absent when no `Known*`-role field was
specified.

### Example 1

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;

  data::Batch batch(data::Layout::CrossSection);
  std::cout << "has(\"x\") before set: " << batch.has("x") << "\n";

  batch.set("x", pluss::make_series({1.0f, 2.0f, 3.0f}, {3}));
  std::cout << "has(\"x\") after set:  " << batch.has("x") << "\n";

  return 0;
}
```

Output

```text
has("x") before set: 0
has("x") after set:  1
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
  std::cout << "has(\"features\") = " << dataset.batch().has(data::field_names::features) << "\n";

  return 0;
}
```

Output

```text
has("features") = 1
```

### Example 3

With only a `StaticCategorical`-role field in the spec, no `Known*`
field was specified -- `"decoder_inputs"` is never set.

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

  data::DataSpec spec{};
  spec.layout = data::Layout::TimeSeries;
  spec.time_key = "t";
  spec.group_keys = {"group"};
  spec.target = "y";
  spec.fields = {{"region", data::Role::StaticCategorical}};
  spec.window = {.lookback = 2, .horizon = 1};
  spec.cfg = f32;

  const auto dataset = data::DataSet::from_frame(df, spec);
  std::cout << "has(\"decoder_inputs\") = " << dataset.batch().has("decoder_inputs") << "\n";

  return 0;
}
```

Output

```text
has("decoder_inputs") = 0
```

## See Also

- [`set`](set.md) -- the only way a field starts existing.
- [`fields`](fields.md) -- every currently-set field, by name.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fields.html">
    <span class="label">Previous</span>
    <span class="title">fields</span>
  </a>
  <a class="next-link" href="layout.html">
    <span class="label">Next</span>
    <span class="title">layout</span>
  </a>
</div>
<!-- apiref:nav:end -->
