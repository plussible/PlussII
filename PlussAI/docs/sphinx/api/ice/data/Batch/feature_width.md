<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 936076ae5ea5 -->
# `pluss::ai::ice::data::Batch::feature_width`

[Back to `pluss::ai::ice::data::Batch`](../Batch.md)

## Signature

```cpp
[[nodiscard]] std::int64_t pluss::ai::ice::data::Batch::feature_width(std::string_view name) const noexcept;
```

## What It Does

Returns field `name`'s own last-axis size -- how many variables are
piled together into it (continuous columns plus categorical slots
combined). Unlike [`field`](field.md)/[`categoricals`](categoricals.md),
this is `noexcept` and never throws: a missing field, or one whose
`Series` is undefined or has no axes at all, simply reads as `0`.

## Parameters

`std::string_view name`
: The field to measure.

## Returns

`std::int64_t` -- `0` for a missing or empty field; otherwise the
field's own last dimension size.

## Errors

None.

## Practical Examples

Three examples: the real width of a `CrossSection` `"features"` field
(one categorical plus one continuous column), `0` for a name that was
never set, and a hand-built batch's own field width matching its last
axis directly.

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
  std::cout << "feature_width(\"features\") = " << dataset.batch().feature_width(data::field_names::features) << "\n";

  return 0;
}
```

Output

```text
feature_width("features") = 2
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
  std::cout << "feature_width(\"missing\") = " << dataset.batch().feature_width("missing") << "\n";

  return 0;
}
```

Output

```text
feature_width("missing") = 0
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
  batch.set("x", pluss::make_series({1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f}, {3, 2}));
  std::cout << "feature_width(\"x\") = " << batch.feature_width("x") << "\n";

  return 0;
}
```

Output

```text
feature_width("x") = 2
```

## See Also

- [`field`](field.md) -- the dense tensor this measures, which throws
  on a missing name (unlike this method).
- [`categoricals`](categoricals.md) -- which of these `feature_width`
  slots are categorical.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="categoricals.html">
    <span class="label">Previous</span>
    <span class="title">categoricals</span>
  </a>
  <a class="next-link" href="field.html">
    <span class="label">Next</span>
    <span class="title">field</span>
  </a>
</div>
<!-- apiref:nav:end -->
