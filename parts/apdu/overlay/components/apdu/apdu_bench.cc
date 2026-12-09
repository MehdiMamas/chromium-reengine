// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// chromium-reengine speed gate: the same workload through the public apdu API.
// Built once with use_rust_apdu=false and once with true; the workflow runs
// the two binaries alternately and compares medians. Prints ns per message.

#include <stdint.h>
#include <stdio.h>

#include <algorithm>
#include <chrono>
#include <optional>
#include <ratio>
#include <vector>

#include "components/apdu/apdu_command.h"
#include "components/apdu/apdu_response.h"

namespace {
// Deterministic xorshift so a failure always reproduces.
struct Rng {
  uint64_t s = 0x9E3779B97F4A7C15ull;
  uint64_t Next() {
    s ^= s << 13;
    s ^= s >> 7;
    s ^= s << 17;
    return s;
  }
  uint8_t Byte() { return static_cast<uint8_t>(Next()); }
};

// Mostly well-formed extended APDUs, some of them damaged, plus pure noise.
std::vector<uint8_t> MakeMessage(Rng& rng) {
  std::vector<uint8_t> m;
  const uint64_t mode = rng.Next() % 5;
  if (mode == 0) {
    m.resize(rng.Next() % 16);
    for (auto& b : m) b = rng.Byte();
    return m;
  }
  for (int i = 0; i < 4; ++i) m.push_back(rng.Byte());
  if (mode == 1) {  // header + Le only
    m.insert(m.end(), {0, rng.Byte(), rng.Byte()});
  } else {
    // Near-maximum Lc is slow to generate, so only 1 in 50 of mode 4.
    const size_t lc = (mode == 4 && rng.Next() % 50 == 0) ? 65535 - rng.Next() % 3
                                                         : rng.Next() % 300;
    m.insert(m.end(), {0, static_cast<uint8_t>(lc >> 8), static_cast<uint8_t>(lc)});
    for (size_t i = 0; i < lc; ++i) m.push_back(rng.Byte());
    if (rng.Next() & 1) {
      const bool zero_le = rng.Next() % 4 == 0;
      m.push_back(zero_le ? 0 : rng.Byte());
      m.push_back(zero_le ? 0 : rng.Byte());
    }
  }
  switch (rng.Next() % 6) {  // damage a third of them
    case 0: m[rng.Next() % m.size()] = rng.Byte(); break;
    case 1: m.pop_back(); break;
    default: break;
  }
  return m;
}

}  // namespace

int main() {
  Rng rng;
  std::vector<std::vector<uint8_t>> corpus;
  for (int i = 0; i < 20000; ++i) corpus.push_back(MakeMessage(rng));
  size_t sink = 0;
  double best = 1e30;
  for (int pass = 0; pass < 30; ++pass) {
    const auto t0 = std::chrono::steady_clock::now();
    for (const auto& m : corpus) {
      if (auto c = apdu::ApduCommand::CreateFromMessage(m)) {
        sink += c->GetEncodedCommand().size();
      }
      if (auto r = apdu::ApduResponse::CreateFromMessage(m)) {
        sink += r->GetEncodedResponse().size();
      }
    }
    const std::chrono::duration<double, std::nano> d =
        std::chrono::steady_clock::now() - t0;
    best = std::min(best, d.count() / corpus.size());
  }
  printf("%.2f %zu\n", best, sink);  // sink keeps the work from being optimised out
  return 0;
}
