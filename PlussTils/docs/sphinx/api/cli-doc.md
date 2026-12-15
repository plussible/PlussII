# pluss doc

```{raw} html
<meta name="pluss-doc-kind" content="reference">
```

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss doc` prints the documentation of a method or a type in the terminal. It reads the pages bundled in the PlussII
download, so it needs no network. Use it when you know the name; when you know only what you want to do, use
[`pluss ask`](cli-ask.md).

## Usage

```text
pluss doc <name> [--full]
pluss doc <name> --link | --open
```

## The name

A name is the title of a page: `Series::cumsum`, `DataFrame::head`, `Note`. Case does not matter and `.` can stand for
`::`. A method reached through an accessor can be named by its type alone, so `Series::movmean` finds
`Series::StatAccessor::movmean`.

## What is shown

| You name | You get |
|---|---|
| a method or function | its signatures, what it does and its first example with the output |
| a type | what it is, then every member on one line |
| a method name that several types have | the list of them |
| a guide page | the whole page |
| something no page is called | [suggestions](#when-nothing-matches) |

## When nothing matches

The command says that no page has the name, and then suggests what it can:

| Heading | When it appears |
|---|---|
| `Did you mean:` | the name is a misspelling of a method or a type |
| `<method> is a method of:` | the method exists, but not on the type you named |
| `Did you mean, on another type:` | the method is misspelled and the type you named does not have it |
| `Related:` | the spelling is fine, and these are the pages the words point to |

The likeliest one is listed first: two letters swapped or a neighbouring key counts as a smaller mistake than any other,
and between equal mistakes the name that more types have wins.

It always ends with the `pluss ask` command that searches for what you typed.

## Options

| Option | What it does |
|---|---|
| `--full` | prints the whole page: parameters, return value, errors and every example |
| `--link` | prints where the page is: a file with a line number, and its address on the website |
| `--open` | opens that file, in VS Code when run from its terminal, otherwise with the system's opener |

`path:1` is a link in most editors' terminals, so clicking the `file:` line of `--link` opens the page in a tab.

## Where pages come from

The documentation in the download, in `share/pluss/docs`. Set `PLUSS_DOCS_DIR` to a folder of documentation sources to
read that instead, which is how you read pages while writing them. A page found in neither place is fetched from
plussible.org once with `curl` and kept in your cache folder.

## Exit codes

| Code | Meaning |
|---|---|
| `0` | the page, the list of members or the link was printed |
| `1` | no page has the name, several do, or the page cannot be read |
| `2` | the command line is wrong |

## Examples

### Example 1: one method

The signatures, the description and the first example.

```bash
pluss doc Series::cumsum
```

```text
Series::cumsum  -  https://plussible.org/docs/qit/api/series/cumsum

  Series Series::cumsum(std::int64_t dim) const
  Series Series::cumsum(std::int64_t dim, bool keepdim) const
  Series& Series::cumsum_(std::int64_t dim)
  Series& Series::cumsum_(std::int64_t dim, bool keepdim)
  Series& Series::cumsum_(std::int64_t dim) const

Computes a cumulative sum along one axis.

Example 1. dim = 1 computes rowwise running totals.

    auto mat = pluss::make_series({
        {1.0, 2.0, 3.0},
        {4.0, 5.0, 6.0},
    });
    
    std::cout << mat.cumsum(1);

Output

    pluss::Series(shape=[2,3], strides=[3,1], dtype=float64, platform=cpu, numel=6, contiguous=true)
    data=[[1, 3, 6],
      [4, 9, 15]]

Each row is scanned independently.


The whole page: pluss doc "Series::cumsum" --full
```

### Example 2: a method behind an accessor

`.` works as `::`, and the accessor can be left out. Only the first lines are shown here.

```bash
pluss doc series.movmean | head -n 11
```

```text
Series::StatAccessor::movmean  -  https://plussible.org/docs/qit/api/series-stat/movmean

  Series Series::StatAccessor::movmean() const
  Series Series::StatAccessor::movmean(std::int64_t window) const
  Series Series::StatAccessor::movmean(std::int64_t window, std::int64_t dim) const
  Series SeriesStatProxy::movmean() const
  Series SeriesStatProxy::movmean(std::int64_t window) const
  Series SeriesStatProxy::movmean(std::int64_t window, std::int64_t dim) const

movmean() computes a trailing arithmetic mean at every position while preserving shape. The default
is a three-value window on the last axis.
```

### Example 3: a type

Every member, one line each. Only the first lines are shown here.

```bash
pluss doc Note | head -n 14
```

```text
Note  -  https://plussible.org/docs/qit/note_api_reference

This is the per-method reference for pluss::Note — one page per method, in the same handwritten,
compiled-and-verified style as the rest of the PlussQit object references. For *building* a Note,
see the separate Note Factory API Reference; everything on this page assumes a Note already exists.

  all                               all() reduces an entire Bool Note to one rank-zero Bool Note.
  any                               any() reduces an entire Bool Note to one rank-zero Bool Note.
  argsort                           argsort() returns the linear positions that would arrange a s...
  at                                at(linear) is the direct, allocation-free way to inspect one ...
  at_indices                        at_indices(indices) addresses a cell with one coordinate per ...
  base64_decode                     base64_decode() is the inverse of base64_encode: it reads eac...
  base64_encode                     base64_encode() replaces each text cell with its Base64 trans...
  begin                             begin() returns a forward iterator positioned at the first Te...
```

### Example 4: the whole page

`--full` adds everything the short view leaves out. Only the start is shown here.

```bash
pluss doc DataFrame::head --full | head -n 14
```

```text
DataFrame::head  -  https://plussible.org/docs/mic/api/dataframe/head

# DataFrame::head

## Signature

```cpp
DataFrameView DataFrame::head(std::int64_t n = 5, bool render = false)
```

## What It Does

Returns a new frame containing the first `n` cases (rows) of the current frame, in their
existing order, with every feature preserved. It is the cheapest way to eyeball what a
```

### Example 5: a name several types have

Name one of them to read it. Only the first lines are shown here.

```bash
pluss doc mean | head -n 9
```

```text
Several pages are called 'mean':
  actuarial::operators::mean
  ArchiveTsResampler::mean
  AtlasTsResampler::mean
  Catalog::mean
  DataFrameGrouped::mean
  DataFrameTsResampler::mean
  DataFrameTsWindowAccessor::mean
  DataFrame::mean
```

### Example 6: a misspelled name

No page is called this, so it asks what you meant, and the exit code is 1.

```bash
pluss doc Series::sun
```

```text
pluss doc: no page is called 'Series::sun'.

Did you mean:
  Series::sum
  Series::sub
  Series::sin
  Series::sgn
  Series::min

Read one with: pluss doc <name>
Or search by what it does: pluss ask "Series sun"
```

### Example 7: a method the type does not have

`DataFrame` has no `movmean`. The types that do are named, with related pages.

```bash
pluss doc DataFrame::movmean
```

```text
pluss doc: no page is called 'DataFrame::movmean'.

movmean is a method of:
  Series::StatAccessor::movmean

Related:
  DataFrameTsWindowAccessor::mean
  DataFrameTsAccessor::rolling
  DataFrameTsAccessor::window

Read one with: pluss doc <name>
Or search by what it does: pluss ask "DataFrame movmean"
```

### Example 8: a link to the page

The cache folder is set here to keep the path short; normally it is the one your system uses for caches.

```bash
pluss doc Series::sum --link
```

```text
Series::sum
  file: /tmp/pluss-cache/docs/PlussQit/docs/sphinx/api/series/sum.md:1
  web:  https://plussible.org/docs/qit/api/series/sum
```

## See also

- [`pluss ask`](cli-ask.md): find a method from a description of what you want.
- [`pluss help`](cli-version.md): the commands themselves.
