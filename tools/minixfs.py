#!/usr/bin/env python3
"""Pack a directory into a Minix v1 floppy image, or unpack one back.

Each image is described by a directory (file contents) plus a sibling
manifest DIR.meta holding what git cannot keep: mode, uid, gid, mtime.
Manifest line:  <octal mode> <uid> <gid> <ISO-8601 mtime> <path>
"""
import argparse
import datetime
import filecmp
import hashlib
import os
import shutil
import struct
import sys
import tempfile

BLOCK = 1024
MAGIC = 0x137F
NAME_LEN = 14
DIRENT = 16
INODE_SIZE = 32
NR_DIRECT = 7
NR_IND = BLOCK // 2
MAX_SIZE = (NR_DIRECT + NR_IND + NR_IND * NR_IND) * BLOCK

S_IFMT, S_IFDIR, S_IFREG = 0o170000, 0o040000, 0o100000


def fmt_time(t):
    return datetime.datetime.fromtimestamp(t).astimezone().isoformat()


def parse_time(s):
    return int(datetime.datetime.fromisoformat(s).timestamp())


def sidecar(img):
    d, b = os.path.split(img)
    return os.path.join(d, '.' + b + '.sha256')


def sha256(path):
    with open(path, 'rb') as f:
        return hashlib.sha256(f.read()).hexdigest()


def mark_built(img):
    with open(sidecar(img), 'w') as f:
        f.write(sha256(img) + '\n')


def image_untouched(img):
    """True if img does not exist or is byte-identical to what we last wrote/read."""
    if not os.path.exists(img):
        return True
    sc = sidecar(img)
    if not os.path.exists(sc):
        return False
    with open(sc) as f:
        return f.read().strip() == sha256(img)


# ---------------------------------------------------------------- reading

class Reader:
    def __init__(self, path):
        with open(path, 'rb') as f:
            self.d = f.read()
        (self.ninodes, self.nzones, self.imap, self.zmap, self.first,
         _log, _max, magic) = struct.unpack_from('<HHHHHHIH', self.d, BLOCK)
        if magic != MAGIC:
            sys.exit(f'{path}: not a Minix v1 filesystem (magic {magic:#x})')
        self.itab = 2 + self.imap + self.zmap

    def block(self, z):
        return self.d[z * BLOCK:(z + 1) * BLOCK] if z else bytes(BLOCK)

    def inode(self, n):
        mode, uid, size, mtime, gid, nl, *zones = struct.unpack_from(
            '<HHIIBB9H', self.d, self.itab * BLOCK + (n - 1) * INODE_SIZE)
        return dict(mode=mode, uid=uid, gid=gid, size=size, mtime=mtime, zones=zones)

    def data(self, ino):
        nblocks = (ino['size'] + BLOCK - 1) // BLOCK
        z = ino['zones']
        zones = list(z[:NR_DIRECT])
        if len(zones) < nblocks:
            zones += struct.unpack('<512H', self.block(z[7]))
        if len(zones) < nblocks:
            for z1 in struct.unpack('<512H', self.block(z[8])):
                zones += struct.unpack('<512H', self.block(z1))
                if len(zones) >= nblocks:
                    break
        return b''.join(self.block(zz) for zz in zones[:nblocks])[:ino['size']]

    def entries(self, ino):
        d = self.data(ino)
        for k in range(0, len(d) - DIRENT + 1, DIRENT):
            n, name = struct.unpack_from('<H14s', d, k)
            name = name.rstrip(b'\0').decode('latin-1')
            if n and name not in ('.', '..'):
                yield name, n

    def walk(self, n=1, path='.'):
        """Yield (path, inode) depth-first in on-disk directory order."""
        ino = self.inode(n)
        yield path, ino
        kind = ino['mode'] & S_IFMT
        if kind == S_IFDIR:
            for name, child in self.entries(ino):
                yield from self.walk(child, name if path == '.' else path + '/' + name)
        elif kind != S_IFREG:
            sys.exit(f'{path}: unsupported file type {ino["mode"]:o}')


# ---------------------------------------------------------------- manifest

def read_meta(path):
    meta = {}
    if os.path.exists(path):
        with open(path) as f:
            for line in f:
                if not line.strip() or line.startswith('#'):
                    continue
                mode, uid, gid, mtime, p = line.rstrip('\n').split(None, 4)
                meta[p] = dict(mode=int(mode, 8), uid=int(uid), gid=int(gid),
                               mtime=parse_time(mtime))
    return meta


def write_meta(path, entries):
    with open(path, 'w') as f:
        f.write('# mode uid gid mtime path\n')
        for p, m in entries:
            f.write(f'{m["mode"]:o} {m["uid"]} {m["gid"]} {fmt_time(m["mtime"])} {p}\n')


# ---------------------------------------------------------------- unpack

def do_unpack(img, out, meta_path):
    r = Reader(img)
    os.makedirs(out)
    entries = []
    dirs = []
    for p, ino in r.walk():
        entries.append((p, ino))
        host = os.path.join(out, p)
        if ino['mode'] & S_IFMT == S_IFDIR:
            os.makedirs(host, exist_ok=True)
            dirs.append((host, ino['mtime']))
        else:
            with open(host, 'wb') as f:
                f.write(r.data(ino))
            os.chmod(host, 0o755 if ino['mode'] & 0o111 else 0o644)
            os.utime(host, (ino['mtime'], ino['mtime']))
    for host, t in reversed(dirs):
        os.utime(host, (t, t))
    write_meta(meta_path, entries)


def tree_diff(a, b):
    cmp = filecmp.dircmp(a, b)
    out = []

    def rec(c, pre):
        out.extend(f'  - {pre}{n}' for n in c.left_only)
        out.extend(f'  + {pre}{n}' for n in c.right_only)
        _, mism, errs = filecmp.cmpfiles(c.left, c.right, c.common_files, shallow=False)
        out.extend(f'  ~ {pre}{n}' for n in mism + errs)
        for n, sub in c.subdirs.items():
            rec(sub, pre + n + '/')
    rec(cmp, '')
    return out


def cmd_unpack(a):
    out = a.dir.rstrip('/')
    meta_path = out + '.meta'
    exists = os.path.exists(out) and os.listdir(out)
    if not exists:
        if a.dry_run:
            print(f'would unpack {a.image} -> {out}/ and {meta_path}')
            return
        if os.path.exists(out):
            os.rmdir(out)
        do_unpack(a.image, out, meta_path)
        mark_built(a.image)
        print(f'unpacked {a.image} -> {out}/ + {meta_path}')
        return
    with tempfile.TemporaryDirectory() as tmp:
        t = os.path.join(tmp, 'd')
        do_unpack(a.image, t, t + '.meta')
        changes = tree_diff(out, t)
        if read_meta(meta_path) != read_meta(t + '.meta'):
            changes.append('  ~ (manifest)')
        if not changes:
            print(f'{out}: already matches {a.image}')
            return
        print(f'{out} vs {a.image}  (- removed, + added, ~ changed):')
        print('\n'.join(changes))
        if not a.force or a.dry_run:
            if not a.dry_run:
                print('target not empty: re-run with -f/--force to overwrite it')
            return
        shutil.rmtree(out)
        shutil.move(t, out)
        shutil.copy(t + '.meta', meta_path)
    mark_built(a.image)
    print(f'overwrote {out}/ + {meta_path}')


# ---------------------------------------------------------------- pack

class Writer:
    def __init__(self, blocks):
        self.blocks = blocks
        self.ninodes = (blocks // 3 + 8 + 7) // 8 * 8
        self.imap = (self.ninodes + 1 + 8191) // 8192
        self.zmap = (blocks + 8191) // 8192
        self.itab = 2 + self.imap + self.zmap
        self.first = self.itab + (self.ninodes * INODE_SIZE + BLOCK - 1) // BLOCK
        self.img = bytearray(blocks * BLOCK)
        self.next_inode = 1
        self.next_zone = self.first

    def alloc_inode(self):
        if self.next_inode > self.ninodes:
            sys.exit('out of inodes')
        self.next_inode += 1
        return self.next_inode - 1

    def alloc_zone(self, data=b''):
        if self.next_zone >= self.blocks:
            sys.exit('image full')
        z = self.next_zone
        self.next_zone += 1
        self.img[z * BLOCK:z * BLOCK + len(data)] = data
        return z

    def write_inode(self, n, m, size, nlinks, data):
        if size > MAX_SIZE:
            sys.exit(f'file too large: {size}')
        chunks = [data[i:i + BLOCK] for i in range(0, len(data), BLOCK)]
        zones = [0] * 9
        for i, c in enumerate(chunks[:NR_DIRECT]):
            zones[i] = self.alloc_zone(c)
        rest = chunks[NR_DIRECT:]
        if rest:
            ind = [self.alloc_zone(c) for c in rest[:NR_IND]]
            zones[7] = self.alloc_zone(struct.pack(f'<{len(ind)}H', *ind))
            rest = rest[NR_IND:]
        if rest:
            dbl = []
            for k in range(0, len(rest), NR_IND):
                ind = [self.alloc_zone(c) for c in rest[k:k + NR_IND]]
                dbl.append(self.alloc_zone(struct.pack(f'<{len(ind)}H', *ind)))
            zones[8] = self.alloc_zone(struct.pack(f'<{len(dbl)}H', *dbl))
        struct.pack_into('<HHIIBB9H', self.img, self.itab * BLOCK + (n - 1) * INODE_SIZE,
                         m['mode'], m['uid'], size, m['mtime'], m['gid'], nlinks, *zones)

    def finish(self):
        struct.pack_into('<HHHHHHIHH', self.img, BLOCK, self.ninodes, self.blocks,
                         self.imap, self.zmap, self.first, 0, MAX_SIZE, MAGIC, 0)
        self._bitmap(2, self.imap, self.next_inode, self.ninodes + 1)
        self._bitmap(2 + self.imap, self.zmap,
                     self.next_zone - self.first + 1, self.blocks - self.first + 1)
        return bytes(self.img)

    def _bitmap(self, start, nblocks, used, valid):
        """Bits [0, used) and [valid, end) set; inode/zone numbering starts at 1."""
        for bit in list(range(used)) + list(range(valid, nblocks * BLOCK * 8)):
            self.img[start * BLOCK + bit // 8] |= 1 << (bit % 8)


def collect(src, meta):
    """Walk src; return [(path, attrs)] in pack order and the paths not in meta."""
    order = {p: i for i, p in enumerate(meta)}
    entries, new = [], []

    def attrs(p, host, isdir):
        if p in meta:
            m = dict(meta[p])
            want = S_IFDIR if isdir else S_IFREG
            if m['mode'] & S_IFMT != want:
                m['mode'] = want | (m['mode'] & 0o7777)
            return m
        new.append(p)
        st = os.stat(host)
        perm = 0o755 if isdir or st.st_mode & 0o100 else 0o644
        return dict(mode=(S_IFDIR if isdir else S_IFREG) | perm, uid=0, gid=0,
                    mtime=int(st.st_mtime))

    def rec(p, host):
        isdir = os.path.isdir(host)
        if os.path.islink(host) or not (isdir or os.path.isfile(host)):
            sys.exit(f'{host}: only regular files and directories are supported')
        entries.append((p, attrs(p, host, isdir)))
        if isdir:
            names = os.listdir(host)
            for n in names:
                if len(n.encode('latin-1')) > NAME_LEN:
                    sys.exit(f'{host}/{n}: name longer than {NAME_LEN} chars')
            kid = lambda n: n if p == '.' else p + '/' + n
            names.sort(key=lambda n: (order.get(kid(n), len(order)), n))
            for n in names:
                rec(kid(n), os.path.join(host, n))
    rec('.', src)
    return entries, new


def build(src, entries, blocks):
    w = Writer(blocks)
    children = {}
    for p, _ in entries[1:]:
        parent = p.rsplit('/', 1)[0] if '/' in p else '.'
        children.setdefault(parent, []).append(p)
    attrs = dict(entries)

    def rec(p, n, parent_n):
        m = attrs[p]
        host = os.path.join(src, p)
        if m['mode'] & S_IFMT == S_IFDIR:
            kids = [(k, w.alloc_inode()) for k in children.get(p, [])]
            data = struct.pack('<H14s', n, b'.') + struct.pack('<H14s', parent_n, b'..')
            data += b''.join(struct.pack('<H14s', kn, k.rsplit('/', 1)[-1].encode('latin-1'))
                             for k, kn in kids)
            subdirs = sum(attrs[k]['mode'] & S_IFMT == S_IFDIR for k, _ in kids)
            w.write_inode(n, m, len(data), 2 + subdirs, data)
            for k, kn in kids:
                rec(k, kn, n)
        else:
            with open(host, 'rb') as f:
                data = f.read()
            w.write_inode(n, m, len(data), 1, data)

    root = w.alloc_inode()
    rec('.', root, root)
    return w.finish()


def cmd_pack(a):
    src = a.dir.rstrip('/')
    meta_path = src + '.meta'
    meta = read_meta(meta_path)
    entries, new = collect(src, meta)
    gone = sorted(set(meta) - {p for p, _ in entries})
    img = build(src, entries, a.blocks)
    for p in new:
        print(f'  + {p}  (not in {meta_path}, using defaults)')
    for p in gone:
        print(f'  - {p}  (in {meta_path} but missing)')
    if not image_untouched(a.image) and not a.force:
        sys.exit(f'{a.image} was changed since it was last built/unpacked '
                 f'(edited in the VM?).\n  pull it back: tools/minixfs.py unpack -f '
                 f'{a.image} {src}\n  or discard it: re-run pack with -f/--force')
    if a.dry_run:
        print(f'would write {a.image}' + (f' and update {meta_path}' if a.update_meta and (new or gone) else ''))
        return
    if a.update_meta and (new or gone):
        write_meta(meta_path, entries)
        print(f'updated {meta_path}')
    os.makedirs(os.path.dirname(a.image) or '.', exist_ok=True)
    with open(a.image, 'wb') as f:
        f.write(img)
    mark_built(a.image)
    print(f'packed {src}/ -> {a.image}')


# ---------------------------------------------------------------- ls

def cmd_ls(a):
    r = Reader(a.image)
    for p, ino in r.walk():
        print(f'{ino["mode"]:6o} {ino["uid"]:4} {ino["gid"]:4} {fmt_time(ino["mtime"])} '
              f'{ino["size"]:8} {p}')


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    sub = ap.add_subparsers(dest='cmd')

    p = sub.add_parser('pack', help='DIR (+ DIR.meta) -> IMAGE')
    p.add_argument('dir')
    p.add_argument('image')
    p.add_argument('-b', '--blocks', type=int, default=1200, help='image size in 1K blocks (default 1200)')
    p.add_argument('-u', '--update-meta', action='store_true', help='add new / drop missing entries in DIR.meta')
    p.add_argument('-f', '--force', action='store_true', help='overwrite IMAGE even if it was changed in the VM')
    p.add_argument('-n', '--dry-run', action='store_true', help='show what would happen, write nothing')
    p.set_defaults(fn=cmd_pack)

    p = sub.add_parser('unpack', help='IMAGE -> DIR + DIR.meta')
    p.add_argument('image')
    p.add_argument('dir')
    p.add_argument('-f', '--force', action='store_true', help='replace a non-empty DIR')
    p.add_argument('-n', '--dry-run', action='store_true', help='only show differences')
    p.set_defaults(fn=cmd_unpack)

    p = sub.add_parser('ls', help='list IMAGE')
    p.add_argument('image')
    p.set_defaults(fn=cmd_ls)

    a = ap.parse_args()
    if not a.cmd:
        ap.print_help()
        return
    a.fn(a)


if __name__ == '__main__':
    main()
