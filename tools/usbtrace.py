#!/usr/bin/env python3
"""Relevé des commandes USB de Cloud2USB (option de compilation USB_TRACE).
Usage : tools/usbtrace.py <nom>.local [/dev/sdX] > releve.txt
Affichage en direct, Ctrl+C pour finir. Avec le périphérique de la clé (lecture seule, sudo), chaque secteur
est traduit à la fin en zone ou fichier (lecture faite après la déconnexion, donc absente du relevé)."""
import socket, struct, sys, time

NAMES = {0x00: 'TEST UNIT READY', 0x03: 'REQUEST SENSE', 0x12: 'INQUIRY', 0x1A: 'MODE SENSE(6)', 0x1B: 'START STOP UNIT',
         0x1E: 'PREVENT ALLOW MEDIUM REMOVAL', 0x23: 'READ FORMAT CAPACITIES', 0x25: 'READ CAPACITY(10)', 0x28: 'READ(10)',
         0x2A: 'WRITE(10)', 0x2F: 'VERIFY(10)', 0x35: 'SYNCHRONIZE CACHE(10)', 0x5A: 'MODE SENSE(10)', 0x9E: 'READ CAPACITY(16)',
         0xA0: 'REPORT LUNS'}
HANDLED = {0x00, 0x03, 0x12, 0x1A, 0x1B, 0x1E, 0x23, 0x25, 0x28, 0x2A}  # traitées par TinyUSB ou la bibliothèque Arduino


def fat_map(dev):  # FAT32 : secteur -> zone ou chemin
    f = open(dev, 'rb')
    def rd(s, n=1):
        f.seek(s * 512)
        return f.read(n * 512)
    b = rd(0)
    part = 0 if b[82:87] == b'FAT32' else struct.unpack_from('<I', b, 454)[0]
    b = rd(part)
    spc, nfats = b[13], b[16]
    rsvd, = struct.unpack_from('<H', b, 14)
    fatsz, root = struct.unpack_from('<I', b, 36)[0], struct.unpack_from('<I', b, 44)[0]
    fat0 = part + rsvd
    data = fat0 + nfats * fatsz
    fat = memoryview(rd(fat0, fatsz)).cast('I')
    def chain(c):
        while 2 <= c < 0x0FFFFFF8:
            yield c
            c = fat[c] & 0x0FFFFFFF
    owner = {}
    def walk(c, path):
        clus = list(chain(c))
        for x in clus:
            owner[x] = path + '/'
        raw = b''.join(rd(data + (x - 2) * spc, spc) for x in clus)
        lfn = ''
        for i in range(0, len(raw), 32):
            e = raw[i:i + 32]
            if e[0] == 0:
                break
            if e[0] == 0xE5:
                lfn = ''
                continue
            if e[11] == 0x0F:
                lfn = (e[1:11] + e[14:26] + e[28:32]).decode('utf-16-le').split('\0')[0] + lfn
                continue
            name = lfn or e[:8].decode('latin-1').strip() + ('.' + e[8:11].decode('latin-1').strip() if e[8] != 32 else '')
            lfn = ''
            if e[11] & 0x08 or name in ('.', '..'):
                continue
            first = struct.unpack_from('<H', e, 20)[0] << 16 | struct.unpack_from('<H', e, 26)[0]
            if e[11] & 0x10:
                walk(first, path + '/' + name)
            else:
                for x in chain(first):
                    owner[x] = path + '/' + name
    walk(root, '')
    def where(s):
        if s < part: return 'table des partitions'
        if s < fat0: return 'démarrage (secteurs réservés)'
        if s < data: return f'FAT {(s - fat0) // fatsz + 1}'
        return owner.get((s - data) // spc + 2, 'libre')
    return where


def line(r, where):
    ms, lba, size, res, cmd = struct.unpack('<IIIi16s', r)
    op = cmd[0]
    if op == 0xFF:
        return f'{ms:>9} ms  *** {size} commandes perdues (file pleine)'
    t = f'{ms:>9} ms  {NAMES.get(op, f"0x{op:02X}"):<28}'
    if op in (0x28, 0x2A):
        t += f' secteur {lba} +{size // 512}' + ('' if res == size else f'  ERREUR ({res})')
        if where:
            a, b = where(lba), where(lba + size // 512 - 1)
            t += f'  {a}' + (f' -> {b}' if b != a else '')
    else:
        t += ' ' + cmd[:{0: 6, 1: 10, 2: 10, 4: 16, 5: 12}.get(op >> 5, 16)].hex(' ')
        if op not in HANDLED:
            t += '  (non gérée par la bibliothèque)'
    return t


if __name__ == '__main__':
    s = socket.create_connection((sys.argv[1], 2323))
    recs, buf = [], b''
    try:
        while d := s.recv(4096):
            buf += d
            while len(buf) >= 32:
                recs.append(buf[:32])
                buf = buf[32:]
                print(line(recs[-1], None), file=sys.stderr)
    except KeyboardInterrupt:
        pass
    s.close()
    where = None
    if len(sys.argv) > 2:
        time.sleep(1)  # l'appareil arrête le relevé
        where = fat_map(sys.argv[2])
    for r in recs:
        print(line(r, where))
