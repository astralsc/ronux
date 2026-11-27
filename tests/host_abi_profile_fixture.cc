#include <cstddef>
#include <cstdlib>

extern "C" {

__attribute__((visibility("default"), noinline, used)) void*
RonuxFixtureSmallAllocate(std::size_t size) {
  return std::malloc(size);
}

__attribute__((visibility("default"), noinline, used)) void*
RonuxFixtureAllocate(std::size_t size) {
  return std::malloc(size);
}

__attribute__((visibility("default"), noinline, used)) void*
RonuxFixtureReallocate(void* pointer, std::size_t size) {
  return std::realloc(pointer, size);
}

__attribute__((visibility("default"), noinline, used)) void*
RonuxFixtureAlignedAllocate(std::size_t alignment, std::size_t size) {
  void* pointer = nullptr;
  return posix_memalign(&pointer, alignment, size) == 0 ? pointer : nullptr;
}

__attribute__((visibility("default"), noinline, used)) void RonuxFixtureFree(
    void* pointer) {
  std::free(pointer);
}

__attribute__((visibility("default"), noinline, used)) std::size_t
RonuxFixtureUsableSize(void*) {
  return 1;
}

__attribute__((visibility("default"), noinline, used)) void
RonuxFixtureArenaInitialize() {}

__attribute__((visibility("default"), noinline, used)) void
RonuxFixtureThreadInitialize() {}

__attribute__((visibility("default"), noinline, used)) void
RonuxFixtureRegistryInitialize() {}

__attribute__((visibility("default"), constructor(101), used)) void
RonuxFixtureConstructorTwo() {}

__attribute__((visibility("default"), constructor(102), used)) void
RonuxFixtureConstructorThree() {}

__attribute__((visibility("default"), constructor(103), used)) void
RonuxFixtureConstructorFour() {}

__attribute__((visibility("default"), constructor(104), used)) void
RonuxFixtureConstructorFive() {}

__attribute__((visibility("default"),
               used)) void* ronux_fixture_allocator_slot = nullptr;
__attribute__((visibility("default"),
               used)) void* ronux_fixture_empty_string_slot = nullptr;
__attribute__((visibility("default"), used)) void* ronux_fixture_jni_slot =
    nullptr;
__attribute__((visibility("default"),
               used)) void* ronux_fixture_arena_guard_slot = nullptr;
__attribute__((visibility("default"),
               used)) void* ronux_fixture_arena_table_slot = nullptr;
__attribute__((visibility("default"),
               used)) void* ronux_fixture_registry_slot = nullptr;

}  // extern "C"

namespace {

struct FixtureConstructor {
  FixtureConstructor() { ronux_fixture_arena_guard_slot = nullptr; }
};

FixtureConstructor g_fixture_constructor;

}  // namespace
