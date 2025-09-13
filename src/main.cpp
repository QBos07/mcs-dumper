#include <appdef.h>
#include <cinttypes>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <ranges>
#include <sdk/os/debug.h>
#include <sdk/os/mcs.h>
#include <span>

APP_NAME("MCS Dumper")
APP_AUTHOR("QBos07")
APP_DESCRIPTION("It dumps the contents of the MCS")
APP_VERSION("1.0.0")

struct MCS_Variable {
  char name[8];
  void *data;
  std::size_t size;
  MCS_VariableType type : 8;
};

#ifndef __clang__
static_assert(sizeof(MCS_Variable) == 20, "wrong size of MCS_Variable");
#endif

struct MCS_DirEntry {
  char name[8];
  MCS_Variable *data;
  std::uint16_t var_num;
};

#ifndef __clang__
static_assert(sizeof(MCS_DirEntry) == 0x10, "wrong size of MCS_DirEntry");
#endif

const auto dirs = reinterpret_cast<MCS_DirEntry (*)[0x87]>(
                      0x8cf80950 + sizeof(MCS_DirEntry)) -
                  1;

static inline unsigned int save_sr(void) {
  unsigned int sr;
  __asm__ volatile("stc sr, %0" : "=r"(sr));
  return sr;
}

static inline void write_sr(unsigned int sr) {
  __asm__ volatile("ldc %0, sr" : : "r"(sr));
}

int main() {
  auto buf = new char[64];
  auto sr = save_sr();
  write_sr(0x100000F0 | sr);
  auto file = std::fopen("\\fls0\\mcs.dmp", "w");
  int num;
  for (auto dir : *dirs) {
    if (!*dir.name)
      continue;
    num = std::sprintf(buf, "Dir: %.8s, Vars: %" PRIu16 "\n", dir.name,
                       dir.var_num);
    std::fwrite(buf, num, 1, stdout);
    std::fwrite(buf, num, 1, file);
    for (auto var : std::span(dir.data, dir.var_num)) {
      num = std::sprintf(buf, " - %.8s, Type: %" PRIu8 ", Size: %zu\n",
                         var.name, var.type, var.size);
      std::fwrite(buf, num, 1, stdout);
      std::fwrite(buf, num, 1, file);
      for (auto chunk :
           (std::span(reinterpret_cast<std::uint8_t *>(var.data), var.size) |
            std::ranges::views::chunk(64))) {
        for (auto byte : chunk) {
          std::fprintf(file, " %02" PRIX8, byte);
        }
        std::fputc('\n', file);
      }
    }
  }
  std::fclose(file);
  write_sr(sr);
  Debug_WaitKey();
}