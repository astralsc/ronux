#ifndef RONUX_COMPAT_BIONIC_STDIO_RUNTIME_H_
#define RONUX_COMPAT_BIONIC_STDIO_RUNTIME_H_

#include <sys/types.h>

#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cwchar>

namespace ronux::compat {

constexpr size_t kBionicFileSize = 152;
constexpr size_t kBionicStandardStreamCount = 3;

}  // namespace ronux::compat

extern "C" {

alignas(sizeof(void*)) extern unsigned char
    __sF[ronux::compat::kBionicStandardStreamCount]
        [ronux::compat::kBionicFileSize];

}  // extern "C"

namespace ronux::compat {

inline FILE* TranslateBionicFile(FILE* stream) noexcept {
  const uintptr_t address = reinterpret_cast<uintptr_t>(stream);
  if (__builtin_expect(address == reinterpret_cast<uintptr_t>(&__sF[0]), 0)) {
    return stdin;
  }
  if (__builtin_expect(address == reinterpret_cast<uintptr_t>(&__sF[1]), 0)) {
    return stdout;
  }
  if (__builtin_expect(address == reinterpret_cast<uintptr_t>(&__sF[2]), 0)) {
    return stderr;
  }
  return stream;
}

void* BionicFileArraySymbolAddress() noexcept;
void* BionicStdinSymbolAddress() noexcept;
void* BionicStdoutSymbolAddress() noexcept;
void* BionicStderrSymbolAddress() noexcept;

}  // namespace ronux::compat

extern "C" {

size_t ronux_fwrite(const void* buffer, size_t size, size_t count,
                       FILE* stream);
size_t ronux_fread(void* buffer, size_t size, size_t count, FILE* stream);
int ronux_fflush(FILE* stream);
int ronux_fclose(FILE* stream);
int ronux_feof(FILE* stream);
int ronux_ferror(FILE* stream);
void ronux_clearerr(FILE* stream);
int ronux_fileno(FILE* stream);
int ronux_fseek(FILE* stream, long offset, int whence);
long ronux_ftell(FILE* stream);
int ronux_fseeko(FILE* stream, off_t offset, int whence);
off_t ronux_ftello(FILE* stream);
char* ronux_fgets(char* string, int count, FILE* stream);
int ronux_fputc(int character, FILE* stream);
int ronux_fputs(const char* string, FILE* stream);
int ronux_getc(FILE* stream);
wint_t ronux_fputwc(wchar_t character, FILE* stream);
int ronux_setvbuf(FILE* stream, char* buffer, int mode, size_t size);
int ronux_ungetc(int character, FILE* stream);
int ronux_vfprintf(FILE* stream, const char* format, va_list arguments);
int ronux_fprintf(FILE* stream, const char* format, ...);
int ronux_vfscanf(FILE* stream, const char* format, va_list arguments);
int ronux_fscanf(FILE* stream, const char* format, ...);
size_t ronux___fread_chk(void* buffer, size_t buffer_size, size_t size,
                            size_t count, FILE* stream);
size_t ronux___fwrite_chk(const void* buffer, size_t buffer_size,
                             size_t size, size_t count, FILE* stream);

}  // extern "C"

#endif  // RONUX_COMPAT_BIONIC_STDIO_RUNTIME_H_
