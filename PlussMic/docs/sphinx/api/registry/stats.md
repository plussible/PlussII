<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c1acb1e013f0 -->

# Registry::stats

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::stats(std::string_view field, std::string_view stat_type) const
```

## What It Does

Computes one summary number for a track of text: its mean, shortest or longest length, the number of states, or the number of distinct words.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The track of text. |
| `stat_type` | `mean` (or `avg`), `min`, `max`, `count`, `vocab` (or `vocab_size`). |

## Returns

A new `Registry` with a `stat` track (the name of the statistic) and a `value` track.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The mean length of a state in characters.

<!-- example: scribble/reference/registry/stats_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"text", Slot(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Slot(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  std::cout << data.stats("text", "mean") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
stat  | Note   | 1      | [mean]
value | Series | 1      | [12.66666667]
========================================================================================================================
```
<!-- /example -->

### Example 2

`min` and `max` give the shortest and longest state.

<!-- example: scribble/reference/registry/stats_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"text", Slot(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Slot(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  std::cout << data.stats("text", "min") << "\n";std::cout << data.stats("text", "max") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
stat  | Note   | 1      | [min]
value | Series | 1      | [11]
========================================================================================================================

========================================================================================================================
scribble::Registry  tracks=2
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
stat  | Note   | 1      | [max]
value | Series | 1      | [14]
========================================================================================================================
```
<!-- /example -->

### Example 3

`count` is the number of states.

<!-- example: scribble/reference/registry/stats_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"text", Slot(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Slot(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  std::cout << data.stats("text", "count") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
stat  | Note   | 1      | [count]
value | Series | 1      | [3]
========================================================================================================================
```
<!-- /example -->

### Example 4

`vocab` is the number of distinct words over all states.

<!-- example: scribble/reference/registry/stats_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"text", Slot(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Slot(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  std::cout << data.stats("text", "vocab") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
stat  | Note   | 1      | [vocab]
value | Series | 1      | [5]
========================================================================================================================
```
<!-- /example -->

### Example 5

`avg` and `vocab_size` are other names for `mean` and `vocab`.

<!-- example: scribble/reference/registry/stats_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"text", Slot(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Slot(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  std::cout << data.stats("text", "avg") << "\n";std::cout << data.stats("text", "vocab_size") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
stat  | Note   | 1      | [avg]
value | Series | 1      | [12.66666667]
========================================================================================================================

========================================================================================================================
scribble::Registry  tracks=2
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
stat  | Note   | 1      | [vocab_size]
value | Series | 1      | [5]
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: the statistic must be one that is known.

<!-- example: scribble/reference/registry/stats_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"text", Slot(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Slot(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  try {
    std::cout << data.stats("text", "median") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "stats: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
stats: Registry::stats: unsupported stat_type 'median'
```
<!-- /example -->

### Example 7

An error: the track must exist.

<!-- example: scribble/reference/registry/stats_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"text", Slot(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Slot(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  try {
    std::cout << data.stats("zzz", "mean") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "stats: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
stats: Registry::stats: unknown track 'zzz'
```
<!-- /example -->

### Example 8

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/stats_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.stats("text", "mean") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "stats: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
stats: Registry::stats: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`featurize`](featurize.md): the same lengths for each state
- [`keywords`](keywords.md): the words

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="stamp.html">
    <span class="label">Previous</span>
    <span class="title">stamp</span>
  </a>
  <a class="next-link" href="std.html">
    <span class="label">Next</span>
    <span class="title">std</span>
  </a>
</div>
