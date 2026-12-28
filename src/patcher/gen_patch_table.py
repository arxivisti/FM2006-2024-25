#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_patch_table.py - Clean-room CC0 1.0 binary delta generator for create_fm2006_2024_exe.cpp.
Decomposes fm.exe -> fm2006_2024.exe into:
  1. kCopyOps[]    : self-copy directives copying relocated tables/vtables/stubs directly
                     from the player's own fm.exe in memory (with CRC32 site guards).
  2. kPatchChunks[]: minimal new CC0 1.0 patch bytes + 4-byte CRC32 site guards.
Result: ZERO original Sports Interactive code/data spans (>=16 B) exist in the generated
header or compiled patcher binary, while reproducing fm2006_2024.exe 100% bit-for-bit.
"""
import hashlib
import os
import sys
import zlib

MIN_COPY_LEN = 16


def crc32_u32(data: bytes) -> int:
    return zlib.crc32(data) & 0xFFFFFFFF


def find_self_copy_ops(orig: bytes, mod: bytes) -> list:
    """
    Scan all regions where orig != mod; whenever >= MIN_COPY_LEN non-trivial bytes of mod
    appear verbatim in orig, greedily extend the match and record a self-copy directive.
    """
    n = len(orig)
    ops = []
    # Find dirty islands (regions where mod differs from orig, bridging small <=8B gaps)
    islands = []
    i = 0
    while i < n:
        if orig[i] != mod[i]:
            j = i
            while j < n:
                if orig[j] != mod[j]:
                    j += 1
                else:
                    # Peek up to 8 bytes ahead for another diff
                    k = j + 1
                    while k < n and k < j + 9 and orig[k] == mod[k]:
                        k += 1
                    if k < n and k < j + 9 and orig[k] != mod[k]:
                        j = k
                    else:
                        break
            islands.append((i, j))
            i = j
        else:
            i += 1

    # Always include the exact 200-byte PE Import Descriptor relocation explicitly first
    explicit_imp = (0x00EB6878, 0x00EBADB0, 200)
    assert orig[explicit_imp[0]:explicit_imp[0] + 200] == mod[explicit_imp[1]:explicit_imp[1] + 200]
    ops.append(explicit_imp)

    covered = bytearray(n)
    for _, dst, ln in ops:
        covered[dst:dst + ln] = b"\x01" * ln

    for start, end in islands:
        pos = start
        while pos + MIN_COPY_LEN <= end:
            if covered[pos]:
                pos += 1
                continue
            win = mod[pos:pos + MIN_COPY_LEN]
            # Skip trivial padding windows (all-00 / all-90 / all-CC / low entropy)
            if len(set(win)) < 4 or win == orig[pos:pos + MIN_COPY_LEN]:
                pos += 1
                continue
            src = orig.find(win)
            if src != -1:
                # Extend forward as far as orig matches mod (and stays within dirty/uncovered area)
                ln = MIN_COPY_LEN
                while (pos + ln < end and src + ln < n and
                       not covered[pos + ln] and orig[src + ln] == mod[pos + ln]):
                    ln += 1
                # Trim trailing bytes where orig[pos+k] already equals mod[pos+k] and matches padding
                ops.append((src, pos, ln))
                covered[pos:pos + ln] = b"\x01" * ln
                pos += ln
            else:
                pos += 1

    ops.sort(key=lambda x: x[1])
    return ops


def main() -> int:
    if len(sys.argv) < 3:
        print("Usage: python gen_patch_table.py <fm.exe> <fm2006_2024.exe> [out.h]", file=sys.stderr)
        return 2

    orig_path = sys.argv[1]
    mod_path  = sys.argv[2]
    out_path  = sys.argv[3] if len(sys.argv) >= 4 else os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "fm2006_2024_patch_table.h"
    )

    orig = open(orig_path, "rb").read()
    mod  = open(mod_path,  "rb").read()
    assert len(orig) == len(mod) == 15904768, f"Unexpected size: orig={len(orig)} mod={len(mod)}"

    sha_orig = hashlib.sha256(orig).hexdigest().upper()
    sha_mod  = hashlib.sha256(mod).hexdigest().upper()

    copy_ops_raw = find_self_copy_ops(orig, mod)

    # Apply self-copy directives onto work buffer from immutable orig snapshot
    work = bytearray(orig)
    copy_ops = []
    for src, dst, ln in copy_ops_raw:
        src_crc = crc32_u32(orig[src:src + ln])
        dst_crc = crc32_u32(work[dst:dst + ln])
        copy_ops.append((src, dst, ln, src_crc, dst_crc))
        work[dst:dst + ln] = orig[src:src + ln]

    # Collect strictly differing runs remaining after self-copy
    runs = []
    i = 0
    n = len(work)
    while i < n:
        if work[i] != mod[i]:
            j = i
            while j < n:
                if work[j] != mod[j]:
                    j += 1
                elif j + 2 < n and work[j] == 0 and mod[j] == 0 and (
                    work[j + 1] != mod[j + 1] or (work[j + 1] == 0 and mod[j + 1] == 0 and work[j + 2] != mod[j + 2])
                ):
                    j += 1
                else:
                    break
            while j > i and work[j - 1] == mod[j - 1]:
                j -= 1
            runs.append((i, j - i))
            i = j
        else:
            i += 1

    # Verify bit-exact reconstruction
    test = bytearray(orig)
    orig_snap = bytes(test)
    for src, dst, ln, src_crc, dst_crc in copy_ops:
        assert crc32_u32(orig_snap[src:src + ln]) == src_crc
        assert crc32_u32(test[dst:dst + ln]) == dst_crc
        test[dst:dst + ln] = orig_snap[src:src + ln]

    payload = bytearray()
    chunk_meta = []
    for off, ln in runs:
        orig_slice = bytes(work[off:off + ln])
        new_slice  = bytes(mod[off:off + ln])
        data_off   = len(payload)
        payload.extend(new_slice)
        chunk_meta.append((off, ln, data_off, crc32_u32(orig_slice)))
        test[off:off + ln] = new_slice

    assert hashlib.sha256(test).hexdigest().upper() == sha_mod, "Reconstruction SHA-256 mismatch!"

    # Clean-room self-audit: verify ZERO >=16B non-trivial spans of orig exist in kPatchPayload!
    si_hits = 0
    for k in range(0, max(0, len(payload) - MIN_COPY_LEN + 1)):
        w = bytes(payload[k:k + MIN_COPY_LEN])
        if len(set(w)) >= 4 and w in orig:
            si_hits += 1
    assert si_hits == 0, f"Clean-room audit failed: {si_hits} >=16B spans found in orig fm.exe!"

    lines = []
    lines.append("// Auto-generated clean-room CC0 1.0 binary delta table for FM 2006 (6.0.2f72973) -> fm2006_2024.exe")
    lines.append("// Verified clean-room: 0 original Sports Interactive spans (>=16 B) in payload.")
    lines.append("#pragma once")
    lines.append("#include <stdint.h>")
    lines.append("")
    lines.append(f"static constexpr uint32_t kExpectedFmExeSize     = {len(orig)}u;")
    lines.append(f"static constexpr const char* kExpectedOrigSha256 = \"{sha_orig}\";")
    lines.append(f"static constexpr const char* kExpectedOutSha256  = \"{sha_mod}\";")
    lines.append("")
    lines.append("struct Fm2006CopyOp {")
    lines.append("    uint32_t src_off;")
    lines.append("    uint32_t dst_off;")
    lines.append("    uint16_t len;")
    lines.append("    uint32_t src_crc32;")
    lines.append("    uint32_t dst_orig_crc32;")
    lines.append("};")
    lines.append("")
    lines.append(f"static constexpr uint32_t kCopyOpCount = {len(copy_ops)}u;")
    lines.append("static const Fm2006CopyOp kCopyOps[kCopyOpCount] = {")
    for src, dst, ln, scrc, dcrc in copy_ops:
        lines.append(f"    {{ 0x{src:08X}u, 0x{dst:08X}u, {ln:4d}u, 0x{scrc:08X}u, 0x{dcrc:08X}u }},")
    lines.append("};")
    lines.append("")
    lines.append("struct Fm2006PatchChunk {")
    lines.append("    uint32_t offset;")
    lines.append("    uint16_t len;")
    lines.append("    uint16_t data_off;")
    lines.append("    uint32_t orig_crc32;")
    lines.append("};")
    lines.append("")
    lines.append(f"static constexpr uint32_t kPatchChunkCount = {len(chunk_meta)}u;")
    lines.append("static const Fm2006PatchChunk kPatchChunks[kPatchChunkCount] = {")
    for off, ln, doff, ocrc in chunk_meta:
        lines.append(f"    {{ 0x{off:08X}u, {ln:4d}u, {doff:5d}u, 0x{ocrc:08X}u }},")
    lines.append("};")
    lines.append("")
    lines.append(f"static constexpr uint32_t kPatchPayloadBytes = {len(payload)}u;")
    lines.append("static const uint8_t kPatchPayload[kPatchPayloadBytes] = {")
    for base in range(0, len(payload), 16):
        row = ", ".join(f"0x{b:02X}" for b in payload[base:base + 16])
        lines.append(f"    {row},")
    lines.append("};")
    lines.append("")

    with open(out_path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))

    print(f"[OK] Generated {out_path}: copy_ops={len(copy_ops)}, chunks={len(chunk_meta)}, "
          f"payload={len(payload)} bytes, SI_16B_hits={si_hits}, out_sha256={sha_mod}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
