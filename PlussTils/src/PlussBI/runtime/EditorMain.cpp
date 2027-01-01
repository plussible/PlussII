#include <BI_tools/ErrorText.h>
#include <BI_tools/Formula.h>
#include <BI_tools/EditorProject.h>
#include <pluss/bi/detail/browser_launch.h>
#include <pluss/bi/detail/json_lite.h>
#include <pluss/bi/editor_assets.h>
#include <httplib.h>

#include <filesystem>
#include <fstream>
#include <optional>
#include <charconv>
#include <iostream>
#include <mutex>
#include <random>
#include <atomic>
#include <functional>
#include <cstdlib>
#include <thread>
#include <chrono>
#include <map>
#include <set>
#include <sstream>
#if defined(_WIN32)
#include <io.h>
#else
#include <unistd.h>
#endif

namespace {
std::string token() {
  std::random_device device;
  constexpr char digits[] = "0123456789abcdef";
  std::string out;
  for (int i = 0; i < 32; ++i) out += digits[device() % 16];
  return out;
}

void json_error(httplib::Response& res, const std::exception& error) {
  res.status = 400;
  std::string message = pluss::bi::editor::error_text(error);
  if (message.starts_with("Nexus::")) {
    const auto delimiter = message.find(':', std::string("Nexus::").size());
    if (delimiter != std::string::npos) message = "Table operation:" + message.substr(delimiter + 1);
  }
  res.set_content(pluss::bi::detail::json_object({{"error", message}}), "application/json");
}

// The views kept beside a project: what the page asks for when it opens, and every page as it was last drawn. They are stamped with the
// file they were drawn from and with this editor, so a changed project or a newer editor never reads an old drawing.
std::filesystem::path views_path(const std::filesystem::path& project) { auto path = project; path += ".views"; return path; }

std::string views_stamp(const std::filesystem::path& loaded, const std::string& editor) {
  std::error_code problem;
  const auto size = std::filesystem::file_size(loaded, problem);
  if (problem) return {};
  const auto time = std::filesystem::last_write_time(loaded, problem);
  if (problem) return {};
  return editor + '|' + std::to_string(size) + '|' + std::to_string(static_cast<long long>(time.time_since_epoch().count()));
}

void views_write(const std::filesystem::path& file, const std::string& stamp, const std::map<std::string, std::string>& entries) {
  auto temporary = file; temporary += ".tmp";
  {
    std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
    if (!out) return;
    out << "PlussBI-views 1\n" << stamp.size() << '\n' << stamp;
    for (const auto& [key, body] : entries) out << key.size() << ' ' << body.size() << '\n' << key << body;
    if (!out) return;
  }
  std::error_code problem;
  std::filesystem::rename(temporary, file, problem);
}

std::map<std::string, std::string> views_read(const std::filesystem::path& file, const std::string& stamp) {
  std::map<std::string, std::string> entries;
  if (stamp.empty()) return entries;
  std::ifstream in(file, std::ios::binary);
  std::string line;
  if (!in || !std::getline(in, line) || line != "PlussBI-views 1") return entries;
  std::size_t length = 0;
  if (!(in >> length) || length != stamp.size() || in.get() != '\n') return entries;
  std::string kept(length, '\0');
  if (!in.read(kept.data(), static_cast<std::streamsize>(length)) || kept != stamp) return entries;
  std::size_t key_size = 0, body_size = 0;
  while (in >> key_size >> body_size && in.get() == '\n') {
    std::string key(key_size, '\0'), body(body_size, '\0');
    if (!in.read(key.data(), static_cast<std::streamsize>(key_size)) || !in.read(body.data(), static_cast<std::streamsize>(body_size))) return {};
    entries.emplace(std::move(key), std::move(body));
  }
  return entries;
}

std::uint64_t request_step_id(const httplib::Request& req) {
  try {
    const auto text = req.get_param_value("id");
    std::size_t used = 0;
    const auto id = std::stoull(text, &used);
    if (id && used == text.size()) return id;
  } catch (const std::exception&) {}
  throw pluss::Error("Invalid filter step ID");
}

bool request_bool(const httplib::Request& req, const char* name) {
  const auto value = req.get_param_value(name);
  if (value == "true") return true;
  if (value == "false") return false;
  throw pluss::Error(std::string("Invalid ") + name + " setting");
}

std::int64_t request_int(const httplib::Request& req, const char* name) {
  const auto value = req.get_param_value(name);
  std::int64_t result = 0;
  const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), result);
  if (error != std::errc{} || end != value.data() + value.size())
    throw pluss::Error(std::string("Invalid ") + name + " value");
  return result;
}

std::int64_t parse_index(std::string_view text) {
  std::int64_t result = 0;
  const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), result);
  if (error != std::errc{} || end != text.data() + text.size())
    throw pluss::Error("Invalid selected cell");
  return result;
}

// One shared file for each value of a column, beside the project: name.dashboard.<value>.html. Every file holds the rows of its
// value alone. Nothing is written unless every value can be shared.
std::vector<std::filesystem::path> share_for_each(const pluss::bi::editor::Project& session, const std::filesystem::path& project,
                                                  const std::string& column) {
  namespace fs = std::filesystem;
  const auto values = session.audience_values(column);
  if (values.empty()) throw pluss::Error("The column " + column + " has no values to share for");
  std::vector<fs::path> written;
  std::set<std::string> used;
  for (const auto& value : values) {
    std::string safe;
    for (const unsigned char c : value) safe += std::isalnum(c) || c == '-' || c == '_' ? static_cast<char>(c) : '_';
    if (safe.empty()) safe = "blank";
    for (std::size_t n = 2; !used.insert(safe).second; ++n) safe = safe.substr(0, safe.find('~')) + "~" + std::to_string(n);
    auto destination = fs::absolute(project);
    destination.replace_extension(".dashboard." + safe + ".html");
    if (fs::is_symlink(destination)) throw pluss::Error("Linked export destination");
    session.share_html(destination, column, value);
    written.push_back(std::move(destination));
  }
  return written;
}
}

int main(int argc, char** argv) {
  try {
    std::filesystem::path project = "untitled.pbw";
    bool open_browser = true, share_only = false, refresh_first = false;
    std::string audience;   // --for COLUMN: one shared file for each value of the column
    std::optional<bool> resume;   // --resume or --discard: the answer to "Recover changes?", given at launch
    for (int i = 1; i < argc; ++i) {
      const std::string arg = argv[i];
      if (arg == "--no-browser") open_browser = false;
      else if (arg == "--share") share_only = true;
      else if (arg == "--refresh") refresh_first = true;
      else if (arg == "--for") {
        if (i + 1 >= argc) { std::cerr << "pluss bi: --for needs a column name\n"; return 2; }
        audience = argv[++i];
      }
      else if (arg == "--resume" || arg == "--discard") {
        if (resume) { std::cerr << "pluss bi: choose --resume or --discard, not both\n"; return 2; }
        resume = arg == "--resume";
      } else if (arg == "--help" || arg == "-h") {
        std::cout << "pluss bi [project.pbw|project.pbi] [--no-browser] [--resume|--discard] [--refresh] [--share [--for COLUMN]]\n";
        return 0;
      } else if (arg.starts_with('-') || project != "untitled.pbw") {
        std::cerr << "pluss bi: unexpected argument " << arg << '\n';
        return 2;
      } else project = arg;
    }
    namespace fs = std::filesystem;
    using namespace pluss::bi::editor;
    if (project.extension() != ".pbw" && project.extension() != ".pbi")
      throw pluss::Error("Choose a .pbw or .pbi project");
    std::optional<Project> session;
    std::atomic<bool> ready{false};
    // A large project is read in the background: the editor answers at once, and what the page asks for while the data loads comes from the
    // views kept beside the project (see views_write); anything else waits with a message.
    std::atomic<bool> loading{false};
    const bool background = !share_only && !refresh_first;
    std::string load_error, held_workspace;   // under `mutex`
    std::atomic<int> held_page{-1};           // the page chosen while loading, applied once the data is in
    std::mutex views_guard;
    std::map<std::string, std::string> preloaded;   // under `views_guard`
    std::string editor_id = std::string(__DATE__ " " __TIME__);
    {
      std::error_code problem;
      const auto binary = std::filesystem::absolute(argv[0], problem);
      if (!problem && std::filesystem::exists(binary, problem)) editor_id = views_stamp(binary, "editor");
    }
    std::function<void(bool)> begin_load;   // set once the server exists
    const auto recovery = Project::recovery_path(project);
    if (fs::is_symlink(recovery)) throw pluss::Error("Linked recovery files are not supported");
    bool choosing = fs::is_regular_file(recovery) && !share_only && !refresh_first;   // a shared file is written from the saved project, whatever the recovery copy holds
    bool restoring = false;
    if (resume && !choosing) { std::cerr << "pluss bi: there are no unsaved changes to " << (*resume ? "resume" : "discard") << '\n'; return 2; }
    if (resume) { restoring = *resume; choosing = false; }   // answered at launch, so the page never asks
    std::set<fs::path> approved;
    fs::path pending;
    auto start = [&] {
      try {
        session.emplace(project, restoring, approved);
        ready = true;
      } catch (const SourceApproval& request) { pending = request.path; }
    };
    if (!choosing) {
      // A large project takes a while to read. A person at a terminal is told so before the link appears; a script reads the link as the first line.
#if defined(_WIN32)
      const bool at_terminal = _isatty(_fileno(stderr)) != 0;
#else
      const bool at_terminal = ::isatty(STDERR_FILENO) != 0;
#endif
      if (!background) {
        if (at_terminal && fs::exists(project)) std::cerr << "Loading " << project.filename().string() << " ...\n";
        start();
        if (ready && resume && !restoring) fs::remove(recovery);
      }
    }
    if (refresh_first) {   // read every table that remembers a file again, keep the project, then (with --share) write the shared files
      if (!ready) throw pluss::Error("This project reads a file that needs your approval; open it with pluss bi first");
      for (const auto& line : session->refresh()) std::cerr << line.table << ": " << line.before << " rows before, " << line.after << " after\n";
      session->save();
      if (!share_only) return 0;
    }
    if (share_only) {   // the same file as File > Share, written without the editor
      if (!ready) throw pluss::Error("This project reads a file that needs your approval; open it with pluss bi first");
      if (!audience.empty()) {
        for (const auto& path : share_for_each(*session, project, audience)) std::cout << path.string() << '\n';
        return 0;
      }
      auto destination = fs::absolute(project); destination.replace_extension(".dashboard.html");
      if (fs::is_symlink(destination)) throw pluss::Error("Linked export destination");
      session->share_html(destination);
      std::cout << destination.string() << '\n';
      return 0;
    }
    std::mutex mutex;
    httplib::Server server;
    server.set_payload_max_length(pluss::bi::editor::EditorPolicy::import_ceiling());
    const int port = server.bind_to_any_port("127.0.0.1");
    if (port <= 0) { std::cerr << "pluss bi: cannot bind a local port\n"; return 1; }
    const std::string secret = token();
    const std::string origin = "http://127.0.0.1:" + std::to_string(port);
    const auto host = "127.0.0.1:" + std::to_string(port);
    const auto cookie = "PlussBI_" + std::to_string(port) + "=" + secret;
    const auto has_cookie = [&](const httplib::Request& req) {
      std::istringstream cookies(req.get_header_value("Cookie"));
      std::string piece;
      while (std::getline(cookies, piece, ';')) {
        const auto first = piece.find_first_not_of(' ');
        if (first != std::string::npos && piece.substr(first) == cookie) return true;
      }
      return false;
    };
    server.set_default_headers({{"Referrer-Policy", "no-referrer"}, {"X-Content-Type-Options", "nosniff"},
                                {"Cache-Control", "no-store"}, {"X-Frame-Options", "DENY"}});
    std::atomic<long long> last_request{0};   // when the editor was last asked for something, in milliseconds on the steady clock
    const auto now_ms = [] { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
    server.set_pre_routing_handler([&](const httplib::Request& req, httplib::Response& res) {
      last_request = now_ms();
      if (req.get_header_value_count("Host") != 1 || req.get_header_value("Host") != host ||
          req.get_header_value_count("Origin") > 1 ||
          ((req.has_header("Origin") || req.method == "POST") && req.get_header_value("Origin") != origin)) {
        res.status = 403;
        return httplib::Server::HandlerResponse::Handled;
      }
      return httplib::Server::HandlerResponse::Unhandled;
    });
    const auto authorized = [&](const httplib::Request& req, httplib::Response& res) {
      // Non-browser clients use the launch credential. Browser sessions use an
      // HttpOnly cookie and a same-origin custom header instead of a URL secret.
      const bool browser = req.get_header_value("X-PlussBI-Client") == "editor" && has_cookie(req);
      if (!browser && req.get_header_value("X-PlussBI-Token") != secret) {
        res.status = 403;
        return false;
      }
      if (!ready && req.path != "/api/start" && loading) {
        // The page that opens asks for the same few things each time: they are answered from the views kept beside the project.
        std::string key;
        if (req.method == "GET") key = req.target;
        else if (req.path == "/api/report" && req.get_param_value("action") == "select") key = "select:" + req.get_param_value("index");
        {
          std::lock_guard views(views_guard);
          const auto kept = preloaded.find(key);
          if (!key.empty() && kept != preloaded.end()) {
            if (key.starts_with("select:")) held_page.store(std::atoi(key.c_str() + 7));
            res.set_header("X-PlussBI-Loading", "1");
            res.set_content(kept->second, "application/json");
            return false;
          }
        }
        if (req.method == "POST" && req.path == "/api/workspace") {   // where the person was is kept and restored when the data is in
          std::lock_guard guard(mutex);
          held_workspace = req.body;
          res.set_header("X-PlussBI-Loading", "1");
          res.set_content(R"({"path":""})", "application/json");
          return false;
        }
        res.status = 503;
        res.set_content(R"({"error":"The project's data is still loading. Try again in a moment."})", "application/json");
        return false;
      }
      if (!ready && req.path != "/api/start") {
        res.status = 409;
        res.set_content(R"({"error":"Finish opening the project first"})", "application/json");
        return false;
      }
      return true;
    };
    // A table comes from the request body (a file the browser sent) or from a path on this computer, which the user
    // picked in the editor's own file browser. Either way the size is checked against the limit the user set in Settings.
    struct Source { std::string name, bytes; };
    const auto read_source = [](const httplib::Request& req, std::size_t limit) {
      using pluss::bi::editor::EditorPolicy;
      if (req.has_param("url")) {
        auto file = Project::fetch_web(req.get_param_value("url"), limit);
        return Source{std::move(file.name), std::move(file.bytes)};
      }
      if (!req.has_param("path")) {
        if (req.body.size() > limit) throw pluss::Error(EditorPolicy::size_message("File", limit));
        return Source{req.get_header_value("X-PlussBI-Filename"), req.body};
      }
      const fs::path path = req.get_param_value("path");
      if (!path.is_absolute() || !fs::is_regular_file(path) || EditorPolicy::import_kind(path.filename().string()) == EditorPolicy::ImportKind::Unknown)
        throw pluss::Error(std::string("Choose ") + std::string(EditorPolicy::import_choices) + " on this computer");
      if (fs::file_size(path) > limit) throw pluss::Error(EditorPolicy::size_message(path.filename().string(), limit));
      std::ifstream in(path, std::ios::binary);
      Source source{path.filename().string(), std::string(fs::file_size(path), '\0')};
      if (!in.read(source.bytes.data(), static_cast<std::streamsize>(source.bytes.size())))
        throw pluss::Error("Cannot read " + path.filename().string());
      return source;
    };
    // The file the request names, decompressed when it is a .gz, read within the limit the user set.
    const auto import_source = [read_source](const httplib::Request& req) {
      using pluss::bi::editor::EditorPolicy;
      const auto asked = req.get_header_value("X-PlussBI-Import-Limit");
      const auto limit = EditorPolicy::import_limit(asked.empty() ? std::nullopt : std::optional<std::size_t>(std::stoull(asked)));
      auto file = read_source(req, limit);
      auto plain = Project::unpack(std::move(file.name), std::move(file.bytes), limit);
      return Source{std::move(plain.name), std::move(plain.bytes)};
    };
    server.Get("/", [&](const httplib::Request& req, httplib::Response& res) {
      if (req.has_param("token") && req.get_param_value("token") == secret)
        res.set_header("Set-Cookie", cookie + "; Path=/; SameSite=Strict; HttpOnly");
      else if (!has_cookie(req)) { res.status = 403; return; }
      res.set_header("Content-Security-Policy", "default-src 'self'; connect-src 'self'; img-src 'self' blob: data:; object-src 'none'; base-uri 'none'; frame-ancestors 'none'; form-action 'self'");
      res.set_content(pluss::bi::editor_assets::html, "text/html; charset=utf-8");
    });
    const auto startup = [&](const httplib::Request& req, httplib::Response& res) {
      if (!authorized(req, res)) return;
      std::lock_guard guard(mutex);
      try {
        if (req.method == "POST" && !ready && !loading) {
          auto decision = req.get_param_value("decision");
          if (choosing && (decision == "restore" || decision == "saved")) {
            restoring = decision == "restore";
            choosing = false;
          } else if (!pending.empty() && decision == "allow" && req.get_param_value("path") == pending.string()) {
            approved.insert(pending);
            pending.clear();
          } else throw pluss::Error("Unexpected project decision");
          begin_load(!restoring);
        }
        bool from_views = false;
        { std::lock_guard views(views_guard); from_views = !preloaded.empty(); }
        const char* status = ready ? "ready" : loading ? (from_views ? "ready" : "loading") : !load_error.empty() ? "failed" : choosing ? "recovery" : "source";
        res.set_content(pluss::bi::detail::json_object({{"status", status}, {"loading", loading ? "true" : "false"}, {"error", load_error},
              {"path", pending.string()}, {"project", project.filename().string()}}), "application/json");
      } catch (const std::exception& error) { json_error(res, error); }
    };
    server.Get("/api/start", startup);
    server.Post("/api/start", startup);
    server.Get("/assets/editor.css", [](const httplib::Request&, httplib::Response& res) {
      static const auto css = std::string(":root{--ribbon-colour:") +
          pluss::bi::editor::EditorPolicy::ribbon_colour + "}" + pluss::bi::editor_assets::css;
      res.set_content(css, "text/css; charset=utf-8");
    });
    server.Get("/assets/editor.js", [](const httplib::Request&, httplib::Response& res) {
      res.set_content(pluss::bi::editor_assets::js, "application/javascript; charset=utf-8");
    });
    // Return the committed edit even when the recovery write fails, so
    // retrying a save cannot accidentally apply the command twice.
    const auto checkpoint = [&](httplib::Response& res) {
      try {
        if (!session->edited()) return;   // nothing to recover: no copy is written, and none is announced
        session->checkpoint();
        res.set_header("X-PlussBI-Recovery", "saved");
      } catch (const std::exception&) {
        res.set_header("X-PlussBI-Recovery", "failed");
      }
    };
    const auto action = [&](auto fn) {
      return [&, fn](const httplib::Request& req, httplib::Response& res) {
        if (!authorized(req, res)) return;
        try {
          std::lock_guard guard(mutex);
          const bool history = req.method == "POST" && req.path != "/api/undo" && req.path != "/api/redo" && req.path != "/api/save" && req.path != "/api/export" && req.path != "/api/share";
          const auto before = history ? session->report_state() : std::string();
          fn(req);
          if (req.method == "POST" && req.path != "/api/save" && req.path != "/api/export" && req.path != "/api/share") {   // writing a file for others changes nothing in the project
            if (req.path != "/api/table/select") session->mark_edited();   // choosing a table to look at changes nothing
            if (history && req.path != "/api/table/select") session->note_report(before);
            checkpoint(res);
          }
          res.set_content(session->state_json(), "application/json");
        } catch (const std::exception& error) { json_error(res, error); }
      };
    };
    // Every request that can change what a page shows moves the count; a page switch only looks.
    std::atomic<unsigned long long> edits{0};
    struct { unsigned long long epoch = 0; std::map<int, std::string> shown; } switches;
    constexpr std::size_t kept_pages = 32;   // finished pages the editor holds at once; the ones farthest from the page in view go first
    std::thread loader;
    begin_load = [&](bool drop_recovery) {
      if (loader.joinable()) loader.join();
      {
        std::lock_guard views(views_guard);
        preloaded = views_read(views_path(project), views_stamp(restoring ? recovery : project, editor_id));
      }
      load_error.clear();
      held_page.store(-1);
      loading = true;
      loader = std::thread([&, drop_recovery] {
        try {
          session.emplace(project, restoring, approved);
          std::lock_guard guard(mutex);
          if (!held_workspace.empty()) session->set_workspace(held_workspace);
          held_workspace.clear();
          if (const auto page = held_page.load(); page >= 0 && static_cast<std::size_t>(page) < session->page_total())
            session->page_command("select", static_cast<std::size_t>(page), {}, {}, {}, {}, {}, 0, {});
          if (drop_recovery && !restoring) { std::error_code problem; fs::remove(recovery, problem); }
          {
            std::lock_guard views(views_guard);   // the pages the views held are the pages as the project opens
            switches.epoch = edits.load();
            switches.shown.clear();
            for (const auto& [key, body] : preloaded) if (key.starts_with("select:")) switches.shown[std::stoi(key.substr(7))] = body;
          }
          ready = true;
        } catch (const SourceApproval& request) {
          std::lock_guard guard(mutex);
          pending = request.path;
        } catch (const std::exception& error) {
          std::lock_guard guard(mutex);
          load_error = pluss::bi::editor::error_text(error);
          choosing = fs::exists(recovery);
        }
        loading = false;
      });
    };
    const auto keep_page = [&](int page, std::string text, int near) {
      switches.shown[page] = std::move(text);
      while (switches.shown.size() > kept_pages) {
        auto farthest = switches.shown.begin();
        for (auto at = switches.shown.begin(); at != switches.shown.end(); ++at)
          if (std::abs(at->first - near) > std::abs(farthest->first - near)) farthest = at;
        switches.shown.erase(farthest);
      }
    };
    server.set_post_routing_handler([&](const httplib::Request& req, httplib::Response&) {
      if (req.method != "GET" && !(req.path == "/api/report" && req.get_param_value("action") == "select")) ++edits;   // asking changes nothing
    });
    const auto report = [&](const httplib::Request& req, httplib::Response& res) {
      if (!authorized(req, res)) return;
      try {
        std::lock_guard guard(mutex);
        if (req.method == "POST") {
          const auto action = req.get_param_value("action");
          // Switching to a page that nothing has changed since it was last drawn reuses what was drawn then.
          if (action == "select") {
            if (switches.epoch != edits.load()) { switches.shown.clear(); switches.epoch = edits.load(); }
            const auto kept = switches.shown.find(request_int(req, "index"));
            if (kept != switches.shown.end()) {
              session->page_command("select", request_int(req, "index"), {}, {}, {}, {}, {}, 0, {});
              res.set_content(kept->second, "application/json");
              return;
            }
          }
          const auto index = request_int(req, "index");
          const bool looking = action == "select" || action == "selectVisual" || action == "pick";
          if (!looking) session->mark_edited();   // looking around is not an edit
          const auto before = looking ? std::string() : session->report_state();
          if (action == "move" || action == "copy") session->move_page(index, request_int(req, "to"), action == "copy");
          else if (action == "layout") session->plot_layout(index, request_int(req, "columns"), request_int(req, "rows"));
          else if (action == "placeVisual" || action == "selectVisual" || action == "removeVisual" || action == "moveVisual" || action == "resizeVisual" || action == "spanVisual" || action == "copyLayout")
            session->visual_command(action, index, request_int(req, "visual"),
                action == "moveVisual" || action == "placeVisual" ? request_int(req, "to") : 0,
                action == "resizeVisual" || action == "spanVisual" ? request_int(req, "width") : 0,
                action == "resizeVisual" || action == "spanVisual" ? request_int(req, "height") : 0);
          else if (action == "filterPage")
            session->filter_page(index, req.get_param_value("feature"), req.get_param_value("relation"), req.get_param_value("value"));
          else if (action == "slicer")
            session->slicer(req.get_param_value("op"), index, req.get_param_value("feature"), req.get_param_value("value"));
          else if (action == "pick")
            session->pick(index, request_int(req, "visual"), req.get_param_value("value"), req.get_param_value("mode"));
          else if (action == "tooltip") session->set_tooltip(index, request_int(req, "visual"), req.get_param_value("page"));
          else if (action == "bookmark") session->bookmark(index, req.get_param_value("mode"), req.get_param_value("name"));
          else if (action == "reportSetting") session->report_setting(req.get_param_value("key"), req.get_param_value("value"));
          else if (action == "theme") session->theme(req.get_param_value("mode"), req.get_param_value("name"), req.get_param_value("settings"));
          else if (action == "columnDefault")
            session->column_default(req.get_param_value("mode"), req.get_param_value("column"), req.get_param_value("aggregate"), req.get_param_value("order"));
          else if (action == "pageHeading") session->page_heading(index, req.get_param_value("text"));
          else if (action == "pageLink")
            session->page_link(index, req.get_param_value("mode"), req.get_param_value("label"), req.get_param_value("target"), req.get_param_value("carry"), req.get_param_value("icon"));
          else if (action == "parameter" && req.get_param_value("mode") == "define")
            session->define_parameter(req.get_param_value("name"), req.get_param_value("kind"), req.get_param_value("options"), req.get_param_value("low"),
                                      req.get_param_value("high"), req.get_param_value("step"), req.get_param_value("value"));
          else if (action == "parameter" && req.get_param_value("mode") == "bind")
            session->bind_parameter(index, req.get_param_value("name"), req.get_param_value("field"));
          else if (action == "parameter")
            session->parameter(req.get_param_value("mode"), req.get_param_value("name"), req.get_param_value("value"));
          else if (action == "drill")
            session->drill(index, request_int(req, "visual"), req.get_param_value("value"), req.get_param_value("mode"));
          else if (action == "levels") {
            std::vector<std::string> levels;
            const auto joined = req.get_param_value("levels");
            for (std::size_t from = 0; from < joined.size();) {
              const auto end = std::min(joined.find(pluss::bi::editor::EditorPolicy::list_separator, from), joined.size());
              levels.push_back(joined.substr(from, end - from));
              from = end + 1;
            }
            session->set_levels(index, request_int(req, "visual"), std::move(levels));
          }
          else if (action == "addCard" || action == "addContainer" || action == "nestCard" || action == "resizeCard" || action == "removeCard" || action == "placeCard" || action == "takePlot" || action == "heightCard" || action == "weightCard" || action == "spaceCard" || action == "mergeCard" || action == "weightColumns" || action == "heightRows")
            session->card_command(action, index, req.get_param_value("name"),
                                  req.has_param("columns") ? request_int(req, "columns") : 0, req.has_param("rows") ? request_int(req, "rows") : 0,
                                  req.has_param("cell") ? request_int(req, "cell") : 0,
                                  req.has_param("visual") ? request_int(req, "visual") : 0, req.get_param_value("heights"));
          else if (action == "addPanel" || action == "movePanel" || action == "dragEdge" || action == "removePanel" || action == "evenPanel" || action == "styleSection" || action == "renameSection" || action == "styleCard" || action.find("Pocket") != std::string::npos || action == "putCard" || action == "dragCardEdge") {
            const auto number = [&](const char* key) { return req.has_param(key) ? static_cast<long>(request_int(req, key)) : 0L; };
            session->canvas_command(action, index, req.get_param_value("name"), number("x"), number("y"), number("w"), number("h"), req.has_param("extra") ? req.get_param_value("extra") : req.get_param_value("edge"),
                                    req.has_param("visual") ? request_int(req, "visual") : 0);
          }
          else if (action == "ask") session->ask(index, req.get_param_value("question"), req.get_param_value("name"));
          else if (action == "setDefaults") session->set_defaults(req.get_param_value("settings"));
          else if (action == "setPageDefaults") session->set_page_defaults(index, req.get_param_value("settings"));
          else if (action == "formatChart")
            session->format_chart(index, req.get_param_value("settings"), req.get_param_value("colour"), req.get_param_value("plot"));
          else session->page_command(action, index, req.get_param_value("name"), req.get_param_value("group"),
              req.get_param_value("measure"), req.get_param_value("colour"), req.get_param_value("plot"),
              req.has_param("cell") ? request_int(req, "cell") : 0, req.get_param_value("z"));
          if (!looking) session->note_report(before);
          checkpoint(res);
        }
        if (req.method == "POST") {   // a move or resize on a canvas page changes only boxes: answer with those
          const auto what = req.get_param_value("action");
          if (what == "addPanel" || what == "movePanel" || what == "dragEdge" || what == "removePanel" || what == "evenPanel" || what == "styleSection" || what == "renameSection" || what == "styleCard" || what.find("Pocket") != std::string::npos || what == "putCard" || what == "dragCardEdge") {
            res.set_content(session->canvas_json(request_int(req, "index")), "application/json");
            return;
          }
        }
        auto text = session->report_json(true);
        if (req.method == "POST" && req.get_param_value("action") == "select" && switches.epoch == edits.load()) keep_page(request_int(req, "index"), text, request_int(req, "index"));
        res.set_content(std::move(text), "application/json");
      } catch (const std::exception& error) { json_error(res, error); }
    };
    server.Get("/api/report", report);
    server.Post("/api/report", report);
    server.Get("/api/state", action([](const auto&) {}));
    // Where a carried container or card would land, for the markers: a read of rectangles only, so it never touches the data.
    server.Get("/api/canvas/drop", [&](const httplib::Request& req, httplib::Response& res) {
      if (!authorized(req, res)) return;
      try {
        std::lock_guard guard(mutex);
        const auto number = [&](const char* key) { return req.has_param(key) ? static_cast<long>(request_int(req, key)) : 0L; };
        res.set_content(session->canvas_preview(request_int(req, "index"), req.get_param_value("name"), number("x"), number("y"), number("w"), number("h"),
                                                req.get_param_value("panel"), req.has_param("visual") ? request_int(req, "visual") : 0), "application/json");
      } catch (const std::exception& error) { json_error(res, error); }
    });
    server.Get("/api/grid", [&](const httplib::Request& req, httplib::Response& res) {
      if (!authorized(req, res)) return;
      try {
        const auto start = request_int(req, "start");
        const auto count = request_int(req, "count");
        std::lock_guard guard(mutex);
        res.set_content(session->grid_json(start, count), "application/json");
      } catch (const std::exception& error) { json_error(res, error); }
    });
    server.Get("/api/grid/width", [&](const httplib::Request& req, httplib::Response& res) {
      if (!authorized(req, res)) return;
      try {
        std::lock_guard guard(mutex);
        res.set_content(session->grid_column_width_json(request_int(req, "column")), "application/json");
      } catch (const std::exception& error) { json_error(res, error); }
    });
    server.Post("/api/selection", [&](const httplib::Request& req, httplib::Response& res) {
      if (!authorized(req, res)) return;
      try {
        std::vector<std::pair<std::int64_t, std::int64_t>> cells;
        const auto [first, last] = req.params.equal_range("cell");
        for (auto it = first; it != last; ++it) {
          if (cells.size() >= pluss::bi::editor::EditorPolicy::max_selection_cells)
            throw pluss::Error("Selection exceeds the editor cell limit");
          const auto& text = it->second;
          const auto split = text.find(':');
          if (split == std::string::npos) throw pluss::Error("Invalid selected cell");
          cells.emplace_back(parse_index(std::string_view(text).substr(0, split)),
                             parse_index(std::string_view(text).substr(split + 1)));
        }
        std::lock_guard guard(mutex);
        res.set_content(session->selection_json(std::move(cells)), "application/json");
      } catch (const std::exception& error) { json_error(res, error); }
    });
    server.Get("/api/quality", [&](const httplib::Request& req, httplib::Response& res) {
      if (!authorized(req, res)) return;
      try {
        std::lock_guard guard(mutex);
        res.set_content(session->quality_json(req.get_param_value("brief") == "true"), "application/json");
      } catch (const std::exception& error) { json_error(res, error); }
    });
    server.Get("/api/plots/previews", [&](const httplib::Request& req, httplib::Response& res) {
      if (!authorized(req, res)) return;
      try { res.set_content(Project::plot_previews_json(), "application/json"); }
      catch (const std::exception& error) { json_error(res, error); }
    });
    server.Post("/api/sql/tables", [&](const httplib::Request& req, httplib::Response& res) {
      if (!authorized(req, res)) return;
      try { res.set_content(Project::sql_tables_json(import_source(req).bytes), "application/json"); }
      catch (const std::exception& error) { json_error(res, error); }
    });
    server.Post("/api/excel/sheets", [&](const httplib::Request& req, httplib::Response& res) {
      if (!authorized(req, res)) return;
      try { res.set_content(Project::excel_sheets_json(import_source(req).bytes), "application/json"); }
      catch (const std::exception& error) { json_error(res, error); }
    });
    server.Post("/api/import", action([&](const httplib::Request& req) {
      const auto [file, bytes] = import_source(req);
      std::optional<std::size_t> rows;
      if (const auto asked = req.get_header_value("X-PlussBI-Import-Rows"); !asked.empty()) rows = std::stoull(asked);
      // The reading options of Settings, Data. Free text (missing-value texts) travels as hexadecimal bytes.
      Project::CsvImport csv;
      csv.rows = rows;
      const auto named = [&](const char* header, std::initializer_list<std::pair<const char*, char>> choices) {
        const auto value = req.get_header_value(header);
        if (value.empty()) return char(0);
        for (const auto& [name, mark] : choices) if (value == name) return mark;
        throw pluss::Error(std::string("Unknown value for ") + header);
      };
      csv.delimiter = named("X-PlussBI-Import-Delimiter", {{"auto", 0}, {"comma", ','}, {"semicolon", ';'}, {"tab", '\t'}, {"bar", '|'}});
      if (const char mark = named("X-PlussBI-Import-Decimal", {{"point", '.'}, {"comma", ','}})) csv.decimal = mark;
      csv.thousands = named("X-PlussBI-Import-Thousands", {{"none", 0}, {"comma", ','}, {"point", '.'}, {"space", ' '}, {"apostrophe", '\''}});
      csv.comment = named("X-PlussBI-Import-Comment", {{"none", 0}, {"hash", '#'}, {"percent", '%'}, {"semicolon", ';'}});
      csv.day_first = req.get_header_value("X-PlussBI-Import-Dayfirst") == "true";
      csv.header = req.get_header_value("X-PlussBI-Import-Header") != "false";
      csv.detect = req.get_header_value("X-PlussBI-Import-Detect") != "false";
      csv.usual_missing = req.get_header_value("X-PlussBI-Import-UsualMissing") != "false";
      for (std::string list = req.get_header_value("X-PlussBI-Import-Missing"); !list.empty();) {
        const auto comma = list.find(',');
        const auto hex = list.substr(0, comma);
        std::string text;
        for (std::size_t at = 0; at + 1 < hex.size(); at += 2) text.push_back(static_cast<char>(std::stoi(hex.substr(at, 2), nullptr, 16)));
        if (!text.empty()) csv.missing.push_back(text);
        list = comma == std::string::npos ? std::string() : list.substr(comma + 1);
      }
      using pluss::bi::editor::EditorPolicy;
      const auto kind = EditorPolicy::import_kind(file);
      if (kind == EditorPolicy::ImportKind::SqlDump) {
        const auto count = req.get_param_value_count("table");
        if (count == 0) throw pluss::Error("Choose at least one table of the dump");
        for (std::size_t i = 0; i < count; ++i) session->import_sql(bytes, req.get_param_value("table", i), csv);
      }
      else if (kind == EditorPolicy::ImportKind::Excel) {
        Project::ExcelImport choice;
        for (std::size_t i = 0; i < req.get_param_value_count("sheet"); ++i) choice.sheets.push_back(req.get_param_value("sheet", i));
        choice.header = req.get_param_value("header") != "false";
        if (req.has_param("headerRow")) choice.header_row = request_int(req, "headerRow");
        choice.rows = rows;
        choice.detect = csv.detect;
        choice.find_table = req.get_header_value("X-PlussBI-Import-ExcelBlock") == "true";
        choice.dates = req.get_header_value("X-PlussBI-Import-ExcelDates") == "true";
        session->import_excel(file, bytes, choice);
      }
      else {
        session->import_csv(file, bytes, csv);
        // A table added from a path or an address can be read again later; one uploaded from the browser has nowhere to go back to.
        const auto location = req.has_param("url") ? req.get_param_value("url") : req.has_param("path") ? req.get_param_value("path") : std::string();
        if (!location.empty()) session->remember_origin(session->active_table(), location, csv);
      }
    }));
    server.Post("/api/refresh", action([&](const httplib::Request& req) {
      std::vector<std::string> named;
      if (req.has_param("table")) named.push_back(req.get_param_value("table"));
      (void)session->refresh(named);
    }));
    server.Post("/api/table/remove", action([&](const httplib::Request& req) { session->remove_table(req.get_param_value("name")); }));
    server.Post("/api/table/title", action([&](const httplib::Request& req) { session->retitle_table(req.get_param_value("name"), req.get_param_value("title")); }));
    server.Post("/api/table/keep", action([&](const httplib::Request& req) { session->keep_table(req.get_param_value("name")); }));
    server.Post("/api/append", action([&](const httplib::Request& req) { session->append_table(req.get_param_value("table")); }));
    server.Post("/api/table/select", action([&](const httplib::Request& req) {
      session->select_table(req.get_param_value("name"));
    }));
    server.Post("/api/format/number", action([&](const httplib::Request& req) {
      pluss::bi::editor::NumberFormat format;
      format.style = req.get_param_value("style");
      format.currency = req.get_param_value("currency");
      try {
        std::size_t used = 0;
        const auto value = req.get_param_value("decimals");
        format.decimals = std::stoi(value, &used);
        if (used != value.size()) throw pluss::Error("Invalid decimal places");
      } catch (const std::exception&) { throw pluss::Error("Enter a whole number of decimal places"); }
      format.grouping = request_bool(req, "grouping");
      format.negative_parentheses = request_bool(req, "negativeParentheses");
      if (req.has_param("scale")) format.scale = req.get_param_value("scale");
      if (req.has_param("showUnit")) format.show_unit = request_bool(req, "showUnit");
      session->set_number_format(req.get_param_value("scope"),
                                req.get_param_value("column"), std::move(format));
    }));
    // The pairs of columns rows are matched on: leftKey and rightKey each repeat, once for every pair.
    const auto key_pairs = [](const httplib::Request& req) {
      const auto count = req.get_param_value_count("leftKey");
      if (count != req.get_param_value_count("rightKey")) throw pluss::Error("Choose a key from each table");
      Project::KeyPairs keys;
      for (std::size_t i = 0; i < count; ++i) keys.emplace_back(req.get_param_value("leftKey", i), req.get_param_value("rightKey", i));
      return keys;
    };
    server.Post("/api/table/join", action([&](const httplib::Request& req) {
      session->join_table(req.get_param_value("name"), req.get_param_value("right"), key_pairs(req), req.get_param_value("how"));
    }));
    server.Get("/api/tooltip", [&](const httplib::Request& req, httplib::Response& res) {
      if (!authorized(req, res)) return;
      try {
        std::lock_guard guard(mutex);
        res.set_content(session->tooltip_json(request_int(req, "index"), request_int(req, "visual"), req.get_param_value("value")), "application/json");
      } catch (const std::exception& error) { json_error(res, error); }
    });
    server.Get("/api/relations", [&](const httplib::Request& req, httplib::Response& res) {
      if (!authorized(req, res)) return;
      try {
        std::lock_guard guard(mutex);
        // `link=N` counts one link's audit; `counted=0` answers at once with the links still to be counted.
        if (req.has_param("link")) res.set_content(session->relation_audit_json(static_cast<std::size_t>(request_int(req, "link"))), "application/json");
        else res.set_content(session->relations_json(req.get_param_value("counted") != "0"), "application/json");
      } catch (const std::exception& error) { json_error(res, error); }
    });
    server.Post("/api/relation", action([&](const httplib::Request& req) {
      const auto what = req.get_param_value("action");
      if (what == "add")
        session->relate(req.get_param_value("left"), req.get_param_value("leftKey"),
                        req.get_param_value("right"), req.get_param_value("rightKey"));
      else if (what == "remove") session->unrelate(request_int(req, "index"));
      else throw pluss::Error("Unknown relation action");
    }));
    server.Post("/api/table/join/inspect", [&](const httplib::Request& req, httplib::Response& res) {
      if (!authorized(req, res)) return;
      try {
        std::lock_guard guard(mutex);
        res.set_content(session->inspect_join_json(req.get_param_value("right"), key_pairs(req)), "application/json");
      } catch (const std::exception& error) { json_error(res, error); }
    });
    server.Post("/api/filter", action([&](const httplib::Request& req) {
      session->filter(req.get_param_value("feature"), req.get_param_value("relation"), req.get_param_value("value"));
    }));
    server.Post("/api/filter/edit", action([&](const httplib::Request& req) {
      session->edit_filter(request_step_id(req), req.get_param_value("feature"),
                          req.get_param_value("relation"), req.get_param_value("value"));
    }));
    server.Post("/api/sort", action([&](const httplib::Request& req) {
      session->sort(req.get_param_value("feature"), request_bool(req, "ascending"),
                   request_bool(req, "nullsLast"));
    }));
    server.Post("/api/columns", action([&](const httplib::Request& req) {
      std::vector<std::string> names;
      const auto [first, last] = req.params.equal_range("column");
      for (auto it = first; it != last; ++it) names.push_back(it->second);
      session->select_columns(std::move(names));
    }));
    server.Post("/api/clean/fill-null", action([&](const httplib::Request& req) {
      session->fill_null(req.get_param_value("feature"), req.get_param_value("value"));
    }));
    server.Post("/api/clean/drop-null", action([&](const httplib::Request& req) {
      session->drop_null(req.get_param_value("feature"));
    }));
    server.Post("/api/clean/drop-duplicates", action([&](const httplib::Request&) {
      session->drop_duplicates();
    }));
    server.Post("/api/operation", action([&](const httplib::Request& req) {
      std::vector<std::string> args;
      // Indexed keys preserve equal values. The form parser deduplicates
      // identical key/value pairs in the original repeated-arg protocol.
      if (req.has_param("arg")) {
        const auto [first, last] = req.params.equal_range("arg");
        for (auto it = first; it != last; ++it) args.push_back(it->second);
      } else {
        for (std::size_t i = 0; req.has_param("arg" + std::to_string(i)); ++i)
          args.push_back(req.get_param_value("arg" + std::to_string(i)));
      }
      if (req.params.size() != args.size() + req.get_param_value_count("id") ||
          req.get_param_value_count("id") != 1)
        throw pluss::Error("Invalid operation parameters");
      session->operation(req.get_param_value("id"), std::move(args));
    }));
    server.Post("/api/calculate", action([&](const httplib::Request& req) {
      session->calculate(req.get_param_value("name"), req.get_param_value("source"),
                        req.get_param_value("operation"), req.get_param_value("amount"));
    }));
    server.Post("/api/summarize", action([&](const httplib::Request& req) {
      session->summarize(req.get_param_value("group"), req.get_param_value("measure"),
                        req.get_param_value("statistic"));
    }));
    server.Get("/api/formula/functions", [&](const httplib::Request& req, httplib::Response& res) {
      if (!authorized(req, res)) return;
      res.set_content(pluss::bi::editor::formula_functions_json(), "application/json");
    });
    server.Post("/api/formula/examples", [&](const httplib::Request& req, httplib::Response& res) {
      if (!authorized(req, res)) return;
      try {
        std::lock_guard guard(mutex);
        std::vector<std::string> examples;
        for (std::size_t i = 0; req.has_param("example" + std::to_string(i)); ++i)
          examples.push_back(req.get_param_value("example" + std::to_string(i)));
        res.set_content(session->formula_examples_json(req.get_param_value("source"),
            req.get_param_value("other"), examples), "application/json");
      } catch (const std::exception& error) { json_error(res, error); }
    });
    server.Post("/api/formula/check", [&](const httplib::Request& req, httplib::Response& res) {
      if (!authorized(req, res)) return;
      try {
        std::lock_guard guard(mutex);
        res.set_content(session->formula_preview_json(req.get_param_value("expression"),
            request_bool(req, "measure")), "application/json");
      } catch (const std::exception& error) { json_error(res, error); }
    });
    server.Post("/api/formula/column", action([&](const httplib::Request& req) {
      session->formula_column(req.get_param_value("name"), req.get_param_value("expression"));
    }));
    server.Post("/api/formula/measure", action([&](const httplib::Request& req) {
      session->formula_measure(req.get_param_value("name"), req.get_param_value("expression"));
    }));
    server.Post("/api/formula/table", action([&](const httplib::Request& req) {
      session->formula_table(req.get_param_value("expression"));
    }));
    server.Post("/api/step/remove", action([&](const httplib::Request& req) {
      session->remove_step(request_step_id(req));
    }));
    server.Post("/api/step/move", action([&](const httplib::Request& req) {
      session->move_step(request_step_id(req), static_cast<std::size_t>(request_int(req, "to")));
    }));
    server.Post("/api/step/preview", action([&](const httplib::Request& req) {
      session->preview_step(request_step_id(req));
    }));
    server.Post("/api/step/final", action([&](const auto&) { session->preview_final(); }));
    server.Post("/api/undo", action([&](const auto&) { session->undo(); }));
    server.Post("/api/redo", action([&](const auto&) { session->redo(); }));
    server.Post("/api/save", action([&](const auto& req) {
      session->set_workspace(req.body);
      session->save();
    }));
    const auto workspace = [&](const httplib::Request& req, httplib::Response& res) {
      if (!authorized(req, res)) return;
      try {
        std::lock_guard guard(mutex);
        session->set_workspace(req.body);
        std::string path;
        if (req.path == "/api/convert") path = session->convert().string();
        else session->checkpoint();
        res.set_content(pluss::bi::detail::json_object({{"path", path}}), "application/json");
      } catch (const std::exception& error) { json_error(res, error); }
    };
    server.Post("/api/workspace", workspace);
    server.Post("/api/convert", workspace);
    // Projects on the machine running the editor: folders and project files, so Open and Save as need no typed path.
    const auto quoted = [](const std::string& text) { return '"' + pluss::bi::detail::json_escape(text) + '"'; };
    server.Get("/api/files", [&](const httplib::Request& req, httplib::Response& res) {
      if (!authorized(req, res)) return;
      try {
        std::lock_guard guard(mutex);
        fs::path dir = req.has_param("dir") ? fs::path(req.get_param_value("dir")) : session->file().parent_path();
        dir = fs::weakly_canonical(dir);
        if (!fs::is_directory(dir)) throw pluss::Error("That folder does not exist");
        // kind=data lists the tables a project can take in; otherwise the projects themselves.
        const bool data = req.get_param_value("kind") == "data";
        std::vector<std::pair<bool, std::string>> found;
        for (const auto& entry : fs::directory_iterator(dir, fs::directory_options::skip_permission_denied)) {
          const auto name = entry.path().filename().string();
          if (name.starts_with('.')) continue;
          const bool folder = entry.is_directory() && !entry.is_symlink();
          const auto extension = entry.path().extension();
          if (data ? (!folder && (!entry.is_regular_file() || pluss::bi::editor::EditorPolicy::import_kind(name) == pluss::bi::editor::EditorPolicy::ImportKind::Unknown))
                   : (folder ? name.ends_with(".assets") : (!entry.is_regular_file() || (extension != ".pbw" && extension != ".pbi")))) continue;
          found.emplace_back(!folder, name);
        }
        std::sort(found.begin(), found.end());
        if (found.size() > pluss::bi::editor::EditorPolicy::max_listed_files) found.resize(pluss::bi::editor::EditorPolicy::max_listed_files);
        std::string files = "[";
        for (const auto& [is_file, name] : found) {
          if (files.size() > 1) files += ',';
          files += pluss::bi::detail::json_object({{"name", name}, {"file", is_file ? "true" : "false"},
              {"size", is_file ? std::to_string(fs::file_size(dir / name)) : "0"},
              {"recovery", is_file && fs::is_regular_file(Project::recovery_path(dir / name)) ? "true" : "false"}});
        }
        res.set_content("{\"dir\":" + quoted(dir.string()) + ",\"parent\":" +
                        quoted(dir.parent_path().string()) + ",\"current\":" +
                        quoted(session->file().string()) + ",\"entries\":" + files + "]}", "application/json");
      } catch (const std::exception& error) { json_error(res, error); }
    });
    // New, Open and Save as. The browser reloads afterwards and meets the new project through the normal start-up.
    server.Post("/api/file", [&](const httplib::Request& req, httplib::Response& res) {
      if (!authorized(req, res)) return;
      try {
        std::lock_guard guard(mutex);
        const auto what = req.get_param_value("action");
        const fs::path target = req.get_param_value("path");
        if (target.empty() || !target.is_absolute()) throw pluss::Error("Choose a folder and a name");
        if (what == "saveas") {
          session->set_workspace(req.body);
          session->save_as(target);
          project = session->file();
        } else if (what == "open" || what == "new") {
          if (target.extension() != ".pbw" && target.extension() != ".pbi") throw pluss::Error("Choose a .pbw or .pbi project");
          if (what == "open" && !fs::is_regular_file(target)) throw pluss::Error("That project does not exist");
          if (what == "new" && fs::exists(target)) throw pluss::Error(target.filename().string() + " already exists");
          const bool recover = what == "open" && fs::is_regular_file(Project::recovery_path(target));
          if (recover && req.get_param_value("recover") != "true")
            throw pluss::Error("That project has unsaved changes. Choose Recover to restore them.");
          if (what == "new" && fs::is_regular_file(Project::recovery_path(target)))
            throw pluss::Error("A recovery copy with that name exists. Choose another name.");
          // A project may read files outside its own folder. Each one is named to the user, who approves it in turn.
          std::set<fs::path> allowed;
          for (std::size_t i = 0; i < req.get_param_value_count("approve"); ++i) allowed.insert(req.get_param_value("approve", i));
          try {
            Project next(target, recover, allowed);
            if (what == "new") next.save();
            session.emplace(std::move(next));
          } catch (const SourceApproval& needed) {
            res.status = 409;
            res.set_content(pluss::bi::detail::json_object({{"error", "This project reads a file outside its folder"},
                                                            {"approve", needed.path.string()}}), "application/json");
            return;
          }
          project = target;
        } else throw pluss::Error("Unknown file command");
        res.set_content(pluss::bi::detail::json_object({{"file", session->file().string()}}), "application/json");
      } catch (const std::exception& error) { json_error(res, error); }
    });
    server.Post("/api/share", action([&](const auto& req) {
      if (const auto column = req.get_header_value("X-PlussBI-Audience"); !column.empty()) { share_for_each(*session, project, column); return; }
      auto destination = std::filesystem::absolute(project); destination.replace_extension(".dashboard.html");
      if (fs::is_symlink(destination)) throw pluss::Error("Linked export destination");
      session->share_html(destination);
    }));
    server.Post("/api/export", action([&](const auto&) {
      auto destination = std::filesystem::absolute(project); destination.replace_extension(".html");
      if (fs::is_symlink(destination)) throw pluss::Error("Linked export destination");
      session->export_html(destination);
    }));
    const std::string url = origin + "/?token=" + secret;
    std::cout << "PlussBI editor: " << url << std::endl;
    if (open_browser && !pluss::bi::detail::open_path_in_browser(url))
      std::cerr << "Could not open a browser; visit the URL above.\n";
    // While nobody is asking for anything, the pages that were not drawn since the last change are drawn, one at a time, so a first visit to a
    // page answers from what is kept, like a return visit does. A request that arrives waits for at most one page. When every page in reach
    // is drawn, they are written beside the project (views_write), so the next start answers from them while the data loads.
    std::atomic<bool> closing{false};
    unsigned long long written_epoch = ~0ull;   // the change count the views on disk were written at
    std::thread warmer([&] {
      constexpr long long quiet_ms = 400;   // idle time before any drawing starts
      const std::vector<std::string> opening{"/api/formula/functions", "/api/state", "/api/quality?brief=true", "/api/grid?start=0&count=23", "/api/report"};
      while (!closing) {
        std::this_thread::sleep_for(std::chrono::milliseconds(150));
        if (now_ms() - last_request < quiet_ms || !ready) continue;
        std::unique_lock guard(mutex, std::try_to_lock);
        if (!guard.owns_lock() || closing) continue;
        unsigned long long epoch = 0;
        bool drew = false, edited = false;
        try {
          if (switches.epoch != edits.load()) { switches.shown.clear(); switches.epoch = edits.load(); }
          epoch = switches.epoch;
          edited = session->edited();
          const auto total = session->page_total(), home = session->page_active();
          // The page in view and then the nearest pages that are not kept yet, within the number of pages the editor keeps: a project of
          // hundreds of pages draws the neighbours of the page in view, and a far page is drawn when it is first asked for.
          for (std::size_t away = 0; away <= kept_pages / 2 + 1 && !drew; ++away) {
            for (const long long page : {static_cast<long long>(home) + static_cast<long long>(away), static_cast<long long>(home) - static_cast<long long>(away)}) {
              if (page < 0 || page >= static_cast<long long>(total) || switches.shown.contains(static_cast<int>(page))) continue;
              session->page_command("select", static_cast<std::size_t>(page), {}, {}, {}, {}, {}, 0, {});
              keep_page(static_cast<int>(page), session->report_json(true), static_cast<int>(home));
              session->page_command("select", home, {}, {}, {}, {}, {}, 0, {});
              drew = true;
              break;   // one page per turn: the lock is released so a request can come in
            }
          }
        } catch (const std::exception&) { continue; }
        if (drew || written_epoch == epoch) continue;
        // Everything in reach is drawn. The opening requests are asked of the editor itself, so they are the answers the page would get.
        auto pages = switches.shown;
        guard.unlock();
        httplib::Client self("127.0.0.1", port);
        self.set_default_headers({{"X-PlussBI-Client", "editor"}, {"Cookie", cookie}});
        self.set_read_timeout(120);
        std::map<std::string, std::string> entries;
        bool whole = true;
        for (const auto& target : opening) {
          const auto answer = self.Get(target);
          if (!answer || answer->status != 200) { whole = false; break; }
          entries[target] = answer->body;
        }
        if (!whole) { written_epoch = epoch; continue; }
        guard.lock();
        if (switches.epoch != epoch || edits.load() != epoch || !ready) continue;   // something changed meanwhile: try again at the next quiet moment
        for (const auto& [page, text] : pages) entries["select:" + std::to_string(page)] = text;
        const auto loaded = edited && fs::exists(recovery) ? recovery : project;
        views_write(views_path(project), views_stamp(loaded, editor_id), entries);
        written_epoch = epoch;
      }
    });
    if (background && !choosing) begin_load(resume && !restoring);
    server.listen_after_bind();
    closing = true;
    warmer.join();
    if (loader.joinable()) loader.join();
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "pluss bi: " << pluss::bi::editor::error_text(error) << '\n';
    return 1;
  }
}
