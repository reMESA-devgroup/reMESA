#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compare raw USSE fields in Vita GXP, ELF32-wrapped GXP or raw LE streams."""
import argparse
import hashlib
import json
from pathlib import Path
import struct


def streams(data, raw):
    if raw:
        if len(data) % 8:
            raise ValueError("partial instruction")
        return {"raw": (0, data)}
    base = 0
    if data.startswith(b'\x7fELF'):
        if len(data) < 52 or data[4:6] != b'\x01\x01':
            raise ValueError("expected ELF32 little endian")
        table = struct.unpack_from('<I', data, 32)[0]
        stride, count = struct.unpack_from('<HH', data, 46)
        if stride < 40 or table + count * stride > len(data):
            raise ValueError("invalid section table")
        hits = []
        for i in range(count):
            _, kind, _, _, pos, size = struct.unpack_from('<6I', data, table + stride*i)
            if kind == 1 and data[pos:pos+4] == b'GXP\0' and pos+size <= len(data):
                hits.append((pos, size))
        if len(hits) != 1:
            raise ValueError("expected one GXP section")
        base, size = hits[0]
        data = data[base:base+size]
    if len(data) < 156 or data[:4] != b'GXP\0':
        raise ValueError("expected GXP or use --raw")
    end = struct.unpack_from('<I', data, 8)[0]
    if not 156 <= end <= len(data):
        raise ValueError("invalid logical size")
    result = {}
    for key, at in [('primary',60), ('secondary',68)]:
        n, rel = struct.unpack_from('<II', data, at)
        if not n:
            continue
        start = at + 4 + rel
        if start < 156 or start + n*8 > end:
            raise ValueError("invalid " + key + " range")
        result[key] = (base+start, data[start:start+8*n])
    return result


def fields(w, profile):
    def bits(i, n=1):
        return (w >> i) & ((1 << n)-1)
    major = bits(59,5)
    if profile == 'p5200-mad':
        name = 'MAD-field-view'
    else:
        name = {0:'VMAD2',1:'V32NMAD',2:'V16NMAD',7:'VMOV',28:'SMP'}.get(major)
        if major == 3 and bits(53):
            name = 'VMAD'
    f = dict(major=major, family=name or 'unknown')
    if profile == 'vita' and w in (0xfa44070000000000, 0xfa4c070000000000):
        return dict(major=major, family='PHAS-pattern', bit19=bits(51))
    if not name:
        return f
    if name == 'SMP':
        f.update(dim=bits(42,2), lod_mode=bits(40,2), fconv=bits(46,2),
                 mask_count=bits(44,2), dest_use_pa=bits(39))
        return f
    mov = name == 'VMOV'
    f.update(mask=bits(24 if mov else 39,4), dst=bits(18 if mov else 22,6),
             dst_bank=bits(32,2), s1_bank=bits(30,2), s1_ext=bits(49))
    if name != 'VMAD2':
        f.update(dst_ext=bits(51))
    if name == 'VMAD':
        f.update(gpi0=bits(28,2), gpi1=bits(12,2), s1=bits(0,6),
                 gpi0_swiz=bits(18,4), gpi1_swiz=bits(14,4), s1_swiz=bits(6,4))
        return f
    f.update(s1=bits(6,6), s2=bits(0,6), s2_bank=bits(28,2), s2_ext=bits(48))
    if name in ('V32NMAD','V16NMAD'):
        f.update(op2=bits(12,3), s1_mod=bits(37,2), s2_mod=bits(36),
                 s1_swiz=bits(15,7)|(bits(34,2)<<7)|(bits(50)<<9)|(bits(53,2)<<10),
                 s2_swiz=bits(44,4))
    else:
        f.update(s0=bits(12,6), s0_bank=bits(34))
        if mov:
            f.update(repeat_count_raw=bits(44,2), move_type=bits(46,2), dtype=bits(40,3), swiz=bits(35,4))
        if name == 'VMAD2':
            f.update(s0_swiz=bits(18,2)|(bits(53)<<2), s1_swiz=bits(20,2)|(bits(44)<<2),
                     s2_swiz=bits(45,3), s1_mod=bits(37,2), s2_mod=bits(35,2))
    return f


def report(path, raw, profile):
    data = path.read_bytes()
    rows = {}
    for key,(start,code) in streams(data,raw).items():
        for i,(word,) in enumerate(struct.iter_unpack('<Q',code)):
            rows[f'{key}/{i}'] = dict(offset=start+8*i, word=f'{word:016x}',
                                        fields=fields(word,profile))
    return dict(file=str(path), sha256=hashlib.sha256(data).hexdigest(), rows=rows)


def diff(a,b):
    for key in dict.fromkeys([*a,*b]):
        x,y = a.get(key),b.get(key)
        if x is None or y is None:
            yield dict(slot=key, before=x, after=y)
        elif x['word'] != y['word']:
            mask = int(x['word'],16)^int(y['word'],16)
            left,right = x['fields'],y['fields']
            changes = {k:[left.get(k),right.get(k)] for k in sorted(left.keys()|right.keys())
                       if left.get(k)!=right.get(k)}
            yield dict(slot=key, xor=f'{mask:016x}', changes=changes)


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('file', type=Path)
    ap.add_argument('other', nargs='?', type=Path)
    ap.add_argument('--raw', action='store_true')
    ap.add_argument('--profile', choices=['vita','p5200-mad'], default='vita')
    args = ap.parse_args()
    if args.profile != 'vita' and not args.raw:
        ap.error("P5200 view requires --raw and preidentified MAD instructions")
    try:
        a = report(args.file,args.raw,args.profile)
        result = dict(profile=args.profile, first=a)
        if args.other:
            b = report(args.other,args.raw,args.profile)
            result.update(second=b, differences=list(diff(a['rows'],b['rows'])))
        print(json.dumps(result,indent=2))
    except (OSError,ValueError) as error:
        ap.error(str(error))
