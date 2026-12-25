# LLAMA.CPP BUNDLED RUNTIME — PORT ASSESSMENT (Konan lane, Dec 24, 2026, ~5:35 PM ET)

Joshua's directive: bundle the runtime INTO the firmware (M687
amendment) so users "just plug the model in." This is the honest
engineering map from the cloned upstream (sources/llama.cpp, HEAD
today), with the majority-users strategy: bundled on capable boards,
companion-proxy for the rest, SAME ux both ways.

## What bundling entails (verified against the tree)

- Public API: include/llama.h (~95 KB, ~1500 lines) — clean C API:
  llama_model_load_from_file, llama_decode, llama_sampler chain,
  llama_token_to_piece. Stable and documented; the OUR-side runner
  (kernel ABI IKernel impl) wraps exactly these.
- Core engine: ggml.c/ggml.cpp + ggml-alloc + ggml-quants +
  ggml-threading + backend-reg (~200 KB source total, C/C++17).
  CPU backend = ggml-cpu/ (the only backend needed on ESP32-S3
  class); all other vendor backends (cuda/vulkan/metal/...) are
  EXCLUDED from our build — cmake flags already support it.
- New upstream folded SIMD/kernels heavily; ESP32-S3 has SIMD but
  the cpu backend compiles generic scalar + optional S3 DSP paths
  (community ESP-IDF forks of ggml exist — see Prior art).

## Board-class reality (majority math)

| Board class | PSRAM | Runs? | Config |
|---|---|---|---|
| CYD #1 (ESP32-2432S028) | none/2-line none | NO local | companion-proxy via dashboard |
| ESP32-S3 8MB PSRAM devkit | 8 MB | YES, small models (1-3B Q4, 320-1024 ctx) | bundled runner, ~1.5-2.5 t/s realistic |
| ESP32-P4 / S3 16MB+ | 16 MB | YES, up to ~4B Q4 or long-ctx 1-3B | sweet spot |
| M5Stack Paper/Cardputer class | 8 MB | YES | same as S3 |

=> Majority coverage achieved by: bundle on S3/P4 boards (fast-growing
cheap devkits), proxy on legacy. The PICKER already computes per-
board fit; the UI is identical either way (kernel_desc.backend_name
shows "bundled" vs "companion").

## Integration plan (staged, bench-gated)

1. [THIS LANE, now] Kernel-ABI shim committed (aibrain_platform.h);
   FakeKernel tested; runner skeleton next (decode loop + sampler +
   token pump = ~300 LOC wrapping llama.h).
2. [BUILD LANE] Vendoring: ggml core + ggml-cpu + llama.cpp src +
   include into platformio lib_exclude-clean build; STM the
   threading shim to FreeRTOS tasks (pthread-emulation in ESP-IDF
   exists upstream-compatible); flash-budget carve-out per
   board class (huge_app 3MB → S3 8-16MB boards get an OTA-less
   fat partition, already our model).
3. [BENCH GATE] tokens/sec + mem measurements per board class
   recorded in the picker (honesty rule: measured numbers shown).
4. [MODEL PIPELINE] Users supply .gguf (dashboard upload / SD).
   Quant guidance auto-computed by fit math (Q4_K_M default rec).

## Prior art to reuse (licenses all MIT-compatible)

- igrr/espidf-llama or community esp-idf ggml forks (threading shim
  reference) — verify freshness before pull; MIT/GPL clean per file.
- M5Stack LLM demos (llava/qwen on CoreS3) — existence proofs.
- llama.android JNI example = the companion-proxy session shape.

## Risks (recorded honestly)

- Upstream moves fast: we PIN a llama.cpp commit (vendored copy in
  sources/llama.cpp@HEAD-today, submodule-style pinning in repo doc).
- Flash budget: runner+model residency on 16MB boards fine; 8MB
  boards = model streamed from SD-mmap? (upstream mmap support in
  ggml is POSIX — ESP32 has fatmm via VFS: bench question).
- Tokens/sec on S3 = usable for chat (1.5-2.5 t/s typical Q4 1B),
  NOT for agentic speed. UI copy must set expectation honestly.
