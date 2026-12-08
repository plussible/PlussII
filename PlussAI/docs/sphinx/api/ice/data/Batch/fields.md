<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c8245c337e12 -->
# `pluss::ai::ice::data::Batch::fields`

[Back to `pluss::ai::ice::data::Batch`](../Batch.md)

## Signature

```cpp
[[nodiscard]] const std::vector<pluss::ai::ice::data::BatchField>& pluss::ai::ice::data::Batch::fields() const noexcept;
```

## What It Does

Returns every field [`set`](set.md) on this batch, in the order they
were added -- the one way to discover field names without already
knowing them, since [`field`](field.md)/[`categoricals`](categoricals.md)
both require naming the field up front. Each `BatchField` holds its own
`name`, `values` (the same `Series` [`field`](field.md) returns), and
`categoricals` (the same list [`categoricals`](categoricals.md)
returns) together, for iterating over a whole batch generically.

## Parameters

None.

## Returns

`const std::vector<BatchField>&` -- empty on a freshly constructed
batch before any [`set`](set.md) call.

## Errors

None.

## Practical Examples

Three examples: field order on a hand-built batch, the single
`"features"` field a `CrossSection` batch always has, and which
subset of `"static_inputs"`/`"encoder_inputs"`/`"decoder_inputs"` a
`Panel`/`TimeSeries` batch actually ends up with, driven entirely by
which roles were present in the spec.

### Example 1

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;

  data::Batch batch(data::Layout::CrossSection);
  batch.set("a", pluss::make_series({1.0f}, {1}));
  batch.set("b", pluss::make_series({2.0f}, {1}));

  std::cout << "fields().size() = " << batch.fields().size() << "\n";
  for (const auto& field : batch.fields()) {
    std::cout << "  \"" << field.name << "\"\n";
  }

  return 0;
}
```

Output

```text
fields().size() = 2
  "a"
  "b"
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
  std::cout << "fields().size() = " << dataset.batch().fields().size() << "\n";
  std::cout << "fields()[0].name = " << dataset.batch().fields()[0].name << "\n";

  return 0;
}
```

Output

```text
fields().size() = 1
fields()[0].name = features
```

### Example 3

Only a `StaticCategorical`-role field was specified -- no `Known*`/
`Observed*` field means `"encoder_inputs"`/`"decoder_inputs"` are
never set; `"encoder_target"` is unconditional.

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
  std::cout << "fields().size() = " << dataset.batch().fields().size() << "\n";
  for (const auto& field : dataset.batch().fields()) {
    std::cout << "  \"" << field.name << "\"\n";
  }

  return 0;
}
```

Output

```text
fields().size() = 2
  "static_inputs"
  "encoder_target"
```

## See Also

- [`BatchField`](../Batch.md) -- the element type (plain `name`/
  `values`/`categoricals` aggregate).
- [`field`](field.md) / [`categoricals`](categoricals.md) -- the
  by-name accessors for one entry at a time.
- [`FieldSpec::role`](../FieldSpec.md) -- what determines which fields
  a `Panel`/`TimeSeries` batch ends up with.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="field.html">
    <span class="label">Previous</span>
    <span class="title">field</span>
  </a>
  <a class="next-link" href="has.html">
    <span class="label">Next</span>
    <span class="title">has</span>
  </a>
</div>
<!-- apiref:nav:end -->
