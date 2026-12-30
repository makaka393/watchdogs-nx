// See watchdogs_script_errors.h.
#include "cpu/watchdogs_script_errors.h"

#include <atomic>
#include <chrono>
#include <cstring>
#include <string>

#include <rex/cvar.h>
#include <rex/logging.h>

#include "renut_pch.h"

REXCVAR_DEFINE_INT32(watchdogs_script_error_test_s, 0, "WatchDogs/Diagnostics",
                     "Makes one argument check of the game's scripts fail every so many seconds, to test that the game goes on; 0: never");

namespace {
constexpr uint64_t kMagic = 0x57444A4D50425546ull;  // "WDJMPBUF"
std::atomic<uint32_t> g_caught{0};
std::atomic<uint32_t> g_texts{0};

int64_t NowMs() {
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
}  // namespace

RexGuestJump::RexGuestJump(PPCContext& ctx, uint8_t* base) : key_(REX_RAW_ADDR(ctx.r3.u32)), saved_(ctx) {
  const uint64_t mark[2] = {kMagic, reinterpret_cast<uint64_t>(this)};
  std::memcpy(key_, mark, sizeof mark);
}

RexGuestJump::~RexGuestJump() {
  const uint64_t none[2] = {0, 0};
  std::memcpy(key_, none, sizeof none);
}

void RexGuestJump::Back(PPCContext& ctx) const {
  const auto fpscr = ctx.fpscr;  // what the processor is set to now: the host's longjmp does not change it
  ctx = saved_;
  ctx.fpscr = fpscr;
  ctx.r3.s64 = value;
}

void RexGuestLongjmp(PPCContext& ctx, uint8_t* base) {
  uint64_t mark[2];
  std::memcpy(mark, REX_RAW_ADDR(ctx.r3.u32), sizeof mark);
  if (mark[0] != kMagic) {
    REXLOG_ERROR("[script] a longjmp to {:08X} from {:08X} that no setjmp waits for", ctx.r3.u32, uint32_t(ctx.lr));
    return;
  }
  auto* const jump = reinterpret_cast<RexGuestJump*>(mark[1]);
  jump->value = ctx.r4.s32 ? ctx.r4.s32 : 1;
  const uint32_t n = g_caught.fetch_add(1, std::memory_order_relaxed) + 1;
  if (n <= 20 || (n & (n - 1)) == 0) REXLOG_WARN("[script] error {} caught: that script call ends, the game goes on", n);
  longjmp(jump->host, 1);
}

void RexScriptError(const uint8_t* text) {
  const uint32_t n = g_texts.fetch_add(1, std::memory_order_relaxed) + 1;
  if (n > 100 && (n & (n - 1)) != 0) return;
  const char* const s = reinterpret_cast<const char*>(text);
  REXLOG_WARN("[script] {}", std::string(s, strnlen(s, 600)));
}

bool RexScriptErrorDue() {
  static const int32_t every_s = REXCVAR_GET(watchdogs_script_error_test_s);
  if (every_s <= 0) [[likely]] return false;
  static std::atomic<int64_t> next{NowMs() + every_s * 1000ll};
  int64_t due = next.load(std::memory_order_relaxed);
  const int64_t now = NowMs();
  return now >= due && next.compare_exchange_strong(due, now + every_s * 1000ll);
}
