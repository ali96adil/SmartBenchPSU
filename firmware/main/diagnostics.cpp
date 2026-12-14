#include "diagnostics.hpp"

namespace smartbenchpsu::diagnostics {
namespace {
extern const char html[] asm("_binary_diagnostics_html_start");
extern const char css[] asm("_binary_diagnostics_css_start");
extern const char js[] asm("_binary_diagnostics_js_start");
}  // namespace

Asset lookup(std::string_view path) {
  if (path == "/diagnostics") return {"text/html; charset=utf-8", html};
  if (path == "/diagnostics.css") return {"text/css; charset=utf-8", css};
  if (path == "/diagnostics.js") return {"text/javascript; charset=utf-8", js};
  return {};
}

}  // namespace smartbenchpsu::diagnostics
