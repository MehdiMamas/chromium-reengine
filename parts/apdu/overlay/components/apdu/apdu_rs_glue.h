// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// chromium-reengine: turns apdu.rs layouts into std types with one copy of
// the bytes. Used by the Rust build of apdu and by the lockstep gates.

#ifndef COMPONENTS_APDU_APDU_RS_GLUE_H_
#define COMPONENTS_APDU_APDU_RS_GLUE_H_

#include <stddef.h>
#include <stdint.h>

#include <optional>
#include <utility>
#include <vector>

#include "base/containers/span.h"
#include "base/containers/span_rust.h"
#include "components/apdu/apdu.rs.h"

namespace apdu::rs {

inline std::vector<uint8_t> Assemble(const Frame& f,
                                     base::span<const uint8_t> body) {
  const base::span<const uint8_t> head = base::span(f.head).first(f.head_len);
  const base::span<const uint8_t> tail = base::span(f.tail).first(f.tail_len);
  body = body.first(f.body_len);
  std::vector<uint8_t> out;
  out.reserve(head.size() + body.size() + tail.size());
  out.insert(out.end(), head.begin(), head.end());
  out.insert(out.end(), body.begin(), body.end());
  out.insert(out.end(), tail.begin(), tail.end());
  return out;
}

struct ParsedCommand {
  uint8_t cla, ins, p1, p2;
  size_t response_length;
  std::vector<uint8_t> data;
};

inline std::optional<ParsedCommand> ParseCommand(
    base::span<const uint8_t> message) {
  CommandHeader h{};
  if (!parse_command(base::SpanToRustSlice(message), h)) {
    return std::nullopt;
  }
  const base::span<const uint8_t> d = message.subspan(h.data_start, h.data_len);
  return ParsedCommand{h.cla, h.ins, h.p1, h.p2, h.response_length,
                       std::vector<uint8_t>(d.begin(), d.end())};
}

inline std::vector<uint8_t> EncodeCommand(uint8_t cla, uint8_t ins, uint8_t p1,
                                          uint8_t p2, size_t response_length,
                                          base::span<const uint8_t> data) {
  return Assemble(encode_command(cla, ins, p1, p2, response_length, data.size()),
                  data);
}

inline std::optional<std::pair<std::vector<uint8_t>, uint16_t>> ParseResponse(
    base::span<const uint8_t> message) {
  size_t body_len = 0;
  uint16_t status = 0;
  if (!parse_response(base::SpanToRustSlice(message), body_len, status)) {
    return std::nullopt;
  }
  const base::span<const uint8_t> b = message.first(body_len);
  return std::pair(std::vector<uint8_t>(b.begin(), b.end()), status);
}

inline std::vector<uint8_t> EncodeResponse(base::span<const uint8_t> data,
                                           uint16_t status) {
  return Assemble(encode_response(data.size(), status), data);
}

}  // namespace apdu::rs

#endif  // COMPONENTS_APDU_APDU_RS_GLUE_H_
