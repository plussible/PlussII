# PlussTils: let with several values and names in format patterns

PlussII adds a little syntax to C++ for the cases where plain C++ is wordy: binding several values in one line,
returning several values from a function, and writing the variables a format pattern prints right inside its braces.
The syntax is off until a file asks for it. A file asks by including one header, `<pluss/tils/niche.h>`. Including
`<pluss/tils.h>` does not turn it on, and a file that includes neither is compiled exactly as written.

## How it works

`pluss` reads a file that includes `<pluss/tils/niche.h>` and writes the ordinary C++ it stands for before it compiles
the file. `pluss run`, `pluss build`, `pluss test` and every target of a `plussmap.toml` do this for you. In a notebook,
the cell that includes the header turns the syntax on for itself and for every cell after it, until the engine
restarts. The header holds the support code the translated text relies on, and whatever syntax PlussII adds later joins
it, so one include says that you want the extra syntax.

A build that does not go through `pluss` compiles the text as written, and the extra syntax is then a compile error.
Files that include `<pluss/tils/niche.h>` belong to projects built with `pluss`.

| You write | You get |
|---|---|
| `let a, b = x, y;` | two names bound at once, each one kept constant |
| `let a, _, c = f();` | the results of `f`, with the middle one dropped |
| `let name(...) { return x, y; }` | a function that returns several values |
| `out.format("{total:>8.1f}")` | `total` read from your code, `>8.1f` the format spec |

## Example 1: several names in one line

One `let` binds both names. Each takes the type of its own value, and neither can be assigned again.

```cpp
#include <pluss/tils/niche.h>

int main() {
  pluss::tils::OutputEngine out;
  // One let binds both names. The type of each is the type of its value, and neither can be assigned again.
  let low, high = pluss::make_series({3.0, 5.0}), pluss::make_series({9.0, 7.0});
  out.writeln("low sums to", low.sum().item<double>());
  out.writeln("high sums to", high.sum().item<double>());
  return 0;
}
```

Output

```text
low sums to 8
high sums to 16
```

The program is `PlussTils/examples/tils/guide/niche_01_several_values.cpp`.

## Example 2: a function that returns several values

`return a, b;` in a `let` function gives back all the values, and the caller names each one. An underscore drops a result
the caller does not need.

```cpp
#include <pluss/tils/niche.h>

// A let function returns several values; the caller binds each one, and an underscore drops one it does not need.
let spread(const let& values) {
  return values.min(), values.max(), values.mean();
}

int main() {
  pluss::tils::OutputEngine out;
  let values = pluss::make_series({3.0, 9.0, 6.0});
  let low, high, _ = spread(values);
  out.writeln("range", low.item<double>(), "to", high.item<double>());
  return 0;
}
```

Output

```text
range 3 to 9
```

The program is `PlussTils/examples/tils/guide/niche_02_function_results.cpp`.

## Example 3: names inside a format pattern

The text before the colon of a placeholder is an expression of yours, and the text after it is the format spec.
`{total=}` prints the name and then the value. A condition may sit in the braces, and `{x:{width}.{precision}f}` takes
the width and precision from variables. `{{` and `}}` are literal braces.

```cpp
#include <pluss/tils/niche.h>

int main() {
  pluss::tils::OutputEngine out;
  double total = 8.0;
  int count = 3;
  int width = 9, precision = 2;
  // The text before a colon in a placeholder is an expression of yours; the text after it is the format spec.
  out.writeln(out.format("{count} values, total {total:>8.1f}"));
  out.writeln(out.format("{total=}"));
  out.writeln(out.format("mean {total / count:{width}.{precision}f}"));
  out.writeln(out.format("{count > 2 ? \"many\" : \"few\"}"));
  return 0;
}
```

Output

```text
3 values, total      8.0
total=8
mean      2.67
many
```

The program is `PlussTils/examples/tils/guide/niche_03_names_in_patterns.cpp`. A pattern written with only `{}` or `{N}`
placeholders is left as it is.

## Decisions

| You want | Do this |
|---|---|
| The extra syntax in a file of a project | Include `<pluss/tils/niche.h>` in that file. |
| The extra syntax in a notebook | Include `<pluss/tils/niche.h>` in a cell; later cells have it too. |
| A file left exactly as written | Do not include the header. `<pluss/tils.h>` alone is enough to stay plain. |
| One value bound to one name, in plain C++ | `let` of [`pluss/tils/let.h`](tils-suppose-let.md) does that without any translation. |

## Pitfalls

**Including only the umbrella header.** `<pluss/tils.h>` does not turn the syntax on, so the line below is read as
plain C++, where `let` names one value:

```cpp
#include <pluss/tils.h>

int main() {
  let a, b = pluss::make_series({2.0}), pluss::make_series({3.0});
}
```

The build stops with

```text
umbrella_only.cpp:5:9: error: no viable constructor or deduction guide for deduction of template arguments of 'let'
    5 |     let a, b = pluss::make_series({2.0}), pluss::make_series({3.0});
      |         ^
```

Include `<pluss/tils/niche.h>` instead.

**Mixing the two kinds of placeholder.** A pattern uses numbered or empty placeholders, or names, and not both:

```cpp
out.writeln(out.format("{} and {name}", 1));
```

```text
mixed.cpp:4:26: error: a format string cannot mix {} or {N} placeholders with {expression} placeholders
```

Write `"{one} and {name}"` with both as expressions, or `"{} and {}"` with both as arguments.

## Where next

[`pluss::tils::OutputEngine::format`](../api/core-output-engine/format.md) · [PlussTils: Values in pipelines, flow and let](tils-suppose-let.md) ·
[`pluss run`](../api/cli-run.md) · [`plussmap.toml`](../api/cli-project-file.md)
