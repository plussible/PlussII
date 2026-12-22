#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "CodeN/core/OpsInternal.h"
#include "pluss/coden.h"
#include "pluss/coden/note_factory.h"

TEST_CASE("CodeN NoteBase inherited convenience methods", "[coden][patch20]") {
  SECTION("scalar/vector/matrix/slab projections") {
    auto scalar = pluss::make_note("alpha");
    REQUIRE(scalar.defined());
    REQUIRE(scalar.is_scalar());
    REQUIRE(scalar.scalar() == "alpha");
    REQUIRE(scalar.vector().size() == 1);
    REQUIRE(scalar.matrix().size() == 1);

    std::vector<std::string> v = {"a", "b", "c"};
    auto vec = pluss::make_note(v);
    REQUIRE(vec.is_vector());
    const auto vv = vec.vector();
    REQUIRE(vv.size() == 3);
    REQUIRE(vv[0] == "a");
    REQUIRE(vv[2] == "c");
    REQUIRE(vec.join_flat("-") == "a-b-c");

    std::vector<std::string> mflat = {"m00", "m01", "m10", "m11"};
    const std::array<std::int64_t, 2> msz{2, 2};
    auto mat = pluss::make_note(mflat, msz);
    REQUIRE(mat.is_matrix());
    const auto mm = mat.matrix();
    REQUIRE(mm.size() == 2);
    REQUIRE(mm[0].numel() == 2);
    REQUIRE(mm[1].numel() == 2);
    REQUIRE(mm[0].at(1) == "m01");
    REQUIRE(mm[1].at(0) == "m10");

    std::vector<std::string> tflat = {"000", "001", "010", "011", "100", "101", "110", "111"};
    const std::array<std::int64_t, 3> tsz{2, 2, 2};
    auto t3 = pluss::make_note(tflat, tsz);
    REQUIRE(t3.is_rank3());
    const auto tt = t3.slabs();
    REQUIRE(tt.size() == 2);
    REQUIRE(tt[1].at(1) == "101");
    REQUIRE(t3.at_indices(std::array<std::int64_t, 3>{1, 1, 0}) == "110");
  }

  SECTION("linear index, copy, for_each, iterator and debug") {
    std::vector<std::string> flat = {"q", "w", "e", "r", "t", "y"};
    const std::array<std::int64_t, 2> sz{2, 3};
    auto note = pluss::make_note(flat, sz);

    REQUIRE(note.at_indices(std::array<std::int64_t, 2>{0, 0}) == "q");
    REQUIRE(note.at_indices(std::array<std::int64_t, 2>{1, 2}) == "y");
    REQUIRE(note.at(4) == "t");

    std::vector<std::string_view> copied;
    note.copy_flat_to(std::back_inserter(copied));
    REQUIRE(copied.size() == 6);
    REQUIRE(copied[1] == "w");
    REQUIRE(copied[5] == "y");

    std::size_t count = 0;
    std::size_t chars = 0;
    note.for_each_flat([&](std::string_view s) {
      ++count;
      chars += s.size();
    });
    REQUIRE(count == 6);
    REQUIRE(chars == 6);

    std::string joined;
    for (auto it = note.begin(); it != note.end(); ++it) {
      joined.append(*it);
    }
    REQUIRE(joined == "qwerty");

    const auto dbg = note.debug(3);
    REQUIRE(dbg.find("shape=[2, 3]") != std::string::npos);
    REQUIRE(dbg.find("values=[\"q\", \"w\", \"e\", ...]") != std::string::npos);
  }
}

TEST_CASE("CodeN TextRef owns its cell past the parent Note", "[coden][patch20]") {
  pluss::TextRef ref;
  {
    const auto n = pluss::make_note({"Ab1", "xyz"});
    ref = n.cell(0);
  }  // n destroyed; ref keeps the arena alive

  REQUIRE(ref.defined());
  REQUIRE(!ref.empty());
  REQUIRE(ref.size() == 3);
  REQUIRE(ref.str() == "Ab1");
  REQUIRE(ref == std::string_view("Ab1"));

  std::string out;
  for (char c : ref) {
    out.push_back(c);
  }
  REQUIRE(out == "Ab1");

  // Implicit conversion to std::string_view.
  const std::string_view sv = ref;
  REQUIRE(sv == "Ab1");

  // owned() is the keep-past-lifetime form of scalar().
  REQUIRE(pluss::make_note("solo").owned().str() == "solo");

  // cell_at mirrors at_indices.
  const auto grid = pluss::make_note(std::vector<std::string>{"p", "q", "r", "s"},
                                     std::array<std::int64_t, 2>{2, 2});
  REQUIRE(grid.cell_at(std::array<std::int64_t, 2>{1, 0}).str() == "r");
}

TEST_CASE("CodeN Note metadata distinguishes rank absence and empty extents",
          "[coden][note-metadata]") {
  const auto undefined = pluss::note::undefined();
  REQUIRE_FALSE(undefined.defined());
  REQUIRE_FALSE(undefined.is_scalar());
  REQUIRE_FALSE(undefined.is_vector());
  REQUIRE_FALSE(undefined.is_matrix());
  REQUIRE_FALSE(undefined.is_rank3());
  REQUIRE_THROWS(undefined.size(0));
  REQUIRE_THROWS(undefined.sizes());

  const auto scalar = pluss::make_note("one");
  const auto singleton = pluss::make_note({"one"});
  const auto matrix = pluss::make_note(
      std::vector<std::string>{"a", "b", "c", "d", "e", "f"},
      std::array<std::int64_t, 2>{2, 3});
  const auto tensor = pluss::make_note(
      std::vector<std::string>{"a", "b", "c", "d", "e", "f", "g", "h"},
      std::array<std::int64_t, 3>{2, 2, 2});

  REQUIRE(scalar.is_scalar());
  REQUIRE_FALSE(singleton.is_scalar());
  REQUIRE(singleton.is_vector());
  REQUIRE(matrix.is_matrix());
  REQUIRE(tensor.is_rank3());
  REQUIRE(matrix.dim() == 2);
  REQUIRE(matrix.sizes() == std::vector<std::int64_t>{2, 3});
  REQUIRE(matrix.numel() == 6);
  REQUIRE(matrix.size(0) == 2);
  REQUIRE(matrix.size(1) == 3);
  REQUIRE(matrix.size(-1) == 3);
  REQUIRE(matrix.size(-2) == 2);
  REQUIRE_THROWS(matrix.size(2));
  REQUIRE_THROWS(matrix.size(-3));

  const auto empty = pluss::make_note(
      std::vector<std::string>{}, std::array<std::int64_t, 2>{2, 0});
  REQUIRE(empty.defined());
  REQUIRE(empty.empty());
  REQUIRE(empty.is_matrix());
  REQUIRE(empty.sizes() == std::vector<std::int64_t>{2, 0});
  REQUIRE(empty.numel() == 0);
}

TEST_CASE("CodeN letter, case, punctuation and space classes follow Unicode",
          "[coden][unicode]") {
  const auto bools = [](const pluss::Note& n) {
    std::vector<int> v;
    for (auto b : n.bools()) v.push_back(static_cast<int>(b));
    return v;
  };
  const auto words = pluss::make_note(
      {"stra\xC3\x9F" "e", "\xE6\x97\xA5\xE6\x9C\xAC", "\xCE\xA3\xCE\x8A\xCE\xA3", "abc1", "a b", "", "cafe\xCC\x81"});

  SECTION("predicates") {
    REQUIRE(bools(words.is_alpha()) == std::vector<int>{1, 1, 1, 0, 0, 0, 0});
    REQUIRE(bools(words.is_alnum()) == std::vector<int>{1, 1, 1, 1, 0, 0, 0});
    REQUIRE(bools(words.contains_any_alpha()) == std::vector<int>{1, 1, 1, 1, 1, 0, 1});
    const auto cased = pluss::make_note({"\xC3\x80\xC3\x89", "\xC3\xA0\xC3\xA9", "\xC7\x85ungla", "\xC3\x85ngstr\xC3\xB6m"});
    REQUIRE(bools(cased.is_upper()) == std::vector<int>{1, 0, 0, 0});
    REQUIRE(bools(cased.is_lower()) == std::vector<int>{0, 1, 0, 0});
    REQUIRE(bools(cased.is_title()) == std::vector<int>{0, 0, 1, 1});
  }

  SECTION("digits stay ASCII-only") {
    const auto d = pluss::make_note({"123", "\xE2\x91\xA0", "x\xC2\xB2", "\xD9\xA3\xD9\xA4"});
    REQUIRE(bools(d.is_digit()) == std::vector<int>{1, 0, 0, 0});
    REQUIRE(bools(d.contains_any_digit()) == std::vector<int>{1, 0, 0, 0});
    REQUIRE(d.keep_digits().at(1).empty());
  }

  SECTION("filters and case") {
    REQUIRE(words.keep_alpha().at(0) == "stra\xC3\x9F" "e");
    REQUIRE(words.keep_alpha().at(1) == "\xE6\x97\xA5\xE6\x9C\xAC");
    REQUIRE(words.remove_letters().at(1).empty());
    REQUIRE(words.keep_alnum().at(3) == "abc1");
    REQUIRE(pluss::make_note("\xCE\xA3\xCE\x8A\xCE\xA3\xCE\xA5\xCE\xA6\xCE\x9F\xCE\xA3").swapcase().at(0) ==
            "\xCF\x83\xCE\xAF\xCF\x83\xCF\x85\xCF\x86\xCE\xBF\xCF\x82");
    REQUIRE(pluss::make_note("stra\xC3\x9F" "e").swapcase().at(0) == "STRASSE");
    REQUIRE(pluss::make_note("\xEF\xAC\x81ne \xEF\xAC\x82ow").capitalize().at(0) == "Fine \xEF\xAC\x82ow");
    REQUIRE(pluss::make_note("\xCE\x91\xCE\xA3").capitalize().at(0) == "\xCE\x91\xCF\x82");
    REQUIRE(pluss::make_note("a\xE2\x80\x94" "b \xE2\x80\x9Cq\xE2\x80\x9D $5").remove_punctuation().at(0) == "ab q 5");
    REQUIRE(pluss::make_note("a \xF0\x9F\x98\x80 b\xE2\x82\xAC").remove_symbols().at(0) == "a  b");
    REQUIRE(pluss::make_note("\xC4\xB0stanbul").strip_accents().at(0) == "Istanbul");
    REQUIRE(pluss::make_note("\xED\x95\x9C").strip_accents().at(0) == "\xED\x95\x9C");
  }

  SECTION("Unicode spaces separate words") {
    const auto t = pluss::make_note("a\xC2\xA0" "b\xE3\x80\x80" "c d");
    const auto parts = t.split_whitespace();
    REQUIRE(parts.tokens().numel() == 4);
    REQUIRE(t.collapse_whitespace().at(0) == "a b c d");
    REQUIRE(bools(pluss::make_note({"\xC2\xA0", " \xE3\x80\x80"}).is_blank()) == std::vector<int>{1, 1});
  }

  SECTION("ASCII behaviour is still reachable") {
    const auto mixed = pluss::make_note({"caf\xC3\xA9", "abc"});
    REQUIRE(mixed.keep_ascii().keep_alpha().at(0) == "caf");
    REQUIRE(bools(mixed.is_alpha()) == std::vector<int>{1, 1});
    REQUIRE(bools(mixed.is_ascii().bools().empty() ? mixed.is_alpha() : mixed.is_ascii()) ==
            std::vector<int>{0, 1});
  }
}
