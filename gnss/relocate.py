#!/usr/bin/env python3
# Copyright (C) 2026 The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
"""Generate the private Angler GNSS closure without modifying stock inputs."""

import argparse
import hashlib
from pathlib import Path
import struct


# These are the original Angler files, not donors or already-patched outputs.
PINNED = {
    "14162a0b5db6d9aeac0d38d0943ffab0a05c02b292fa2ff4a647abf24b45aec0": (1, "libloc_api_v02.so"),
    "6e6702b259cbddd0be7744756164ce5af8880d609c37d2b0c0a3d1e0f0783a7c": (2, "libloc_api_v02.so"),
    "5e97519c9d1e55a048fb3e01c366918357db0483973c27ad13ba3e4f12b0a611": (1, "libloc_ds_api.so"),
    "5a5a2c43b560c4ed3ea72d03dc58bedfdbdb5ce43f94029ba1e3efbd230b16f6": (2, "libloc_ds_api.so"),
    "fa342076ec767e6be41c1cfd424306bca6e10988c10db1777bc04ca4f20a6fb1": (1, "libdsi_netctrl.so"),
    "75293b3c73d41d500248d9fb8ca9fad3bcd8a0fca0b4f4446bd73535f08390e8": (2, "libdsi_netctrl.so"),
    "5c2e7b3cfde8222192c95958f63afc74337407da139c658ac24bf8be85685030": (1, "libqdi.so"),
    "1e05113448eba7bcc64d48d09d33cacb95da52617ac3237c07d0afbe06e1e2f4": (2, "libqdi.so"),
    "f884e42fa80d0724ffc93f551f0860cf72671a7f392397825fe34fc3389ebab6": (2, "liblbs_core.so"),
    "f42ed0e8b7b43e93890d711757ee7a72d80711fbb8951e956852757975a34382": (2, "libizat_core.so"),
    "ff2862e1165872caf98058b4507a4bc484594c6d288706aed246799a9539f816": (2, "libgeofence.so"),
    "bf80e871f8e5476a2e0cba10b9bcdd3f6ccf664008673963a8a72623a2fd27bb": (2, "flp.default.so"),
    "59bcd9070dd028d4926190b5d5ea4776ae28d2aad3c984dff91329bcc71f3773": (1, "libdsutils.so"),
    "50f4fe0bb0e95bb6f12aeee14e4ad796a6f4639badbe915df5295540e73a61e5": (2, "libdsutils.so"),
    "c5d70751b7d74223cec45de5b827f3447793a1c056ad3c514e6c8e9c84db641d": (1, "libqmi_client_qmux.so"),
    "9e22932dc44bcc8cdc2be139b5ae22e6222af6028863bd66fd66722a16dc23fd": (2, "libqmi_client_qmux.so"),
    "1d4cc288bbc65d238e8d7934ee9c109482e059b1c84fd63a2be5d4b3940905af": (1, "libqmi.so"),
    "e8a15d07f46c07128965727b0ccc9ecaf848463c1c673e94f58f9793bc26433e": (2, "libqmi.so"),
    "b69be058cd69bd48fb4a7047f650e98f99dd3c1e631aa2c5b0b7923dcaa48064": (1, "libqmi_cci.so"),
    "085cd3a292b91ebddc74c9a8f4f58b8d0ec23fdfcb2cb816a32edd6b1f3971c0": (2, "libqmi_cci.so"),
    "7b762fa4772ebed27ffe3cbad429cdd7a81143429fe851c6e9a6257eadfce7b9": (1, "libqmi_client_helper.so"),
    "493fe0e3a6fa27156f83095cb3b2bc03a14c2cefcfc3219970ec0b82acb361f5": (2, "libqmi_client_helper.so"),
    "1e1a9223172f901370b7a98acf4464475384bdf7d5e54b677f4c0d414c146a99": (1, "libnetmgr.so"),
    "de112d1645c14977191cf15b38a2dec1c2795a4c643eec74b6dd8e84e67b7528": (2, "libnetmgr.so"),
    "6b219a88d711c586d7b7ad646c8fb5516d5b936f8ef1affed20bcd8aef25c023": (1, "libconfigdb.so"),
    "c5541780b73245c7eb6a2fcc3ab2b6069d017bef5c81714ea6c86827bd4ebb0e": (2, "libconfigdb.so"),
}

PRIVATE = {
    "libloc_api_v02.so": "libagn_api_v02.so",
    "libloc_ds_api.so": "libagn_ds_api.so",
    "libdsi_netctrl.so": "libags_netctrl.so",
    "libqdi.so": "libagq.so",
    "libdsutils.so": "libagutils.so",
    "libqmi_client_qmux.so": "libagm_client_qmux.so",
    "libqmi.so": "libagm.so",
    "libqmi_cci.so": "libagm_cci.so",
    "libqmi_client_helper.so": "libagm_client_helper.so",
    "libnetmgr.so": "libagnmgr.so",
    "libconfigdb.so": "libagnfigdb.so",
    "libloc_core.so": "libagn_core.so",
    "liblbs_core.so": "libagl_core.so",
    "libizat_core.so": "libagzt_core.so",
    "libgeofence.so": "libagofence.so",
    "flp.default.so": "flp.anglerp.so",
}

EDGES = {
    "libloc_api_v02.so": {"libloc_core.so", "libloc_ds_api.so", "libqmi_cci.so"},
    "libloc_ds_api.so": {"libdsi_netctrl.so", "libqmi_cci.so"},
    "libdsi_netctrl.so": {"libconfigdb.so", "libdsutils.so", "libnetmgr.so", "libqdi.so",
                         "libqmi.so", "libqmi_cci.so", "libqmi_client_helper.so",
                         "libqmi_client_qmux.so"},
    "libqdi.so": {"libdsutils.so", "libqmi.so", "libqmi_cci.so",
                  "libqmi_client_helper.so", "libqmi_client_qmux.so"},
    "libdsutils.so": set(),
    "libqmi_client_qmux.so": {"libdsutils.so"},
    "libqmi.so": {"libdsutils.so", "libqmi_client_qmux.so"},
    "libqmi_cci.so": {"libqmi_client_qmux.so"},
    "libqmi_client_helper.so": {"libdsutils.so", "libqmi_cci.so", "libqmi_client_qmux.so"},
    "libnetmgr.so": {"libconfigdb.so", "libdsutils.so"},
    "libconfigdb.so": {"libdsutils.so"},
    "liblbs_core.so": {"libloc_core.so", "libizat_core.so", "libloc_api_v02.so"},
    "libizat_core.so": {"libloc_core.so", "libloc_api_v02.so"},
    "libgeofence.so": {"libloc_core.so", "libizat_core.so", "liblbs_core.so"},
    "flp.default.so": {"libloc_core.so", "libizat_core.so", "libgeofence.so", "liblbs_core.so"},
}

SOURCES = {
    "ead89cb8c86a3d7596f768e88995c14376d1eeff638f11f267e2a325c95671fd": (
        "ContextBase.cpp", b"libloc_api_v02.so", b"libagn_api_v02.so", 3),
    "f4d9b29f972ea7a6096f21d83fdf03ca31f9da30697801de419cdc514412880f": (
        "LocDualContext.cpp", b"liblbs_core.so", b"libagl_core.so", 1),
    "ee9be9d2dd31c132d252fe8507ac7475e98ed50b6232f115c1eb16a020f38492": (
        "loc.cpp", b"libgeofence.so", b"libagofence.so", 2),
}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def relocate(original):
    digest = hashlib.sha256(original).hexdigest()
    if digest in SOURCES:
        name, before, after, count = SOURCES[digest]
        require(original.count(before) == count, "Unexpected source transformation inputs")
        return name, original.replace(before, after)

    require(digest in PINNED, "Not an audited original Angler GNSS input")
    elf_class, kind = PINNED[digest]
    require(original[:6] == b"\x7fELF" + bytes((elf_class, 1)),
            "Unexpected ELF class or endianness")
    require(struct.unpack_from("<HH", original, 16) == (3, 40 if elf_class == 1 else 183),
            "Expected an ARM/AArch64 shared object")
    if elf_class == 1:
        section_offset = struct.unpack_from("<I", original, 32)[0]
        section_stride, section_count = struct.unpack_from("<HH", original, 46)
        section_format, dynamic_format = "<IIIIIIIIII", "<iI"
    else:
        section_offset = struct.unpack_from("<Q", original, 40)[0]
        section_stride, section_count = struct.unpack_from("<HH", original, 58)
        section_format, dynamic_format = "<IIQQQQIIQQ", "<qQ"
    require(section_stride == struct.calcsize(section_format), "Unexpected ELF sections")
    sections = [struct.unpack_from(section_format, original, section_offset + i * section_stride)
                for i in range(section_count)]
    dynamics = [s for s in sections if s[1] == 6]
    require(len(dynamics) == 1, "Expected one ELF dynamic table")
    dynamic = dynamics[0]
    strings = sections[dynamic[6]]
    require(strings[1] == 3, "Expected a dynamic string table")

    def string_at(offset):
        require(0 <= offset < strings[5], "Invalid dynamic string offset")
        start = strings[4] + offset
        end = original.index(b"\0", start, strings[4] + strings[5])
        return original[start:end].decode("ascii")

    changes = []
    found = set()
    sonames = []
    for offset in range(dynamic[4], dynamic[4] + dynamic[5], struct.calcsize(dynamic_format)):
        tag, value = struct.unpack_from(dynamic_format, original, offset)
        if tag == 0:
            break
        if tag not in (1, 14):  # DT_NEEDED, DT_SONAME
            continue
        name = string_at(value)
        if tag == 14:
            sonames.append(name)
            require(name == kind, "Unexpected original SONAME")
        elif name in PRIVATE:
            require(name not in found, "Duplicate private dependency")
            found.add(name)
        else:
            continue
        changes.append((strings[4] + value, name.encode(), PRIVATE[name].encode()))
    require(sonames == [kind], "Expected exactly one original SONAME")
    require(found == EDGES[kind], "Unexpected GNSS dependency closure")

    patches = []
    if kind == "libqdi.so":
        # Only the local SIOCGIFNAME descriptor changes. NETLINK_ROUTE, the
        # complete QMI ABI, ioctl arguments/results and cleanup stay identical.
        if elf_class == 1:
            patches = [(0x6e04, bytes.fromhex("484649463246"), bytes.fromhex("012049463246"))]
        else:
            # w1 originally copies w0: changing only w0 would select SOCK_STREAM.
            patches = [(0xbe04, bytes.fromhex("40008052a6030391e103002ae203152a"),
                        bytes.fromhex("20008052a603039141008052e203152a"))]
    elif kind == "libdsutils.so":
        # ds_get_epid uses a control socket, not IP traffic. The kernel routes
        # RMNET_IOCTL_EXTENDED through dev_ioctl before protocol-specific ioctl.
        # Preserve SOCK_DGRAM, GET_EPID arguments, returned endpoint and cleanup.
        if elf_class == 1:
            patches = [(0x475e, bytes.fromhex("022000220146"), bytes.fromhex("012000220221"))]
        else:
            patches = [
                (0x7094, bytes.fromhex("4000805202008052e103002a"),
                 bytes.fromhex("200080520200805241008052")),
                (0x7210, bytes.fromhex("400080528c00805202008052cc0200b9e103002a"),
                 bytes.fromhex("200080528c00805202008052cc0200b941008052")),
            ]
    for address, before, after in patches:
        executable = [s for s in sections if s[2] & 4 and
                      s[3] <= address and address + len(before) <= s[3] + s[5]]
        require(len(executable) == 1, "GNSS control socket site is not executable code")
        section = executable[0]
        changes.append((section[4] + address - section[3], before, after))

    result = bytearray(original)
    for offset, before, after in changes:
        require(len(before) == len(after), "Never resize the original ELF")
        require(result[offset:offset + len(before)] == before, "Unexpected or overlapping ELF edit")
        result[offset:offset + len(before)] = after
    return PRIVATE[kind], result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    require(args.source.resolve() != args.destination.resolve(), "Never overwrite stock inputs")
    name, result = relocate(args.source.read_bytes())
    require(args.destination.name == name, "Unexpected private output filename")
    args.destination.parent.mkdir(parents=True, exist_ok=True)
    temporary = args.destination.with_name(args.destination.name + ".tmp")
    temporary.write_bytes(result)
    temporary.replace(args.destination)


if __name__ == "__main__":
    main()
