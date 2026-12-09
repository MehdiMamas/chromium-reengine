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
#include "components/apdu/apdu_command.h"
#include "components/apdu/apdu_response.h"
#include "components/apdu/apdu_rs_glue.h"
#include "testing/libfuzzer/libfuzzer_base_wrappers.h"

DEFINE_LLVM_FUZZER_TEST_ONE_INPUT_SPAN(const base::span<const uint8_t> data) {
  const std::vector<uint8_t> m(data.begin(), data.end());
  std::optional<apdu::ApduCommand> c = apdu::ApduCommand::CreateFromMessage(m);
  std::optional<apdu::rs::ParsedCommand> p = apdu::rs::ParseCommand(m);
  CHECK_EQ(c.has_value(), p.has_value());
  if (p) {
    CHECK_EQ(c->cla(), p->cla);
    CHECK_EQ(c->ins(), p->ins);
    CHECK_EQ(c->p1(), p->p1);
    CHECK_EQ(c->p2(), p->p2);
    CHECK_EQ(c->response_length(), p->response_length);
    CHECK(c->data() == p->data);
    CHECK(c->GetEncodedCommand() ==
          apdu::rs::EncodeCommand(p->cla, p->ins, p->p1, p->p2, p->response_length,
                                  p->data));
  }
  std::optional<apdu::ApduResponse> r = apdu::ApduResponse::CreateFromMessage(m);
  auto pr = apdu::rs::ParseResponse(m);
  CHECK_EQ(r.has_value(), pr.has_value());
  if (pr) {
    CHECK(r->data() == pr->first);
    CHECK_EQ(static_cast<uint16_t>(r->status()), pr->second);
    CHECK(r->GetEncodedResponse() == apdu::rs::EncodeResponse(pr->first, pr->second));
  }
  return 0;
}
