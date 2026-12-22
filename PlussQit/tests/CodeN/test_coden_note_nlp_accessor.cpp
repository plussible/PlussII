#include <catch2/catch_test_macros.hpp>

#include <pluss/pluss.h>

#include <algorithm>
#include <array>
#include <type_traits>

namespace {

static_assert(std::is_same_v<pluss::Note::NlpAccessor,
                             decltype(std::declval<const pluss::Note&>().nlp())>);
static_assert(std::is_same_v<pluss::Note::RegexAccessor,
                             decltype(std::declval<const pluss::Note&>().regex())>);
static_assert(std::is_same_v<pluss::Note::TexAccessor,
                             decltype(std::declval<const pluss::Note&>().tex())>);

template <class T>
concept HasRootRemoveEmails = requires(const T& value) {
  value.nlp_remove_emails();
};

template <class T>
concept HasRootTokenizeWords = requires(const T& value) {
  value.tokenize_words();
};

template <class T>
concept HasWordAlias = requires(const T& value) {
  value.nlp().words();
};

template <class T>
concept HasBigramAlias = requires(const T& value) {
  value.nlp().bigrams();
};

template <class T>
concept HasLatinAlias = requires(const T& value) {
  value.nlp().to_latin();
};

template <class T>
concept HasDoubleMetaphoneAlias = requires(const T& value) {
  value.nlp().double_metaphone();
};

template <class T>
concept HasRootRegexFindall = requires(const T& value) {
  value.regex_findall("x");
};

template <class T>
concept HasRootRegexCount = requires(const T& value) {
  value.count_regex("x");
};

template <class T>
concept HasRootFindAllRegex = requires(const T& value) {
  value.find_all_regex("x");
};

template <class T>
concept HasRegexTokenAlias = requires(const T& value) {
  value.nlp().regex_tokens("x");
};

template <class T>
concept HasLegacyRootTextAliases =
    requires(const T& value) { value.trim(); } ||
    requires(const T& value) { value.trim_left(); } ||
    requires(const T& value) { value.trim_right(); } ||
    requires(const T& value) { value.expand_dims(0); } ||
    requires(const T& value) { value.normalize_spaces(); } ||
    requires(const T& value) { value.remove_non_ascii(); } ||
    requires(const T& value) { value.strip_diacritics(); } ||
    requires(const T& value) { value.normalize(0); } ||
    requires(const T& value) { value.latex_to_text(); } ||
    requires(const T& value) { value.split_graphemes(); } ||
    requires(const T& value) { value.phonetic_double_metaphone(); };

template <class T>
concept HasMisleadingNlpAliases =
    requires(const T& value) { value.nlp().bibliography(); } ||
    requires(const T& value) { value.nlp().noun_phrases(); } ||
    requires(const T& value) { value.nlp().without_punct(); } ||
    requires(const T& value) { value.nlp().join_tokens(" "); };

template <class T>
concept HasIgnoredNlpOptions =
    requires(const T& value) { value.nlp().sentences(1); } ||
    requires(const T& value) { value.nlp().pos_tags("custom"); } ||
    requires(const T& value) { value.nlp().named_entities("custom"); };

template <class T>
concept HasMisleadingTexAliases =
    requires(const T& value) { value.tex_equations(1); } ||
    requires(const T& value) { value.tex_strip_commands(); } ||
    requires(const T& value) { value.tex_strip_environments(); } ||
    requires(const T& value) { value.tex_resolve_includes(); } ||
    requires(const T& value) { value.tex_strip_math(); } ||
    requires(const T& value) { value.tex_strip_text(); };

template <class T>
concept HasLongTexNames =
    requires(const T& value) { value.tex().environment_names(); } ||
    requires(const T& value) { value.tex().environments(); } ||
    requires(const T& value) { value.tex().environments(false); } ||
    requires(const T& value) { value.tex().expand_inputs(); } ||
    requires(const T& value) { value.tex().expand_macros(); } ||
    requires(const T& value) { value.tex().inline_macros(); } ||
    requires(const T& value) { value.tex().standardize_dots(); } ||
    requires(const T& value) { value.tex().standardize_integrals(); } ||
    requires(const T& value) { value.tex().standardize_limits(); } ||
    requires(const T& value) { value.tex().standardize_matrices(); } ||
    requires(const T& value) { value.tex().standardize_primes(); } ||
    requires(const T& value) { value.tex().standardize_subscripts(); } ||
    requires(const T& value) { value.tex().standardize_summations(); } ||
    requires(const T& value) { value.tex().standardize_superscripts(); } ||
    requires(const T& value) { value.tex().standardize_vectors(); } ||
    requires(const T& value) { value.tex().extract_command_args("x"); } ||
    requires(const T& value) { value.tex().extract_environment("x"); } ||
    requires(const T& value) { value.tex().extract_functions(); } ||
    requires(const T& value) { value.tex().extract_greek(); } ||
    requires(const T& value) { value.tex().extract_identifiers(); } ||
    requires(const T& value) { value.tex().extract_numbers(); } ||
    requires(const T& value) { value.tex().extract_operators(); } ||
    requires(const T& value) { value.tex().extract_symbols(); };

} // namespace

static_assert(sizeof(pluss::Note) == sizeof(void*));
static_assert(!HasRootRemoveEmails<pluss::Note>);
static_assert(!HasRootTokenizeWords<pluss::Note>);
static_assert(!HasWordAlias<pluss::Note>);
static_assert(!HasBigramAlias<pluss::Note>);
static_assert(!HasLatinAlias<pluss::Note>);
static_assert(!HasDoubleMetaphoneAlias<pluss::Note>);
static_assert(!HasRootRegexFindall<pluss::Note>);
static_assert(!HasRootRegexCount<pluss::Note>);
static_assert(!HasRootFindAllRegex<pluss::Note>);
static_assert(!HasRegexTokenAlias<pluss::Note>);
static_assert(!HasLegacyRootTextAliases<pluss::Note>);
static_assert(!HasMisleadingNlpAliases<pluss::Note>);
static_assert(!HasIgnoredNlpOptions<pluss::Note>);
static_assert(!HasMisleadingTexAliases<pluss::Note>);
static_assert(!HasLongTexNames<pluss::Note>);

TEST_CASE("Note NLP accessor is the sole public linguistic gateway", "[coden][nlp_accessor]") {
  const auto note = pluss::make_note({"Email a@b.io", "Two words"});

  REQUIRE(note.nlp().remove_emails().at(0) == "Email");
  REQUIRE(note.nlp().tokens().tokens().at(0) == "Email");
  REQUIRE(note.nlp().tokens().offsets().integers()[2] == 4);
}

TEST_CASE("NLP token transforms never cross cell boundaries", "[coden][nlp_accessor]") {
  const auto note = pluss::make_note({"z a z", "b a b"});

  const auto sorted = note.nlp().sort_tokens();
  REQUIRE(sorted.tokens().vector() ==
          std::vector<std::string_view>{"a", "z", "z", "a", "b", "b"});
  REQUIRE(std::ranges::equal(sorted.offsets().integers(),
                             std::array<std::int64_t, 3>{0, 3, 6}));

  const auto unique = note.nlp().unique_tokens();
  REQUIRE(unique.tokens().vector() ==
          std::vector<std::string_view>{"z", "a", "b", "a"});
  REQUIRE(std::ranges::equal(unique.offsets().integers(),
                             std::array<std::int64_t, 3>{0, 2, 4}));

  const auto chars = pluss::make_note({"cafe", "go"}).nlp().char_ngrams(3);
  REQUIRE(chars.tokens().vector() ==
          std::vector<std::string_view>{"caf", "afe"});
  REQUIRE(std::ranges::equal(chars.offsets().integers(),
                             std::array<std::int64_t, 3>{0, 2, 2}));
}

TEST_CASE("NLP option arguments reject values without a defined meaning",
          "[coden][nlp_accessor]") {
  const auto note = pluss::make_note("one two three");
  REQUIRE_THROWS_AS(note.nlp().keywords(0), pluss::Error);
  REQUIRE_THROWS_AS(note.nlp().keyphrases(-1), pluss::Error);
  REQUIRE_THROWS_AS(note.nlp().char_ngrams(0), pluss::Error);
  REQUIRE_THROWS_AS(note.nlp().word_ngrams(-2), pluss::Error);
  REQUIRE_THROWS_AS(note.nlp().min_length(-1), pluss::Error);
  REQUIRE_THROWS_AS(note.nlp().max_length(-1), pluss::Error);
  REQUIRE_THROWS_AS(note.nlp().match_tokens(""), pluss::Error);
  REQUIRE_THROWS_AS(note.nlp().remove_stopwords("fr"), pluss::Error);
}

TEST_CASE("TokenBatch distinguishes handle state from ragged payload state",
          "[coden][token_batch]") {
  const pluss::TokenBatch absent;
  REQUIRE_FALSE(absent.defined());
  REQUIRE(absent.empty());
  REQUIRE_THROWS_AS(absent.tokens(), pluss::Error);
  REQUIRE_THROWS_AS(absent.offsets(), pluss::Error);

  const auto populated = pluss::note::make({"one two", "", "three"}).nlp().tokens();
  REQUIRE(populated.defined());
  REQUIRE_FALSE(populated.empty());
  REQUIRE(populated.tokens().is_text());
  REQUIRE(populated.tokens().sizes() == std::vector<std::int64_t>{3});
  REQUIRE(populated.offsets().is_int64());
  const std::array<std::int64_t, 4> populated_offsets{0, 2, 2, 3};
  REQUIRE(std::ranges::equal(populated.offsets().integers(), populated_offsets));

  const auto no_tokens = pluss::note::make({"", "!!!"}).nlp().tokens();
  REQUIRE(no_tokens.defined());
  REQUIRE(no_tokens.empty());
  REQUIRE(no_tokens.tokens().defined());
  REQUIRE(no_tokens.tokens().numel() == 0);
  const std::array<std::int64_t, 3> empty_offsets{0, 0, 0};
  REQUIRE(std::ranges::equal(no_tokens.offsets().integers(), empty_offsets));

  const auto propagated = pluss::note::undefined().nlp().tokens();
  REQUIRE(propagated.defined());
  REQUIRE(propagated.empty());
  REQUIRE_FALSE(propagated.tokens().defined());
  const std::array<std::int64_t, 1> absent_offsets{0};
  REQUIRE(std::ranges::equal(propagated.offsets().integers(), absent_offsets));
}

TEST_CASE("Note regex accessor owns the canonical pattern operations", "[coden][regex_accessor]") {
  const auto note = pluss::make_note({"A1,b22", "none"});

  REQUIRE(note.regex().match(R"([A-Z]\d,\w+)").bools()[0] == 1);
  REQUIRE(note.regex().search(R"(\d+)").bools()[1] == 0);
  REQUIRE(note.regex().replace(R"(\d+)", "#").at(0) == "A#,b#");
  REQUIRE(note.regex().count(R"(\d+)").integers()[0] == 2);
  REQUIRE(note.regex().findall(R"(\d+)").tokens().at(1) == "22");
  REQUIRE(note.regex().split("[,]").offsets().integers()[1] == 2);
}

TEST_CASE("Note regex matches stay on character boundaries", "[coden][regex_accessor][unicode]") {
  const auto note = pluss::make_note({"caf\xC3\xA9 na\xC3\xAFve", "abc"});

  // `.` takes a whole character, so no match cuts a UTF-8 sequence in half.
  REQUIRE(note.regex().count(".").integers()[0] == 10);
  const auto chars = note.regex().findall(".");
  REQUIRE(chars.tokens().at(3) == "\xC3\xA9");
  REQUIRE(chars.tokens().is_utf8_valid().bools()[3] == 1);
  REQUIRE(note.regex().replace(".", "[$&]").at(0) == "[c][a][f][\xC3\xA9][ ][n][a][\xC3\xAF][v][e]");
  REQUIRE(note.regex().replace("a*", "-").is_utf8_valid().bools()[0] == 1);
  const auto parts = note.regex().split("a*");
  for (std::int64_t i = 0; i < parts.tokens().numel(); ++i) {
    REQUIRE(parts.tokens().is_utf8_valid().bools()[static_cast<std::size_t>(i)] == 1);
  }
  REQUIRE(note.regex().search("\xC3\xA9").bools()[0] == 1);
}

TEST_CASE("Note soundex and metaphone fold accents and skip words without ASCII letters", "[coden][nlp][unicode]") {
  const auto note = pluss::make_note({"\xC3\xBC" "ber", "caf\xC3\xA9", "\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E", "Robert"});
  const auto sx = note.nlp().soundex();
  REQUIRE(sx.at(0) == "U160");
  REQUIRE(sx.at(1) == "C100");
  REQUIRE(sx.at(2) == "");
  REQUIRE(sx.at(3) == "R163");
  const auto mp = note.nlp().metaphone();
  for (std::int64_t i = 0; i < mp.numel(); ++i) {
    REQUIRE(mp.is_utf8_valid().bools()[static_cast<std::size_t>(i)] == 1);
  }
  REQUIRE(mp.at(2) == "");
}

TEST_CASE("Note language and script cover the major scripts and Latin-script languages", "[coden][nlp][language]") {
  const auto note = pluss::make_note({
      "The weather is very nice today and we are going to the park.",
      "Le temps est tr\xC3\xA8s beau aujourd'hui et nous allons au parc.",
      "El tiempo es muy bueno hoy y vamos al parque con los ni\xC3\xB1os.",
      "Das Wetter ist heute sehr sch\xC3\xB6n und wir gehen in den Park.",
      "Me din de Kofi. Akwaaba! \xC6\x86te s\xC9\x9Bn? Me ho y\xC9\x9B.",
      "\xD0\x9F\xD1\x80\xD0\xB8\xD0\xB2\xD0\xB5\xD1\x82 \xD0\xBC\xD0\xB8\xD1\x80",
      "\xC5\x8B\xC9\x94 \xC9\x9B\xC5\x8B\xC9\x94",
      "\xD8\xA7\xD9\x84\xD8\xB7\xD9\x82\xD8\xB3 \xD8\xAC\xD9\x85\xD9\x8A\xD9\x84",
      "\xD7\xA9\xD7\x9C\xD7\x95\xD7\x9D \xD7\xA2\xD7\x95\xD7\x9C\xD7\x9D",
      "\xE4\xBB\x8A\xE6\x97\xA5\xE3\x81\xAF\xE5\xA4\xA9\xE6\xB0\x97\xE3\x81\x8C\xE8\x89\xAF\xE3\x81\x84",
      "\xE4\xBB\x8A\xE5\xA4\xA9\xE5\xA4\xA9\xE6\xB0\x94\xE5\xBE\x88\xE5\xA5\xBD",
      "\xEC\x98\xA4\xEB\x8A\x98\xEC\x9D\x80 \xEB\x82\xA0\xEC\x94\xA8\xEA\xB0\x80 \xEC\xA2\x8B\xEB\x8B\xA4",
      ""});
  const std::vector<std::string> want_lang{"en", "fr", "es", "de", "ak", "ru", "gaa", "ar", "he", "ja", "zh", "ko", "unknown"};
  const std::vector<std::string> want_script{"Latin", "Latin", "Latin", "Latin", "Latin", "Cyrillic", "Latin", "Arabic", "Hebrew",
                                             "Hiragana", "Han", "Hangul", "Unknown"};
  for (std::int64_t i = 0; i < note.numel(); ++i) {
    INFO("cell " << i);
    REQUIRE(std::string(note.nlp().language().at(i)) == want_lang[static_cast<std::size_t>(i)]);
    REQUIRE(std::string(note.nlp().script().at(i)) == want_script[static_cast<std::size_t>(i)]);
  }
}

TEST_CASE("Note language reads Ga by its letters and Akan stays apart", "[coden][nlp][language][ga]") {
  const auto note = pluss::make_note({
      "Oyiwala\xC5\x8B" "do",
      "\xC5\x8Bm\xC9\x9Bn\xC9\x9B ni am\xC9\x9B y\xC9\x9B mli",
      "Medaase, mepaaky\xC9\x9Bw. \xC6\x86te s\xC9\x9Bn?",
      "Hello, how are you today?"});
  const auto language = note.nlp().language();
  REQUIRE(std::string(language.at(0)) == "gaa");
  REQUIRE(std::string(language.at(1)) == "gaa");
  REQUIRE(std::string(language.at(2)) == "ak");
  REQUIRE(std::string(language.at(3)) == "en");
}

TEST_CASE("Note regex word boundaries count the end of the cell", "[coden][regex_accessor]") {
  const auto note = pluss::make_note({"ab cd", "ab", "", " "});
  const auto boundary = note.regex().count(R"(\b)");
  REQUIRE(boundary.integers()[0] == 4);
  REQUIRE(boundary.integers()[1] == 2);
  REQUIRE(boundary.integers()[2] == 0);
  REQUIRE(boundary.integers()[3] == 0);
  const auto inside = note.regex().count(R"(\B)");
  REQUIRE(inside.integers()[0] == 2);
  REQUIRE(inside.integers()[1] == 1);
  REQUIRE(inside.integers()[2] == 0);
  REQUIRE(inside.integers()[3] == 2);
  REQUIRE(note.regex().replace(R"(\b)", "|").at(0) == "|ab| |cd|");
}

TEST_CASE("Note stems follow the English Snowball rules", "[coden][nlp][stems]") {
  const auto note = pluss::make_note("running studies generously happily relational caresses ponies generate");
  const auto stems = note.nlp().stems();
  const std::vector<std::string> want{"run", "studi", "generous", "happili", "relat", "caress", "poni", "generat"};
  REQUIRE(stems.tokens().numel() == static_cast<std::int64_t>(want.size()));
  for (std::size_t i = 0; i < want.size(); ++i) REQUIRE(std::string(stems.tokens().at(static_cast<std::int64_t>(i))) == want[i]);
}

TEST_CASE("Note stopwords use the full English list", "[coden][nlp][stopwords]") {
  const auto cleaned = pluss::make_note("this is a test of the system and it has been very useful for us").nlp().without_stopwords();
  const std::vector<std::string> want{"test", "system", "useful", "us"};
  REQUIRE(cleaned.tokens().numel() == static_cast<std::int64_t>(want.size()));
  for (std::size_t i = 0; i < want.size(); ++i) REQUIRE(std::string(cleaned.tokens().at(static_cast<std::int64_t>(i))) == want[i]);
}

TEST_CASE("Note metaphone matches the original rules", "[coden][nlp][metaphone]") {
  const auto note = pluss::make_note({"Thompson", "knight", "Schmidt", "Xavier", "phone"});
  const std::vector<std::string> want{"0MPSN", "NT", "SXMTT", "SFR", "FN"};
  for (std::int64_t i = 0; i < note.numel(); ++i) {
    INFO("cell " << i);
    REQUIRE(std::string(note.nlp().metaphone().at(i)) == want[static_cast<std::size_t>(i)]);
  }
}

TEST_CASE("Note lemmas reduce irregular and regular forms to dictionary words", "[coden][nlp][lemmas]") {
  const auto note = pluss::make_note("The children were running while studies of the teams and the mice improved morning services");
  const auto lemmas = note.nlp().lemmas();
  const std::vector<std::string> want{"the", "child", "be", "run", "while", "study", "of", "the", "team", "and", "the", "mouse", "improve", "morning", "service"};
  REQUIRE(lemmas.tokens().numel() == static_cast<std::int64_t>(want.size()));
  for (std::size_t i = 0; i < want.size(); ++i) {
    INFO("token " << i);
    REQUIRE(std::string(lemmas.tokens().at(static_cast<std::int64_t>(i))) == want[i]);
  }
}

TEST_CASE("Note pos_tags and named_entities read ordinary English", "[coden][nlp][pos]") {
  const auto tags = pluss::make_note("The quick brown fox jumps over the lazy dog.").nlp().pos_tags();
  const std::vector<std::string> want{"The/DT", "quick/JJ", "brown/JJ", "fox/NN", "jumps/VBZ", "over/IN", "the/DT", "lazy/JJ", "dog/NN"};
  REQUIRE(tags.tokens().numel() == static_cast<std::int64_t>(want.size()));
  for (std::size_t i = 0; i < want.size(); ++i) REQUIRE(std::string(tags.tokens().at(static_cast<std::int64_t>(i))) == want[i]);
  const auto names = pluss::make_note("Angela Merkel met Emmanuel Macron in Berlin on Monday.").nlp().named_entities();
  REQUIRE(names.tokens().numel() == 3);
  REQUIRE(std::string(names.tokens().at(0)) == "Angela Merkel");
  REQUIRE(std::string(names.tokens().at(1)) == "Emmanuel Macron");
  REQUIRE(std::string(names.tokens().at(2)) == "Berlin");
}
