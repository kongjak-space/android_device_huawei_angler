#!/usr/bin/env python3
# Copyright (C) 2026 The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
"""Relocate only the consumed Parcel ABI in the four original Angler CNE DSOs."""

import argparse
import hashlib
from pathlib import Path
import struct


# Identity, not filenames, selects the audited ABI. The original files are inputs
# only; the build installs separate derived copies. See PROVENANCE.md.
PINNED = {
    "246e489e1d9bc7e9f2dc5d0deedddef049f4e3350bd927dc0931df42f04f4367": (2, "libcne"),
    "16e750815ec013ba8d65967fc822efd1893b56f476d7130da172ef7a07f7108e": (1, "libcne"),
    "57fc46795230d7203155df706906d13f53be66a82e4930547d27f769978daa27": (2, "libcneapiclient"),
    "c40992832519b6b127224c6a6f944d57b22fb13bcfafb969d4f7f7e54fd5e5ca": (1, "libcneapiclient"),
}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def consumed_symbols(elf_class, kind):
    size_t = "m" if elf_class == 2 else "j"
    common = {
        "_ZN7android6ParcelC1Ev",
        "_ZN7android6ParcelD1Ev",
        "_ZN7android6Parcel10writeInt32Ei",
        "_ZN7android6Parcel5writeEPKv" + size_t,
        "_ZN7android6Parcel7setDataEPKh" + size_t,
        "_ZNK7android6Parcel4dataEv",
        "_ZNK7android6Parcel8dataSizeEv",
    }
    if kind == "libcne":
        common.update({
            "_ZN7android6Parcel13writeString16EPKDs" + size_t,
            "_ZN7android6Parcel13writeString16ERKNS_8String16E",
            "_ZNK7android6Parcel11readInplaceE" + size_t,
            "_ZNK7android6Parcel12readString16Ev",
            "_ZNK7android6Parcel9readInt32Ev",
        })
    else:
        common.update({
            "_ZNK7android6Parcel4readEPv" + size_t,
            "_ZNK7android6Parcel9readInt32EPi",
        })
    return {name.encode("ascii") for name in common}


def relocate(original):
    identity = PINNED.get(hashlib.sha256(original).hexdigest())
    require(identity is not None, "Not an audited original Angler CNE blob")
    elf_class, kind = identity
    require(original[:4] == b"\x7fELF" and original[4:6] == bytes((elf_class, 1)),
            "Unexpected ELF class or endianness")
    require(struct.unpack_from("<HH", original, 16) == (3, 183 if elf_class == 2 else 40),
            "Expected an ARM/AArch64 shared object")

    if elf_class == 2:
        section_offset = struct.unpack_from("<Q", original, 40)[0]
        section_stride, section_count = struct.unpack_from("<HH", original, 58)
        section_format = "<IIQQQQIIQQ"
        symbol_format = "<IBBHQQ"
        dynamic_format = "<qQ"
    else:
        section_offset = struct.unpack_from("<I", original, 32)[0]
        section_stride, section_count = struct.unpack_from("<HH", original, 46)
        section_format = "<IIIIIIIIII"
        symbol_format = "<IIIBBH"
        dynamic_format = "<iI"
    sections = [struct.unpack_from(section_format, original, section_offset + i * section_stride)
                for i in range(section_count)]
    symbol_tables = [(i, s) for i, s in enumerate(sections) if s[1] == 11]
    require(len(symbol_tables) == 1, "Expected one dynamic symbol table")
    symbol_index, symbols = symbol_tables[0]
    strings = sections[symbols[6]]

    def string_at(offset):
        start = strings[4] + offset
        end = original.index(b"\0", start, strings[4] + strings[5])
        return original[start:end]

    # GNU lookup tables contain only defined symbols in these exact DSOs. All
    # edited imports precede symoffset, so no hash, bloom or relocation repair is
    # needed. Refuse a new layout instead of silently emitting a malformed ELF.
    hashes = [s for s in sections if s[1] == 0x6ffffff6]
    require(len(hashes) == 1 and not any(s[1] == 5 for s in sections),
            "Expected GNU-only symbol hashing")
    hash_start = struct.unpack_from("<I", original, hashes[0][4] + 4)[0]
    versions = [s for s in sections if s[1] == 0x6fffffff and s[6] == symbol_index]
    require(len(versions) == 1, "Expected one symbol version table")

    changes = []
    found = set()
    for index, offset in enumerate(range(symbols[4], symbols[4] + symbols[5], symbols[9])):
        symbol = struct.unpack_from(symbol_format, original, offset)
        name = string_at(symbol[0])
        if not name.startswith((b"_ZN7android6Parcel", b"_ZNK7android6Parcel")):
            continue
        section = symbol[3] if elf_class == 2 else symbol[5]
        version = struct.unpack_from("<H", original, versions[0][4] + index * 2)[0]
        require(section == 0 and index < hash_start and version <= 1,
                "Parcel symbol is not an unversioned, unhashed import")
        found.add(name)
        changes.append((strings[4] + symbol[0], name, name.replace(b"6Parcel", b"6CneBuf", 1)))
    require(found == consumed_symbols(elf_class, kind), "Consumed Parcel ABI has changed")

    dynamics = [s for s in sections if s[1] == 6 and s[6] == symbols[6]]
    require(len(dynamics) == 1, "Expected one dynamic table using dynstr")
    dynamic = dynamics[0]
    binder_count = 0
    for offset in range(dynamic[4], dynamic[4] + dynamic[5], struct.calcsize(dynamic_format)):
        tag, value = struct.unpack_from(dynamic_format, original, offset)
        if tag == 1 and string_at(value) == b"libbinder.so":
            changes.append((strings[4] + value, b"libbinder.so", b"liban_cne.so"))
            binder_count += 1
    require(binder_count == 1, "Expected exactly one libbinder dependency")

    result = bytearray(original)
    for offset, before, after in changes:
        require(len(before) == len(after), "Relocation must not resize ELF strings")
        require(result[offset:offset + len(before)] == before, "Overlapping string edits")
        result[offset:offset + len(before)] = after
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    require(args.source.resolve() != args.destination.resolve(), "Never overwrite stock inputs")
    result = relocate(args.source.read_bytes())
    args.destination.parent.mkdir(parents=True, exist_ok=True)
    args.destination.write_bytes(result)


if __name__ == "__main__":
    main()
