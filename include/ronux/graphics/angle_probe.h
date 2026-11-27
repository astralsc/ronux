#ifndef RONUX_GRAPHICS_ANGLE_PROBE_H_
#define RONUX_GRAPHICS_ANGLE_PROBE_H_

#include <string>

#include "ronux/graphics/graphics_backend.h"

namespace ronux {
namespace graphics {

struct AngleProbeOptions {
  std::string egl_library_path;
  std::string gles_library_path;
  bool allow_software_device = false;
};

BackendCapability InspectAngleLibraries(const AngleProbeOptions& options);

BackendCapability ProbeAngleVulkan(const AngleProbeOptions& options);

}  // namespace graphics
}  // namespace ronux

#endif  // RONUX_GRAPHICS_ANGLE_PROBE_H_
