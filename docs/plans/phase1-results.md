# Phase 1 results: starting count, what Google already ported, first parts

Plan: [foundation.md](foundation.md) · Issue: #1 · Counted 2026-12-06 on the pinned stable tag **159.0.8154.59** (commit `feb46ee`, dated 2026-12-01).

## TLDR
- **Starting count:** 21,988,461 lines of first-party C/C++ to replace, Blink included. About 49,559 lines of first-party Rust are already in.
- **Google is already porting:** images, fonts, JSON, QR codes, CBOR, URL types and parts of `base/`, `net/`, `media/` and Blink. We stay clear of those areas.
- **First part (Phase 3):** `components/apdu`, the parser for FIDO security-key messages. It is 378 lines (225 without tests), depends only on `//base`, and has a fuzzer and unit tests.
- **Second, larger part (Phase 4):** `components/query_parser`, the history search query parser. It is 1,139 lines, about 3 times the first, and needs the first shim (ICU word breaking).

## The meter (baseline)
Counted with [tokei](https://github.com/XAMPPRocky/tokei) over a shallow checkout of the pinned tag.
- **Counted:** all first-party code, which means everything outside `third_party/` plus `third_party/blink`. Blink is Chromium's own engine, even though it lives under `third_party/`.
- **Excluded:** Blink's `web_tests`.
- **Test and fuzzer files** are counted. They are C++ that has to go too.

| Language | Outside third_party | Blink | Total |
|---|---:|---:|---:|
| C++ | 15,152,475 | 2,169,611 | 17,322,086 |
| C/C++ headers (`.h`) | 2,778,841 | 457,087 | 3,235,928 |
| Objective-C++ | 1,421,610 | 3,890 | 1,425,500 |
| Objective-C | 3,192 | 0 | 3,192 |
| C | 1,755 | 0 | 1,755 |
| **To replace** | 19,357,873 | 2,630,588 | **21,988,461** |
| Rust already in | 46,336 | 3,223 | 49,559 |

**Vendored code (stage 2, not counted):** about 2.6 M lines of C/C++ and 2.4 M lines of Rust under `third_party/` without Blink. 294 Rust crates are vendored.

The biggest areas, in C/C++ lines:

| Folder | Lines | Folder | Lines |
|---|---:|---|---:|
| chrome | 6.26 M | ash | 1.00 M |
| components | 3.29 M | net | 0.75 M |
| third_party/blink | 2.63 M | chromeos | 0.62 M |
| content | 1.41 M | media | 0.59 M |
| ios | 1.33 M | services | 0.48 M |
| ui | 1.13 M | base | 0.46 M |

A Windows build can't prove `ios`, `ash`, `chromeos` or most of the Objective-C++. They stay in the meter, so the percentage is not flattering.

Recount:

```
tokei src -e third_party -e .git -t "C++,C++ Header,C,C Header,Rust,Objective-C++,Objective-C" -o json
tokei src/third_party/blink -e web_tests -t "C++,C++ Header,C,C Header,Rust,Objective-C++" -o json
```

## What Google has already ported (we do not touch these)
All of these were checked in the pinned tag. Sources are in the comment on issue #1.

| Area | Status |
|---|---|
| PNG, BMP and ICO decoders, colour profiles and EXIF (Skia) | Rust, switched on by build flags |
| AVIF (CrabbyAvif), JPEG XL (jxl-rs) | Rust, shipped |
| JPEG decoder (`zune_jpeg`) | In the tree; whether it is on by default was not checked |
| Web fonts (Skrifa/Fontations) | Rust, shipped |
| Text shaping (HarfRust) | In the tree, behind a flag |
| JSON reader (`serde_json_lenient`), QR codes (`qr_code`) | Rust, shipped |
| CBOR parser (`components/cbor`) | Rust on by default (not in Cronet). FIDO uses CBOR. |
| `base/`: base64, command_line, feature, run_loop, unguessable_token | Rust files present |
| `url/`: gurl, origin | Rust API present |
| `net/base/filename_util`, `net/http/http_chunked_decoder` | Rust files: Google is porting `net/` pieces |
| `media/filters`, `media/formats/mpeg`, `media/parsers/parse_jpeg` | Rust files: Google is porting media parsers |
| Blink: XML parser glue (`xml_ffi.rs`), audio FFT (`rustfft_ffi.rs`), font patching (`ift_patcher.rs`) | Rust files present |
| Mojo Rust bindings | In the tree; production use not checked |
| HTML and CSS parsers, V8 | No Rust found |

**What this means for scoring:** candidates in `net/`, `media/` and `base/` score low on "Google not there", because stop rule 3 fires if upstream is porting or planning the same part. Phase 1 found what Google has *ported*. It did not find any published list of what Google *plans*. That gap stays open, and before each part we will re-check that part's bug tracker component.

Other facts:
- **Release cadence:** Chrome stable has moved to a 2-week cycle since Chrome 153 (Chrome blog, 2026-03-03). Phase 4 rebases onto the next milestone.
- **Ladybird:** alpha released 2026-11-23, macOS and Linux only. It is moving to Rust part by part.
- **Servo:** 61.6 % WPT pass rate at the end of 2025.

## How the parts will be connected (interop findings)
From Chromium's own Rust docs, read for Phase 1 (`docs/rust/*`, `third_party/crubit` README):
- **cxx is the recommended bridge.** It passes strings, byte slices, `Vec`/`std::vector` and plain structs. It cannot pass C++ iterators, virtual classes or out-parameter maps. Those need a small C++ shim or a changed API.
- **Crubit:** calling Rust from C++ is supported. Calling C++ from Rust is experimental and banned in `//base`, `//net` and Cronet dependencies. We use cxx.
- **`unsafe`:** allowed with `allow_unsafe = true` and no extra approval. The rules are to write the safe version first, keep `unsafe` as small as possible, and add a safety comment to each use.
- **Build and tests:** the GN `rust_static_library` target, with gtest through `//testing/rust_gtest_interop`. A Rust unit test therefore runs in the same test binary as the C++ tests.
- **Shims count against us:** any C++ shim is still C++ in the meter. A part's net gain is its C++ lines minus its shim lines, and it is reported that way.

## How candidates were found
1. Listed every first-party folder that holds a fuzzer and unit-test files, leaving out `chrome`, `ios`, `ash`, `chromeos`, `android_webview`, `chromecast`, `remoting`, `tools` and `testing`. Kept folders of 300 to 8,000 lines. That gave 52 folders. **These are top-folder counts.** Subfolders are not included, so `components/webcrypto` is really 14,154 lines and `url_formatter` 6,472.
2. Dropped folders that already hold or link Rust: QR codes, `web_package`, `ble_scan_parser`, `facilitated_payments` validation and the phishing classifier.
3. Scored the rest on 6 criteria, 1 to 3 points each, 18 in total:
   - **Leaf:** few outside dependencies.
   - **Tests.**
   - **Fuzzer.**
   - **Google not there.**
   - **Size fit:** 300 to 3,000 lines is best.
   - **cxx-friendly API:** bytes or strings in, plain structs out.

   Every candidate already had tests and a fuzzer, so those two criteria barely separate them. The ranking is really decided by Leaf, Google, Size and API. Ties go to the part with fewer outside dependencies.

## The 20 candidates, scored

| # | Part | Lines | Fuzzers | Test files | Leaf | Tests | Fuzz | Google not there | Size | API | **Score** | Notes |
|---|---|---:|---:|---:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|---|
| 1 | components/apdu | 378 | 1 | 1 | 3 | 2 | 3 | 3 | 3 | 3 | **17** | only `//base`; bytes ↔ struct; not web-facing |
| 2 | net/ntlm | 2,906 | 1 | 4 | 3 | 3 | 3 | 1 | 3 | 3 | **16** | NTLM auth messages; in `net/` (overlap risk) |
| 3 | components/link_header_util | 389 | 1 | 1 | 2 | 2 | 3 | 3 | 3 | 2 | **15** | `Link:` header; uses `net::HttpUtil`; returns iterators and fills an out-param map, so it needs a shim |
| 4 | components/url_matcher | 3,677 | 1 | 4 | 2 | 3 | 3 | 3 | 2 | 2 | **15** | extension/policy URL rules; RE2 (the `regex` crate is vendored) |
| 5 | device/fido/hid | 2,686 | 1 | 3 | 2 | 3 | 3 | 3 | 3 | 1 | **15** | HID framing; async callbacks |
| 6 | net/base/registry_controlled_domains | 1,024 | 1 | 1 | 3 | 2 | 3 | 1 | 3 | 3 | **15** | public-suffix lookup; `net/` overlap |
| 7 | components/query_parser | 1,139 | 1 | 2 | 2 | 2 | 3 | 3 | 3 | 1 | **14** | virtual node classes, UTF-16, ICU word breaks |
| 8 | services/network/public/cpp/cors | 2,303 | 1 | 4 | 1 | 3 | 3 | 3 | 3 | 1 | **14** | large WPT cors suite; GURL/Origin types |
| 9 | components/subresource_filter/core/common | 4,013 | 1 | 11 | 2 | 3 | 3 | 3 | 2 | 1 | **14** | ad-filter rule index (flatbuffers) |
| 10 | components/favicon_base | 1,349 | 1 | 2 | 1 | 2 | 3 | 3 | 3 | 2 | **14** | 83 users |
| 11 | components/lookalikes/core | 2,969 | 1 | 3 | 1 | 3 | 3 | 3 | 3 | 1 | **14** | 33 outside deps |
| 12 | media/formats/dts | 314 | 1 | 1 | 3 | 2 | 3 | 1 | 2 | 3 | **14** | `media/` overlap; very small |
| 13 | base/substring_set_matcher | 830 | 1 | 2 | 2 | 2 | 3 | 1 | 3 | 2 | **13** | Aho-Corasick (crate vendored); `base/` overlap |
| 14 | components/webcrypto | 3,263 | 6 | 1 | 2 | 2 | 3 | 3 | 2 | 1 | **13** | 14 k lines with subfolders; WPT WebCryptoAPI |
| 15 | components/url_formatter | 3,728 | 1 | 3 | 1 | 3 | 3 | 3 | 2 | 1 | **13** | 6.5 k with subfolders; 206 users |
| 16 | media/formats/mp2t | 4,540 | 3 | 6 | 2 | 3 | 3 | 1 | 2 | 2 | **13** | MPEG-TS; `media/` overlap |
| 17 | net/filter (gzip/brotli/zstd streams) | 3,148 | 3 | 4 | 2 | 3 | 3 | 1 | 2 | 2 | **13** | `net/` overlap |
| 18 | ui/gfx/codec | 1,649 | 2 | 2 | 2 | 2 | 3 | 1 | 3 | 2 | **13** | PNG already Rust in Skia |
| 19 | net/server | 3,295 | 2 | 4 | 1 | 3 | 3 | 1 | 2 | 1 | **11** | DevTools HTTP server; sockets |
| 20 | base/time | 5,236 | 2 | 4 | 1 | 3 | 3 | 1 | 1 | 1 | **10** | used everywhere |

## Pick
- **Phase 3: `components/apdu`** (score 17).
  - It depends only on `//base` and its API is bytes in, struct out. That fits cxx with no shim.
  - Its fuzzer can be reused for differential fuzzing.
  - It is not web-facing, so the WPT gate is skipped and the reason is written down.
  - It is small on purpose. It proves the whole pipeline (build, gates, lockstep, delete, meter) on the easiest real part.
- **Phase 4: `components/query_parser`** (score 14).
  - It is about 3 times larger and adds the first shim (ICU word breaking), so it measures pace on harder work.
  - It is not web-facing either. It comes before `link_header_util` because `link_header_util` reaches into `net/http`, an area Google is porting.
- **Parked:**
  - `net/ntlm` (16): technically the best fit, but it is in `net/`. It stays parked until a bug-tracker check shows no port is planned.
  - `link_header_util` (15): parked until `net::HttpUtil` is either ported by Google or shimmed.
  - Its WPT coverage (`preload/link-header-*`) tests preload behaviour, not parser edge cases, so the fuzzer and unit tests carry most of the proof anyway.

## Not checked / open
- **Google's plans:** nothing published was found. Each part gets a bug-tracker check before work starts.
- **Defaults not confirmed:** whether the JPEG and HarfRust ports are on by default, and whether Mojo-Rust is used in production. None of these affect the picks.
- **Spot-checked only:** the reviewer recounted some candidate sizes; the 52-folder sweep was not fully redone.
