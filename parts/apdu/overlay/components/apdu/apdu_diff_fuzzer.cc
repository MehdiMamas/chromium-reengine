// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// chromium-reengine differential fuzzer: any input where the C++ apdu and the
// Rust port (apdu.rs) disagree crashes, so libFuzzer saves it.

#include <stddef.h>
#include <stdint.h>

#include <optional>
#include <vector>

#include "base/check_op.h"
#include "base/containers/span_rust.h"
#include "components/apdu/apdu.rs.h"
#include "components/apdu/apdu_command.h"
#include "components/apdu/apdu_response.h"
#include "testing/libfuzzer/libfuzzer_base_wrappers.h"

namespace {
std::vector<uint8_t> ToStd(const rust::Vec<uint8_t>& v) {
  return std::vector<uint8_t>(v.begin(), v.end());
}
}  // namespace

DEFINE_LLVM_FUZZER_TEST_ONE_INPUT_SPAN(const base::span<const uint8_t> data) {
  const std::vector<uint8_t> m(data.begin(), data.end());
  std::optional<apdu::ApduCommand> c = apdu::ApduCommand::CreateFromMessage(m);
  apdu::rs::CommandParts p{};
  CHECK_EQ(c.has_value(), apdu::rs::parse_command(base::SpanToRustSlice(m), p));
  if (c) {
    CHECK_EQ(c->cla(), p.cla);
    CHECK_EQ(c->ins(), p.ins);
    CHECK_EQ(c->p1(), p.p1);
    CHECK_EQ(c->p2(), p.p2);
    CHECK_EQ(c->response_length(), p.response_length);
    CHECK(c->data() == ToStd(p.data));
    CHECK(c->GetEncodedCommand() ==
          ToStd(apdu::rs::encode_command(p.cla, p.ins, p.p1, p.p2, p.response_length,
                                         base::SpanToRustSlice(c->data()))));
  }
  std::optional<apdu::ApduResponse> r = apdu::ApduResponse::CreateFromMessage(m);
  rust::Vec<uint8_t> body;
  uint16_t status = 0;
  CHECK_EQ(r.has_value(),
           apdu::rs::parse_response(base::SpanToRustSlice(m), body, status));
  if (r) {
    CHECK(r->data() == ToStd(body));
    CHECK_EQ(static_cast<uint16_t>(r->status()), status);
    CHECK(r->GetEncodedResponse() ==
          ToStd(apdu::rs::encode_response(base::SpanToRustSlice(body), status)));
  }
  return 0;
}
