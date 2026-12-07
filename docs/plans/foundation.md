# Plan: Chromium re-engineering lab (foundation, v4)

> Status: waiting for the owner's decision (Yes / Partial / No at the end). Discussion: issue #1.
> Earlier form: the Studio canvas `chromium-reengine` (tags v3, v4), kept as history. Research questions and sources: [research.md](research.md).

**TLDR.** A $0 lab that tests whether AI agents can make Chromium measurably faster, lighter or safer without changing behaviour. Cheapest steps first: read and profile (no build), then one small library, and a full Chromium build only if that wins. You choose: **Yes** (whole plan), **Partial** (reading and profiling only) or **No** (stop). See the last section.

## Goal
Find out, cheaply and honestly, whether one developer with AI agents can make a **proven, behaviour-identical** improvement to Chromium (speed, memory or safety) and keep it alive across an upstream update.

No optimism: every step has a gate that can say "no", and a "no" is a valid, written result.

## Scope
**In**
- An open lab, cheapest first: profile stock Chrome (no build) → test changes on one library built alone → full Chromium build only after a standalone win.
- Control vs experiment builds, objective gates.
- One target component.
- A LaTeX paper of measured results.

**Out**
- Shipping a browser.
- New features, UI changes.
- Whole-engine rewrites.
- Paid compute.

**Cost:** $0 cash. Agent work uses the existing Claude plan; usage is measured on the first Phase 3 round and reported (pause only if it looks too high). Electricity not counted.

## Approach
**Chosen: research lab + upstream-style patches.** Agents propose changes; only gates accept them (unit tests, the area's Web Platform Tests, fuzzers, lockstep old-vs-new comparison, pre-registered statistics).

```mermaid
flowchart LR
    A[Agents propose<br/>3+ candidates] --> G{Unit tests}
    G -->|pass| G2{Area WPT}
    G2 -->|pass| G3{Fuzzers}
    G3 -->|pass| G4{Lockstep<br/>old vs new}
    G4 -->|pass| G5{Pre-registered stats<br/>≥3% and ≥2× noise}
    G5 -->|pass| W[Win: written up]
    G -->|fail| N[Rejected, logged]
    G2 -->|fail| N
    G3 -->|fail| N
    G4 -->|fail| N
    G5 -->|fail| N
```

### Rejected alternatives
| Option | Why not |
|---|---|
| Flag-tuned fork (Thorium style) | One outside Speedometer 3 run (unverified) suggests no gain; Chrome already ships PGO + ThinLTO |
| Distributed fork with rewritten parts | Weekly security merges forever; Google API keys, Sync and Widevine are restricted |
| Build Chromium first (v2 plan) | Biggest cost before any evidence |
| Defender folder exclusion (v2 plan) | A Dev Drive keeps Defender on in performance mode (asynchronous scans) |
| New engine (Ladybird / Servo) | Ladybird is a funded full-time team; Servo parity estimated at ~44 full-time engineers, ~€8.8M a year (draft report, not re-opened) |
| WSL on Windows | Owner rule: no WSL |
| Rented cloud box | Money before need |

## Platform
Native Windows build on the desktop (owner's choice 2026-12-06). Runs **any time, hidden, at low priority**; closing the Claude app stops every run (Windows job object). Later maybe: the Windows laptop as a real Linux box (owner's idea, in progress).

```mermaid
flowchart TB
    subgraph Desktop["Desktop PC (Windows 11, 32 GB RAM)"]
        direction TB
        CL[Claude app] -->|job object: closing stops all| J[Lab runner<br/>low priority, hidden]
        J --> P2[Phase 2: stock Chrome<br/>WPR/WPA + public symbols]
        J --> DD[(Dev Drive, ReFS<br/>Defender performance mode)]
        DD --> L3[Phase 3: one library<br/>pinned commit, under 20 GB]
        DD --> C4[Phase 4: Chromium control + experiment<br/>same PGO profile, ≤250 GB]
        J --> H[Headless Chrome benchmarks<br/>Speedometer 3.1, nothing on screen]
    end
    J --> R[(Private repo<br/>results, paper)]
```

## Phases (each ends in proof)

```mermaid
flowchart TD
    P0[Phase 0 · Foundation<br/>this plan + issue] -->|Yes or Partial| P1
    P0 -->|No| STOP0[Stop]
    P1[Phase 1 · Dec 7-13<br/>answer 20 questions at the source<br/>paper outline] --> P2
    P2[Phase 2 · Dec 14-20 · no build<br/>profile stock Chrome, top-10 self-time<br/>pick target by score] -->|Yes| P3
    P2 -->|Partial| ASK[Ask owner again<br/>before any build]
    P3[Phase 3 · Dec 21 - Jan 3 · under 20 GB<br/>build target alone, A/A noise,<br/>injected 2% slowdown, 3+ candidates] --> D3{Candidate passes all gates<br/>and ≥3% and ≥2× noise?}
    D3 -->|no, after 3 rounds| NULL[Written null result<br/>no full build; stop rule 2 report]
    D3 -->|yes| P4[Phase 4 · Jan 4-17 · ≤250 GB<br/>Chromium control vs experiment<br/>Speedometer 3.1 A/B, rebase to next milestone]
    P4 --> D4{Browser-level confidence<br/>interval excludes zero?}
    D4 -->|yes| WIN[Win + rebase time recorded]
    D4 -->|no| NOWIN[Written: no browser-level win]
```

| # | When | What | Proof |
|---|---|---|---|
| 0 | now | This plan + issue | Gate + fresh reviewer + owner yes |
| 1 | Dec 7-13 | Answer the brief's 20 research questions ([research.md](research.md)) at the source; LaTeX paper outline, no results | Every claim tagged by evidence class |
| 2 | Dec 14-20, no build | Profile stock Chrome on Speedometer 3.1 with WPR/WPA and Google's public symbols (fallback: Chrome's Perfetto tracing); top-10 self-time table; score targets, preferring one that builds on its own | Table with names resolved; target picked by score |
| 3 | Dec 21 - Jan 3, <20 GB | Dev Drive; build the target library alone at a pinned commit; A/A noise run + injected 2% slowdown on its microbenchmark; 3+ agent candidates; all gates | One candidate passes everything and beats the pre-set minimum effect (≥3% on its microbenchmark **and** ≥2× the A/A noise; fixed and shown to the owner before candidates run, as information: no extra yes needed), or, after 3 rounds with no pass, a written null result: no full build, and stop rule 2 sends the owner the report. First paper draft after this phase |
| 4 | Jan 4-17, only after a Phase 3 win, ≤250 GB | Chromium `--no-history` at a pinned stable tag; control and experiment with the same PGO profile; Speedometer 3.1 A/B; rebase onto the next milestone (every 2 weeks since Chrome 153) and time it | Browser-level A/B whose confidence interval excludes zero, or a written "no browser-level win"; rebase time recorded |

## Edge cases and risks
- **Desktop noise** (this PC is a workstation): A/A noise floor; noisy runs are rerun.
- **Windows linking is RAM-hungry** (docs: 64 GB not excessive; desktop has 32 GB): limit parallel links if needed.
- **Fuzzers:** libFuzzer runs on Windows in ASan builds; FuzzTest for new targets; a target without a usable fuzzer is scored down.
- **No official PGO profile in a self-built Chromium:** Phase 4 compares control vs experiment with the same profile, never against Chrome.
- **A library win may not show in the browser:** Phase 4 checks that.
- **Windows only:** wins may differ on other platforms.
- **Release-like flags (CFI)** may slow builds or block BOLT-style tools.
- **Many facts are snippet-level (UNVERIFIED):** Phase 1 re-reads them.

## Stop rules
Any rule firing pauses the project and sends the owner a one-line report with lettered options.

```mermaid
flowchart LR
    RUN[Lab running] --> S1{Injected 2% slowdown<br/>not caught in 30 runs/arm?}
    RUN --> S2{No candidate passes<br/>after 3 rounds?}
    RUN --> S3{Upstream landing<br/>the same change?}
    RUN --> S4{Rebase of one patch<br/>over 1 day?}
    RUN --> S5{One cycle over 8 h?<br/>first full build excluded}
    S1 & S2 & S4 & S5 -->|yes| STOP[Pause + one-line report<br/>with options to owner]
    S3 -->|yes, first time| SW[Switch target once]
    S3 -->|yes, again| STOP
```

1. Injected 2% slowdown not caught within 30 runs per arm.
2. No candidate passes all gates after 3 rounds (3% and 2× noise; then no full Chromium build).
3. Upstream already landing the same change (switch target once, then stop).
4. Rebase of one patch onto the next milestone takes more than 1 day.
5. One cycle (incremental rebuild + full A/A or A/B run) takes more than 8 h on this PC (first full build excluded).

## Owner decision (one answer covers all)
- **Yes: approve the plan (recommended).** Also grants: a Dev Drive (admin once, growable file on C:, Defender stays on in performance mode: asynchronous scans); Visual Studio 2026 Community + Windows SDK 10.0.28000 + Debugging Tools when Phase 3 first needs them (no WSL); up to 250 GB disk (a hard cap on the Dev Drive's growth; the worst case uses all of it; the ASan build may first delete the rebuildable control output); the full Chromium build (checkout, 2 builds, 1 ASan build) only after a Phase 3 win; CPU any time, hidden low-priority builds that stop when the Claude app closes; benchmarks in headless Chrome on Windows, nothing on screen; repo stays private.
- **Partial: approve Phases 1-2 only** (reading + profiling stock Chrome, $0, installs only Microsoft's free WPA viewer); ask again before any build.
- **No: stop here.**

## Glossary
**PGO** profile-guided optimisation · **ThinLTO** link-time optimisation · **WPT** Web Platform Tests · **WPR/WPA** Windows Performance Recorder/Analyzer · **A/A run** two identical builds compared, to measure noise · **ASan** AddressSanitizer, catches memory bugs · **Self-time** time inside a function itself · **Pinned** fixed to one exact upstream version · **Microbenchmark** a small timing test of one piece of code · **Dev Drive** a ReFS volume tuned for builds · **Confidence interval** the range the true difference likely sits in · **Noise** how much two identical runs differ · **Pre-registered** the pass bar is written down before results exist · **Null result** a written "it did not work" · **Round** 3+ candidates run once through every gate · **Lockstep** old and new code fed the same inputs, outputs compared · **Milestone** a Chrome release branch · **Rebase** moving our patch onto a newer upstream version · **Speedometer** the standard browser-speed benchmark · **Perfetto** Chrome's built-in tracing · **libFuzzer / FuzzTest** tools that feed random inputs to find crashes · **CFI / BOLT** a safety build flag / a post-link optimiser.
