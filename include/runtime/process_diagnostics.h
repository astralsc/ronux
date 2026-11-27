#ifndef RONUX_RUNTIME_PROCESS_DIAGNOSTICS_H_
#define RONUX_RUNTIME_PROCESS_DIAGNOSTICS_H_

namespace ronux::runtime {

enum class ProcessDiagnosticStage { kStartup, kNativeRuntime, kShutdown };

void InstallCpuLimitDiagnostics();
void LogProcessDiagnostics(ProcessDiagnosticStage stage);

}  // namespace ronux::runtime

#endif  // RONUX_RUNTIME_PROCESS_DIAGNOSTICS_H_
