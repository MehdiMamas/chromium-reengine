// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// chromium-reengine lockstep gate: the C++ apdu and the Rust port (apdu.rs)
// get the same inputs and must give byte-identical results.

#include <stdint.h>

#include <optional>
#include <vector>

#include "base/containers/span_rust.h"
#include "base/strings/string_number_conversions.h"
#include "components/apdu/apdu.rs.h"
#include "components/apdu/apdu_command.h"
#include "components/apdu/apdu_response.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace apdu {
namespace {

std::vector<uint8_t> ToStd(const rust::Vec<uint8_t>& v) {
  return std::vector<uint8_t>(v.begin(), v.end());
}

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

void CheckOne(const std::vector<uint8_t>& m) {
  SCOPED_TRACE(base::HexEncode(base::span(m).first(std::min<size_t>(m.size(), 32))));
  // Command.
  std::optional<ApduCommand> c = ApduCommand::CreateFromMessage(m);
  rs::CommandParts p{};
  const bool ok = rs::parse_command(base::SpanToRustSlice(m), p);
  ASSERT_EQ(c.has_value(), ok);
  if (ok) {
    ASSERT_EQ(c->cla(), p.cla);
    ASSERT_EQ(c->ins(), p.ins);
    ASSERT_EQ(c->p1(), p.p1);
    ASSERT_EQ(c->p2(), p.p2);
    ASSERT_EQ(c->response_length(), p.response_length);
    ASSERT_EQ(c->data(), ToStd(p.data));
    ASSERT_EQ(c->GetEncodedCommand(),
              ToStd(rs::encode_command(p.cla, p.ins, p.p1, p.p2, p.response_length,
                                       base::SpanToRustSlice(c->data()))));
  }
  // Response.
  std::optional<ApduResponse> r = ApduResponse::CreateFromMessage(m);
  rust::Vec<uint8_t> body;
  uint16_t status = 0;
  ASSERT_EQ(r.has_value(), rs::parse_response(base::SpanToRustSlice(m), body, status));
  if (r) {
    ASSERT_EQ(r->data(), ToStd(body));
    ASSERT_EQ(static_cast<uint16_t>(r->status()), status);
    ASSERT_EQ(r->GetEncodedResponse(),
              ToStd(rs::encode_response(base::SpanToRustSlice(body), status)));
  }
}

TEST(ApduLockstep, GeneratedMessages) {
  Rng rng;
  for (int i = 0; i < 200000; ++i) {
    ASSERT_NO_FATAL_FAILURE(CheckOne(MakeMessage(rng)));
  }
}

// Edges random generation rarely or never hits.
TEST(ApduLockstep, FixedEdges) {
  CheckOne({1, 2, 3, 4, 0, 0, 0});                      // Le 0 means 65536
  CheckOne(std::vector<uint8_t>(65545, 0));             // max length
  CheckOne(std::vector<uint8_t>(65546, 0));             // one past max
  std::vector<uint8_t> max_lc = {1, 2, 3, 4, 0, 0xFF, 0xFF};
  max_lc.resize(7 + 65535, 0x11);
  CheckOne(max_lc);
  max_lc.insert(max_lc.end(), {0, 0});
  CheckOne(max_lc);
  CheckOne({});
  CheckOne({0x90});
}

// Encoding clamps oversized fields; check the edges directly.
TEST(ApduLockstep, EncodeEdges) {
  for (size_t le : {size_t{0}, size_t{1}, size_t{255}, size_t{256}, size_t{65535},
                    size_t{65536}, size_t{65537}, size_t{1} << 20}) {
    for (size_t lc : {size_t{0}, size_t{1}, size_t{65535}, size_t{65536}}) {
      std::vector<uint8_t> data(lc, 0x5A);
      ApduCommand cmd(1, 2, 3, 4, le, data);
      EXPECT_EQ(cmd.GetEncodedCommand(),
                ToStd(rs::encode_command(1, 2, 3, 4, le, base::SpanToRustSlice(data))))
          << "le=" << le << " lc=" << lc;
    }
  }
}

}  // namespace
}  // namespace apdu
