<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d48f042b77b3 -->

# Slot::replace

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::replace(double from, double to) const
pluss::scribble::Slot pluss::scribble::Slot::replace(double from, pluss::null_t to) const
pluss::scribble::Slot pluss::scribble::Slot::replace(pluss::null_t from, double to) const
pluss::scribble::Slot pluss::scribble::Slot::replace(const pluss::Series& from, const pluss::Series& to) const
pluss::scribble::Slot pluss::scribble::Slot::replace(const pluss::Series& from, pluss::null_t to) const
pluss::scribble::Slot pluss::scribble::Slot::replace(pluss::null_t from, const pluss::Series& to) const
pluss::scribble::Slot pluss::scribble::Slot::replace(const pluss::Note& from, const pluss::Note& to) const
pluss::scribble::Slot pluss::scribble::Slot::replace(const pluss::Note& from, pluss::null_t to) const
pluss::scribble::Slot pluss::scribble::Slot::replace(pluss::null_t from, const pluss::Note& to) const
pluss::scribble::Slot pluss::scribble::Slot::replace(const pluss::Timeline& from, const pluss::Timeline& to) const
pluss::scribble::Slot pluss::scribble::Slot::replace(const pluss::Timeline& from, pluss::null_t to) const
pluss::scribble::Slot pluss::scribble::Slot::replace(pluss::null_t from, const pluss::Timeline& to) const
pluss::scribble::Slot pluss::scribble::Slot::replace(const pluss::Duration& from, const pluss::Duration& to) const
pluss::scribble::Slot pluss::scribble::Slot::replace(const pluss::Duration& from, pluss::null_t to) const
pluss::scribble::Slot pluss::scribble::Slot::replace(pluss::null_t from, const pluss::Duration& to) const
pluss::scribble::Slot pluss::scribble::Slot::replace(double from, double to, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::replace(double from, pluss::null_t to, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::replace(pluss::null_t from, double to, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::replace(const pluss::Series& from, const pluss::Series& to, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::replace(const pluss::Series& from, pluss::null_t to, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::replace(pluss::null_t from, const pluss::Series& to, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::replace(const pluss::Note& from, const pluss::Note& to, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::replace(const pluss::Note& from, pluss::null_t to, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::replace(pluss::null_t from, const pluss::Note& to, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::replace(const pluss::Timeline& from, const pluss::Timeline& to, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::replace(const pluss::Timeline& from, pluss::null_t to, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::replace(pluss::null_t from, const pluss::Timeline& to, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::replace(const pluss::Duration& from, const pluss::Duration& to, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::replace(const pluss::Duration& from, pluss::null_t to, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::replace(pluss::null_t from, const pluss::Duration& to, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Replaces every value equal to `from` with `to` and returns the result. Use it to clean a code that stands for something else, such as -999 for "no reading", or to rename a category. The comparison is on whole values: the text "apple" matches "apple" and not "pineapple". A missing position is never equal to a number or text; name it with `pluss::series::null` as `from` to treat the gaps (that is `fillnull`), and as `to` to make matches missing. A NaN `from` matches the NaN values. The forms for text, times, durations and one-number series each need a slot of that kind. A slot that mixes kinds needs a `Policy` that names the cells to search.

## Parameters

| Parameter | Meaning |
|---|---|
| `from` | The value to find: a number, a series that holds one number, a note, a timeline or a duration that holds one value, or `pluss::series::null` for the missing positions. |
| `to` | The value to write in its place, of the same type as `from`, or `pluss::series::null` to make the matches missing. |
| `kinds` | Which cells of a mixed slot are searched: `pluss::scribble::Policy::series_only`, `note_only`, `timeline_only` or `duration_only`. The other cells stay unchanged. |

## Returns

A new `Slot` of the same length and kind.

## Errors

Raises `pluss::Error` when `from` is not the kind the slot holds, when a series, text, time or duration holds more or fewer than one value, and when the slot was declared without a value. It also raises when a slot mixes kinds and no `Policy` names the cells to search.

## Practical Examples

### Example 1

A number becomes another number.

<!-- example: scribble/reference/slot/replace_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 1.0, 3.0}));
  std::cout << data.replace(1.0, 100.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  100
1  2
2  100
3  3
ptype: Series
```
<!-- /example -->

### Example 2

A missing value `to` makes the matches missing.

<!-- example: scribble/reference/slot/replace_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, -999.0, 3.0, -999.0}));
  std::cout << data.replace(-999.0, pluss::series::null).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  NULL
2  3
3  NULL
ptype: Series
```
<!-- /example -->

### Example 3

A missing value `from` is the same as `fillnull`: the gaps get the value.

<!-- example: scribble/reference/slot/replace_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}));
  std::cout << data.replace(pluss::series::null, 0.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  0
2  3
ptype: Series
```
<!-- /example -->

### Example 4

NaN can be named as the value to replace, although it is never equal to itself.

<!-- example: scribble/reference/slot/replace_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Slot(pluss::make_series({1.0, nan, 3.0, nan}));
  std::cout << data.replace(nan, 0.0).tabelize().to_string() << "\n";
  std::cout << data.replace(nan, pluss::series::null).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  0
2  3
3  0
ptype: Series
0  1
1  NULL
2  3
3  NULL
ptype: Series
```
<!-- /example -->

### Example 5

A value that is not there changes nothing, and a missing position is never a match for a number.

<!-- example: scribble/reference/slot/replace_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}));
  std::cout << data.replace(2.0, 9.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  NULL
2  3
ptype: Series
```
<!-- /example -->

### Example 6

Text is replaced by whole values; each of `from` and `to` is a note that holds one text.

<!-- example: scribble/reference/slot/replace_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto words = Slot(pluss::make_note({"apple", "pear", "apple", "fig"}));
  std::cout << words.replace(pluss::make_note({"apple"}), pluss::make_note({"plum"})).tabelize().to_string() << "\n";
  std::cout << words.replace(pluss::make_note({"apple"}), pluss::series::null).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  plum
1  pear
2  plum
3  fig
ptype: Note
0  NULL
1  pear
2  NULL
3  fig
ptype: Note
```
<!-- /example -->

### Example 7

A time is replaced by a time that holds one value.

<!-- example: scribble/reference/slot/replace_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto times = Slot(pluss::make_timeline({"2025-01-01", "2025-02-01", "2025-03-01"}));
  std::cout << times.replace(pluss::make_timeline({"2025-02-01"}), pluss::make_timeline({"1999-01-01"})).tabelize().to_string() << "\n";
  std::cout << times.replace(pluss::make_timeline({"2025-02-01"}), pluss::series::null).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  2025-01-01
1  1999-01-01
2  2025-03-01
ptype: Timeline
0  2025-01-01
1  NULL
2  2025-03-01
ptype: Timeline
```
<!-- /example -->

### Example 8

A duration is replaced by a duration that holds one value.

<!-- example: scribble/reference/slot/replace_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto spans = Slot(pluss::make_duration({"PT1H", "PT2H", "PT1H"}));
  std::cout << spans.replace(pluss::make_duration({"PT1H"}), pluss::make_duration({"PT5H"})).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  PT5H
1  PT2H
2  PT5H
ptype: Duration
```
<!-- /example -->

### Example 9

A series that holds one number works like the number forms, for code that already has its values as series.

<!-- example: scribble/reference/slot/replace_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 1.0}));
  std::cout << data.replace(pluss::make_series(1.0), pluss::make_series(7.0)).tabelize().to_string() << "\n";
  std::cout << data.replace(pluss::make_series(1.0), pluss::series::null).tabelize().to_string() << "\n";
  std::cout << data.replace(pluss::series::null, pluss::make_series(7.0)).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  7
1  2
2  7
ptype: Series
0  NULL
1  2
2  NULL
ptype: Series
0  1
1  2
2  1
ptype: Series
```
<!-- /example -->

### Example 10

An error: the kind of `from` must be the kind the slot holds.

<!-- example: scribble/reference/slot/replace_10.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto words = Slot(pluss::make_note({"apple", "pear"}));
  try {
    std::cout << words.replace(1.0, 2.0).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "replace: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
replace: Slot::replace: every non-null cell must be numeric Series
```
<!-- /example -->

### Example 11

An error: a series, text, time or duration value must hold exactly one value.

<!-- example: scribble/reference/slot/replace_11.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    std::cout << data.replace(pluss::make_series({1.0, 2.0}), pluss::make_series({0.0})).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "replace: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
replace: Slot::replace(Series, Series): from Series must be scalar
```
<!-- /example -->

### Example 12

`Policy::series_only` replaces among the number cells of a mixed slot; the other cells stay as they are.

<!-- example: scribble/reference/slot/replace_12.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "pear", 1.5, "fig"});
  std::cout << mixed.replace(1.5, 9.0, pluss::scribble::Policy::series_only);
  return 0;
}
```

Output

```text
0  9
1  pear
2  9
3  fig
ptype: Mixed (Series, Note)
```
<!-- /example -->

### Example 13

`Policy::note_only` replaces among the text cells of a mixed slot.

<!-- example: scribble/reference/slot/replace_13.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "pear", 9.0, "pear"});
  std::cout << mixed.replace(pluss::make_note({"pear"}), pluss::make_note({"plum"}), pluss::scribble::Policy::note_only);
  return 0;
}
```

Output

```text
0  1.5
1  plum
2  9
3  plum
ptype: Mixed (Series, Note)
```
<!-- /example -->

### Example 14

A mixed slot without a choice of cells is refused.

<!-- example: scribble/reference/slot/replace_14.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "pear", 9.0});
  try {
    std::cout << mixed.replace(1.5, 9.0).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "replace: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
replace: Slot::replace: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

## See Also

- [`fillnull`](fillnull.md): fill the missing positions
- [`fillnan`](fillnan.md): replace NaN values
- [`fillinf`](fillinf.md): replace infinities
- [`ffill`](ffill.md): carry the previous value forward
- [`eq`](eq.md): find the positions equal to a value

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="repeated.html">
    <span class="label">Previous</span>
    <span class="title">repeated</span>
  </a>
  <a class="next-link" href="rfloordiv.html">
    <span class="label">Next</span>
    <span class="title">rfloordiv</span>
  </a>
</div>
