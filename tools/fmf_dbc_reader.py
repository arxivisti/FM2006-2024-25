#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
fmf_dbc_reader.py -- Clean-Room CC0 FM 2020 .fmf (afe. v7) & .dbc (cbd. v5) Reader
==================================================================================
Zero third-party dependencies (uses Windows CNG bcrypt.dll AES-128-CTR via ctypes +
stdlib zlib/struct). Reads FM 2020 editor archive files (.fmf) strictly READ-ONLY
and streams all database change records (db_changes) cleanly.
"""

import collections
import ctypes
import os
import struct
import zlib

_BCRYPT = ctypes.windll.bcrypt
_ALG_AES = ctypes.c_wchar_p("AES")
_PROP_CHAIN = ctypes.c_wchar_p("ChainingMode")


def aes128_ctr_decrypt(key: bytes, iv: bytes, data: bytes) -> bytes:
    """Decrypt AES-128-CTR (big-endian 128-bit counter) via Windows CNG bcrypt.dll."""
    h_alg = ctypes.c_void_p()
    if _BCRYPT.BCryptOpenAlgorithmProvider(ctypes.byref(h_alg), _ALG_AES, None, 0) != 0:
        raise RuntimeError("BCryptOpenAlgorithmProvider(AES) failed")
    try:
        mode = ctypes.create_unicode_buffer("ChainingModeECB")
        if _BCRYPT.BCryptSetProperty(h_alg, _PROP_CHAIN, mode, ctypes.sizeof(mode), 0) != 0:
            raise RuntimeError("BCryptSetProperty(ChainingModeECB) failed")
        h_key = ctypes.c_void_p()
        if _BCRYPT.BCryptGenerateSymmetricKey(h_alg, ctypes.byref(h_key), None, 0, key, len(key), 0) != 0:
            raise RuntimeError("BCryptGenerateSymmetricKey failed")
        try:
            n = len(data)
            nblk = (n + 15) // 16
            hi = int.from_bytes(iv[:8], "big")
            lo = int.from_bytes(iv[8:], "big")
            out = bytearray(n)
            chunk_blks = 65536
            in_buf = bytearray(chunk_blks * 16)
            out_buf = (ctypes.c_ubyte * (chunk_blks * 16))()
            cb_res = ctypes.c_ulong(0)
            pos = 0
            blk_idx = 0
            mask64 = (1 << 64) - 1
            while blk_idx < nblk:
                cnt = min(chunk_blks, nblk - blk_idx)
                mv = memoryview(in_buf)
                cur_lo, cur_hi = lo, hi
                for i in range(cnt):
                    struct.pack_into(">QQ", mv, i * 16, cur_hi, cur_lo)
                    cur_lo = (cur_lo + 1) & mask64
                    if cur_lo == 0:
                        cur_hi = (cur_hi + 1) & mask64
                lo, hi = cur_lo, cur_hi
                blen = cnt * 16
                c_in = (ctypes.c_ubyte * blen).from_buffer(in_buf)
                st = _BCRYPT.BCryptEncrypt(h_key, c_in, blen, None, None, 0, out_buf, blen, ctypes.byref(cb_res), 0)
                if st != 0:
                    raise RuntimeError(f"BCryptEncrypt failed: {st:#x}")
                take = min(blen, n - pos)
                d_int = int.from_bytes(data[pos:pos + take], "little")
                k_int = int.from_bytes(bytes(out_buf[:take]), "little")
                out[pos:pos + take] = (d_int ^ k_int).to_bytes(take, "little")
                pos += take
                blk_idx += cnt
            return bytes(out)
        finally:
            _BCRYPT.BCryptDestroyKey(h_key)
    finally:
        _BCRYPT.BCryptCloseAlgorithmProvider(h_alg, 0)


def unpack_fmf(fmf_path: str) -> dict:
    """Unpack an FM 2020 .fmf (afe. v7) archive strictly READ-ONLY -> {filename: bytes}."""
    raw = open(fmf_path, "rb").read()
    if raw[:6] != b"\x02\x01afe.":
        raise ValueError(f"Not an afe. FMF archive: {fmf_path}")
    dir_off = struct.unpack_from("<Q", raw, 9)[0]
    dec_dir = zlib.decompress(raw[dir_off + 18:])
    p = 0
    dn_l = struct.unpack_from("<I", dec_dir, p)[0]; p += 4
    p += dn_l
    nf = struct.unpack_from("<I", dec_dir, p)[0]; p += 4
    files = {}
    for _ in range(nf):
        nl = struct.unpack_from("<I", dec_dir, p)[0]; p += 4
        nm = dec_dir[p:p + nl].decode("utf-8", "replace"); p += nl
        el = struct.unpack_from("<I", dec_dir, p)[0]; p += 4
        ex = dec_dir[p:p + el].decode("utf-8", "replace"); p += el
        off, csz, usz, _, _ = struct.unpack_from("<QQQQQ", dec_dir, p); p += 40
        chunk = raw[26 + off: 26 + off + csz]
        l1, l2 = struct.unpack_from("<II", chunk, 0)
        if l1 != 16 or l2 != 16:
            raise ValueError(f"Unexpected AES key/iv lengths ({l1}, {l2}) in {fmf_path}")
        files[nm + ex] = aes128_ctr_decrypt(chunk[8:24], chunk[24:40], chunk[40:])
    return files


def decompress_dbc(dbc_bytes: bytes) -> bytes:
    """Decompress a cbd. v5 .dbc payload into its raw binary record tree."""
    if dbc_bytes[:6] != b"\x02\x01cbd.":
        raise ValueError(f"Not a cbd. DBC file: {dbc_bytes[:12]!r}")
    z_off = dbc_bytes.find(b"\x78\x9c", 0, 32)
    if z_off < 0:
        z_off = dbc_bytes.find(b"\x78\xda", 0, 32)
    if z_off < 0:
        z_off = dbc_bytes.find(b"\x78\x01", 0, 32)
    if z_off < 0:
        raise ValueError("No zlib stream found in .dbc header")
    return zlib.decompress(dbc_bytes[z_off:])


def _read_val(b: bytes, p: int, tc: int):
    if tc == 0x00: return None, p
    if tc == 0x01: return struct.unpack_from("<i", b, p)[0], p + 4
    if tc == 0x02: return struct.unpack_from("<I", b, p)[0], p + 4
    if tc == 0x03: return b[p] != 0, p + 1
    if tc == 0x04: return struct.unpack_from("<f", b, p)[0], p + 4
    if tc == 0x05: return struct.unpack_from("<d", b, p)[0], p + 8
    if tc == 0x0a: return _read_rec(b, p)
    if tc == 0x0b:
        cnt = struct.unpack_from("<i", b, p)[0]; p += 4
        out = []
        for _ in range(cnt):
            tc2 = b[p + 1]; p += 2
            v, p = _read_val(b, p, tc2)
            out.append(v)
        return out, p
    if tc == 0x0e:
        l = struct.unpack_from("<i", b, p)[0]; p += 4
        return b[p:p + l].decode("utf-8", "replace"), p + l
    if tc == 0x0f:
        return struct.unpack_from("<ii", b, p), p + 8
    if tc == 0x11: return b[p], p + 1
    if tc == 0x12: return struct.unpack_from("<h", b, p)[0], p + 2
    if tc == 0x13: return struct.unpack_from("<b", b, p)[0], p + 1
    if tc == 0x14: return struct.unpack_from("<H", b, p)[0], p + 2
    if tc == 0x15: return struct.unpack_from("<i", b, p)[0], p + 4
    if tc == 0x16: return struct.unpack_from("<h", b, p)[0], p + 2
    if tc == 0x17: return struct.unpack_from("<i", b, p)[0], p + 4
    if tc == 0x18: return struct.unpack_from("<q", b, p)[0], p + 8
    if tc == 0x19: return struct.unpack_from("<f", b, p)[0], p + 4
    if tc == 0x1a:
        l = struct.unpack_from("<i", b, p)[0]; p += 4
        return b[p:p + l].decode("utf-8", "replace"), p + l
    if tc == 0x1b:
        l = struct.unpack_from("<i", b, p)[0]; p += 4
        return b[p:p + l * 2].decode("utf-16-le", "replace"), p + l * 2
    if tc == 0x20:
        return struct.unpack_from("<HH", b, p), p + 4
    if tc == 0x24:
        # 4-byte RGBA / colour or UID
        return struct.unpack_from("<I", b, p)[0], p + 4
    raise ValueError(f"Unknown DBC type code {tc:#x} at pos={p - 1} ctx={b[max(0, p - 16):p + 24].hex()}")


def _read_rec(b: bytes, p: int):
    cnt = struct.unpack_from("<i", b, p)[0]; p += 4
    d = {}
    for _ in range(cnt):
        k = b[p:p + 4][::-1].decode("latin1")
        tc = b[p + 5]; p += 6
        v, p = _read_val(b, p, tc)
        d[k] = v
    return d, p


def iter_dbc_changes(dbc_bin: bytes):
    """Yield every db_changes record dict from a decompressed FM 2020 .dbc binary."""
    # FM 2020 .dbc root has header record ending with 'sgts' (stages list), immediately followed by
    # u32 n_changes and n_changes raw records (each starting with i32 field_count).
    marker = dbc_bin.find(b"sgts\x01\x0b", 0, 2048)
    if marker < 0:
        raise ValueError("Could not locate sgts list header before db_changes in DBC binary")
    # Skip sgts list cleanly using _read_val(tc=0x0b)
    _, pos = _read_val(dbc_bin, marker + 6, 0x0b)
    n_changes = struct.unpack_from("<I", dbc_bin, pos)[0]
    pos += 4
    for _ in range(n_changes):
        rec, pos = _read_rec(dbc_bin, pos)
        yield rec
