// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

//! Rust port of //components/apdu (ISO 7816-4 extended-length APDUs) for
//! chromium-reengine. Behaviour must match apdu_command.cc / apdu_response.cc
//! byte for byte; apdu_lockstep_unittest.cc checks that.

#[cxx::bridge(namespace = "apdu::rs")]
mod ffi {
    /// A parsed command; its data is message[data_start..data_start + data_len].
    struct CommandHeader {
        cla: u8,
        ins: u8,
        p1: u8,
        p2: u8,
        response_length: usize,
        data_start: usize,
        data_len: usize,
    }

    /// An encoding: head[..head_len], then the first body_len bytes of the
    /// caller's body, then tail[..tail_len]. Returning layout, not a Vec, keeps
    /// the body to one copy (a Vec would be copied again into std::vector).
    struct Frame {
        head: [u8; 7],
        head_len: usize,
        body_len: usize,
        tail: [u8; 2],
        tail_len: usize,
    }

    extern "Rust" {
        fn parse_command(message: &[u8], out: &mut CommandHeader) -> bool;
        fn encode_command(
            cla: u8,
            ins: u8,
            p1: u8,
            p2: u8,
            response_length: usize,
            data_len: usize,
        ) -> Frame;
        fn parse_response(message: &[u8], body_len: &mut usize, status: &mut u16) -> bool;
        fn encode_response(data_len: usize, status: u16) -> Frame;
    }
}

const MIN_HEADER: usize = 4;
const LENGTH_OFFSET: usize = 5;
const DATA_OFFSET: usize = 7;
const MAX_DATA_LENGTH: usize = 65535;
/// A zero Le on the wire means 65536.
const MAX_RESPONSE_LENGTH: usize = 65536;
const MAX_LENGTH: usize = MAX_DATA_LENGTH + DATA_OFFSET + 2;

fn be16(m: &[u8], at: usize) -> usize {
    (usize::from(m[at]) << 8) | usize::from(m[at + 1])
}

fn response_length(raw: usize) -> usize {
    if raw == 0 { MAX_RESPONSE_LENGTH } else { raw }
}

fn parse_command(m: &[u8], out: &mut ffi::CommandHeader) -> bool {
    if m.len() < MIN_HEADER || m.len() > MAX_LENGTH {
        return false;
    }
    let (le, data_len): (usize, usize) = match m.len() {
        MIN_HEADER => (0, 0),
        5 | 6 => return false,
        // Every longer form starts its length field with a zero byte.
        _ if m[4] != 0 => return false,
        DATA_OFFSET => (response_length(be16(m, LENGTH_OFFSET)), 0),
        n => {
            let lc = be16(m, LENGTH_OFFSET);
            if n == lc + DATA_OFFSET {
                (0, lc)
            } else if n == lc + DATA_OFFSET + 2 {
                (response_length(be16(m, DATA_OFFSET + lc)), lc)
            } else {
                return false;
            }
        }
    };
    *out = ffi::CommandHeader {
        cla: m[0],
        ins: m[1],
        p1: m[2],
        p2: m[3],
        response_length: le,
        data_start: if data_len > 0 { DATA_OFFSET } else { 0 },
        data_len,
    };
    true
}

fn encode_command(cla: u8, ins: u8, p1: u8, p2: u8, response_length: usize, data_len: usize) -> ffi::Frame {
    let mut f = ffi::Frame { head: [cla, ins, p1, p2, 0, 0, 0], head_len: 4, body_len: 0, tail: [0; 2], tail_len: 0 };
    if data_len > 0 {
        let lc = data_len.min(MAX_DATA_LENGTH);
        f.head[5] = (lc >> 8) as u8;
        f.head[6] = lc as u8;
        f.head_len = 7;
        f.body_len = lc;
    } else if response_length > 0 {
        f.head_len = 5;
    }
    if response_length > 0 {
        let le = response_length.min(MAX_RESPONSE_LENGTH);
        f.tail = [(le >> 8) as u8, le as u8];
        f.tail_len = 2;
    }
    f
}

fn parse_response(m: &[u8], body_len: &mut usize, status: &mut u16) -> bool {
    let Some(n) = m.len().checked_sub(2) else {
        return false;
    };
    *body_len = n;
    *status = u16::from_be_bytes([m[n], m[n + 1]]);
    true
}

fn encode_response(data_len: usize, status: u16) -> ffi::Frame {
    ffi::Frame { head: [0; 7], head_len: 0, body_len: data_len, tail: status.to_be_bytes(), tail_len: 2 }
}
