<!-- pluss-hand-authored -->
# Note::NlpAccessor::named_entities

[Back to Note NLP Accessor API Reference](../../note_nlp_accessor_api_reference)

## Signature

```cpp
TokenBatch Note::NlpAccessor::named_entities() const
```

## Extract Title-Cased Name Candidates

`named_entities()` finds the names of people, places and organisations in each cell: runs of capitalised words, which may contain `of`, `de`, `van`, `von`, `der`, `la`, `le`, `del`, `da`, `bin` or `al` between two capitalised words (`University of Oxford`). A leading title (`Dr.`, `Mr.`, `Prof.`) is not part of the name. Month and weekday names are not names, and neither is a first word of a sentence that is an ordinary English word. Duplicates inside a cell are removed and first-occurrence order is kept.

The extractor reads capital letters and word lists; it does not know what a name refers to, so it cannot tell a person from a place from an organisation, and an ordinary word that is capitalised inside a sentence is a candidate.

The result is a closed `TokenBatch`. `tokens()` is one rank-1 Text Note containing every emitted token in row-major cell order; `offsets()` is a rank-1 Int64 Note of length `receiver.numel() + 1`. Cell `r` owns the half-open token range `[offsets[r], offsets[r + 1])`. Empty cells therefore retain an empty range rather than disappearing. Tokens never cross a cell boundary.

An undefined receiver produces a defined structural batch whose token Note is undefined and whose offsets are `[0]`. An empty defined receiver produces an empty token Note and one zero offset per logical boundary. Bool, Int64, Float64, and Bytes receivers are rejected because this operation requires UTF-8 Text cells.

The implementation processes cells independently and preserves their order. Its work is linear in the input bytes plus any ordering or ranking step described above; returned text is owned by the result, so it remains valid after the receiver or temporary accessor leaves scope.

## Example 1: Representative Input And Exact Boundaries

```cpp
const auto lexical = pluss::note::make({
    "Alice visited New York. Bob is running quickly!",
    "The systems were tested and studies improved."});
const auto result = lexical.nlp().named_entities();
std::cout << "tokens=" << pluss::note::print(result.tokens()) << '\n';
std::cout << "offsets=[";
for (std::size_t i = 0; i < result.offsets().integers().size(); ++i)
  std::cout << (i ? ", " : "") << result.offsets().integers()[i];
std::cout << "]\n";
```

### Output

```text
tokens=Note(shape=[3], dim=1, numel=3, encoding=utf8)
["Alice", "New York", "Bob"]
offsets=[0, 3, 3]
```

For a `TokenBatch`, the offsets above are part of the result, not display metadata: they are what reconstruct the ragged sequence belonging to each source cell. For a shape-preserving Note, the printed shape confirms that analysis did not reduce or flatten the receiver.

## Example 2: Absence And Dtype Validation

```cpp
const auto absent = pluss::note::undefined().nlp().named_entities();
std::cout << "tokens-defined=" << std::boolalpha
          << absent.tokens().defined() << " offset0="
          << absent.offsets().integers()[0] << '\n';
try {
  (void)pluss::note::make({true}).nlp().named_entities();
} catch (const pluss::Error&) {
  std::cout << "Bool: rejected\n";
}
```

### Output

```text
tokens-defined=false offset0=0
Bool: rejected
```

## Example 3: Names With Particles And Titles

A name can contain `of`, `de` or `van`; a title before a name is dropped; month and weekday names are not names.

```cpp
const auto text = pluss::note::make("Dr. Smith met Angela Merkel at the University of Oxford in Berlin on Monday in March.");
const auto result = text.nlp().named_entities();
for (std::int64_t i = 0; i < result.tokens().numel(); ++i)
  std::cout << result.tokens().at(i) << (i + 1 < result.tokens().numel() ? " | " : "\n");
```

### Output

```text
Smith | Angela Merkel | University of Oxford | Berlin
```

## Example 4: Sentence-Initial Words

A capitalised first word of a sentence is a name only when it is not an ordinary word: `Barack` is, `Where` and `Today` are not.

```cpp
const auto text = pluss::note::make({"Barack Obama spoke. Where was Hawaii? Today Paris sleeps."});
const auto result = text.nlp().named_entities();
for (std::int64_t i = 0; i < result.tokens().numel(); ++i)
  std::cout << result.tokens().at(i) << (i + 1 < result.tokens().numel() ? " | " : "\n");
```

### Output

```text
Barack Obama | Hawaii | Paris
```

## See Also

- [`acronyms`](acronyms.md): the uppercase-only sibling extractor.
- [`pos_tags`](pos_tags.md): the part-of-speech context entity detection can use.
- [TokenBatch API Reference](../../tokenbatch_api_reference.md): ownership, offsets, emptiness, and row reconstruction for ragged results.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="min_length.html"><span class="label">Previous</span><span class="title">min_length</span></a>
  <a class="next-link" href="normalize_numbers.html"><span class="label">Next</span><span class="title">normalize_numbers</span></a>
</div>
