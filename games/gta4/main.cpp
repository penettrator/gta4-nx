#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#if defined(PC2NX_USE_DEKO3D)
#include "d3d9_dk_com_bridge.h"
#else
#include "d3d9_com_bridge.h"
#include "d3d9_device.h"
#endif
#include "gen_gta4.h"
#include "guest_profiler.h"
#include "iat_bridge.h"
#include "indirect_dispatch.h"
#include "pe_loader.h"
#include "quick_menu.h"
#include "switch_pc_profiler.h"
#include "x86_fallback.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#if defined(__SWITCH__)
#include <csignal>
#include <fcntl.h>
#include <sys/stat.h>
#include <switch.h>
#include <unistd.h>
extern "C" int setenv(const char*, const char*, int);
#if defined(PC2NX_PGO_GEN)
extern "C" void __gcov_dump(void);
#endif

extern "C" {
alignas(16) u8 __nx_exception_stack[0x2000];
u64 __nx_exception_stack_size = sizeof(__nx_exception_stack);

void __libnx_exception_handler(ThreadExceptionDump* ctx) {
  char buf[256];
  const int n = std::snprintf(
      buf, sizeof(buf),
      "[nx_crash] err=0x%X pc=0x%llX lr=0x%llX sp=0x%llX far=0x%llX x0=0x%llX x1=0x%llX\n",
      ctx->error_desc,
      static_cast<unsigned long long>(ctx->pc.x),
      static_cast<unsigned long long>(ctx->lr.x),
      static_cast<unsigned long long>(ctx->sp.x),
      static_cast<unsigned long long>(ctx->far.x),
      static_cast<unsigned long long>(ctx->cpu_gprs[0].x),
      static_cast<unsigned long long>(ctx->cpu_gprs[1].x));
  if (n > 0) {
    (void)write(2, buf, static_cast<size_t>(n));
    fsync(2);
  }
  std::_Exit(1);
}

#if defined(PC2NX_USE_DEKO3D)
Result __real_nvGpuChannelKickoff(NvGpuChannel* c);
Result __wrap_nvGpuChannelKickoff(NvGpuChannel* c) {
  Result rc = __real_nvGpuChannelKickoff(c);
  if (R_FAILED(rc)) {
    const u32 n_ent = c ? c->num_entries : 0u;
    const u32 f_inc = c ? c->fence_incr : 0u;
    std::fprintf(stderr,
        "[nv_kickoff_err] rc=0x%08X (mod=%u desc=%u) num_entries=%u fence_incr=%u\n",
        rc, R_MODULE(rc), R_DESCRIPTION(rc), n_ent, f_inc);
    std::fflush(stderr);
    for (int attempt = 0; attempt < 10 && R_FAILED(rc); ++attempt) {
      svcSleepThread(5'000'000ULL);
      rc = __real_nvGpuChannelKickoff(c);
    }
    if (R_FAILED(rc)) {
      NvNotification notif{};
      NvError err{};
      const Result rn = c ? nvGpuChannelGetErrorNotification(c, &notif) : 0u;
      const Result re = c ? nvGpuChannelGetErrorInfo(c, &err) : 0u;
      std::fprintf(stderr,
          "[nv_kickoff_fatal] rc=0x%08X (mod=%u desc=%u) notif_rc=0x%X status=0x%X info32=%u info16=%u "
          "err_rc=0x%X type=%u info=%08X,%08X,%08X,%08X\n",
          rc, R_MODULE(rc), R_DESCRIPTION(rc),
          rn, static_cast<unsigned>(notif.status), notif.info32,
          static_cast<unsigned>(notif.info16),
          re, err.type, err.info[0], err.info[1], err.info[2], err.info[3]);
      std::fflush(stderr);
    } else {
      std::fprintf(stderr, "[nv_kickoff_recovered] OK after retry\n");
      std::fflush(stderr);
    }
  }
  return rc;
}
#endif
}
#elif defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

static LONG WINAPI Gta4CrashHandler(EXCEPTION_POINTERS* ep) {
  const auto code = ep && ep->ExceptionRecord ? ep->ExceptionRecord->ExceptionCode : 0;
  const auto addr = ep && ep->ExceptionRecord ? reinterpret_cast<uintptr_t>(ep->ExceptionRecord->ExceptionAddress) : 0;
  const auto base = reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr));
  const uintptr_t rva = (addr >= base) ? (addr - base) : 0;
  const auto fault_va = (ep && ep->ExceptionRecord && ep->ExceptionRecord->NumberParameters >= 2)
                            ? ep->ExceptionRecord->ExceptionInformation[1]
                            : 0;
  std::fprintf(stderr, "[gta4_crash] code=0x%08lX rip=0x%llX rva=0x%llX fault=0x%llX tid=%lu\n",
               static_cast<unsigned long>(code), static_cast<unsigned long long>(addr),
               static_cast<unsigned long long>(rva), static_cast<unsigned long long>(fault_va),
               static_cast<unsigned long>(GetCurrentThreadId()));
  if (ep && ep->ContextRecord) {
    const auto* c = ep->ContextRecord;
    std::fprintf(stderr, "[gta4_crash] rax=0x%llX rbx=0x%llX rcx=0x%llX rdx=0x%llX rsi=0x%llX rdi=0x%llX r13=0x%llX r14=0x%llX\n",
                 static_cast<unsigned long long>(c->Rax), static_cast<unsigned long long>(c->Rbx),
                 static_cast<unsigned long long>(c->Rcx), static_cast<unsigned long long>(c->Rdx),
                 static_cast<unsigned long long>(c->Rsi), static_cast<unsigned long long>(c->Rdi),
                 static_cast<unsigned long long>(c->R13), static_cast<unsigned long long>(c->R14));
  }
  void* bt[12]{};
  const USHORT nbt = CaptureStackBackTrace(7, 12, bt, nullptr);
  for (USHORT i = 0; i < nbt; ++i) {
    const auto p = reinterpret_cast<uintptr_t>(bt[i]);
    const uintptr_t pr = (p >= base) ? (p - base) : 0;
    HMODULE hm = nullptr;
    char mod_name[64] = "?";
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(p), &hm) && hm) {
      GetModuleFileNameA(hm, mod_name, sizeof(mod_name));
    }
    std::fprintf(stderr, "  #%u rip=0x%llX rva=0x%llX (%s)\n", i + 7u,
                 static_cast<unsigned long long>(p), static_cast<unsigned long long>(pr), mod_name);
  }
  std::fflush(stderr);
  return EXCEPTION_EXECUTE_HANDLER;
}
#endif

namespace {

using FrameClock = std::chrono::steady_clock;

std::atomic<bool> g_exiting{false};
#if defined(__SWITCH__)
std::atomic<bool> g_pc_profile_enabled{false};
std::atomic<bool> g_pc_profile_started{false};
#endif
std::atomic<uint64_t> g_current_frame{0};
std::mutex g_trace_mutex;
std::ofstream g_frames;
std::vector<char> g_frames_buf;
FrameClock::time_point g_trace_start{};
FrameClock::time_point g_last_flush{};
#if !defined(PC2NX_USE_DEKO3D)
uint64_t g_interval_presents = 0;
#endif
uint64_t g_dump_frame = 0;
std::string g_dump_frame_path;
std::atomic<bool> g_dump_done{false};

#if defined(PC2NX_USE_DEKO3D)
void RecordPresentDk(const pc2nx::d3d9dk::DekoStats& s) {
  if (g_exiting.load(std::memory_order_acquire) || pc2nx::win32::GlobalWin32Runtime().HasExited()) {
    pc2nx::win32::ExitCurrentGuestThread(0u);
  }
  g_current_frame.store(s.frames, std::memory_order_relaxed);
#if defined(__SWITCH__)
  static std::atomic<bool> s_dk_fastload_ended{false};
  if (s.frames >= 1u && !s_dk_fastload_ended.exchange(true, std::memory_order_acq_rel)) {
    appletSetCpuBoostMode(ApmCpuBoostMode_Normal);
  }
  static std::atomic<bool> s_dk_rt_pinned{false};
  if (s.frames >= 1u && !s_dk_rt_pinned.exchange(true, std::memory_order_acq_rel)) {
    const Result pin_rc = svcSetThreadCoreMask(static_cast<Handle>(threadGetCurHandle()), 0, 0x7);
    std::fprintf(stderr, "[gta4_dk] pinned render thread preferred=0 mask=0x7 rc=0x%X\n", pin_rc);
    std::fflush(stderr);
  }
  if (s.frames >= 120u && (s.frames % 120u) == 0u &&
      pc2nx::win32::GlobalQuickMenu().Snapshot().auto_core_balance) {
    const uint32_t rt_tid = pc2nx::win32::GlobalWin32Runtime().Threads().CurrentThreadId();
    pc2nx::win32::GlobalWin32Runtime().Threads().MaybeRebalanceCores(rt_tid);
  }
  if (g_pc_profile_enabled.load(std::memory_order_relaxed) && s.frames >= 100u &&
      !g_pc_profile_started.exchange(true, std::memory_order_acq_rel)) {
    const uint32_t h = static_cast<uint32_t>(threadGetCurHandle());
    std::fprintf(stderr, "[pc_prof] attached to dk render thread handle=0x%X at frame=%llu\n",
                 h, static_cast<unsigned long long>(s.frames));
    pc2nx::win32::GlobalSwitchPcProfiler().Start(
        h, 2u, 262144u, &g_current_frame, "gta4-dk-profile", "gta4");
  }
#endif
  if (s.frames == 1u || (s.frames % 300u) == 0u) {
    const double arena_mb =
        static_cast<double>(pc2nx::win32::GlobalWin32Runtime().Arena().TotalRegionBytes()) /
        (1024.0 * 1024.0);
    std::fprintf(stderr, "[d3d9dk_present] frame=%llu draws=%llu prims=%llu hits=%llu misses=%llu arena_mb=%.1f\n",
                 static_cast<unsigned long long>(s.frames),
                 static_cast<unsigned long long>(s.draws),
                 static_cast<unsigned long long>(s.primitives),
                 static_cast<unsigned long long>(s.shader_hits),
                 static_cast<unsigned long long>(s.shader_misses),
                 arena_mb);
    std::fflush(stderr);
  }
}
#else
void MaybeDumpFrame(const pc2nx::d3d9::D3D9DeviceStats& s) {
  if (g_dump_frame == 0u || g_dump_frame_path.empty()) return;
  if (s.frame_count < g_dump_frame) return;
  if (g_dump_done.exchange(true, std::memory_order_acq_rel)) return;
  auto dev = pc2nx::d3d9::GetPrimaryD3D9Device();
  if (!dev) return;
  std::vector<uint8_t> bgra;
  uint32_t w = 0u, h = 0u;
  if (!dev->ReadbackBackbuffer(bgra, w, h) || w == 0u || h == 0u || bgra.size() < size_t(w) * h * 4u) {
    std::fprintf(stderr, "[dump_frame] ReadbackBackbuffer failed at frame=%llu\n",
                 static_cast<unsigned long long>(s.frame_count));
    return;
  }
  std::FILE* fp = std::fopen(g_dump_frame_path.c_str(), "wb");
  if (!fp) {
    std::fprintf(stderr, "[dump_frame] fopen failed: %s\n", g_dump_frame_path.c_str());
    return;
  }
  std::fprintf(fp, "P6\n%u %u\n255\n", w, h);
  std::vector<uint8_t> rgb(size_t(w) * h * 3u);
  for (size_t i = 0, n = size_t(w) * h; i < n; ++i) {
    rgb[i * 3u + 0u] = bgra[i * 4u + 2u];
    rgb[i * 3u + 1u] = bgra[i * 4u + 1u];
    rgb[i * 3u + 2u] = bgra[i * 4u + 0u];
  }
  std::fwrite(rgb.data(), 1u, rgb.size(), fp);
  std::fclose(fp);
  std::fprintf(stderr, "[dump_frame] Wrote %ux%u PPM at frame=%llu -> %s\n",
               w, h, static_cast<unsigned long long>(s.frame_count), g_dump_frame_path.c_str());
}

void RecordPresent(const pc2nx::d3d9::D3D9DeviceStats& s, double present_ms) {
  if (g_exiting.load(std::memory_order_acquire)) return;
  g_current_frame.store(s.frame_count, std::memory_order_relaxed);
#if defined(__SWITCH__)
  static std::atomic<bool> s_fastload_ended{false};
  if (s.frame_count >= 1u && !s_fastload_ended.exchange(true, std::memory_order_acq_rel)) {
    appletSetCpuBoostMode(ApmCpuBoostMode_Normal);
  }
  if (s.frame_count >= 120u && (s.frame_count % 120u) == 0u &&
      pc2nx::win32::GlobalQuickMenu().Snapshot().auto_core_balance) {
    const uint32_t rt_tid = pc2nx::win32::GlobalWin32Runtime().Threads().CurrentThreadId();
    pc2nx::win32::GlobalWin32Runtime().Threads().MaybeRebalanceCores(rt_tid);
  }
  if (g_pc_profile_enabled.load(std::memory_order_relaxed) && s.frame_count >= 100u &&
      !g_pc_profile_started.exchange(true, std::memory_order_acq_rel)) {
    const uint32_t h = static_cast<uint32_t>(threadGetCurHandle());
    {
      // Pin GTA IV Render Thread to Core 0 (allow Core 1, keep Core 2 for d3d9_cs, Core 3 for OS).
      const Result pin_rc = svcSetThreadCoreMask(static_cast<Handle>(h), 0, 0x3);
      std::fprintf(stderr, "[gta4] pinned render thread preferred=0 mask=0x3 rc=0x%X\n", pin_rc);
    }
    std::fprintf(stderr, "[pc_prof] attached to render thread handle=0x%X at frame=%llu\n",
                 h, static_cast<unsigned long long>(s.frame_count));
    pc2nx::win32::GlobalSwitchPcProfiler().Start(
        h, 2u, 262144u, &g_current_frame, "gta4-profile", "gta4");
  }
#endif
  std::lock_guard<std::mutex> lock(g_trace_mutex);
  MaybeDumpFrame(s);
  if (!g_frames.is_open()) return;
  const auto now = FrameClock::now();
  const auto ms = std::chrono::duration<double, std::milli>(now - g_trace_start).count();
  const auto fallback = pc2nx::GlobalIndirectDispatcher().GetStats().fallback_calls;
  g_frames << s.frame_count << ',' << ms << ',' << present_ms << ',' << s.draw_calls << ','
           << s.primitives << ',' << s.draw_cpu_ns << ',' << s.fence_wait_ns << ','
           << s.idle_wait_ns << ',';
  if (s.gpu_frame && s.gpu_submits) g_frames << s.gpu_total_ms;
  g_frames << ',' << fallback << ',' << s.vram_bytes_live << ',' << s.vram_blocks_bytes << '\n';
  ++g_interval_presents;
  if (s.frame_count == 1 || now - g_last_flush >= std::chrono::seconds(10)) {
    const double seconds = std::chrono::duration<double>(now - g_last_flush).count();
    if (s.frame_count != 1 && seconds > 0.0) {
      std::fprintf(stderr, "[present_fps] frame=%llu fps=%.2f mean_ms=%.2f\n",
                   static_cast<unsigned long long>(s.frame_count),
                   g_interval_presents / seconds, 1000.0 * seconds / g_interval_presents);
    }
    g_interval_presents = 0;
    g_frames.flush();
    g_last_flush = now;
  }
}
#endif

void PrintSummary(const char* tag, pc2nx::IndirectDispatcher& disp,
                  const std::string& missed_json) {
  const auto st = disp.GetStats();
  std::printf("[%s] Dispatcher: funcs=%zu imports=%zu pic=%llu table=%llu fallback=%llu\n",
              tag, st.registered_functions, st.registered_imports,
              static_cast<unsigned long long>(st.pic_hits),
              static_cast<unsigned long long>(st.table_hits),
              static_cast<unsigned long long>(st.fallback_calls));
#if defined(PC2NX_USE_DEKO3D)
  if (auto* dev = pc2nx::d3d9dk::GetPrimaryD3D9DekoDevice()) {
    const auto dst = dev->Stats();
    std::printf("[%s] D3D9DekoDevice: frames=%llu draws=%llu prims=%llu hits=%llu misses=%llu\n",
                tag, static_cast<unsigned long long>(dst.frames),
                static_cast<unsigned long long>(dst.draws),
                static_cast<unsigned long long>(dst.primitives),
                static_cast<unsigned long long>(dst.shader_hits),
                static_cast<unsigned long long>(dst.shader_misses));
  }
#else
  if (auto dev = pc2nx::d3d9::GetPrimaryD3D9Device()) {
    const auto dst = dev->GetStats();
    std::printf("[%s] D3D9Device: frames=%llu draws=%llu prims=%llu vram_live=%lluB\n",
                tag, static_cast<unsigned long long>(dst.frame_count),
                static_cast<unsigned long long>(dst.draw_calls),
                static_cast<unsigned long long>(dst.primitives),
                static_cast<unsigned long long>(dst.vram_bytes_live));
  }
#endif
  const auto img_reads = pc2nx::win32::GlobalWin32Runtime().Filesystem().ImgReadCount();
  const auto img_bytes = pc2nx::win32::GlobalWin32Runtime().Filesystem().ImgReadBytes();
  std::printf("[%s] VFS img_reads=%llu img_bytes=%llu (%.1f MiB) cache_hits=%llu cache_misses=%llu\n",
              tag, static_cast<unsigned long long>(img_reads),
              static_cast<unsigned long long>(img_bytes),
              static_cast<double>(img_bytes) / (1024.0 * 1024.0),
              static_cast<unsigned long long>(
                  pc2nx::win32::GlobalWin32Runtime().Filesystem().CacheHits()),
              static_cast<unsigned long long>(
                  pc2nx::win32::GlobalWin32Runtime().Filesystem().CacheMisses()));
  for (const auto& [name, cnt, bytes] :
       pc2nx::win32::GlobalWin32Runtime().Filesystem().GetTopImgStats(15u)) {
    std::printf("[%s]   img %-24s reads=%llu bytes=%.2f MiB\n", tag, name.c_str(),
                static_cast<unsigned long long>(cnt),
                static_cast<double>(bytes) / (1024.0 * 1024.0));
  }
  const auto bs = pc2nx::win32::GlobalWin32Runtime().Filesystem().GetBrookSReadStats();
  std::printf("[%s] brook_s.img offsets: total=%llu unique=%llu dup=%llu max_rep=%u (off=0x%llX)\n",
              tag, static_cast<unsigned long long>(bs.total_reads),
              static_cast<unsigned long long>(bs.unique_offsets),
              static_cast<unsigned long long>(bs.dup_reads), bs.max_repeats,
              static_cast<unsigned long long>(bs.max_repeat_off));
  std::printf("[%s] MemArena region_bytes=%llu (%.1f MiB)\n", tag,
              static_cast<unsigned long long>(
                  pc2nx::win32::GlobalWin32Runtime().Arena().TotalRegionBytes()),
              static_cast<double>(
                  pc2nx::win32::GlobalWin32Runtime().Arena().TotalRegionBytes()) /
                  (1024.0 * 1024.0));
  const auto missed = disp.GetMissedTargets();
  std::printf("[%s] Missed indirect targets: %zu\n", tag, missed.size());
  if (!missed_json.empty() && !missed.empty()) {
    disp.WriteMissedTargetsJson(missed_json);
  }
  std::fflush(stdout);
}

  int RunGuestWithExitJmp(pc2nx::IndirectDispatcher& disp, pc2nx::X86Context& ctx, uint32_t start_va) {
    volatile int rc = 0;
    std::jmp_buf jb{};
    pc2nx::win32::SetCurrentThreadExitJmp(&jb);
    if (setjmp(jb) == 0) {
      try {
        disp.DispatchIndirect(ctx, start_va);
      } catch (const pc2nx::win32::ProcessExitException& ex) {
        rc = static_cast<int>(ex.exit_code);
      } catch (const std::exception& ex) {
        std::fprintf(stderr, "[pc2nx_gta4] Unhandled exception: %s\n", ex.what());
        rc = 2;
      }
    } else {
      rc = static_cast<int>(pc2nx::win32::GetCurrentThreadExitCode());
    }
    pc2nx::win32::SetCurrentThreadExitJmp(nullptr);
    return rc;
  }

  }  // namespace

#if defined(PC2NX_GTA4_HAS_PRECOMPILED_BINK)
#include "register_binkw32_dll.h"
#endif
#if defined(PC2NX_GTA4_HAS_PRECOMPILED_1911)
#include "register_dll_1911.h"
#endif

int main(int argc, char** argv) {
#if defined(__SWITCH__)
  std::signal(SIGABRT, [](int) {
    constexpr char msg[] = "[nx_abort] SIGABRT\n";
    (void)write(2, msg, sizeof(msg) - 1u);
    fsync(2);
    std::_Exit(1);
  });
#endif
  std::set_terminate([]() {
    std::fprintf(stderr, "[pc2nx_gta4] FATAL: std::terminate called!\n");
    std::fflush(stderr);
    std::_Exit(3);
  });
  bool headless = false;
  bool auto_start = false;
  bool command_stream = true;
  bool static_imports = true;
  bool pc_profile = false;
  uint32_t timeout_ms = 0u;
  uint32_t entry_override = 0u;
  uint32_t display_w = 1280u;
  uint32_t display_h = 720u;
  double max_fps = 0.0;
  std::string exe_path =
#if defined(__SWITCH__)
      "sdmc:/switch/pc2nx_gta4/GTAIV.exe";
#else
      "D:/Grand Theft Auto IV/GTAIV.exe";
#endif
  std::string game_dir =
#if defined(__SWITCH__)
      "sdmc:/switch/pc2nx_gta4";
#else
      "D:/Grand Theft Auto IV";
#endif
  std::string missed_json;
  std::string frame_trace;

#if defined(__SWITCH__)
#if defined(PC2NX_PGO_GEN)
  mkdir("/switch/pc2nx_gta4/pgo", 0755);
  setenv("GCOV_PREFIX", "/switch/pc2nx_gta4/pgo", 1);
  setenv("GCOV_PREFIX_STRIP", "4", 1);
#endif
  appletSetCpuBoostMode(ApmCpuBoostMode_FastLoad);
  if (appletGetOperationMode() == AppletOperationMode_Console) {
    if (!std::ifstream("sdmc:/switch/pc2nx_gta4/720p.flag").good()) {
      display_w = 1920u;
      display_h = 1080u;
    }
  } else if (std::ifstream("sdmc:/switch/pc2nx_gta4/1080p.flag").good()) {
    display_w = 1920u;
    display_h = 1080u;
  }
  if (std::ifstream("sdmc:/switch/pc2nx_gta4/telemetry.flag").good()) {
    frame_trace = "sdmc:/switch/pc2nx_gta4/frames.csv";
  }
#if defined(PC2NX_PGO_GEN)
  pc_profile = true;
#else
  pc_profile = std::ifstream("sdmc:/switch/pc2nx_gta4/pc_profile.flag").good();
#endif
  command_stream = !std::ifstream("sdmc:/switch/pc2nx_gta4/no_d3d9_cs.flag").good();
#endif

  for (int i = 1; i < argc; ++i) {
    if (std::strcmp(argv[i], "--headless") == 0) headless = true;
    else if (std::strcmp(argv[i], "--auto-start") == 0) auto_start = true;
    else if (std::strcmp(argv[i], "--d3d9-cs") == 0) command_stream = true;
    else if (std::strcmp(argv[i], "--no-d3d9-cs") == 0) command_stream = false;
    else if (std::strcmp(argv[i], "--no-static-imports") == 0) static_imports = false;
    else if (std::strcmp(argv[i], "--exe") == 0 && i + 1 < argc) exe_path = argv[++i];
    else if (std::strcmp(argv[i], "--game-dir") == 0 && i + 1 < argc) game_dir = argv[++i];
    else if (std::strcmp(argv[i], "--missed-json") == 0 && i + 1 < argc) missed_json = argv[++i];
    else if (std::strcmp(argv[i], "--telemetry") == 0 && i + 1 < argc) frame_trace = argv[++i];
    else if (std::strcmp(argv[i], "--max-fps") == 0 && i + 1 < argc) {
      max_fps = std::strtod(argv[++i], nullptr);
    } else if (std::strcmp(argv[i], "--timeout-ms") == 0 && i + 1 < argc) {
      timeout_ms = static_cast<uint32_t>(std::strtoul(argv[++i], nullptr, 0));
    } else if (std::strcmp(argv[i], "--entry-va") == 0 && i + 1 < argc) {
      entry_override = static_cast<uint32_t>(std::strtoul(argv[++i], nullptr, 0));
    } else if (std::strcmp(argv[i], "--dump-frame") == 0 && i + 2 < argc) {
      g_dump_frame = static_cast<uint64_t>(std::strtoull(argv[++i], nullptr, 0));
      g_dump_frame_path = argv[++i];
    } else if (std::strcmp(argv[i], "--res") == 0 && i + 1 < argc) {
      unsigned rw = 0, rh = 0;
      if (std::sscanf(argv[++i], "%ux%u", &rw, &rh) == 2 && rw > 0 && rh > 0) {
        display_w = rw;
        display_h = rh;
      }
    }
  }

#if defined(__SWITCH__)
  headless = false;
  if (missed_json.empty()) missed_json = "sdmc:/switch/pc2nx_gta4/missed_rvas.json";
  const int log_fd = open("sdmc:/switch/pc2nx_gta4/pc2nx_gta4.log", O_WRONLY | O_CREAT | O_TRUNC, 0666);
  if (log_fd >= 0) {
    dup2(log_fd, STDOUT_FILENO);
    dup2(log_fd, STDERR_FILENO);
  }
  std::setvbuf(stdout, nullptr, _IOFBF, 16384u);
  std::setvbuf(stderr, nullptr, _IOFBF, 16384u);
#endif

#if defined(_WIN32)
  SetUnhandledExceptionFilter(&Gta4CrashHandler);
  if (command_stream) {
    // Work around an NVIDIA Windows Vulkan ICD (nvoglv64.dll) race in CS mode.
    _putenv_s("PC2NX_V2E_NODRAIN", "0");
  }
#endif
  auto& disp = pc2nx::GlobalIndirectDispatcher();
  disp.Clear();
  disp.SetFallbackHandler(&pc2nx::fallback::DefaultFallbackHandler);
  disp.SetLogMisses(true);

  auto& rt = pc2nx::win32::GlobalWin32Runtime();
  std::string err;
#if defined(__SWITCH__)
  constexpr uint32_t kArenaBytes = 1280u * 1024u * 1024u;
#else
  constexpr uint32_t kArenaBytes = 1536u * 1024u * 1024u;
#endif
  if (!rt.Init(kArenaBytes, game_dir, err)) {
    std::fprintf(stderr, "[pc2nx_gta4] Runtime Init failed: %s\n", err.c_str());
    return 1;
  }
#if defined(__SWITCH__)
  rt.Threads().EnableWorkerPlacement(
      !std::ifstream("sdmc:/switch/pc2nx_gta4/default_affinity.flag").good(),
#if defined(PC2NX_USE_DEKO3D)
      true
#else
      false
#endif
  );
#endif
  std::string cmdline = "\"C:\\GTAIV.exe\" -norestrictions -nomemrestrict -novblank";
  {
    std::ifstream cmd_file(game_dir + "/commandline.txt");
    std::string line;
    while (std::getline(cmd_file, line)) {
      while (!line.empty() && (line.back() == '\r' || line.back() == '\n' || line.back() == ' ' || line.back() == '\t')) {
        line.pop_back();
      }
      size_t start = 0;
      while (start < line.size() && (line[start] == ' ' || line[start] == '\t')) ++start;
      if (start >= line.size() || line[start] == '#') continue;
      const std::string arg = line.substr(start);
      // Guard against -availablevidmem signed 32-bit overflow in GTA IV streaming.
      if (arg.find("-availablevidmem") != std::string::npos) continue;
      if (cmdline.find(arg) == std::string::npos) {
        cmdline.push_back(' ');
        cmdline.append(arg);
      }
    }
  }
  pc2nx::win32::GlobalQuickMenu().LoadConfig(
#if defined(__SWITCH__)
      "sdmc:/switch/pc2nx_gta4/pc2nx_menu.ini"
#else
      "pc2nx_menu.ini"
#endif
  );
  const int raw_scale_pct = pc2nx::win32::GlobalQuickMenu().Snapshot().render_scale_pct;
  const int scale_pct = (raw_scale_pct < 100) ? std::max(67, raw_scale_pct) : 100;
  const uint32_t guest_w = (scale_pct < 100)
                               ? std::max(64u, (((display_w * static_cast<uint32_t>(scale_pct)) / 100u) + 3u) & ~3u)
                               : display_w;
  const uint32_t guest_h = (scale_pct < 100)
                               ? std::max(480u, (((display_h * static_cast<uint32_t>(scale_pct)) / 100u) + 3u) & ~3u)
                               : display_h;
  if (scale_pct < 100 && cmdline.find("-width") == std::string::npos &&
      cmdline.find("-height") == std::string::npos) {
    cmdline += " -width " + std::to_string(guest_w) + " -height " + std::to_string(guest_h);
  }
  std::fprintf(stderr, "[pc2nx_gta4] cmdline=%s\n", cmdline.c_str());
  rt.SetCommandLine(cmdline);
  rt.Windows().SetHeadless(headless);

#if defined(PC2NX_USE_DEKO3D)
  (void)headless; (void)command_stream; (void)max_fps;
  rt.Windows().SetDefaultDisplaySize(guest_w, guest_h);
  pc2nx::d3d9dk::D3D9DekoBridgeConfig dk_cfg{};
  dk_cfg.width = guest_w;
  dk_cfg.height = guest_h;
  dk_cfg.dksh_pack_path = "sdmc:/switch/pc2nx_gta4/pc2nx_shaders.dkshpack";
  dk_cfg.on_present = &RecordPresentDk;
  pc2nx::d3d9dk::RegisterD3D9DekoExports(rt, dk_cfg);
#else
  pc2nx::d3d9::D3D9BridgeConfig dcfg{};
  if (!frame_trace.empty()) {
    g_frames_buf.assign(256u * 1024u, '\0');
    g_frames.rdbuf()->pubsetbuf(g_frames_buf.data(), static_cast<std::streamsize>(g_frames_buf.size()));
    g_frames.open(frame_trace, std::ios::out | std::ios::trunc);
    if (g_frames.is_open()) {
      g_frames << "frame,elapsed_ms,present_ms,draws,primitives,draw_ns,fence_ns,idle_ns,"
                  "gpu_total_ms,fallback_calls,live_bytes,block_bytes\n";
      g_trace_start = FrameClock::now();
      g_last_flush = g_trace_start;
      dcfg.on_present = &RecordPresent;
    }
  } else {
    dcfg.on_present = &RecordPresent;
  }
  dcfg.headless = headless;
  dcfg.headless_readback = false;
  dcfg.command_stream = command_stream;
  if (scale_pct >= 50 && scale_pct < 100) {
    std::fprintf(stderr, "[scale_boot] guest=%ux%u (%d%%) display=%ux%u\n",
                 guest_w, guest_h, scale_pct, display_w, display_h);
  }
  dcfg.display_width = guest_w;
  dcfg.display_height = guest_h;
  dcfg.max_fps = max_fps;
  rt.Windows().SetDefaultDisplaySize(guest_w, guest_h);
  dcfg.pipeline_cache_path =
#if defined(__SWITCH__)
      "sdmc:/switch/pc2nx_gta4/pc2nx_pso.cache";
#else
      "D:/pc2nx/build/games/gta4/pc2nx_pso.cache";
#endif
  pc2nx::d3d9::SetD3D9BridgeConfig(dcfg);
  pc2nx::d3d9::RegisterD3D9Exports(rt);
#endif

  pc2nx::win32::LoadedPeModule mod;
#if defined(PC2NX_GTA4_HAS_PRECOMPILED_BINK)
  pc2nx::win32::RegisterPrecompiled_binkw32_dll(rt);
#endif
#if defined(PC2NX_GTA4_HAS_PRECOMPILED_1911)
  pc2nx::win32::RegisterPrecompiled_dll_1911(rt);
#endif
  if (!pc2nx::win32::LoadPeFromFile(rt, exe_path, 0x00D90000u, mod, err)) {
    std::fprintf(stderr, "[pc2nx_gta4] LoadPeFromFile failed: %s\n", err.c_str());
#if !defined(PC2NX_USE_DEKO3D)
    pc2nx::d3d9::ResetD3D9BridgeState();
#endif
    rt.Shutdown();
    return 1;
  }

  disp.SetPrimaryImageBase(mod.loaded_base);
  const size_t bound_slots = static_imports ? gta4_exe::BindStaticImports(disp) : 0;
  std::fprintf(stderr, "[iat] resolved static slots=%zu/%zu\n",
               bound_slots, gta4_exe::kImportSlotCount);
  disp.RegisterFunctions(gta4_exe::kRecompiledFunctions, gta4_exe::kRecompiledFunctionCount,
                         mod.loaded_base);
  uint32_t start_va = mod.entry_va;
  if (entry_override != 0u) {
    start_va = entry_override;
  } else if (mod.entry_va == mod.loaded_base + 0x00A72F00u) {
    // Skip 1911.dll D3D12 intro wrapper and enter GTAIV WinMainCRTStartup directly.
    start_va = mod.loaded_base + 0x009F922Bu;
  }
  std::printf("[pc2nx_gta4] Loaded %s at 0x%08X (EP=0x%08X, start=0x%08X, funcs=%zu, res=%ux%u)\n",
              exe_path.c_str(), mod.loaded_base, mod.entry_va, start_va,
              gta4_exe::kRecompiledFunctionCount, display_w, display_h);
  std::fflush(stdout);

  const uint32_t stack_size = 2u * 1024u * 1024u;
  const uint32_t stack_limit = rt.Arena().VirtualAlloc(
      0u, stack_size, pc2nx::win32::kMemReserve | pc2nx::win32::kMemCommit,
      pc2nx::win32::kPageReadWrite, "main_stack");
  const uint32_t stack_base = stack_limit + stack_size;
  const uint32_t teb_va = rt.Threads().AttachCurrentThread(stack_base, stack_limit, 1000u);

  pc2nx::X86Context ctx{};
  pc2nx::BindRuntimeThread(ctx);
  ctx.mem_base = rt.Arena().Base();
  ctx.fs_base = teb_va;
  ctx.esp = stack_base - 16u;
  pc2nx::mem_write32(ctx.mem_base, ctx.esp, 0xDEAD0000u);

  std::atomic<bool> finished{false};
  bool hang_prof = false;
#if defined(_MSC_VER)
  {
    char buf[2]{};
    size_t sz = 0;
    hang_prof = getenv_s(&sz, buf, sizeof(buf), "PC2NX_TRACE_HANG") == 0 && buf[0] == '1';
  }
#else
  if (const char* v = std::getenv("PC2NX_TRACE_HANG")) {
    hang_prof = (v[0] == '1' && v[1] == '\0');
  }
#endif
  if (hang_prof) {
    rt.Threads().SetMainSampling(true, reinterpret_cast<uintptr_t>(&ctx));
    pc2nx::win32::GlobalGuestProfiler().Start(&rt.Threads(), 4u);
  }
  std::thread watchdog;
  if (timeout_ms > 0u) {
    watchdog = std::thread([&]() {
      const auto deadline = FrameClock::now() + std::chrono::milliseconds(timeout_ms);
      while (!finished.load(std::memory_order_acquire)) {
        if (FrameClock::now() >= deadline) {
          g_exiting.store(true, std::memory_order_release);
          std::printf("\n[pc2nx_gta4] Watchdog timeout (%u ms) reached.\n", timeout_ms);
          if (hang_prof) {
            rt.Threads().SetMainSampling(false, 0);
            pc2nx::win32::GlobalGuestProfiler().Stop();
            pc2nx::win32::GlobalGuestProfiler().Dump(stderr, disp, 20u);
          }
          PrintSummary("pc2nx_gta4_timeout", disp, missed_json);
          if (g_frames.is_open()) g_frames.close();
          std::fflush(nullptr);
          std::_Exit(0);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
      }
    });
  }

#if defined(__SWITCH__)
  std::thread exit_poller([&]() {
    PadState pad;
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&pad);
    int hold = 0;
    int shot_cd = 0;
    uint64_t last_frame = 0u;
    int stall_ticks = 0;
    while (!finished.load(std::memory_order_acquire)) {
      if (rt.HasExited()) {
        g_exiting.store(true, std::memory_order_release);
        rt.RequestExit(0u);
        rt.Threads().RequestExitAll();
        break;
      }
      const uint64_t cur_f = g_current_frame.load(std::memory_order_relaxed);
      if (cur_f >= 600u && cur_f == last_frame) {
        if (++stall_ticks == 100) {  // 5 seconds without a new frame
          std::fprintf(stderr, "[pc2nx_gta4_hang] Frame stalled at %llu for 5s\n",
                       static_cast<unsigned long long>(cur_f));
          if (auto* dk = pc2nx::d3d9dk::GetPrimaryD3D9DekoDevice()) dk->DumpHangState(stderr);
          rt.Threads().DumpThreadStates(stderr);
          std::fflush(stderr);
        }
      } else {
        last_frame = cur_f;
        stall_ticks = 0;
      }
      padUpdate(&pad);
      const u64 k = padGetButtons(&pad);
      if ((k & HidNpadButton_L) && (k & HidNpadButton_R) && (k & HidNpadButton_Down)) {
        if (shot_cd == 0) {
          if (auto* dk = pc2nx::d3d9dk::GetPrimaryD3D9DekoDevice()) dk->RequestScreenshot();
          shot_cd = 20;
        }
      } else if (shot_cd > 0) {
        --shot_cd;
      }
      if ((k & HidNpadButton_L) && (k & HidNpadButton_R) && (k & HidNpadButton_Plus)) {
        if (++hold >= 4) {
          g_exiting.store(true, std::memory_order_release);
          if (auto* dk = pc2nx::d3d9dk::GetPrimaryD3D9DekoDevice()) dk->DumpHangState(stderr);
          rt.Threads().DumpThreadStates(stderr);
          std::fflush(stderr);
          fsync(STDERR_FILENO);
          rt.RequestExit(0u);
          rt.Threads().RequestExitAll();
          break;
        }
      } else {
        hold = 0;
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
  });
#endif

  std::thread auto_input_thread;
  if (auto_start) {
    rt.Input().SetHeadless(true);
    auto_input_thread = std::thread([&]() {
      uint32_t step = 0u;
      std::this_thread::sleep_for(std::chrono::milliseconds(2500));
      while (!finished.load(std::memory_order_acquire) && !g_exiting.load(std::memory_order_acquire)) {
        const bool press = ((step % 4u) == 0u);
        pc2nx::win32::GamepadState gp{};
        gp.connected = true;
        gp.buttons = press ? 0x1000u : 0u;  // XINPUT_GAMEPAD_A
        rt.Input().SetSyntheticGamepad(0u, gp);
        rt.Input().SetSyntheticKey(0x1Cu, 0x0Du, press);  // DIK_RETURN / VK_RETURN
        ++step;
        std::this_thread::sleep_for(std::chrono::milliseconds(250));
      }
    });
  }
#if defined(__SWITCH__)
  g_pc_profile_enabled.store(pc_profile, std::memory_order_release);
#else
  (void)pc_profile;
#endif
  const int exit_rc = RunGuestWithExitJmp(disp, ctx, start_va);

  finished.store(true, std::memory_order_release);
  g_exiting.store(true, std::memory_order_release);
  rt.RequestExit(0u);
  rt.Threads().RequestExitAll();
  if (auto_input_thread.joinable()) auto_input_thread.join();
  if (watchdog.joinable()) watchdog.join();
#if defined(__SWITCH__)
  if (exit_poller.joinable()) exit_poller.join();
  std::fprintf(stderr, "[pc2nx_gta4_exit] stage=poller_joined rc=%d\n", exit_rc);
  std::fflush(stderr);
  fsync(STDERR_FILENO);
  if (pc_profile) {
    pc2nx::win32::GlobalSwitchPcProfiler().StopAndDump(
        "sdmc:/switch/pc2nx_gta4/pc_profile.bin");
  }
#endif

  PrintSummary("pc2nx_gta4_exit", disp, missed_json);
  if (g_frames.is_open()) g_frames.close();
  std::fflush(nullptr);
  rt.Threads().Shutdown();
  std::fprintf(stderr, "[pc2nx_gta4_exit] stage=threads_shutdown active=%u\n",
               rt.Threads().ActiveWorkerCount());
  std::fflush(stderr);
#if defined(__SWITCH__)
  fsync(STDERR_FILENO);
#endif
#if defined(PC2NX_USE_DEKO3D)
  std::fprintf(stderr, "[pc2nx_gta4_exit] stage=dk_shutdown\n");
  std::fflush(stderr);
#if defined(__SWITCH__)
  fsync(STDERR_FILENO);
#endif
  if (auto* dk = pc2nx::d3d9dk::GetPrimaryD3D9DekoDevice()) dk->Shutdown();
#else
  pc2nx::d3d9::ResetD3D9BridgeState();
#endif
  std::fprintf(stderr, "[pc2nx_gta4_exit] stage=rt_shutdown\n");
  std::fflush(stderr);
#if defined(__SWITCH__)
  fsync(STDERR_FILENO);
#endif
  rt.Shutdown();
#if defined(__SWITCH__)
#if defined(PC2NX_PGO_GEN)
  mkdir("/switch/pc2nx_gta4/pgo", 0755);
  setenv("GCOV_PREFIX", "/switch/pc2nx_gta4/pgo", 1);
  setenv("GCOV_PREFIX_STRIP", "4", 1);
  disp.DumpEdgeRetProfile("/switch/pc2nx_gta4/pgo/edge_ret_profile.tsv");
  __gcov_dump();
  std::fprintf(stderr, "[pgo] dumped .gcda + edge_ret_profile.tsv to /switch/pc2nx_gta4/pgo\n");
  std::fflush(stderr);
  fsync(STDERR_FILENO);
#endif
  appletSetCpuBoostMode(ApmCpuBoostMode_Normal);
  std::fprintf(stderr, "[pc2nx_gta4_exit] stage=return0\n");
  std::fflush(nullptr);
  fsync(STDERR_FILENO);
  if (envHasNextLoad()) {
    envSetNextLoad("sdmc:/hbmenu.nro", "\"sdmc:/hbmenu.nro\"");
  }
#endif
  return exit_rc;
}
