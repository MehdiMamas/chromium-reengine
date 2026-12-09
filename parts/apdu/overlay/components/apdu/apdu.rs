// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

//! Rust port of //components/apdu (ISO 7816-4 extended-length APDUs) for
//! chromium-reengine. Behaviour must match apdu_command.cc / apdu_response.cc
//! byte for byte; apdu_lockstep_unittest.cc checks that.

#[cxx::bridge(namespace = "apdu::rs")]
mod ffi {
    struct CommandParts {
        cla: u8,
        ins: u8,
        p1: u8,
        p2: u8,
        response_length: usize,
        data: Vec<u8>,
    }

    extern "Rust" {
        fn parse_command(message: &[u8], out: &mut CommandParts) -> bool;
        fn encode_command(
            cla: u8,
            ins: u8,
            p1: u8,
            p2: u8,
            response_length: usize,
            data: &[u8],
        ) -> Vec<u8>;
        fn parse_response(message: &[u8], data: &mut Vec<u8>, status: &mut u16) -> bool;
        fn encode_response(data: &[u8], status: u16) -> Vec<u8>;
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

fn parse_command(m: &[u8], out: &mut ffi::CommandParts) -> bool {
    if m.len() < MIN_HEADER || m.len() > MAX_LENGTH {
        return false;
    }
    let (le, data): (usize, &[u8]) = match m.len() {
        MIN_HEADER => (0, &[]),
        5 | 6 => return false,
        // Every longer form starts its length field with a zero byte.
        _ if m[4] != 0 => return false,
        DATA_OFFSET => (response_length(be16(m, LENGTH_OFFSET)), &[]),
        n => {
            let lc = be16(m, LENGTH_OFFSET);
            if n == lc + DATA_OFFSET {
                (0, &m[DATA_OFFSET..])
            } else if n == lc + DATA_OFFSET + 2 {
                (response_length(be16(m, DATA_OFFSET + lc)), &m[DATA_OFFSET..n - 2])
            } else {
                return false;
            }
        }
    };
    *out = ffi::CommandParts {
        cla: m[0],
        ins: m[1],
        p1: m[2],
        p2: m[3],
        response_length: le,
        data: data.to_vec(),
    };
    true
}

fn encode_command(cla: u8, ins: u8, p1: u8, p2: u8, response_length: usize, data: &[u8]) -> Vec<u8> {
    let mut e = vec![cla, ins, p1, p2];
    if !data.is_empty() {
        let lc = data.len().min(MAX_DATA_LENGTH);
        e.extend_from_slice(&[0, (lc >> 8) as u8, lc as u8]);
        e.extend_from_slice(&data[..lc]);
    } else if response_length > 0 {
        e.push(0);
    }
    if response_length > 0 {
        let le = response_length.min(MAX_RESPONSE_LENGTH);
        e.extend_from_slice(&[(le >> 8) as u8, le as u8]);
    }
    e
}

fn parse_response(m: &[u8], data: &mut Vec<u8>, status: &mut u16) -> bool {
    let Some(body_len) = m.len().checked_sub(2) else {
        return false;
    };
    *data = m[..body_len].to_vec();
    *status = u16::from_be_bytes([m[body_len], m[body_len + 1]]);
    true
}

fn encode_response(data: &[u8], status: u16) -> Vec<u8> {
    let mut e = data.to_vec();
    e.extend_from_slice(&status.to_be_bytes());
    e
}
