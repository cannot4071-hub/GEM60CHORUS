#!/usr/bin/env python3
"""Lossless PNG recompress: max zlib on IDAT, strip ancillary chunks. Stdlib only."""
import struct, sys, zlib
from pathlib import Path

def read_chunks(data: bytes):
    assert data[:8] == b"\x89PNG\r\n\x1a\n"
    pos = 8
    chunks = []
    while pos + 8 <= len(data):
        length = struct.unpack(">I", data[pos:pos+4])[0]
        ctype = data[pos+4:pos+8]
        cdata = data[pos+8:pos+8+length]
        chunks.append((ctype, cdata))
        pos += 12 + length
        if ctype == b"IEND":
            break
    return chunks

def write_chunk(ctype: bytes, cdata: bytes) -> bytes:
    crc = zlib.crc32(ctype)
    crc = zlib.crc32(cdata, crc) & 0xFFFFFFFF
    return struct.pack(">I", len(cdata)) + ctype + cdata + struct.pack(">I", crc)

def recompress(src: Path, dst: Path) -> None:
    data = src.read_bytes()
    chunks = read_chunks(data)
    idat = b"".join(c[1] for c in chunks if c[0] == b"IDAT")
    # inflate original, recompress at level 9
    raw = zlib.decompress(idat)
    # try filter-preserving recompress (same filtered scanlines)
    best = zlib.compress(raw, 9)
    # also try with different wbits strategies
    for wbits in (15,):
        c = zlib.compressobj(9, zlib.DEFLATED, wbits, 9, zlib.Z_DEFAULT_STRATEGY)
        alt = c.compress(raw) + c.flush()
        if len(alt) < len(best):
            best = alt
    out = bytearray(b"\x89PNG\r\n\x1a\n")
    # keep critical + tRNS/gAMA only; drop large ancillary
    keep = {b"IHDR", b"PLTE", b"tRNS", b"IEND"}
    wrote_idat = False
    for ctype, cdata in chunks:
        if ctype == b"IDAT":
            if not wrote_idat:
                out += write_chunk(b"IDAT", best)
                wrote_idat = True
            continue
        if ctype in keep or ctype == b"IHDR":
            out += write_chunk(ctype, cdata)
    dst.parent.mkdir(parents=True, exist_ok=True)
    # only replace if smaller or equal
    if len(out) < len(data):
        dst.write_bytes(bytes(out))
    else:
        dst.write_bytes(data)

def main():
    src_dir, dst_dir = Path(sys.argv[1]), Path(sys.argv[2])
    dst_dir.mkdir(parents=True, exist_ok=True)
    total_in = total_out = 0
    for src in sorted(src_dir.glob("*.png")):
        dst = dst_dir / src.name
        recompress(src, dst)
        total_in += src.stat().st_size
        total_out += dst.stat().st_size
        print(f"  {src.name}: {src.stat().st_size} -> {dst.stat().st_size}")
    if total_in:
        print(f"total {total_in} -> {total_out} ({100*total_out/total_in:.1f}%)")

if __name__ == "__main__":
    main()
