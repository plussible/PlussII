#include "../src/doc/doc.h"
#include "../tools/pluss_cli/doc_command.h"
#include "../tools/pluss_cli/version_command.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace {

int failures = 0;

void require(bool condition, const std::string& message) {
  if (!condition) {
    std::cerr << "core doc test failed: " << message << '\n';
    ++failures;
  }
}

void write(const std::filesystem::path& path, const std::string& text) {
  std::filesystem::create_directories(path.parent_path());
  std::ofstream(path, std::ios::binary) << text;
}

}  // namespace

int main() {
  namespace fs = std::filesystem;
  using namespace pluss::tils::doc_detail;

  // The cache folder is a temporary one, so the test neither reads nor leaves anything in the user's.
  const fs::path home = fs::temp_directory_path() / "pluss_doc_home";
  std::error_code ignored;
  fs::remove_all(home, ignored);
  fs::create_directories(home);
#if defined(_WIN32)
  _putenv_s("LOCALAPPDATA", home.string().c_str());
#else
  setenv("HOME", home.c_str(), 1);
  setenv("XDG_CACHE_HOME", home.c_str(), 1);
#endif

  // Pages are read from a folder laid out like the sources, so the test needs no network.
  const fs::path docs = fs::temp_directory_path() / "pluss_doc_test";
  fs::remove_all(docs, ignored);
  write(docs / "PlussQit/docs/sphinx/api/series/sum.md",
        "# Series::sum\n\n[Back to Series API Reference](../../series_api_reference.md)\n\n```{raw} html\n<meta name=\"x\" content=\"y\">\n```\n\n"
        "Adds up the elements.\n\n\n\n```cpp\nauto s = x.sum();\n```\n");
  write(docs / "PlussQit/docs/sphinx/series_api_reference.md", "# Series API Reference\n\nThe tensor type.\n");
  write(docs / "PlussMic/docs/sphinx/api/dataframe/show.md", "# DataFrame::show\n\nShows a frame.\n");
#if defined(_WIN32)
  _putenv_s("PLUSS_DOCS_DIR", docs.string().c_str());
#else
  setenv("PLUSS_DOCS_DIR", docs.c_str(), 1);
#endif

  // The documentation bundled in a download: a one-page pack made by tools/bundle_docs.py, laid
  // out as <prefix>/share/pluss/docs/docs.pack. It is read when PLUSS_DOCS_DIR does not have the page.
  {
    const fs::path prefix = fs::temp_directory_path() / "pluss_doc_prefix";
    fs::remove_all(prefix, ignored);
    const std::string pack = std::string("\x50\x4c\x44\x4f\x43\x50\x4b\x31\x01\x00\x00\x00\x26\x00\x50\x6c\x75\x73\x73\x51\x69\x74\x2f\x64\x6f\x63\x73\x2f\x73\x70\x68\x69\x6e\x78\x2f\x61\x70\x69\x2f\x73\x65\x72\x69\x65\x73\x2f\x73\x75\x6d\x2e\x6d\x64\x44\x00\x00\x00\x00\x00\x00\x00\x35\x00\x00\x00\x36\x00\x00\x00\x53\x56\x08\x4e\x2d\xca\x4c\x2d\xb6\xb2\x2a\x2e\xcd\xe5\xe2\x72\x2b\xca\xcf\x55\x28\xc9\x48\x55\x48\x2a\xcd\x4b\xc9\x49\xb5\x52\x48\x4c\x49\x29\x56\x28\x2d\x00\x8b\xa5\xe6\xa4\xe6\xa6\xe6\x95\x14\xeb\x71\x01\x00", 121);
    write(prefix / "share/pluss/docs/docs.pack", pack);
    const auto page = find("Series::sum");
    std::string why;
#if defined(_WIN32)
    _putenv_s("PLUSS_DOCS_DIR", "");
#else
    unsetenv("PLUSS_DOCS_DIR");
#endif
    const std::string text = *markdown(*page, prefix.string(), &why);
    require(text.find("From the bundle: adds up the elements.") != std::string::npos, "a page is read from the bundled documentation: " + why);
    const std::string file = file_of(*page, prefix.string(), &why);
    require(!file.empty() && file.find("sum.md") != std::string::npos, "a bundled page can be written out for an editor");
    fs::remove_all(prefix, ignored);
#if defined(_WIN32)
    _putenv_s("PLUSS_DOCS_DIR", docs.string().c_str());
#else
    setenv("PLUSS_DOCS_DIR", docs.c_str(), 1);
#endif
  }

  // Finding pages by name: exact, case-insensitive, dotted, and a type by its bare name.
  const auto sum = find("Series::sum");
  require(sum && sum->title == "Series::sum" && sum->slug == "qit/api/series/sum", "a method page is found by its title");
  require(sum && sum->url == "https://plussible.org/docs/qit/api/series/sum", "the website address is the page's slug");
  require(find("series.SUM") && find("series.SUM")->slug == sum->slug, "case and '.' do not matter");
  const auto type = find("Series");
  require(type && type->title == "Series API Reference", "a bare type name finds the type's own page");
  require(!find("Series::nonexistentmember"), "an unknown name finds nothing");
  require(!find(""), "an empty name finds nothing");

  // Reading a page: the site's navigation and raw HTML are removed, blank runs collapsed.
  const std::string text = terminal_text(*markdown(*sum, ""));
  require(text.find("Adds up the elements.") != std::string::npos && text.find("auto s = x.sum();") != std::string::npos, "the body and its code are kept");
  require(text.find("Back to") == std::string::npos && text.find("<meta") == std::string::npos, "navigation and raw HTML are removed");
  require(text.find("\n\n\n") == std::string::npos, "runs of blank lines are collapsed");

  // A method through its accessor, and the members of a type.
  require(named("Series", "movmean").size() == 1 && named("", "movmean").size() == 1, "an accessor's method needs no accessor");
  require(named("DataFrame", "movmean").empty(), "another type's method is not taken");
  const auto held = members("Series");
  require(held.size() > 100 && std::all_of(held.begin(), held.end(), [](const DocPage& page) { return page.title.starts_with("Series::"); }),
          "the members of a type");

  // The short view of pluss doc: signatures, what it does and the first example, however the page labels it.
  const auto shown = [](const std::string& page) {
    std::ostringstream out;
    require(pluss_cli::doc::brief(pluss_cli::doc::lines_of(page), out), "a page with signatures has a short view");
    return out.str();
  };
  for (const std::string heading : {"## Examples\n\nExample 1. Plain.\n", "## Practical Examples\n\n### Example 1\n\nExample 1 shows it.\n",
                                    "## Example 1: Titled\n", "## Example: Unnumbered\n", "## Examples\n"}) {
    const std::string view = shown("# X::f\n\n## Signature\n\n```cpp\nint X::f() const\n```\n\n## What It Does\n\n`f()` returns one.\n\n" + heading +
                                   "\n```cpp\nfirst_code();\n```\n\n```text\nfirst output\n```\n\n## Example 2: Later\n\n```cpp\nsecond_code();\n```\n");
    require(view.find("int X::f() const") != std::string::npos && view.find("f() returns one.") != std::string::npos, "signatures and summary: " + heading);
    require(view.find("first_code();") != std::string::npos && view.find("first output") != std::string::npos, "the first example and its output: " + heading);
    require(view.find("second_code();") == std::string::npos, "only the first example: " + heading);
  }
  std::ostringstream none;
  require(!pluss_cli::doc::brief(pluss_cli::doc::lines_of("# A guide\n\nWords.\n"), none), "a guide has no short view");

  // What is said when there is no page: spellings, other owners of the method, and the next command to run.
  require(!types_like("Seris").empty() && types_like("Seris").front() == "Series", "a misspelled type is suggested");
  const auto said = [](const std::string& name) {
    std::ostringstream out;
    pluss_cli::doc::suggest(name, "", out);
    return out.str();
  };
  require(said("DataFrame::movmean").find("Series::StatAccessor::movmean") != std::string::npos, "another type's method is offered");
  require(said("DataFrame::movmena").find("Series::StatAccessor::movmean") != std::string::npos, "and when it is misspelled too");
  require(said("Series::average").find("Series::mean\n") == std::string::npos, "meaning needs the download's index");
  require(said("Series::average").find("average_precision") == std::string::npos, "a name inside a longer one is not a misspelling");
  require(said("Series::sun").find("Did you mean:\n") != std::string::npos, "a misspelling is asked back");
  require(said("DataFrame::movmean").find("movmean is a method of:\n") != std::string::npos, "a method of another type is said to be one");
  // The likeliest slip comes first.
  require(search("Series::sun").front().title == "Series::sum", "a neighbouring key on the commonest name");
  require(search("Series::cumsun").front().title == "Series::cumsum", "a neighbouring key before two mistakes");
  require(search("movmena").front().title == "Series::StatAccessor::movmean", "swapped letters are one slip");
  require(search("cumsun").front().title == "Series::cumsum", "between equals, the type with the most pages");
  require(said("xyzzyq").find("pluss ask \"xyzzyq\"") != std::string::npos, "with nothing close, the command to search with is given");

  // A name that matches nothing has close ones.
  require(!find("Series::sun"), "a near miss is not a page");
  const auto near = search("Series::sun");
  require(std::any_of(near.begin(), near.end(), [](const DocPage& page) { return page.title == "Series::sum"; }),
          "a near miss lists the page that was meant");
  require(!search("sum", 5).empty() && search("sum", 3).size() <= 3, "search returns at most the limit");

  fs::remove_all(docs, ignored);
  fs::remove_all(home, ignored);
  if (failures == 0) std::cout << "core doc tests passed\n";
  {
    using pluss_cli::version::notice;
    using pluss_cli::version::parse;
    const std::string list = R"({"version":"0.0.7","transient":{"published":"2026-12-15","revision":"abcdef0123456789abcdef0123456789abcdef01"}})";
    require(parse("0.0.10") && (*parse("0.0.10") > *parse("0.0.9")), "versions compare by number, not by text");
    require(!parse("0.0") && !parse("0.0.x") && !parse("") && !parse("1..2"), "text that is not a version is refused");
    require(notice(list, "steady", "0.0.6", "").find("0.0.7") != std::string::npos, "an older Steady is told of the newer one");
    require(notice(list, "steady", "0.0.7", "").empty() && notice(list, "steady", "0.1.0", "").empty(), "a current or newer Steady is told nothing");
    require(notice(list, "transient", "0.0.6", "1234567890ab1234").find("newer Transient") != std::string::npos, "another Transient revision is told of the newer one");
    require(notice(list, "transient", "0.0.6", "abcdef0123456789").empty(), "the published Transient revision is told nothing");
    require(notice(list, "transient", "0.0.6", "").empty() && notice(list, "development", "0.0.1", "ffffffffffff").empty(), "an unstamped or source build is not compared");
    require(notice("not json", "steady", "0.0.6", "").empty() && notice("{}", "transient", "0.0.6", "abcdef0123456789").empty(), "a list that cannot be read says nothing");
  }
  {
    using namespace pluss_cli::version;
    const std::string sums =
        "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa  plussii-cpp-0.0.7-Darwin-arm64-mps.zip\n"
        "BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB  plussii-cpp-0.0.7-Darwin-arm64.zip\n"
        "cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc *plussii-cpp-transient-Linux-x86_64.zip\r\n";
    const auto mps = choose(sums, "Darwin-arm64-mps"), cpu = choose(sums, "Darwin-arm64"), linux_zip = choose(sums, "Linux-x86_64");
    require(mps && mps->file == "plussii-cpp-0.0.7-Darwin-arm64-mps.zip" && mps->version == "0.0.7", "the archive with the GPU backend is chosen by its name");
    require(cpu && cpu->file == "plussii-cpp-0.0.7-Darwin-arm64.zip" && cpu->checksum == std::string(64, 'b'), "the plain archive is not mistaken for it, and its checksum is lower-case");
    require(linux_zip && linux_zip->version == "transient", "a Transient line, with a star and a carriage return, is read");
    require(!choose(sums, "Windows-AMD64") && !choose(sums, ""), "a machine with no archive gets none");
    require(newer(*cpu, "steady", "0.0.6", "", "") && !newer(*cpu, "steady", "0.0.7", "", "") && !newer(*cpu, "steady", "0.1.0", "", ""), "a Steady archive is newer by number");
    require(newer(*linux_zip, "transient", "0.0.6", "1111111111111111", "2222222222222222") && !newer(*linux_zip, "transient", "0.0.6", "2222222222222222ffff", "2222222222222222"), "a Transient archive is newer by commit");
    require(newer(*linux_zip, "transient", "0.0.6", "", "2222222222222222"), "an unstamped download is offered the Transient");
    require(published_revision(R"({"transient":{"revision":"abcdef0123456789"}})") == "abcdef0123456789" && published_revision("{}").empty(), "the published commit is read");
  }
  return failures == 0 ? 0 : 1;
}
