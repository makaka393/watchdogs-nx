// Watch Dogs (2026-12-25): who holds the host's heap. A build with WD_HEAP_CENSUS=ON notes every block of malloc's family (not the
// 32 MB arena of blur_small_alloc.cpp) with the place that asked for it; the memory report prints the places that hold the most, and
// how much each grew since the report before. tools/heap_census.py names them. For test builds: every allocation takes one lock and a
// look at a 48 MB table.
#if defined(__SWITCH__) && defined(WD_HEAP_CENSUS)
#include <switch.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <malloc.h>
#include <reent.h>
#include <string>

#include <rex/logging.h>

extern "C" {
void *__real_malloc(size_t n);
void *__real_calloc(size_t a, size_t b);
void *__real_realloc(void *p, size_t n);
void *__real_memalign(size_t a, size_t n);
void *__real_aligned_alloc(size_t a, size_t n);
int __real_posix_memalign(void **out, size_t a, size_t n);
void __real_free(void *p);
void *__real_av_malloc(size_t n);
void *__real_av_mallocz(size_t n);
void *__real_av_realloc(void *p, size_t n);
extern char _start;
void __malloc_lock(struct _reent *);
void __malloc_unlock(struct _reent *);
extern void *__malloc_av_[];  // newlib's bins (mallocr.c): 128 rings of free pieces
}

namespace {
constexpr uint32_t kBlocks = 1u << 21, kSites = 4096;
struct Block {
  uintptr_t p;
  uint32_t size;
  uint32_t site;
};
Block g_blocks[kBlocks];
struct Site {
  uintptr_t ra;
  int64_t bytes, blocks, before;
};
Site g_sites[kSites];
uint64_t g_lost_blocks, g_lost_sites;
Mutex g_lock;

uint32_t SlotOf(uintptr_t p) { return uint32_t((p >> 4) * 0x9E3779B97F4A7C15ull >> 43); }

void Note(void *p, size_t n, uintptr_t ra) {
  if (!p)
    return;
  mutexLock(&g_lock);
  uint32_t s = uint32_t((ra >> 2) * 0x9E3779B97F4A7C15ull >> 52), tries = 0;
  while (g_sites[s].ra != ra && g_sites[s].ra != 0 && ++tries < 64)
    s = (s + 1) % kSites;
  if (g_sites[s].ra != ra && g_sites[s].ra != 0) {
    s = 0;
    ++g_lost_sites;
  } else {
    g_sites[s].ra = ra;
  }
  // A block can come here twice: posix_memalign asks memalign, which is noted as well. The outer one's note stands. (Two entries for one
  // block, of which a free took away one, looked like a leak of 3 KB for every sound frame, 2026-12-25.)
  uint32_t b = SlotOf(uintptr_t(p)), hole = kBlocks;
  for (tries = 0; g_blocks[b].p != 0 && g_blocks[b].p != uintptr_t(p) && ++tries < 4096; b = (b + 1) % kBlocks)
    if (g_blocks[b].p == 1 && hole == kBlocks)
      hole = b;
  if (g_blocks[b].p == uintptr_t(p)) {
    Site &was = g_sites[g_blocks[b].site];
    was.bytes -= g_blocks[b].size;
    --was.blocks;
  } else if (hole != kBlocks) {
    b = hole;
  }
  if (g_blocks[b].p > 1 && g_blocks[b].p != uintptr_t(p)) {
    ++g_lost_blocks;
  } else {
    g_blocks[b] = {uintptr_t(p), uint32_t(std::min<size_t>(n, 0xFFFFFFFFu)), s};
    g_sites[s].bytes += int64_t(n);
    ++g_sites[s].blocks;
  }
  mutexUnlock(&g_lock);
}

void Forget(void *p) {
  if (!p)
    return;
  mutexLock(&g_lock);
  uint32_t b = SlotOf(uintptr_t(p));
  for (uint32_t tries = 0; g_blocks[b].p != 0 && tries < 4096; ++tries, b = (b + 1) % kBlocks) {
    if (g_blocks[b].p == uintptr_t(p)) {
      Site &s = g_sites[g_blocks[b].site];
      s.bytes -= g_blocks[b].size;
      --s.blocks;
      g_blocks[b].p = 1;  // (a hole: the search goes on over it)
      break;
    }
  }
  mutexUnlock(&g_lock);
}
} // namespace

thread_local uintptr_t t_heap_census_site = 0;  // operator new's caller (blur_small_alloc.cpp)

#define SITE (t_heap_census_site ? t_heap_census_site : uintptr_t(__builtin_return_address(0)))
extern "C" {
void *__wrap_malloc(size_t n) { void *p = __real_malloc(n); Note(p, n, SITE); return p; }
void *__wrap_calloc(size_t a, size_t b) { void *p = __real_calloc(a, b); Note(p, a * b, SITE); return p; }
void *__wrap_memalign(size_t a, size_t n) { void *p = __real_memalign(a, n); Note(p, n, SITE); return p; }
void *__wrap_aligned_alloc(size_t a, size_t n) { void *p = __real_aligned_alloc(a, n); Note(p, n, SITE); return p; }
int __wrap_posix_memalign(void **out, size_t a, size_t n) {
  const int r = __real_posix_memalign(out, a, n);
  if (r == 0)
    Note(*out, n, SITE);
  return r;
}
void *__wrap_realloc(void *p, size_t n) {
  Forget(p);
  void *q = __real_realloc(p, n);
  Note(q ? q : (n ? p : nullptr), n, SITE);
  return q;
}
void __wrap_free(void *p) { Forget(p); __real_free(p); }
// FFmpeg asks through functions of its own: the place that called them.
#define WD_AV(real) \
  const uintptr_t before = t_heap_census_site; \
  if (!before) \
    t_heap_census_site = uintptr_t(__builtin_return_address(0)); \
  void *q = real; \
  t_heap_census_site = before; \
  return q
void *__wrap_av_malloc(size_t n) { WD_AV(__real_av_malloc(n)); }
void *__wrap_av_mallocz(size_t n) { WD_AV(__real_av_mallocz(n)); }
void *__wrap_av_realloc(void *p, size_t n) { WD_AV(__real_av_realloc(p, n)); }
}

// The free pieces by their size: many small ones are no use to the next large block.
static std::string FreePieces() {
  struct Piece { size_t prev_size, size; Piece *fd, *bk; };
  static constexpr size_t kUpTo[] = {1024, 16384, 131072, 1u << 20, 4u << 20, SIZE_MAX};
  size_t count[6] = {}, bytes[6] = {};
  __malloc_lock(_REENT);
  for (int i = 1; i < 128; ++i) {
    Piece *const bin = reinterpret_cast<Piece *>(reinterpret_cast<char *>(&__malloc_av_[2 * i + 2]) - 2 * sizeof(size_t));
    for (Piece *p = bin->bk; p != bin; p = p->bk) {
      const size_t size = p->size & ~size_t(7);
      int k = 0;
      while (size > kUpTo[k])
        ++k;
      ++count[k];
      bytes[k] += size;
    }
  }
  __malloc_unlock(_REENT);
  static constexpr const char *kName[] = {"1 KB", "16 KB", "128 KB", "1 MB", "4 MB", "more"};
  std::string out;
  for (int k = 0; k < 6; ++k) {
    char one[64];
    std::snprintf(one, sizeof(one), "%s to %s: %zu (%zu KB)", k ? "," : "", kName[k], count[k], bytes[k] >> 10);
    out += one;
  }
  return out;
}

void WdHeapCensusReport() {
  static Site copy[kSites];
  mutexLock(&g_lock);
  std::memcpy(copy, g_sites, sizeof(copy));
  for (Site &s : g_sites)
    s.before = s.bytes;
  const uint64_t lost = g_lost_blocks, lost_sites = g_lost_sites;
  mutexUnlock(&g_lock);
  const struct mallinfo mi = mallinfo();
  int64_t total = 0, blocks = 0;
  for (const Site &s : copy)
    total += s.bytes, blocks += s.blocks;
  REXLOG_INFO("[heap] {} KB in {} blocks known here; malloc says {} KB in use, {} KB free in {} pieces, {} KB taken; {} blocks and {} "
              "sites had no room in the tables; base {:#x}", total >> 10, blocks, size_t(mi.uordblks) >> 10, size_t(mi.fordblks) >> 10,
              size_t(mi.ordblks), size_t(mi.arena) >> 10, lost, lost_sites, uintptr_t(&_start));
  REXLOG_INFO("[heap] free pieces up{}", FreePieces());
  std::sort(std::begin(copy), std::end(copy), [](const Site &a, const Site &b) { return a.bytes > b.bytes; });
  std::string line;
  for (int i = 0; i < 70 && copy[i].bytes > 100000; ++i) {
    char one[96];
    std::snprintf(one, sizeof(one), " %llx:%lld:%lld:%+lld", (unsigned long long)(copy[i].ra - uintptr_t(&_start)), (long long)(copy[i].bytes >> 10),
                  (long long)copy[i].blocks, (long long)((copy[i].bytes - copy[i].before) >> 10));
    line += one;
  }
  REXLOG_INFO("[heap] sites (offset:KB:blocks:KB since the last){}", line);
}
#endif
