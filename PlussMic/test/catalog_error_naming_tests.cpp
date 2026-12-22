#include <catch2/catch_test_macros.hpp>
#include <pluss/pluss.h>

#include <string>
#include <string_view>
#include <vector>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

namespace {
Catalog sample() {
  return Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))},
                  {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}});
}
std::string message_of(const auto& call) {
  try {
    call();
  } catch (const pluss::Error& e) {
    return e.message();
  }
  return {};
}
}  // namespace

TEST_CASE("catalog errors name the catalog, not the frame it uses inside", "[catalog][errors]") {
  const auto data = sample();
  const std::vector<std::string_view> missing{"height"};
  for (const auto& text : {message_of([&] { (void)data.top("height", 1); }), message_of([&] { (void)data.bottom("height", 1); }),
                           message_of([&] { (void)data.arrange({"height"}); }), message_of([&] { (void)data.reorder({"height"}); }),
                           message_of([&] { (void)data.drop_duplicates(missing); })}) {
    INFO(text);
    CHECK(!text.empty());
    CHECK(text.find("DataFrame") == std::string::npos);
    CHECK(text.find("Shelf") == std::string::npos);
    CHECK(text.find("Catalog") != std::string::npos);
    CHECK(text.find("unknown key 'height'") != std::string::npos);
  }
}

TEST_CASE("a negative row count is refused by name", "[catalog][errors]") {
  const auto data = sample();
  CHECK(message_of([&] { (void)data.top("score", -1); }).find("Catalog::top: n must be >= 0") != std::string::npos);
  CHECK(message_of([&] { (void)data.bottom("score", -1); }).find("Catalog::bottom: n must be >= 0") != std::string::npos);
}

TEST_CASE("an undefined catalog is refused by every row method", "[catalog][errors]") {
  const Catalog none;
  CHECK(!message_of([&] { (void)none.top("score", 1); }).empty());
  CHECK(!message_of([&] { (void)none.shift(); }).empty());
  CHECK(!message_of([&] { (void)none.rank(); }).empty());
  CHECK(!message_of([&] { (void)none.duplicated(); }).empty());
  CHECK(!message_of([&] { (void)none.transpose(); }).empty());
}

TEST_CASE("top and bottom keep whole rows, and ignore a missing value", "[catalog][rows]") {
  const auto data = Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
                             {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))}});
  const auto best = data.top("score", 2);
  CHECK(best.keys("visits").as_series().host<double>() == std::vector<double>{30.0, 10.0});
  const auto worst = data.bottom("score", 2);
  CHECK(worst.keys("visits").as_series().host<double>() == std::vector<double>{40.0, 10.0});
}

TEST_CASE("a reduction leaves a key that is not numbers out, as DataFrame leaves out a column", "[catalog][reduce]") {
  const auto words = Catalog({{"city", Stream(pluss::make_note({"Accra", "Tema"}))}, {"score", Stream(pluss::make_series({1.0, 2.0}))}});
  const auto frame = pluss::table::DataFrame({{"city", pluss::table::Shelf(pluss::make_note({"Accra", "Tema"}))},
                                              {"score", pluss::table::Shelf(pluss::make_series({1.0, 2.0}))}});
  const auto first = [](const pluss::table::Shelf& shelf) { return shelf.as_series().host<double>().at(0); };
  for (const auto& total : {words.sum(), words.mean(), words.min(), words.max(), words.std(), words.var()}) {
    CHECK(total.size() == 1);
  }
  CHECK(first(words.sum().to_shelf()) == first(frame.sum()));
  CHECK(first(words.mean().to_shelf()) == first(frame.mean()));
  CHECK(first(words.std().to_shelf()) == first(frame.std()));
}

TEST_CASE("a reduction across keys honours skipnull and names errors for Catalog", "[catalog][reduce]") {
  const auto gap = Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
                            {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))}});
  CHECK(gap.sum().size() == 2);
  pluss::kindle::CatalogReduceOptions strict_options;
  strict_options.skipnull = false;
  const auto strict = gap.sum(strict_options);
  CHECK(strict.nnull() == 1);
  CHECK(message_of([&] { (void)gap.all(); }).rfind("Catalog::all", 0) == 0);
}

TEST_CASE("an error names the Catalog call that was made", "[catalog][errors]") {
  const auto data = Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))}});
  const auto short_flags = pluss::make_series({true, false});
  CHECK(message_of([&] { (void)data.where(short_flags); }).rfind("Catalog::where", 0) == 0);
  CHECK(message_of([&] { (void)data.filter(short_flags); }).rfind("Catalog::filter", 0) == 0);
  auto edited = data;
  CHECK(message_of([&] { edited.rename_("height", "tall"); }).rfind("Catalog::rename_", 0) == 0);
  CHECK(message_of([&] { (void)data.rename("height", "tall"); }).rfind("Catalog::rename:", 0) == 0);
  CHECK(message_of([&] { (void)data.tally(std::vector<std::string_view>{"height"}); }).find("unknown key 'height'") != std::string::npos);
}

TEST_CASE("place names a missing anchor as a key", "[catalog][errors]") {
  const auto data = Catalog({{"a", Stream(pluss::make_series({1.0}))}, {"b", Stream(pluss::make_series({2.0}))}});
  CHECK(message_of([&] { (void)data.place("b", "height"); }).find("unknown anchor key 'height'") != std::string::npos);
  CHECK(message_of([&] { (void)data.place("c", Stream(pluss::make_series({3.0})), "height"); }).find("unknown anchor key 'height'") != std::string::npos);
  CHECK(data.place("b", "a").keys() == std::vector<std::string>({"b", "a"}));
}

TEST_CASE("file errors name the Catalog call, not the loader inside", "[catalog][errors]") {
  const auto loads = {message_of([&] { (void)Catalog::load_csv("no_such_file.csv"); }), message_of([&] { (void)Catalog::load_json("no_such_file.json"); }),
                      message_of([&] { (void)Catalog::from_json("not json"); })};
  const char* names[] = {"Catalog::load_csv:", "Catalog::load_json:", "Catalog::from_json:"};
  std::size_t i = 0;
  for (const auto& text : loads) CHECK(text.rfind(names[i++], 0) == 0);
  const auto data = Catalog({{"a", Stream(pluss::make_series({1.0}))}});
  CHECK(message_of([&] { data.save_as("xyz", "never_written.xyz"); }).rfind("Catalog::save_as:", 0) == 0);
}

TEST_CASE("join family errors name the call that was made", "[catalog][errors]") {
  const auto left = Catalog({{"id", Stream(pluss::make_series({1.0, 2.0}))}});
  const auto right = Catalog({{"id", Stream(pluss::make_series({2.0, 3.0}))}});
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"height"};
  spec.right_keys = {"id"};
  CHECK(message_of([&] { (void)left.join(right, spec); }).rfind("Catalog::join:", 0) == 0);
  CHECK(message_of([&] { (void)left.join_detailed(right, spec); }).rfind("Catalog::join_detailed:", 0) == 0);
  CHECK(message_of([&] { (void)left.merge(right, "height"); }).rfind("Catalog::merge:", 0) == 0);
  const Catalog none;
  CHECK(message_of([&] { (void)none.compare(right); }).rfind("Catalog::compare", 0) == 0);
}

TEST_CASE("extend refuses a repeated label in its own words", "[catalog][errors]") {
  const auto left = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0})).with_label(pluss::table::Shelf(pluss::make_note({"a", "b"})))}});
  const auto right = Catalog({{"v", Stream(pluss::make_series({3.0, 4.0})).with_label(pluss::table::Shelf(pluss::make_note({"b", "c"})))}});
  CHECK(message_of([&] { (void)left.extend(right, pluss::table::FrameMatchRule::Unite, false, true); }).rfind("Catalog::extend: a label appears in both", 0) == 0);
  CHECK(left.extend(right).keys("v").size() == 4);
}

TEST_CASE("derive, observe and matmul errors name the Catalog call", "[catalog][errors]") {
  const auto data = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0}))}, {"w", Stream(pluss::make_series({3.0, 4.0}))}});
  CHECK(message_of([&] { (void)data.derive("v", "w", "pow3"); }).rfind("Catalog::derive:", 0) == 0);
  CHECK(message_of([&] { (void)data.observe(9); }).rfind("Catalog::observe:", 0) == 0);
  CHECK(message_of([&] { (void)data.observe(-3); }).rfind("Catalog::observe:", 0) == 0);
  CHECK(data.observe(-1).nentries() == 2);
  const auto three = Catalog({{"a", Stream(pluss::make_series({1.0, 2.0, 3.0}))}});
  CHECK(message_of([&] { (void)data.matmul(three); }).rfind("Catalog::matmul:", 0) == 0);
}

TEST_CASE("pivot, contingency and unstack errors speak of keys and levels", "[catalog][errors]") {
  const auto sales = Catalog({{"region", Stream(pluss::make_note({"N", "S"}))}, {"q", Stream(pluss::make_note({"q1", "q1"}))}, {"amt", Stream(pluss::make_series({1.0, 2.0}))}});
  const auto pivot_msg = message_of([&] { (void)sales.pivot("region", "zzz", "amt"); });
  CHECK(pivot_msg.rfind("Catalog::pivot:", 0) == 0);
  CHECK(pivot_msg.find("unknown key 'zzz'") != std::string::npos);
  CHECK(message_of([&] { (void)sales.pivot_table("region", "zzz", "amt"); }).rfind("Catalog::pivot_table:", 0) == 0);
  CHECK(message_of([&] { (void)sales.contingency("region", "zzz"); }).rfind("Catalog::contingency: unknown key 'zzz'", 0) == 0);
  const auto flat = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0}))}});
  const auto text = message_of([&] { (void)flat.unstack("v"); });
  CHECK(text.find("case label") == std::string::npos);
  CHECK(text.rfind("Catalog::unstack:", 0) == 0);
}

TEST_CASE("factor and query errors name the call made", "[catalog][errors]") {
  const auto data = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0}))}});
  CHECK(message_of([&] { (void)data.factor("zzz"); }).rfind("Catalog::factor: unknown key 'zzz'", 0) == 0);
  CHECK(message_of([&] { (void)data.query([](const Catalog&) { return pluss::make_series({1.0, 2.0}); }); }).rfind("Catalog::query:", 0) == 0);
}

TEST_CASE("text methods name the call and say key", "[catalog][errors]") {
  const auto data = Catalog({{"t", Stream(pluss::make_note({"a b", "c"}))}});
  CHECK(message_of([&] { (void)data.clean("zzz"); }).rfind("Catalog::clean: unknown key 'zzz'", 0) == 0);
  CHECK(message_of([&] { (void)data.grep("zzz", "a"); }).rfind("Catalog::grep: unknown key 'zzz'", 0) == 0);
  CHECK(message_of([&] { (void)data.featurize("zzz"); }).rfind("Catalog::featurize: unknown key 'zzz'", 0) == 0);
  CHECK(message_of([&] { (void)data.tfidf("zzz"); }).rfind("Catalog::tfidf: unknown key 'zzz'", 0) == 0);
  CHECK(message_of([&] { (void)data.stats("zzz", "mean"); }).rfind("Catalog::stats: unknown key 'zzz'", 0) == 0);
  CHECK(message_of([&] { (void)data.keywords("zzz"); }).rfind("Catalog::keywords: unknown key 'zzz'", 0) == 0);
  CHECK(message_of([&] { (void)data.similarity("t", "zzz"); }).rfind("Catalog::similarity: unknown key 'zzz'", 0) == 0);
}

TEST_CASE("cast errors name the Catalog", "[catalog][errors]") {
  const auto words = Catalog({{"n", Stream(pluss::make_note({"x"}))}});
  const auto dur = message_of([&] { (void)words.cast().duration(); });
  CHECK(dur.rfind("Catalog", 0) == 0);
  CHECK(dur.find("Stream") == std::string::npos);
  const auto when = message_of([&] { (void)words.cast().timeline(); });
  CHECK(when.rfind("Catalog::cast(Timeline):", 0) == 0);
}

TEST_CASE("accessor and search errors speak of the Catalog", "[catalog][errors]") {
  const auto mixed = Catalog({{"city", Stream(pluss::make_note({"a"}))}, {"v", Stream(pluss::make_series({1.0}))}});
  const auto nt = message_of([&] { (void)mixed.nt().upper(); });
  CHECK(nt.find("Stream") == std::string::npos);
  CHECK(nt.rfind("Catalog", 0) == 0);
  const auto tl = message_of([&] { (void)mixed.tl().year(); });
  CHECK(tl.find("Stream") == std::string::npos);
  const auto labelled = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0})).with_label(pluss::table::Shelf(pluss::make_note({"a", "b"})))}});
  const auto found = message_of([&] { (void)labelled.search().labels("zz"); });
  CHECK(found.find("DataFrame") == std::string::npos);
  CHECK(found.rfind("Catalog::search().labels:", 0) == 0);
}

TEST_CASE("sql and direct cast errors speak of the Catalog", "[catalog][errors]") {
  const auto data = Catalog({{"v", Stream(pluss::make_series({1.0}))}, {"t", Stream(pluss::make_note({"x"}))}});
  const auto sql = message_of([&] { (void)data.sql().execute("SELECT v FROM nope"); });
  CHECK(sql.find("DataFrame") == std::string::npos);
  CHECK(sql.rfind("Catalog::sql().execute", 0) == 0);
  const auto cast = message_of([&] { (void)data.keys({"t"}).cast(pluss::table::ShelfCastTarget::Timeline); });
  CHECK(cast.rfind("Catalog", 0) == 0);
}

TEST_CASE("clean keeps the other keys, and transform names its own errors", "[catalog][errors]") {
  const auto data = Catalog({{"text", Stream(pluss::make_note({"Hello, World!", " fine  day "}))}, {"id", Stream(pluss::make_series({1.0, 2.0}))}});
  const auto cleaned = data.clean("text");
  CHECK(cleaned.nkeys() == 2);
  CHECK(cleaned.keys("text").size() == 2);
  CHECK(cleaned.keys("id").as_series().host<double>() == std::vector<double>{1.0, 2.0});
  const auto text = message_of([&] { (void)data.transform([](const Stream& s) { return s.head(1); }); });
  CHECK(text.find("Catalog::transform") != std::string::npos);
  CHECK(text.find("Catalog::map") == std::string::npos);
}

TEST_CASE("rename_ keeps the title", "[catalog][title]") {
  auto data = Catalog({{"score", Stream(pluss::make_series({1.0, 2.0}))}});
  data.title_("Sales").rename_("score", "points");
  CHECK(data.title() == "Sales");
  CHECK(data.copy().title() == "Sales");
}
