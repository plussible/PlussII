#include <catch2/catch_test_macros.hpp>
#include <pluss/pluss.h>
#include <sstream>

#include <string>
#include <vector>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

namespace {
Archive sample() {
  return Archive({Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
                  Catalog({{"score", Stream(pluss::make_series({2.0, 7.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0}))}})},
                 Stream(pluss::make_note({"mon", "tue"})));
}
std::string message_of(const auto& call) {
  try {
    call();
  } catch (const pluss::Error& e) {
    return e.message();
  }
  return {};
}
void names_archive_only(const std::string& text) {
  INFO(text);
  CHECK(!text.empty());
  CHECK(text.find("Archive") != std::string::npos);
  for (const char* inner : {"Catalog", "DataFrame", "Shelf", "Atlas", "Stream"}) CHECK(text.find(inner) == std::string::npos);
}
}  // namespace

TEST_CASE("archive errors from the catalogs it works on name the archive", "[archive][errors]") {
  const auto data = sample();
  const auto text = Archive({Catalog({{"city", Stream(pluss::make_note({"Accra", "Tema"}))}})});
  names_archive_only(message_of([&] { (void)data.keys({"price"}); }));
  names_archive_only(message_of([&] { (void)data.drop({"price"}); }));
  names_archive_only(message_of([&] { (void)data.rename("price", "cost"); }));
  names_archive_only(message_of([&] { (void)data.tl().year(); }));
  names_archive_only(message_of([&] { (void)text.ts().diff(); }));
  names_archive_only(message_of([&] { (void)text.fillnan(pluss::mic::FillValue("n/a")); }));
}

TEST_CASE("archive label and depth reduction errors name the archive", "[archive][errors]") {
  const auto data = sample();
  names_archive_only(message_of([&] { (void)data.label().pos("sun"); }));
  names_archive_only(message_of([&] { (void)data.label().slice("tue", "mon"); }));
  names_archive_only(message_of([&] { (void)data.label().align(Stream(pluss::make_note({"sun"}))); }));
  pluss::kindle::ArchiveDepthReduceOptions strict;
  strict.keys = pluss::kindle::Align::Strict;
  const auto uneven = Archive({Catalog({{"a", Stream(pluss::make_series({1.0}))}}), Catalog({{"a", Stream(pluss::make_series({1.0}))}, {"b", Stream(pluss::make_series({2.0}))}})});
  names_archive_only(message_of([&] { (void)uneven.sum_depth(strict); }));
  names_archive_only(message_of([&] { (void)data.tabelize(); }));
}

TEST_CASE("archive cast reads unreadable text as missing and raises for unreadable dates", "[archive][cast]") {
  const auto text = Archive({Catalog({{"a", Stream(pluss::make_note({"1", "pear"}))}})});
  CHECK(message_of([&] { (void)text.cast().series(); }).empty());
  const auto dates = Archive({Catalog({{"d", Stream(pluss::make_note({"soon"}))}})});
  names_archive_only(message_of([&] { (void)dates.cast().timeline(); }));
}

TEST_CASE("archive fillinvalid leaves text keys as they are", "[archive][fill]") {
  const auto mixed = Archive({Catalog({{"city", Stream(pluss::make_note({"Accra"}))}, {"score", Stream(pluss::make_series({1.5}))}})});
  CHECK(message_of([&] { (void)mixed.fillinvalid(pluss::mic::FillValue(0.0)); }).empty());
}

TEST_CASE("archive time-series and time-feature errors name the archive", "[archive][errors]") {
  const auto data = sample();
  names_archive_only(message_of([&] { (void)data.ts().sort(); }));
  names_archive_only(message_of([&] { (void)data.ts().resample("1D").sum(); }));
}

TEST_CASE("archive null and NaN methods take keys and all, as DataFrame does", "[archive][null]") {
  const auto data = Archive({Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}))},
                                      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}), pluss::make_series({true, true, false}))}})});
  CHECK(data.dropnull().catalog(0).nentries() == 1);
  CHECK(data.dropnull({"score"}).catalog(0).nentries() == 2);
  CHECK(data.dropnull({}, true).catalog(0).nentries() == 3);
  const std::vector<std::string_view> names{"visits"};
  CHECK(data.dropnull(names).catalog(0).nentries() == 2);
  CHECK(data.dropnan({"score"}).catalog(0).nentries() == 3);
  names_archive_only(message_of([&] { (void)data.dropnull({"price"}); }));
  pluss::table::DataFrame::DropOptions options;
  options.features = {"score", "visits"};
  options.threshold = 2;
  CHECK(data.dropnull(options).catalog(0).nentries() == 1);
}

TEST_CASE("archive null predicates accept a policy and count kinds", "[archive][null]") {
  const auto data = Archive({Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0}))}})});
  pluss::kindle::TabelizePolicy outer;
  outer.align = pluss::kindle::Align::Outer;
  CHECK(data.isabsent().catalog(0).keys({"visits"}).nentries() == 3);
  CHECK(data.isnull(outer).catalog(0).keys({"visits"}).nentries() == 3);
  CHECK(data.notnull(outer).catalog(0).keys({"score"}).nentries() == 3);
  CHECK(data.fillabsent(pluss::mic::FillValue(0.0)).catalog(0).minentries() == 3);
  CHECK(data.count_kinds().depth() == 1);
  pluss::kindle::TabelizePolicy strict;
  strict.align = pluss::kindle::Align::Strict;
  names_archive_only(message_of([&] { (void)data.isabsent(strict); }));
}

TEST_CASE("archive tabelize pads across catalogs only when asked", "[archive][tabelize]") {
  const auto data = Archive({Catalog({{"a", Stream(pluss::make_series({1.0, 2.0, 3.0}))}}), Catalog({{"a", Stream(pluss::make_series({4.0, 5.0}))}})});
  const auto text = message_of([&] { (void)data.tabelize(); });
  names_archive_only(text);
  CHECK(text.find("Outer") != std::string::npos);
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Outer;
  CHECK(data.tabelize(policy).ncases() == 3);
  policy.align = pluss::kindle::Align::Inner;
  CHECK(data.tabelize(policy).ncases() == 2);
  policy.align = pluss::kindle::Align::Outer;
  policy.fill = pluss::kindle::FillPolicy::Scalar;
  policy.fill_scalar = pluss::mic::FillValue(0.0);
  CHECK(data.tabelize(policy).ncases() == 3);
}

TEST_CASE("archive astype reads text as numbers like DataFrame, unreadable text becomes missing", "[archive][cast]") {
  const auto data = Archive({Catalog({{"code", Stream(pluss::make_note({"12", "Accra"}))}})});
  const auto converted = data.astype(pluss::codem::ScalarType::Int32);
  CHECK(converted.catalog(0).keys({"code"}).nentries() == 2);
  CHECK(converted.invalid().catalog(0).keys({"code"}).nentries() == 2);
}

// ---- Axel: the same checks as Archive, with registries and slots.
namespace {
using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;
void names_axel_only(const std::string& text) {
  INFO(text);
  CHECK(!text.empty());
  CHECK(text.find("Axel") != std::string::npos);
  for (const char* inner : {"Registry", "DataFrame", "Shelf", "Atlas", "Slot", "Catalog", "Archive"}) CHECK(text.find(inner) == std::string::npos);
}
}  // namespace

TEST_CASE("axel errors from the registries it works on name the axel", "[axel][errors]") {
  const auto data = Axel({Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}}), Registry({{"score", Slot(pluss::make_series({2.0, 7.0}))}})});
  names_axel_only(message_of([&] { (void)data.tracks({"price"}); }));
  names_axel_only(message_of([&] { (void)data.drop({"price"}); }));
  names_axel_only(message_of([&] { (void)data.tl().year(); }));
  names_axel_only(message_of([&] { (void)data.dropnull({"price"}); }));
}

TEST_CASE("axel null methods take fields and all, and tabelize pads only when asked", "[axel][null]") {
  const auto data = Axel({Registry({{"a", Slot(pluss::make_series({1.0, 2.0, 3.0}))}}), Registry({{"a", Slot(pluss::make_series({4.0, 5.0}))}})});
  const auto text = message_of([&] { (void)data.tabelize(); });
  names_axel_only(text);
  CHECK(text.find("Outer") != std::string::npos);
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Outer;
  CHECK(data.tabelize(policy).ncases() == 3);
  policy.align = pluss::kindle::Align::Inner;
  CHECK(data.tabelize(policy).ncases() == 2);
  const auto masked = Axel({Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}), pluss::make_series({true, true, false}))}})});
  CHECK(masked.dropnull().registry(0).maxstate() == 1);
  CHECK(masked.dropnull({"score"}).registry(0).maxstate() == 2);
  CHECK(masked.dropnull({}, true).registry(0).maxstate() == 3);
  CHECK(masked.count_kinds().depth() == 1);
  CHECK(data.isabsent().depth() == 2);
  pluss::kindle::TabelizePolicy strict;
  strict.align = pluss::kindle::Align::Strict;
  const auto uneven = Axel({Registry({{"a", Slot(pluss::make_series({1.0, 2.0, 3.0}))}, {"b", Slot(pluss::make_series({4.0, 5.0}))}})});
  names_axel_only(message_of([&] { (void)uneven.isabsent(strict); }));
  CHECK(data.fillabsent(pluss::mic::FillValue(0.0)).depth() == 2);
}

TEST_CASE("registry and axel fillinvalid leave text tracks as they are", "[axel][fill]") {
  using pluss::scribble::Axel;
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  const Registry mixed({{"city", Slot(pluss::make_note({"Accra"}))}, {"score", Slot(pluss::make_series({1.5}))}});
  CHECK(message_of([&] { (void)mixed.fillinvalid(pluss::mic::FillValue(0.0)); }).empty());
  const Axel stack({mixed, mixed});
  CHECK(message_of([&] { (void)stack.fillinvalid(pluss::mic::FillValue(0.0)); }).empty());
}

TEST_CASE("axel concat_depth never drops labels silently", "[axel][concat]") {
  const auto labelled = Axel({Registry({{"a", Slot(pluss::make_series({1.0}))}})}, Slot(pluss::make_note({"mon"})));
  const auto plain = Axel({Registry({{"a", Slot(pluss::make_series({2.0}))}})});
  const auto text = message_of([&] { (void)labelled.concat_depth(plain); });
  names_axel_only(text);
  CHECK(text.find("depth labels") != std::string::npos);
  CHECK(!message_of([&] { (void)plain.concat_depth(labelled); }).empty());
  CHECK(labelled.concat_depth(labelled).depth() == 2);
  CHECK(labelled.concat_depth(Axel(std::vector<Registry>{})).labels().has_value());
}

TEST_CASE("atlas errors from the frames it works on name the atlas", "[atlas][errors]") {
  using pluss::table::Atlas;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const auto data = Atlas({DataFrame({{"score", Shelf(pluss::make_series({1.0, 2.0}))}})});
  const auto text = message_of([&] { (void)data.tl().year(); });
  CHECK(text.find("Atlas") != std::string::npos);
  for (const char* inner : {"DataFrame", "Shelf", "Archive", "Axel", "Catalog", "Registry"}) CHECK(text.find(inner) == std::string::npos);
  const auto zone = Atlas({DataFrame({{"when", Shelf(pluss::make_timeline({"2024-01-31T09:15:30Z"}))}})});
  const auto unknown = message_of([&] { (void)zone.tl().tz("Mars/Olympus"); });
  CHECK(unknown.rfind("Atlas::tl().tz: ", 0) == 0);
  CHECK(unknown.find("Unknown timezone") != std::string::npos);
  const auto archive_zone = Archive({Catalog({{"when", Stream(pluss::make_timeline({"2024-01-31T09:15:30Z"}))}})});
  CHECK(message_of([&] { (void)archive_zone.tl().tz("Mars/Olympus"); }).rfind("Archive::tl().tz: ", 0) == 0);
}

TEST_CASE("an undefined atlas prints as undefined", "[atlas][display]") {
  const pluss::table::Atlas data;
  CHECK(data.to_string() == "table::Atlas <undefined>");
  std::ostringstream out;
  out << data;
  CHECK(out.str().find("<undefined>") != std::string::npos);
}
