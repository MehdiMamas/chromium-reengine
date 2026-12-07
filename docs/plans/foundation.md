# Plan: Chromium, 1-to-1, in Rust (foundation, v5)

> Status: waiting for the owner's decision (A / B / C at the end). Discussion: issue #1.
> Replaces v4 ("make Chromium faster"), which drifted from the goal. History: git log of this file; Studio canvas `chromium-reengine` tags v3, v4.

**TLDR.** Turn Chromium into Rust **inside Chromium itself**, one part at a time. Each part is rewritten in Rust, proven to behave exactly like the C++ it replaces (Chromium's own tests + feeding old and new the same inputs and comparing), and only then swapped in. Progress = % of Chromium's own C++ replaced. In plain words: prove each swap is identical, then swap. Parts Google already ported to Rust are reused, not redone. $0.

## Goal
Owner's words: "I'm aiming for making Chromium 1-to-1 just in Rust." and "if it is not made the right way, then might as well just drop the whole thing."

So: **the same browser, same behaviour, same tests passing, with its C++ replaced by Rust**, part by part, each part proven identical before it lands. The first milestone is not "done"; it is proof that one real part can be swapped 1:1 and that the pace can be measured, so the rest can be projected honestly.

**What counts as done.** Stage 1: all of Chromium's own (first-party) C++ in Rust. Stage 2: the vendored C/C++ libraries it ships (V8, Skia, ICU, ANGLE...); whether and how they count is your call later. This plan covers only the start of stage 1.

## Why build this (nobody else does)
Owner rule: build only what nobody made; otherwise contribute.

| Existing effort | What it is | Why it is not this |
|---|---|---|
| Google's own Rust in Chromium | Reported (Phase 1 re-checks): Rust PNG decoder, Fontations/Skrifa fonts replacing FreeType, jxl-rs discussed | Picks a few risky parsers; no plan to replace all C++. **We reuse every part they ported** and skip those parts. |
| Servo | A separate engine in Rust | Not Chromium: own design. Its AI policy (servo/book `src/policy/ai-usage.md`) bans LLM-written code, so we could not contribute anyway. |
| Ladybird | A separate engine, reportedly moving parts to Rust | Not Chromium: own design. Its Windows build is reported to need WSL2 (owner rule: no WSL). |

No one is rewriting Chromium itself 1:1 in Rust, so building it is justified. Where our work fits Google's direction, we offer it upstream (only with the owner's yes: public).

## Scope
**In**
- Replacing Chromium C++ with Rust, one part at a time, in place, using Chromium's own supported tools.
- Proving each part identical before it lands.
- A progress meter (% of first-party C++ lines replaced) and a measured pace.
- A private fork that rebases onto each new Chrome milestone.

**Out**
- A different browser or a from-scratch clone.
- New features, UI changes, behaviour changes (even "fixes": 1:1 means bug-for-bug).
- Shipping or distributing a browser.
- Third-party C/C++ libraries Chromium vendors (V8, Skia, ICU, ANGLE...) in the first phases: counted separately, decided later.
- Paid compute.

**Cost:** $0 cash. Agent work uses the existing Claude plan (usage measured on the first part and reported). Electricity not counted.

## Approach
**Chosen: strangler pattern inside Chromium.** Chromium already supports Rust: no approval is needed to use it, only normal code-owner review (`docs/rust/README.md`). A Rust part is built with the `rust_static_library` GN template and called from C++ through **cxx** (Chromium's recommended tool; Crubit for Rust-called-from-C++ is supported, the other direction is still experimental; no other FFI tools are supported, `docs/rust/ffi.md`). Tests run under gtest via `//testing/rust_gtest_interop`. The C++ caller switches to the Rust part behind a build flag, so old and new can be built and compared side by side. Where cxx cannot pass a C++ type, a small C++ shim file is expected; shims stay C++ and count as not yet replaced.

```mermaid
flowchart LR
    S[Pick next part<br/>by score] --> R[Agents write Rust<br/>via cxx + small shims]
    R --> G1{Chromium unit tests<br/>for that part}
    G1 -->|pass| G2{Area WPT}
    G2 -->|pass| G3{Fuzzers<br/>old vs new}
    G3 -->|pass| G4{Lockstep:<br/>same inputs,<br/>same outputs}
    G4 -->|pass| G5{No slower<br/>pre-registered stats}
    G5 -->|pass| L[Swap in, delete C++<br/>meter goes up]
    G1 & G2 & G3 & G4 & G5 -->|fail| F[Fix or reject, logged]
```

**Order per part:** both versions live in one build until every gate passes; only then is the C++ deleted and the meter counted.

**When a gate has nothing to run:** a part with no web-facing behaviour skips WPT (written down why); a part with no fuzzer gets one written first (FuzzTest), against the C++ version, before any Rust exists. The no-slower check uses a margin fixed before results exist.

**Part-selection score:** a leaf (few dependencies), has its own tests and fuzzers, C++ only, not already ported or planned by Google, size known. Start small, grow as the pace is proven.

**Progress meter:** first-party C++ lines in the pinned checkout (counted with `tokei`, vendored third-party code excluded and reported separately; `third_party/blink` counts as first-party, its `web_tests` excluded; C++ shims count as unreplaced) minus lines removed by landed Rust parts. Rust lines added are reported beside it. The real unit of 1:1 is behaviour (tests passing); line counts are only the rough meter.

### Rejected alternatives
| Option | Why not |
|---|---|
| From-scratch Rust clone of Chromium | Cannot be proven 1:1 until finished; Chromium moves weekly, so it never catches up |
| Contribute to Servo | Not Chromium; bans AI-written code |
| Build on Ladybird | Not Chromium; needs WSL on Windows |
| Rewrite only performance hot spots (v4 plan) | Not the goal (owner: drifted) |
| Bindgen / cbindgen / zngur for interop | Chromium supports only cxx, bindgen (C APIs) and Crubit |
| WSL on Windows | Owner rule: no WSL |
| Rented cloud box | Money before need |

**Chromium's AI policy** (`agents/ai_policy.md`) allows AI tools, but anything sent upstream must be understood by the human author, who must answer reviewers personally. So upstreaming stays optional and owner-driven; the private fork does not depend on it.

## Platform
Native Windows build on the desktop. Runs **any time, hidden, at low priority**; closing the Claude app stops every run (Windows job object).

```mermaid
flowchart TB
    subgraph Desktop["Desktop PC (Windows 11, 32 GB RAM)"]
        direction TB
        CL[Claude app] -->|job object: closing stops all| J[Lab runner<br/>low priority, hidden]
        J --> DD[(Dev Drive, ReFS<br/>Defender performance mode<br/>≤250 GB cap)]
        DD --> CK[Chromium checkout<br/>pinned stable tag]
        CK --> CB[Control build<br/>C++ only]
        CK --> EB[Rust build<br/>parts swapped by flag]
        CK --> AB[ASan + fuzz build<br/>on demand]
        J --> T[Tests, WPT, fuzzers,<br/>headless benchmarks<br/>nothing on screen]
    end
    J --> R[(Private repo<br/>patches, meter, results)]
```

**Disk budget (estimate, Phase 2 measures):** checkout + control build about 100 GB (Chromium's Windows doc minimum); Rust build tree about 60-80 GB; ASan/fuzz tree built on demand, replacing the rebuildable control output when space is short. Reaching the 250 GB cap fires stop rule 6, never a silent failure.

## Phases (each ends in proof)

```mermaid
flowchart TD
    P0[Phase 0 · this plan + issue] -->|A| P1
    P0 -->|C| STOP0[Stop]
    P1[Phase 1 · Dec 7-13 · no build<br/>interop + rules study<br/>score 20 candidate parts<br/>baseline meter] --> P2
    P2[Phase 2 · Dec 14-27 · ≤250 GB<br/>Dev Drive, VS, full build<br/>baseline tests = control] --> P3
    P3[Phase 3 · Dec 28 - Jan 17<br/>first part in Rust<br/>all 1:1 gates] --> D3{All gates pass?}
    D3 -->|no, after 3 rounds| NULL[Written report<br/>stop rule 2]
    D3 -->|yes| P4[Phase 4 · Jan 18 - Feb 7<br/>rebase onto next milestone<br/>second, larger part]
    P4 --> PROJ[Measured pace →<br/>projection for all of Chromium<br/>owner decides next]
```

Dates are estimates; after Phase 2 they are reset from the measured build time.

| # | When (estimate) | What | Proof |
|---|---|---|---|
| 0 | now | This plan + issue | Fresh reviewer + owner yes |
| 1 | Dec 7-13, no build | Read Chromium's Rust docs end to end (cxx, Crubit, unsafe, gtest interop, `//third_party/rust`); list what Google already ported or plans; score 20 candidate parts; count the baseline meter on the pinned tag | Scored table with sources; baseline meter number |
| 2 | Dec 14-27 | Dev Drive; Visual Studio 2026 + Windows SDK; Chromium checkout at a pinned stable tag; full build; run the candidate parts' unit tests and area WPT to record the control results | Build log; control test results saved (pass/fail per test) |
| 3 | Dec 28 - Jan 17 | Top-scored part rewritten in Rust behind a build flag; all 1:1 gates with both versions present; only then the C++ is deleted in the experiment branch | Every gate's output saved; meter goes up by that part's lines |
| 4 | Jan 18 - Feb 7 | Rebase onto the next milestone (reported every 2 weeks since Chrome 153; Phase 1 re-checks); port a second, larger part; record hours per 1,000 C++ lines | Rebase time (one sample, labelled as such); second part through all gates; pace and projection written for the owner |

## Edge cases and risks
- **Bug-for-bug:** the Rust part must keep C++ quirks (even wrong ones). Lockstep and differential fuzzing catch the difference; a quirk is copied, never "fixed".
- **Undefined behaviour in the C++** may make outputs differ in ways that are not real: logged, judged case by case, never silently accepted.
- **cxx limits** (no templates, limited types across the boundary): parts with template-heavy APIs score down.
- **Upstream changes the part** we are porting during a milestone: rebase cost is measured; Google porting the same part triggers stop rule 3.
- **Windows linking is RAM-hungry** (docs: 64 GB not excessive; desktop has 32 GB): limit parallel links.
- **Scale:** Chromium has tens of millions of C++ lines; the honest output of the first phases is a measured pace and projection, not a finished port.
- **Windows only** at first: other platforms may differ.
- **Reported facts** (Google's ports, Ladybird plans, release cadence) are re-checked in Phase 1.

## Stop rules
Any rule firing pauses the project and sends the owner a one-line report with lettered options.

```mermaid
flowchart LR
    RUN[Lab running] --> S1{Full build fails<br/>or cycle over 8 h?}
    RUN --> S2{First part fails a gate<br/>after 3 rounds?}
    RUN --> S3{Google porting<br/>the same part?}
    RUN --> S4{Rebase over 1 day?}
    RUN --> S5{Lockstep can't be<br/>wired for the part?}
    RUN --> S6{250 GB cap reached<br/>or Claude plan usage<br/>runs out?}
    S1 & S2 & S4 & S6 -->|yes| STOP[Pause + report<br/>with options]
    S5 -->|yes| SW[Switch part once]
    S3 -->|yes| SW
    SW -->|happens again| STOP
```

1. Full Chromium build fails on this PC, or one incremental cycle (rebuild + tests) takes more than 8 h.
2. The first part fails a 1:1 gate after 3 rounds of fixes.
3. Google is already porting the same part (switch once, then stop).
4. Rebasing onto the next milestone takes more than 1 day.
5. Lockstep comparison cannot be wired for the part (switch once, then stop).
6. The 250 GB disk cap is reached, or Claude plan usage runs out (work waits; nothing is bought).

## Owner decision (one answer covers all)
- **A) Approve the plan (recommended).** Also grants: a Dev Drive (admin once, growable file on C:, Defender stays on in performance mode); Visual Studio 2026 Community + Windows SDK + Debugging Tools (no WSL); up to 250 GB disk (hard cap); the full Chromium checkout and builds (control, Rust, ASan) from Phase 2; CPU any time, hidden low-priority runs that stop when the Claude app closes; repo stays private; nothing sent upstream without asking. Does not commit you to stage 2 (vendored libraries).
- **B) Approve Phase 1 only** ($0, no installs, no build). Ends with the scored table and the baseline meter number; you then pick A or C.
- **C) Stop here.**

## Glossary
**cxx** the Rust↔C++ bridge Chromium uses · **Crubit** Google's newer C++/Rust bridge · **GN** Chromium's build-file system · **gtest** Chromium's C++ test framework · **WPT** Web Platform Tests · **Lockstep** old and new code fed the same inputs, outputs compared · **Differential fuzzing** random inputs to both versions, any difference fails · **No-slower check (non-inferiority)** a test that the new version is not slower by more than a fixed margin · **Strangler pattern** replacing a system piece by piece while it keeps running · **Leaf** a part that few other parts depend on · **ASan** AddressSanitizer, catches memory bugs · **Dev Drive** a ReFS volume tuned for builds · **Milestone** a Chrome release branch · **Rebase** moving our patches onto a newer upstream version · **Pinned** fixed to one exact upstream version.
