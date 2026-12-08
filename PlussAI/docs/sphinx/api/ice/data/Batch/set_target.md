<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8921a2c8f8a2 -->
# `pluss::ai::ice::data::Batch::set_target`

[Back to `pluss::ai::ice::data::Batch`](../Batch.md)

## Signature

```cpp
void pluss::ai::ice::data::Batch::set_target(pluss::Series target) noexcept;
```

## What It Does

Sets the batch's target/label `Series`, read back by
[`target`](target.md). Kept deliberately separate from the named field
list [`set`](set.md)/[`field`](field.md) manage -- a batch has at most
one target, never a named collection of them.
[`DataSet::from_frame`](../DataSet/from_frame.md) calls this once, from
the `DataSpec::target` column; an inference-only batch (no label
available) simply never calls it, leaving [`target`](target.md)
undefined.

## Parameters

`Series target`
: The target/label tensor. Passing an undefined `Series` is valid --
  it simply leaves [`target`](target.md) undefined too.

## Returns

`void`.

## Errors

None -- `noexcept`.

## Practical Examples

Three examples: undefined before any call, defined after, and calling
it again overwrites rather than accumulating.

### Example 1

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;

  data::Batch batch(data::Layout::CrossSection);
  std::cout << "target().defined() before = " << batch.target().defined() << "\n";

  batch.set_target(pluss::make_series({9.0f, 8.0f}, {2}));
  std::cout << "target().defined() after  = " << batch.target().defined() << "\n";

  return 0;
}
```

Output

```text
target().defined() before = 0
target().defined() after  = 1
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
  batch.set_target(pluss::make_series({9.0f, 8.0f}, {2}));
  std::cout << "target():\n" << batch.target() << "\n";

  return 0;
}
```

Output

```text
target():
pluss::Series(shape=[2], strides=[1], dtype=float32, platform=cpu, numel=2, contiguous=true)
data=[9, 8]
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
  batch.set_target(pluss::make_series({9.0f, 8.0f}, {2}));
  batch.set_target(pluss::make_series({1.0f, 2.0f, 3.0f}, {3}));
  std::cout << "target():\n" << batch.target() << "\n";

  return 0;
}
```

Output

```text
target():
pluss::Series(shape=[3], strides=[1], dtype=float32, platform=cpu, numel=3, contiguous=true)
data=[1, 2, 3]
```

## See Also

- [`target`](target.md) -- the reader for what this sets.
- [`set`](set.md) -- the parallel setter for named fields, kept
  separate from the target.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="set.html">
    <span class="label">Previous</span>
    <span class="title">set</span>
  </a>
  <a class="next-link" href="size.html">
    <span class="label">Next</span>
    <span class="title">size</span>
  </a>
</div>
<!-- apiref:nav:end -->
