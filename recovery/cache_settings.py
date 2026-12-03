#!/usr/bin/env python3
"""Retarget settings in the official Angler TWRP image without changing its code."""

import argparse
import gzip
import hashlib
from pathlib import Path
import struct


_ORIGINAL_SHA256 = "21e41c0607b150f8dc5e5a4b0975a64d1eb62c4aff34920231d027e0793e8028"
_FSTAB = "etc/recovery.fstab"


def _cpio_entries(archive):
    entries = []
    offset = 0
    while offset + 110 <= len(archive):
        header = archive[offset:offset + 110]
        if header[:6] not in (b"070701", b"070702"):
            raise ValueError("Unsupported recovery cpio format")
        fields = [int(header[6 + 8 * i:14 + 8 * i], 16) for i in range(13)]
        name_end = offset + 110 + fields[11]
        if fields[11] < 1 or name_end > len(archive) or archive[name_end - 1] != 0:
            raise ValueError("Invalid recovery cpio filename")
        name = archive[offset + 110:name_end - 1].decode("utf-8")
        data_start = (name_end + 3) & ~3
        data_end = data_start + fields[6]
        end = (data_end + 3) & ~3
        if end > len(archive):
            raise ValueError("Truncated recovery cpio entry")
        entries.append((name, offset, data_start, end, archive[data_start:data_end]))
        offset = end
        if name == "TRAILER!!!":
            return entries
    raise ValueError("Missing recovery cpio trailer")


def _retarget_fstab(payload):
    lines = payload.decode("utf-8").splitlines(keepends=True)
    cache = [i for i, line in enumerate(lines) if line.split()[:1] == ["/cache"]]
    data = [i for i, line in enumerate(lines) if line.split()[:1] == ["/data"]]
    if len(cache) != 1 or len(data) != 1 or len(lines[cache[0]].split()) != 3:
        raise ValueError("Unexpected official recovery fstab layout")
    cache_line = lines.pop(cache[0]).rstrip("\n")
    data_index = next(i for i, line in enumerate(lines) if line.split()[:1] == ["/data"])
    # The first settings partition wins. Keep cache out of normal storage/MTP.
    lines.insert(data_index, cache_line + " flags=settingsstorage;storage=0\n")
    return "".join(lines).encode("utf-8")


def _boot_id(kernel, ramdisk):
    digest = hashlib.sha1()
    for payload in (kernel, ramdisk, b""):
        digest.update(payload)
        digest.update(struct.pack("<I", len(payload)))
    return digest.digest()


def repack(original):
    if hashlib.sha256(original).hexdigest() != _ORIGINAL_SHA256:
        raise ValueError("Input is not the supported official Angler TWRP image")
    if original[:8] != b"ANDROID!":
        raise ValueError("Invalid Android boot image")
    kernel_size = struct.unpack_from("<I", original, 8)[0]
    ramdisk_size = struct.unpack_from("<I", original, 16)[0]
    page_size = struct.unpack_from("<I", original, 36)[0]
    if page_size != 4096 or struct.unpack_from("<I", original, 24)[0] or struct.unpack_from("<I", original, 40)[0]:
        raise ValueError("Unsupported recovery boot image layout")
    ramdisk_start = page_size + ((kernel_size + page_size - 1) // page_size) * page_size
    ramdisk_end = ramdisk_start + ramdisk_size
    if ((ramdisk_end + page_size - 1) // page_size) * page_size != len(original):
        raise ValueError("Unexpected recovery boot image trailer")
    kernel = original[page_size:page_size + kernel_size]
    compressed = original[ramdisk_start:ramdisk_end]
    if original[576:596] != _boot_id(kernel, compressed):
        raise ValueError("Original recovery boot image ID mismatch")
    archive = gzip.decompress(compressed)
    entries = _cpio_entries(archive)
    matches = [entry for entry in entries if entry[0] == _FSTAB]
    if len(matches) != 1:
        raise ValueError("Expected one recovery fstab")
    _, start, data_start, end, before = matches[0]
    after = _retarget_fstab(before)
    header = bytearray(archive[start:start + 110])
    header[54:62] = f"{len(after):08x}".encode("ascii")
    if header[:6] == b"070702":
        header[102:110] = f"{sum(after) & 0xffffffff:08x}".encode("ascii")
    replacement = bytes(header) + archive[start + 110:data_start] + after + bytes((-len(after)) % 4)
    changed_archive = archive[:start] + replacement + archive[end:]
    changed_entries = _cpio_entries(changed_archive)
    if len(entries) != len(changed_entries):
        raise ValueError("Recovery archive entry count changed")
    for old, new in zip(entries, changed_entries):
        if old[0] != new[0]:
            raise ValueError("Recovery archive member changed")
        old_header = archive[old[1]:old[1] + 110]
        new_header = changed_archive[new[1]:new[1] + 110]
        if old[0] == _FSTAB:
            if old_header[:54] != new_header[:54] or old_header[62:102] != new_header[62:102]:
                raise ValueError("Recovery fstab ownership or mode changed")
        elif old_header != new_header or old[4] != new[4]:
            raise ValueError("Recovery code or unrelated member changed: " + old[0])
    changed_ramdisk = gzip.compress(changed_archive, compresslevel=9, mtime=0)
    boot_header = bytearray(original[:page_size])
    struct.pack_into("<I", boot_header, 16, len(changed_ramdisk))
    boot_header[576:608] = _boot_id(kernel, changed_ramdisk) + bytes(12)
    image = bytes(boot_header) + original[page_size:ramdisk_start] + changed_ramdisk
    image += bytes((-len(image)) % page_size)
    if len(image) > 33554432:
        raise ValueError("Recovery image exceeds its partition")
    if image[page_size:page_size + kernel_size] != kernel:
        raise ValueError("Recovery kernel changed")
    if image[64:576] != original[64:576] or image[608:1632] != original[608:1632]:
        raise ValueError("Recovery CPU command line changed")
    return image


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("original", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    image = repack(args.original.read_bytes())
    with args.output.open("xb") as output:
        output.write(image)
    print(hashlib.sha256(image).hexdigest(), args.output)


if __name__ == "__main__":
    main()
