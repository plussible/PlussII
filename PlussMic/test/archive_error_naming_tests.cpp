#include <catch2/catch_test_macros.hpp>
#include <pluss/pluss.h>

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
