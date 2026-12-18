#!/usr/bin/env python3
"""Shrink userdata (the last partition of LUN 0) and add `linux` behind it.

  gpt_split.py plan HEAD.bin TAIL.bin DISK_BYTES ANDROID_GIB OUTDIR
  gpt_split.py selftest GPT_BOTH0.bin

HEAD = first 6 blocks (MBR, header, entries), TAIL = last 5 blocks (entries,
header), 4096-byte blocks. Only files are touched; writing them to the tablet is
a separate step. Every other partition record stays byte-identical.
"""
import os, struct, subprocess, sys, tempfile, uuid, zlib

B, HEAD, TAIL, ESZ = 4096, 6, 5, 128
HDR = '<8sIIIIQQQQ16sQIII'
LINUX = uuid.UUID('0FC63DAF-8483-4772-8E79-3D69D8477DE4').bytes_le
need = lambda ok, msg: ok or sys.exit('REFUSED: ' + msg)


def parse(hdr, arr, what):
    h = list(struct.unpack(HDR, hdr[:92]))
    need(h[0] == b'EFI PART' and h[2] == 92 and h[12] == ESZ, what + ': bad header')
    need(zlib.crc32(hdr[:16] + bytes(4) + hdr[20:92]) == h[3], what + ': header CRC')
    need(h[11] * ESZ <= len(arr) and zlib.crc32(arr[:h[11] * ESZ]) == h[13], what + ': entries CRC')
    return h


def build(h, arr, count):
    h = h[:]; h[11], h[13], h[3] = count, zlib.crc32(arr[:count * ESZ]), 0
    h[3] = zlib.crc32(struct.pack(HDR, *h))
    return struct.pack(HDR, *h).ljust(B, b'\0')


def split(head, tail, size, android_gib):
    need(len(head) == HEAD * B and len(tail) == TAIL * B and size % B == 0, 'capture size')
    last = size // B - 1
    arr, arr2 = head[2 * B:], tail[:4 * B]
    p, b = parse(head[B:2 * B], arr, 'primary'), parse(tail[4 * B:], arr2, 'backup')
    need(arr == arr2, 'primary and backup entries differ')
    need((p[5], p[6], p[10]) == (1, last, 2) and (b[5], b[6], b[10]) == (last, 1, last - 4), 'header positions')
    need((p[7], p[8], p[9]) == (b[7], b[8], b[9]) and p[7] == 6 and p[8] < last - 4, 'usable range')
    n = p[11]
    need(not any(arr[n * ESZ:]), 'space behind the entries is not empty')
    ents = [bytearray(arr[i * ESZ:(i + 1) * ESZ]) for i in range(n)]
    name = lambda e: e[56:].decode('utf-16le').rstrip('\0')
    used = [(i, *struct.unpack('<QQ', e[32:48])) for i, e in enumerate(ents) if any(e[:16])]
    ud = [u for u in used if name(ents[u[0]]) == 'userdata']
    need(len(ud) == 1 and not any(name(ents[u[0]]) == 'linux' for u in used), 'userdata/linux entries')
    i, start, end = ud[0]
    need(start == max(u[1] for u in used) and end == p[8], 'userdata is not the last partition')
    align = 256  # 1 MiB
    cut = (start + android_gib * 2**30 // B + align - 1) // align * align
    need(android_gib >= 32 and (end + 1 - cut) * B >= 24 * 2**30, 'both sides need enough room')
    ents[i][40:48] = struct.pack('<Q', cut - 1)
    new = bytearray(ESZ)
    new[:16], new[16:32] = LINUX, uuid.uuid4().bytes_le
    new[32:48] = struct.pack('<QQ', cut, end)
    new[56:56 + 10] = 'linux'.encode('utf-16le')
    free = next((j for j, e in enumerate(ents) if j > i and not any(e)), None)
    if free is None: ents.append(new)
    else: ents[free] = new
    count = n if free is not None else 64
    need(len(ents) <= count <= 128, 'entry table is full')
    out = b''.join(map(bytes, ents)).ljust(4 * B, b'\0')
    return head[:B] + build(p, out, count) + out, out + build(b, out, count), (start, cut, end)


def selftest(path):
    """Rebuild this tablet's layout on a sparse file; sgdisk is the second opinion."""
    both = open(path, 'rb').read()
    size = 118 * 2**30 + 7 * B * 1000; last = size // B - 1
    h = list(struct.unpack(HDR, both[B:B + 92])); arr = bytearray(both[2 * B:6 * B])
    h[6], h[8] = last, last - 5
    arr[31 * ESZ + 40:31 * ESZ + 48] = struct.pack('<Q', last - 5)
    b = h[:]; b[5], b[6], b[10] = last, 1, last - 4
    head = both[:B] + build(h, arr, 32) + arr; tail = bytes(arr) + build(b, arr, 32)
    nh, nt, (s, cut, e) = split(bytes(head), tail, size, 58)
    assert nh[2 * B:][:31 * ESZ] == bytes(arr[:31 * ESZ]) and nh[:B] == head[:B]
    assert nh[2 * B:][31 * ESZ:][:40] == bytes(arr[31 * ESZ:][:40])  # GUIDs + start kept
    for bad in (dict(g=20), dict(g=110)):
        try: split(bytes(head), tail, size, bad['g'])
        except SystemExit: pass
        else: raise AssertionError(bad)
    broken = bytearray(head); broken[3 * B] ^= 1
    try: split(bytes(broken), tail, size, 58)
    except SystemExit: pass
    else: raise AssertionError('corrupt table accepted')
    with tempfile.TemporaryDirectory() as d:
        img = d + '/d.img'
        with open(img, 'wb') as f:
            f.truncate(size); f.write(nh); f.seek(size - TAIL * B); f.write(nt)
        dev = subprocess.check_output(['losetup', '-f', '--show', '-r', '-P', '-b', '4096', img], text=True).strip()
        try:
            v = subprocess.run(['sgdisk', '-v', dev], text=True, capture_output=True).stdout
            print(v); assert 'No problems found' in v or 'Identified 1 problem' not in v and 'problem' not in v.lower()
            print(subprocess.check_output(['sgdisk', '-p', dev], text=True)[-420:])
            print('kernel sees', sum(x.startswith(dev[5:] + 'p') for x in os.listdir('/sys/block/' + dev[5:])), 'partitions')
        finally: subprocess.run(['losetup', '-d', dev])
    print('selftest ok')


if __name__ == '__main__':
    if len(sys.argv) == 3 and sys.argv[1] == 'selftest': selftest(sys.argv[2])
    elif len(sys.argv) == 7 and sys.argv[1] == 'plan':
        head, tail = (open(a, 'rb').read() for a in sys.argv[2:4])
        nh, nt, (s, c, e) = split(head, tail, int(sys.argv[4]), int(sys.argv[5]))
        os.makedirs(sys.argv[6])
        for n, data in (('new-head.bin', nh), ('new-tail.bin', nt)): open(os.path.join(sys.argv[6], n), 'wb').write(data)
        print(f'userdata {s}..{c-1} ({(c-s)*B/2**30:.1f} GiB)\nlinux    {c}..{e} ({(e+1-c)*B/2**30:.1f} GiB)')
    else: sys.exit(__doc__)
