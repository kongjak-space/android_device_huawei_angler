# Copyright (C) 2026 The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
"""Fix the autofocus message handoff in Angler's stock camera stats library."""

import argparse
import hashlib
from pathlib import Path


STOCK_SHA256 = "8779a166db92f9bd064c523d73129ba4d90aa0037c454ff451ab0d3bd8318527"
AF_HANDOFF = 0x1DD56
# af_port_handle_set_parm_event: a successful async enqueue transfers ownership
# to the AF thread. Load msg->sync_flag while the message is still ours and
# carry it in callee-saved r5. Keep the enqueue target, failure branch, and
# sender-owned synchronous free path unchanged.
ORIGINAL = bytes.fromhex("11 f0 93 f8 01 28 09 d1 65 68")  # bl; cmp; bne; ldr
FIXED = bytes.fromhex("65 68 11 f0 92 f8 01 28 08 d1")     # ldr; bl; cmp; bne


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    if args.source.resolve() == args.destination.resolve():
        parser.error("source and destination must be different")

    blob = bytearray(args.source.read_bytes())
    end = AF_HANDOFF + len(ORIGINAL)
    if hashlib.sha256(blob).hexdigest() != STOCK_SHA256 or blob[AF_HANDOFF:end] != ORIGINAL:
        parser.error("unexpected Angler camera stats library")

    blob[AF_HANDOFF:end] = FIXED
    args.destination.parent.mkdir(parents=True, exist_ok=True)
    args.destination.write_bytes(blob)


if __name__ == "__main__":
    main()
