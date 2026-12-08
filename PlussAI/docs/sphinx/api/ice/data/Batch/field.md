<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bfb6ba81c9e6 -->
# `pluss::ai::ice::data::Batch::field`

[Back to `pluss::ai::ice::data::Batch`](../Batch.md)

## Signature

```cpp
[[nodiscard]] const pluss::Series& pluss::ai::ice::data::Batch::field(std::string_view name) const;
[[nodiscard]] pluss::Series& pluss::ai::ice::data::Batch::field(std::string_view name);
```

## What It Does

Returns the `Series` stored under `name`. The non-`const` overload
returns a mutable reference -- assigning through it replaces the
field's value in place, without going through [`set`](set.md) (though
`set` is still required to *create* the field the first time; `field`
never creates one).

## Parameters

`std::string_view name`
: The field to look up -- `"features"`, `"static_inputs"`,
  `"encoder_inputs"`, `"decoder_inputs"`, or any name a hand-built
  batch used with [`set`](set.md).

## Returns

`const Series&` / `Series&` -- a reference into this batch's own
storage.

## Errors

Throws if no field named `name` exists.

## Practical Examples

Three examples: a `const` read, the non-`const` overload mutating a
field in place, and the missing-field error.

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
  const pluss::Series& features = dataset.batch().field(data::field_names::features);
  std::cout << "features:\n" << features << "\n";

  return 0;
}
```

Output

```text
features:
pluss::Series(shape=[4,2], strides=[2,1], dtype=float32, platform=cpu, numel=8, contiguous=true)
data=[[0, 10],
  [1, 7],
  [0, 13],
  [1, 9]]
```

### Example 2

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;

  data::Batch batch(data::Layout::CrossSection);
  batch.set("x", pluss::make_series({1.0f, 2.0f, 3.0f}, {3}));

  batch.field("x") = batch.field("x").mul(2.0F);
  std::cout << "field(\"x\") after *2:\n" << batch.field("x") << "\n";

  return 0;
}
```

Output

```text
field("x") after *2:
pluss::Series(shape=[3], strides=[1], dtype=float32, platform=cpu, numel=3, contiguous=true)
data=[2, 4, 6]
```

### Example 3

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;

  data::Batch batch(data::Layout::CrossSection);

  bool threw = false;
  try {
    const pluss::Series& missing = batch.field("missing");
    static_cast<void>(missing);
  } catch (const std::exception&) {
    threw = true;
  }
  std::cout << "field(\"missing\") threw: " << threw << "\n";

  return 0;
}
```

Output

```text
field("missing") threw: 1
```

## See Also

- [`has`](has.md) -- check existence first, to avoid the throw.
- [`set`](set.md) -- the only way a field is created.
- [`fields`](fields.md) -- every field, without needing a name.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="feature_width.html">
    <span class="label">Previous</span>
    <span class="title">feature_width</span>
  </a>
  <a class="next-link" href="fields.html">
    <span class="label">Next</span>
    <span class="title">fields</span>
  </a>
</div>
<!-- apiref:nav:end -->
