<!-- pluss-hand-authored -->
# Note::NlpAccessor::lemmas

[Back to Note NLP Accessor API Reference](../../note_nlp_accessor_api_reference)

## Signature

```cpp
TokenBatch Note::NlpAccessor::lemmas() const
```

## Reduce Tokens To Dictionary-Like Forms

`lemmas()` lowercases word tokens and maps each to a dictionary form. Irregular forms come first (`children` to `child`, `went` to `go`, `were` to `be`); then `-ed` and `-ing` forms of listed verbs (`studied`, `using`) and listed plural nouns (`studies`, `elements`) reduce to their base word; comparative and superlative adjectives (`larger`, `latest`) reduce to the adjective. A word the lists do not know loses a regular plural ending and is otherwise kept. The word lists cover about 90,000 English base words.

Use `stems()` for a more mechanical suffix-stripping key. Each word is lemmatized on its own, without its sentence: a word that is both noun and verb (`training`, `leaves`) gets the form that is most common for it, not the one its sentence needs.

The result is a closed `TokenBatch`. `tokens()` is one rank-1 Text Note containing every emitted token in row-major cell order; `offsets()` is a rank-1 Int64 Note of length `receiver.numel() + 1`. Cell `r` owns the half-open token range `[offsets[r], offsets[r + 1])`. Empty cells therefore retain an empty range rather than disappearing. Tokens never cross a cell boundary.

An undefined receiver produces a defined structural batch whose token Note is undefined and whose offsets are `[0]`. An empty defined receiver produces an empty token Note and one zero offset per logical boundary. Bool, Int64, Float64, and Bytes receivers are rejected because this operation requires UTF-8 Text cells.

The implementation processes cells independently and preserves their order. Its work is linear in the input bytes plus any ordering or ranking step described above; returned text is owned by the result, so it remains valid after the receiver or temporary accessor leaves scope.

## Example 1: Representative Input And Exact Boundaries

```cpp
const auto lexical = pluss::note::make({
    "Alice visited New York. Bob is running quickly!",
    "The systems were tested and studies improved."});
const auto result = lexical.nlp().lemmas();
std::cout << "tokens=" << pluss::note::print(result.tokens()) << '\n';
std::cout << "offsets=[";
for (std::size_t i = 0; i < result.offsets().integers().size(); ++i)
  std::cout << (i ? ", " : "") << result.offsets().integers()[i];
std::cout << "]\n";
```

### Output

```text
tokens=Note(shape=[15], dim=1, numel=15, encoding=utf8)
["alice", "visit", "new", "york", "bob", "be", "run", "quickly", "the", "system", "be", "test", "and", "study", "improve"]
offsets=[0, 8, 15]
```

For a `TokenBatch`, the offsets above are part of the result, not display metadata: they are what reconstruct the ragged sequence belonging to each source cell. For a shape-preserving Note, the printed shape confirms that analysis did not reduce or flatten the receiver.

## Example 2: Absence And Dtype Validation

```cpp
const auto absent = pluss::note::undefined().nlp().lemmas();
std::cout << "tokens-defined=" << std::boolalpha
          << absent.tokens().defined() << " offset0="
          << absent.offsets().integers()[0] << '\n';
try {
  (void)pluss::note::make({true}).nlp().lemmas();
} catch (const pluss::Error&) {
  std::cout << "Bool: rejected\n";
}
```

### Output

```text
tokens-defined=false offset0=0
Bool: rejected
```

## Example 3: Irregular Forms

Irregular verbs and plurals map to their dictionary form; the auxiliary verbs map to `be`, `do` and `have`.

```cpp
const auto words = pluss::note::make("The children were running while the mice and geese had eaten better apples; she went home and did the work.");
const auto result = words.nlp().lemmas();
for (std::int64_t i = 0; i < result.tokens().numel(); ++i)
  std::cout << result.tokens().at(i) << (i + 1 < result.tokens().numel() ? " " : "\n");
```

### Output

```text
the child be run while the mouse and goose have eat good apple she go home and do the work
```

## Example 4: Words The Lists Do Not Know

Unknown plurals lose a regular plural ending; words that end in `s` without being plurals are kept.

```cpp
const auto words = pluss::note::make("cumulants accessors diagnostics news series lens glass");
const auto result = words.nlp().lemmas();
for (std::int64_t i = 0; i < result.tokens().numel(); ++i)
  std::cout << result.tokens().at(i) << (i + 1 < result.tokens().numel() ? " " : "\n");
```

### Output

```text
cumulant accessor diagnostics news series lens glass
```

## See Also

- [`stems`](stems.md): the faster, cruder sibling normalizer.
- [`pos_tags`](pos_tags.md): the part-of-speech context lemmatization can use.
- [TokenBatch API Reference](../../tokenbatch_api_reference.md): ownership, offsets, emptiness, and row reconstruction for ragged results.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="language.html"><span class="label">Previous</span><span class="title">language</span></a>
  <a class="next-link" href="lower_tokens.html"><span class="label">Next</span><span class="title">lower_tokens</span></a>
</div>
