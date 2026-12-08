<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a7047f2a319b -->
# `pluss::ai::ice::data::Batch::set`

[Back to `pluss::ai::ice::data::Batch`](../Batch.md)

## Signature

```cpp
void pluss::ai::ice::data::Batch::set(
    std::string name, pluss::Series values, std::vector<pluss::ai::ice::data::CategoricalVariable> categoricals = {});
```

## What It Does

Creates a new field named `name` holding `values` (and `categoricals`,
if any slots within `values`' own last axis are categorical), or
overwrites an existing field of the same name in place. The only way a
field starts existing -- [`field`](field.md)/[`categoricals`](categoricals.md)
never create one, only read an already-`set` one.
[`DataSet::from_frame`](../DataSet/from_frame.md) calls this once per
materialized field (`"features"`, or `"static_inputs"`/
`"encoder_inputs"`/`"decoder_inputs"` for a windowed layout); a
hand-built batch (what [`TensorSource`](../../source/TensorSource.md)'s
own `do_transfer_batch` constructs) calls it directly.

## Parameters

`std::string name`
: The field's name. An existing field of the same name is overwritten,
  including its `categoricals`.

`Series values`
: The field's own tensor.

`std::vector<CategoricalVariable> categoricals`
: Which slots within `values`' own last axis are categorical, and each
  one's cardinality. Empty by default -- a purely continuous field
  needs nothing here.

## Returns

`void`.

## Errors

None.

## Practical Examples

Three examples: creating a new field, overwriting an existing field of
the same name, and setting one with real categorical metadata attached.

### Example 1

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;

  data::Batch batch(data::Layout::CrossSection);
  std::cout << "has(\"x\") before = " << batch.has("x") << "\n";

  batch.set("x", pluss::make_series({1.0f, 2.0f, 3.0f}, {3}));
  std::cout << "has(\"x\") after  = " << batch.has("x") << "\n";

  return 0;
}
```

Output

```text
has("x") before = 0
has("x") after  = 1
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
  std::cout << "before overwrite: " << batch.field("x") << "\n";

  batch.set("x", pluss::make_series({9.0f, 8.0f, 7.0f}, {3}));
  std::cout << "after overwrite:  " << batch.field("x") << "\n";
  std::cout << "fields().size() = " << batch.fields().size() << "\n";

  return 0;
}
```

Output

```text
before overwrite: pluss::Series(shape=[3], strides=[1], dtype=float32, platform=cpu, numel=3, contiguous=true)
data=[1, 2, 3]
after overwrite:  pluss::Series(shape=[3], strides=[1], dtype=float32, platform=cpu, numel=3, contiguous=true)
data=[9, 8, 7]
fields().size() = 1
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
  // A two-column field, "city" (slot 0, categorical) and "sales" (slot 1).
  batch.set(
      "features",
      pluss::make_series({0.0f, 10.0f, 1.0f, 7.0f}, {2, 2}),
      {data::CategoricalVariable{.variable_index = 0, .cardinality = 3}});

  const auto cats = batch.categoricals("features");
  std::cout << "cats.size() = " << cats.size() << "\n";
  std::cout << "variable_index = " << cats[0].variable_index << ", cardinality = " << cats[0].cardinality << "\n";

  return 0;
}
```

Output

```text
cats.size() = 1
variable_index = 0, cardinality = 3
```

## See Also

- [`field`](field.md) / [`categoricals`](categoricals.md) -- the
  by-name readers for what this sets.
- [`set_target`](set_target.md) -- the parallel setter for the target,
  kept separate from the named field list.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="layout.html">
    <span class="label">Previous</span>
    <span class="title">layout</span>
  </a>
  <a class="next-link" href="set_target.html">
    <span class="label">Next</span>
    <span class="title">set_target</span>
  </a>
</div>
<!-- apiref:nav:end -->
