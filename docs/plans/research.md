# Research: the 20 questions and sources

The brief's 20 questions, answered as far as evidence went on 2026-12-06. Phase 1 re-reads every ESTIMATE, 3RD-PARTY and UNVERIFIED row at the source. "Plan on it" means enough to plan on, not proven.

Evidence classes: **VERIFIED** read at the primary source this session · **3RD-PARTY** someone else's claim · **UNVERIFIED** snippet-level, not opened · **ESTIMATE** our calculation · **HYPOTHESIS** to be tested.

| # | Question | Answer today | Evidence | Status |
|---|---|---|---|---|
| 1 | Is anyone pursuing the same project? | No Chromium fork re-implements internals while keeping behaviour identical (limited search). Closest: Chromium's own Rust work and Ladybird's LibJS port. | 3RD-PARTY | Partly |
| 2 | How far have they got? | Chromium: fonts, QR, JSON in Rust (read); PNG and JXL seen only in snippets. Ladybird: over half its web APIs in Rust, alpha shipped 2026-11-23. | 3RD-PARTY | Plan on it |
| 3 | Independently verified speedups? | None found. Thorium's own claims are unproven; one outside Speedometer 3 run (snippet only) suggests Thorium gains nothing. Ladybird reports no regressions, not gains. | UNVERIFIED | Plan on it |
| 4 | Which subsystems are moving to Rust? | Fonts, QR, JSON, Mojo bindings, C++/Rust interop (read); PNG and JPEG XL from snippets, recheck in Phase 1. | 3RD-PARTY | Plan on it |
| 5 | Which optimisations are upstream already? | PGO, ThinLTO, Android orderfiles. BOLT/Propeller: no evidence Chrome uses them. | VERIFIED | Partly |
| 6 | Largest measurable bottlenecks today? | Not in the literature for current Chrome. We profile stock Chrome ourselves in Phase 2, no build needed. | HYPOTHESIS | PoC |
| 7 | How much is algorithm vs memory vs scheduling vs hardware? | No source gives this split. Only our own profiles can, and only for the benchmarks we run. | HYPOTHESIS | PoC |
| 8 | Best impact for the effort? | Hypothesis: a less-tuned leaf library that is hot in the profile, builds on its own and has fuzzers. Chromium's hottest code is already tuned fleet-wide by Google. To be scored from profiles. | HYPOTHESIS | Phase 1 |
| 9 | Which parts have clean boundaries? | Where Chromium already swapped implementations: fonts, image decoders, JSON (two paths behind a flag). | VERIFIED | Partly |
| 10 | Can we compare C++ and Rust automatically? | Yes for code with clear inputs and outputs: Ladybird ran both pipelines in lockstep; Google fuzzed giflib-rs against C 200M times. Hard for stateful or rendering code. | 3RD-PARTY | Plan on it |
| 11 | What can one developer plus AI replace? | Small, well-tested leaf components. Ladybird did 25k lines in 2 weeks with constant human steering. | 3RD-PARTY | Partly |
| 12 | What needs years of research? | V8 JIT and GC, style and layout, Skia and GPU, sandbox and IPC. Servo parity is estimated at about 44 full-time engineers (draft report, not re-opened). | UNVERIFIED | Plan on it |
| 13 | How expensive is build and test? | Local: 100 GB+, 16 GB+ RAM, no outside remote build on Windows. Our build time is unmeasured; we only pay it after a standalone win. | VERIFIED | Phase 4 |
| 14 | How do we cut build time and cost? | Profile first, build small libraries on their own first, then one --no-history Chromium checkout, local sccache, touched targets only, night-time benchmarks. | ESTIMATE | Plan on it |
| 15 | Can a synced fork stay healthy? | Chrome ships a new milestone every 2 weeks since Chrome 153 (2026-09-08) and security fixes weekly; Helium patched a critical bug in 1 day (news report, not re-opened). Only a tiny patch set survives that, so wins go upstream. | 3RD-PARTY | Phase 4 |
| 16 | What needs Google's permission? | Google API keys and Sync (restricted since 2021-03-15), Widevine (by exception), Web Store (helper extension). | 3RD-PARTY | Partly |
| 17 | Upstream or independent? | Upstream for any real win: it reaches every user and removes the patch burden. The fork is a lab, not a product. | ESTIMATE | Plan on it |
| 18 | Strongest argument against? | Google already does this with more people, data and fleet-scale benchmarks, and agents are weak at real-repo speedups. | ESTIMATE | Plan on it |
| 19 | What evidence says stop? | The five stop rules on the Plan page. | ESTIMATE | Plan on it |
| 20 | What could set us apart? | An open, reproducible method with published negative results and objective gates, not a browser or a speed claim. | HYPOTHESIS | Phase 4 |

## Sources

- [Chromium Windows build instructions](https://chromium.googlesource.com/chromium/src/+/main/docs/windows_build_instructions.md)
- [Chromium Linux build instructions](https://chromium.googlesource.com/chromium/src/+/main/docs/linux/build_instructions.md)
- [Rust in Chromium README](https://chromium.googlesource.com/chromium/src/+/main/docs/rust/README.md)
- [Chromium PGO docs](https://chromium.googlesource.com/chromium/src/+/refs/heads/main/docs/pgo.md)
- [Chromium perf regression and Pinpoint docs](https://chromium.googlesource.com/chromium/src/+/main/docs/speed/addressing_performance_regressions.md)
- [Chromium release cycle](https://chromium.googlesource.com/chromium/src/+/HEAD/docs/process/release_cycle.md)
- [Chromium memory safety](https://www.chromium.org/Home/chromium-security/memory-safety/)
- [Chrome: memory-safe fonts](https://developer.chrome.com/blog/memory-safety-fonts)
- [Chromium API keys](https://chromium.org/developers/how-tos/api-keys)
- [Fork patch speed (PiunikaWeb)](https://piunikaweb.com/2026/11/29/helium-browser-leads-the-pack-in-a-race-to-patch-critical-security-flaw/)
- [Thorium releases](https://api.github.com/repos/Alex313031/thorium/releases)
- [Thorium args.gn](https://raw.githubusercontent.com/Alex313031/thorium/main/args.gn)
- [Thorium performance claims](https://thorium.rocks/performance)
- [Ladybird adopts Rust](https://ladybird.org/posts/adopting-rust/)
- [Ladybird November 2026 newsletter](https://ladybird.org/newsletter/2026-11-30/)
- [Ladybird alpha](https://www.omgubuntu.co.uk/2026/11/ladybird-browser-enters-alpha)
- [Servo 2025 stats](https://blogs.igalia.com/mrego/servo-2025-stats/)
- [Servo readiness report (draft)](https://webtransitions.org/servo-readiness)
- [Google: AI code migrations](https://research.google/blog/accelerating-code-migrations-with-ai/)
- [InfoQ: giflib to Rust](https://infoq.com/news/2026/09/c-rust-rewrite/)
- [AlphaEvolve](https://deepmind.google/blog/alphaevolve-a-gemini-powered-coding-agent-for-designing-advanced-algorithms/)
- [AlphaDev](https://deepmind.google/blog/alphadev-discovers-faster-sorting-algorithms/)
- [DARPA TRACTOR](https://www.darpa.mil/research/programs/translating-all-c-to-rust)
- [MIT Lincoln Lab TRACTOR evaluation](https://www.ll.mit.edu/tractor)
- [SWE-Perf](https://arxiv.org/html/2507.12415v1)
- [SWE-fficiency](https://arxiv.org/pdf/2511.06090)
- [PIE: learning performance-improving edits](https://arxiv.org/abs/2302.07867)
- [BOLT paper](https://arxiv.org/abs/1807.06735)
- [Propeller](https://research.google/pubs/propeller-a-profile-guided-relinking-optimizer-for-warehouse-scale-applications/)
- [BOLT on Chromium experiment](https://aaupov.github.io/blog/2022/11/12/bolt-chromium)
- [MLGO](https://arxiv.org/abs/2101.04808)
- [Mytkowicz: producing wrong data](https://sape.inf.usi.ch/publications/asplos09.html)
- [Stabilizer](https://people.cs.umass.edu/~emery/pubs/stabilizer-asplos13.pdf)
- [OSS-Fuzz](https://google.github.io/oss-fuzz/)
- [Microsoft: Dev Drive](https://learn.microsoft.com/en-us/windows/dev-drive/)
- [Speedometer 3.1](https://browserbench.org/Speedometer3.1/)
- [Chromium: debugging on Windows (public symbol server)](https://www.chromium.org/developers/how-tos/debugging-on-windows/)
