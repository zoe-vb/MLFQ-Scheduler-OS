#!/usr/bin/env python3
"""Convert a flat binary image to UF2 blocks for RP2040 flashing."""

import struct
import sys

UF2_MAGIC_START0 = 0x0A324655
UF2_MAGIC_START1 = 0x9E5D5157
UF2_MAGIC_END = 0x0AB16F30
UF2_FLAG_FAMILY_ID_PRESENT = 0x00002000
RP2040_FAMILY_ID = 0xE48BFF56
UF2_BLOCK_SIZE = 512
UF2_PAYLOAD_SIZE = 256
DEFAULT_BASE_ADDR = 0x10000000


def make_uf2_block(payload: bytes, target_addr: int, block_no: int, block_count: int) -> bytes:
    if len(payload) > UF2_PAYLOAD_SIZE:
        raise ValueError("payload too large for UF2 block")

    padded_payload = payload + (b"\x00" * (UF2_PAYLOAD_SIZE - len(payload)))
    header = struct.pack(
        "<IIIIIIII",
        UF2_MAGIC_START0,
        UF2_MAGIC_START1,
        UF2_FLAG_FAMILY_ID_PRESENT,
        target_addr,
        UF2_PAYLOAD_SIZE,
        block_no,
        block_count,
        RP2040_FAMILY_ID,
    )

    padding_len = UF2_BLOCK_SIZE - 4 - len(header) - len(padded_payload)
    if padding_len < 0:
        raise ValueError("UF2 block overflow")

    return header + padded_payload + (b"\x00" * padding_len) + struct.pack("<I", UF2_MAGIC_END)


def main() -> int:
    if len(sys.argv) not in (3, 4):
        print("usage: bin2uf2.py <input.bin> <output.uf2> [base_addr]", file=sys.stderr)
        return 2

    input_path = sys.argv[1]
    output_path = sys.argv[2]
    base_addr = int(sys.argv[3], 0) if len(sys.argv) == 4 else DEFAULT_BASE_ADDR

    with open(input_path, "rb") as f:
        image = f.read()

    if not image:
        print("error: input binary is empty", file=sys.stderr)
        return 1

    block_count = (len(image) + UF2_PAYLOAD_SIZE - 1) // UF2_PAYLOAD_SIZE

    with open(output_path, "wb") as f:
        for block_no in range(block_count):
            offset = block_no * UF2_PAYLOAD_SIZE
            payload = image[offset : offset + UF2_PAYLOAD_SIZE]
            target_addr = base_addr + offset
            f.write(make_uf2_block(payload, target_addr, block_no, block_count))

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
