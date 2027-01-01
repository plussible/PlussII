// The plot engine as a WebAssembly module: the browser hands it one plot's gathered data and settings as JSON and gets back the
// same SVG picture the editor draws, because both call picture::draw_picture. Built by build.py.
#include <BI_tools/PlotRequest.h>

// The answer stays valid until the next call. A first character of 0x01 marks a plot that cannot be drawn, followed by the reason.
extern "C" const char* pluss_draw(const char* request) {
  static std::string answer;
  answer = pluss::bi::editor::engine::draw_request(request);
  return answer.c_str();
}

// The card of a plot of one number, drawn as the editor draws it; same answer convention as pluss_draw.
extern "C" const char* pluss_card(const char* request) {
  static std::string answer;
  answer = pluss::bi::editor::engine::draw_card_request(request);
  return answer.c_str();
}
