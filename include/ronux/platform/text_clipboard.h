#ifndef RONUX_PLATFORM_TEXT_CLIPBOARD_H_
#define RONUX_PLATFORM_TEXT_CLIPBOARD_H_

#include <memory>
#include <string>

#include "ronux/status.h"

namespace ronux {
namespace platform {

class TextClipboard {
 public:
  virtual ~TextClipboard() = default;

  virtual Status ReadText(std::string* text) = 0;
  virtual Status WriteText(const std::string& text) = 0;
};

std::unique_ptr<TextClipboard> CreateSdlTextClipboard();

}  // namespace platform
}  // namespace ronux

#endif  // RONUX_PLATFORM_TEXT_CLIPBOARD_H_
