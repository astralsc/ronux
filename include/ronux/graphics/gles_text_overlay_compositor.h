#ifndef RONUX_GRAPHICS_GLES_TEXT_OVERLAY_COMPOSITOR_H_
#define RONUX_GRAPHICS_GLES_TEXT_OVERLAY_COMPOSITOR_H_

#include <memory>

#include "ronux/graphics/text_overlay_frame.h"

struct SDL_Window;

namespace ronux::graphics {

struct GlesTextOverlaySource {
  bool (*may_present)() = nullptr;
  bool (*query)(RonuxTextOverlayFrameInfo *) = nullptr;
  bool (*copy)(std::uint64_t, void *, std::size_t) = nullptr;
};

class GlesTextOverlayCompositor {
public:
  explicit GlesTextOverlayCompositor(GlesTextOverlaySource source);
  ~GlesTextOverlayCompositor();

  bool Draw(SDL_Window *window);

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

} // namespace ronux::graphics

#endif // RONUX_GRAPHICS_GLES_TEXT_OVERLAY_COMPOSITOR_H_
