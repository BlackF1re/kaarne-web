# GTK-only low-RAM qualification

The WPE comparison is archived in PR #2. The GTK probe is now the only engine in active benchmark workflows. Do not disable TLS checks, sandboxing, JavaScript, Wasm, storage or process isolation to reduce measured RAM.

## Last completed baseline

Run [48071694787](https://github.com/BlackF1re/kaarne-web/actions/runs/48071694787), Debian sid amd64, WebKitGTK 2.54.4, compact, software rendering, two repetitions. Mean of per-run median steady process-tree PSS (MiB):

| Variant | Simple | DOM | Canvas | Combined |
| --- | ---: | ---: | ---: | ---: |
| baseline | 253.4 | 275.3 | 270.7 | 265.0 |
| raster-mesa | 253.3 | 248.9 | 257.1 | 264.8 |
| combined (also software Canvas) | 245.7 | 275.3 | 262.7 | 269.3 |

Raster/Mesa single-worker is promising on DOM, not a universal reduction. Software Canvas is not consistently beneficial for GTK. Two samples are insufficient for precise claims. GTK passed 192/256/384 MiB cgroup tests with one CPU and no swap; WPE failed the combined case at 192 MiB. These are host results, not physical device RAM measurements.

## Changes and experiments

- Bound inactive tab history, keeping URLs even if serialized state is too large.
- Cortex-A8 single-core render default (CPU Skia, one raster/Mesa worker), reversible with KAARNE_WEB_RENDER_PROFILE=default.
- Keep DocumentViewer by default under low RAM. Test DocumentBrowser separately, with back-forward page cache disabled. Cold ephemeral probe cannot measure warm HTTP cache benefit; measure repeated real navigation before adoption.
- Compare stock pressure reference 96/32 MB against 64/24 and 48/16. They are reclamation triggers, not hard process limits.
- Test JSC GC and compiler worker counts with JIT and Wasm still enabled. Environment options may be ignored by particular engine builds or redundant on a single-core CPU; verify effective options before attributing savings.
- Test 128, 160, 192 and 256 MiB budgets with no swap, one CPU and a fixed viewport. Failure is data, not a successful qualification. Require modern API checks separately.
- Custom engine: host GCC/G++ required by upstream inspector source generators even though target compilation uses Clang. Full engine compilation and Cortex-A8 smoke remain unverified.

## Candidate build reductions

Prioritize excluding unused build-time tooling, developer inspector UI/remote debugging only if upstream supports a clean removal, gamepad, WebXR, speech synthesis, and optional media capture/recording. Keep normal HTML/CSS/JS, Wasm, forms, SVG, modern images, Canvas, storage, fonts, file transfer, downloads and authentication. Keep WebGL and media playback in the first candidate. WebRTC is already disabled by upstream GTK 2.54 default. Do not infer RAM savings from binary or package size; measure peak cgroup, PSS, cold/warm latency and CPU. Do not remove accessibility, codecs, or media APIs from a release without testing compatibility.

Native device acceptance is mandatory. No modification of the reader distribution.
