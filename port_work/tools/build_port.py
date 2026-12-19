"""Build translated .sob scripts in port_work/Scr_ru/ and pack port_work/SCRIPT.LPK.

Usage: python tools/build_port.py [--encoding ru_f|cp932]
"""
from pathlib import Path
import argparse
import hashlib
import html
import json
import shutil
import struct
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
SRC_SCR = ROOT.parent / 'Scr'
ORIG_LPK = ROOT.parent / 'SCRIPT.LPK'
OUT_SCR = ROOT / 'Scr_ru'
OUT_LPK = ROOT / 'SCRIPT.LPK'
MARKUP_DIR = ROOT / 'markup_tables'
DRAFT_DIR = ROOT / 'translation' / 'tl_tables_draft'
META_PATH = ROOT / 'table_metadata.json'
SPEAKERS_PATH = ROOT / 'speaker_names.json'
UI_STRINGS_PATH = ROOT / 'ui_strings.json'
SCENE_TITLES_PATH = ROOT / 'scene_titles.json'
EXTRA_JP_PATH = ROOT / 'data' / 'additional_jp_strings.json'
RUF_DIR = ROOT
HEADER_RE = re.compile(r'^(#)([^\\$]+)((?:\\[A-Za-z0-9_]+)?\$&)')

CP932_TRANS = str.maketrans({
    '\u2014': '\u2015',  # em dash -> horizontal bar (CP932)
    '\u00ab': '"',       # « -> "
    '\u00bb': '"',       # » -> "
})


NO_START_CHARS = set('.,!?;:»”)]…')


def wrap_text_lucifen(text: str, max_len: int = 52) -> list[str]:
    """Wrap text on word boundaries with hanging-punctuation protection."""
    text = text.replace('\r\n', ' ').replace('\n', ' ').strip()
    if not text:
        return ['']
    words = text.split()
    lines = []
    cur = ''
    for word in words:
        if not cur:
            cur = word
        elif len(cur) + 1 + len(word) <= max_len:
            cur += ' ' + word
        else:
            lines.append(cur)
            cur = word
    if cur:
        lines.append(cur)

    i = 1
    while i < len(lines):
        line = lines[i]
        if line and line[0] in NO_START_CHARS:
            punct = ''
            while line and line[0] in NO_START_CHARS:
                punct += line[0]
                line = line[1:]
            lines[i - 1] += punct
            lines[i] = line.lstrip()
            if not lines[i]:
                lines.pop(i)
                continue
        i += 1
    return lines


def encode_tl(text: str, encoding: str) -> bytes:
    if encoding == 'ru_f':
        if str(RUF_DIR) not in sys.path:
            sys.path.insert(0, str(RUF_DIR))
        import ru_f_translate as rf
        # Remap characters that collide with Lucifen control delimiters or engine quirks:
        # ю ($ -> _), — (# -> /), ь (& -> ~), Я (> -> *), Ю (% -> '), Ё (< -> Е), ─ -> —
        # «» -> " to free ^, ' -> " and % -> " проц." to free ', then - (0x2D) -> ^
        safe = (
            text.replace('\u2500', '—')
                .replace('«', '"')
                .replace('»', '"')
                .replace("'", '"')
                .replace('%', ' проц.')
                .replace('ю', '_')
                .replace('—', '/')
                .replace('ь', '~')
                .replace('Я', '*')
                .replace('Ё', 'Е')
                .replace('Ю', "'")
        )
        ruf = rf.apply_ru_f(safe).replace('-', '^')
        return ruf.encode('cp932', errors='strict')
    return text.translate(CP932_TRANS).encode('cp932')


def parse_markup_rows(path: Path):
    rows = []
    for line in path.read_text(encoding='utf-8').splitlines()[6:]:
        m = re.search(r'<!-- id:([^ ]+) -->', line)
        if not m:
            continue
        ident = m.group(1)
        cells = line.split('|')[1:-1]
        prefix = html.unescape(cells[0].strip().split('-->', 1)[1].lstrip(' '))
        postfix = html.unescape(cells[2].strip())
        rows.append((ident, prefix, postfix))
    return rows


def parse_draft_rows(path: Path):
    rows = []
    for line in path.read_text(encoding='utf-8').splitlines()[6:]:
        cells = line.split('|')[1:-1]
        if len(cells) < 4:
            continue
        tl = html.unescape(cells[2].strip())
        rows.append(tl)
    return rows


def encode_prefix(prefix: str, speakers: dict[str, str], encoding: str) -> bytes:
    m = HEADER_RE.match(prefix)
    if not m:
        return prefix.encode('cp932')
    lead, jp_name, tail = m.group(1), m.group(2), m.group(3)
    rest = prefix[m.end():]
    ru_name = speakers.get(jp_name, jp_name)
    name_bytes = encode_tl(ru_name, encoding) if ru_name != jp_name else jp_name.encode('cp932')
    return lead.encode('cp932') + name_bytes + tail.encode('cp932') + rest.encode('cp932')


def encode_ui_text(text: str, encoding: str) -> bytes:
    parts = re.split(r'(%s|\n)', text)
    out = []
    for part in parts:
        if part == '%s':
            out.append(b'%s')
        elif part == '\n':
            out.append(b'\n')
        elif part:
            out.append(encode_tl(part, encoding))
    return b''.join(out)


def local_data_refs(buf: bytes, base: int) -> dict[int, list[int]]:
    """Return local data offsets and the relocation fields that reference them."""
    cursor = 8
    # The first four relocation groups refer to engine symbols or shared code.
    for _ in range(4):
        count, = struct.unpack_from('<I', buf, cursor)
        cursor += 4 + 8 * count
    count, = struct.unpack_from('<I', buf, cursor)
    if cursor + 4 + 8 * count != base - 12:
        raise ValueError('Invalid SOB relocation tables')
    code_size, data_end = struct.unpack_from('<II', buf, base - 8)
    refs = {}
    for field in range(cursor + 8, base - 12, 8):
        target, = struct.unpack_from('<I', buf, field)
        if code_size <= target < data_end:
            refs.setdefault(target, []).append(field)
    return refs


def apply_ui_strings(encoding: str = 'ru_f'):
    if not EXTRA_JP_PATH.exists():
        return 0, 0
    ui_map = {}
    if UI_STRINGS_PATH.exists():
        ui_map.update(json.loads(UI_STRINGS_PATH.read_text(encoding='utf-8')))
    if SCENE_TITLES_PATH.exists():
        ui_map.update(json.loads(SCENE_TITLES_PATH.read_text(encoding='utf-8')))
    if not ui_map:
        return 0, 0
    extra_rows = json.loads(EXTRA_JP_PATH.read_text(encoding='utf-8'))
    by_file = {}
    for r in extra_rows:
        if r['jp'] in ui_map:
            by_file.setdefault(r['file'], []).append(r)

    ui_files = 0
    ui_rows = 0
    for fname, rows in sorted(by_file.items()):
        sob_path = OUT_SCR / fname
        if not sob_path.exists():
            continue
        buf = bytearray(sob_path.read_bytes())
        if buf[:4] not in (b'SOB0', b'SOB2'):
            continue
        base = struct.unpack_from('<I', buf, 4)[0] + 0x10
        data_refs = local_data_refs(buf, base)
        changed = False
        for r in rows:
            rel_old = r['text_offset'] - base
            refs = data_refs.pop(rel_old, [])
            if not refs:
                continue
            new_off = len(buf)
            buf.extend(encode_ui_text(ui_map[r['jp']], encoding))
            buf.append(0x00)
            rel_new = new_off - base
            for ptr_off in refs:
                struct.pack_into('<I', buf, ptr_off, rel_new)
            ui_rows += 1
            changed = True
        if changed:
            struct.pack_into('<I', buf, base - 4, len(buf) - base)
            sob_path.write_bytes(buf)
            ui_files += 1
    return ui_files, ui_rows


def legacy_rows(path, ids):
    rows = {}
    for line in path.read_text(encoding='utf-8').splitlines():
        match = re.search(r'<!-- id:([^ ]+) -->', line)
        if match:
            rows[match[1]] = html.unescape(line.split('|')[3].strip())
    if set(ids) != rows.keys():
        raise ValueError(f'Legacy row IDs differ in {path}')
    return [rows[ident] for ident in ids]


def build_sob_scripts(encoding: str = 'ru_f', legacy=False):
    OUT_SCR.mkdir(parents=True, exist_ok=True)
    metadata = json.loads(META_PATH.read_text(encoding='utf-8'))
    speakers = json.loads(SPEAKERS_PATH.read_text(encoding='utf-8')) if SPEAKERS_PATH.exists() else {}

    # Copy all original files from Scr/ first (424 .sob + non-.sob like config.dat)
    src_files = sorted(p for p in SRC_SCR.iterdir() if p.is_file())
    for src in src_files:
        shutil.copy2(src, OUT_SCR / src.name)

    updated_files = []
    updated_rows = 0
    updated_choices = 0

    for draft_path in sorted(DRAFT_DIR.glob('*.md')):
        stem = draft_path.stem
        markup_path = MARKUP_DIR / f'{stem}.md'
        sob_path = OUT_SCR / f'{stem}.sob'
        if not markup_path.exists() or not sob_path.exists():
            continue

        mk_rows = parse_markup_rows(markup_path)
        tl_rows = parse_draft_rows(draft_path)
        if len(mk_rows) != len(tl_rows):
            raise ValueError(f'Row count mismatch in {stem}: markup={len(mk_rows)} draft={len(tl_rows)}')
        if legacy:
            old = legacy_rows(ROOT / 'md_tables' / draft_path.name, [row[0] for row in mk_rows])
            if not any(old):
                continue
            tl_rows = [previous.replace('–', '—') or current for previous, current in zip(old, tl_rows)]
        if not mk_rows:
            continue

        buf = bytearray(sob_path.read_bytes())
        base = struct.unpack_from('<I', buf, 4)[0] + 0x10
        data_refs = local_data_refs(buf, base)

        # Group choice candidates by record_offset
        choice_groups = {}
        text_items = []

        for (ident, prefix, postfix), tl in zip(mk_rows, tl_rows):
            meta = metadata[ident]
            if meta['kind'] == 'text':
                # Strip Japanese leading fullwidth-space paragraph indent (\u3000) from prefix
                clean_prefix = prefix.rstrip('\u3000')
                wrapped_lines = wrap_text_lucifen(tl, max_len=52)
                body_bytes = b'\\'.join(encode_tl(line, encoding) for line in wrapped_lines)
                # Keep engine commands (clean_prefix/postfix) in original CP932; encode speaker & TL body
                full_bytes = encode_prefix(clean_prefix, speakers, encoding) + body_bytes + postfix.encode('cp932')
                text_items.append((meta, full_bytes))
            elif meta['kind'] == 'choice_candidate':
                rec_off = meta['record_offset']
                choice_groups.setdefault(rec_off, []).append((meta, encode_tl(tl, encoding)))

        # Append translated text records
        for meta, text_bytes in text_items:
            new_rec_off = len(buf)
            buf.append(0x00)
            buf.extend(struct.pack('<H', meta['seq']))
            buf.extend(text_bytes)
            buf.append(0x00)

            rel_off = new_rec_off - base
            for ptr_off in data_refs.get(meta['record_offset'] - base, ()):
                struct.pack_into('<I', buf, ptr_off, rel_off)
            updated_rows += 1

        # Append translated choice blocks
        for rec_off, opts in choice_groups.items():
            opts.sort(key=lambda x: x[0]['option_index'])
            header = buf[rec_off:rec_off + 5]
            option_count, = struct.unpack_from('<H', header, 3)
            if [meta['option_index'] for meta, _ in opts] != list(range(option_count)):
                raise ValueError(f'Incomplete choice block in {stem} at {rec_off:#x}')
            new_rec_off = len(buf)
            buf.extend(header)
            for _, opt_bytes in opts:
                buf.extend(struct.pack('<H', len(opt_bytes) + 3))
                buf.extend(opt_bytes)
                buf.append(0x00)
            buf.append(0x00)

            rel_off = new_rec_off - base
            for ptr_off in data_refs.get(rec_off - base, ()):
                struct.pack_into('<I', buf, ptr_off, rel_off)
            updated_choices += len(opts)

        # Update len1 at (base - 4) so the engine knows the expanded data chunk size
        struct.pack_into('<I', buf, base - 4, len(buf) - base)

        sob_path.write_bytes(buf)
        updated_files.append(sob_path)

    ui_files, ui_rows = apply_ui_strings(encoding)
    print(f'SOB build done: {len(src_files)} total .sob in {OUT_SCR}, '
          f'{len(updated_files)} translated ({updated_rows} text rows, {updated_choices} choice rows), '
          f'{ui_files} UI files ({ui_rows} UI rows)')
    return updated_files


def derive_script_keys():
    name = b'SCRIPT'
    key0 = 0xa5b9ac6b
    key1 = 0x9a639de5
    for n in range(len(name)):
        key0 ^= name[len(name) - 1 - n]
        key1 ^= name[n]
        key0 = ((key0 >> 7) | (key0 << 25)) & 0xffffffff
        key1 = ((key1 << 7) | (key1 >> 25)) & 0xffffffff
    return key0, key1


def crypt_index(buf: bytearray, key1: int):
    d = 0x31746285
    k1 = key1
    for i in range(len(buf) // 4):
        d = ((d << 4) | (d >> 28)) & 0xffffffff
        shift = d & 31
        val = struct.unpack_from('<I', buf, i * 4)[0] ^ k1
        struct.pack_into('<I', buf, i * 4, val)
        k1 = ((k1 >> shift) | (k1 << (32 - shift))) & 0xffffffff


def parse_short_trie(trie_bytes: bytes, entries_count: int):
    names = {}

    def walk(offset: int, prefix: bytearray):
        letter_num = trie_bytes[offset]
        pos = offset + 1
        for _ in range(letter_num):
            letter = trie_bytes[pos]
            next_letter = struct.unpack_from('<H', trie_bytes, pos + 1)[0]
            pos += 3
            if letter:
                prefix.append(letter)
                walk(pos + next_letter, prefix)
                prefix.pop()
            else:
                names[next_letter] = bytes(prefix).decode('cp932')

    walk(0, bytearray())
    assert len(names) == entries_count, f'Trie count {len(names)} != {entries_count}'
    return names


def encrypt_resource(raw: bytes, key0: int) -> bytes:
    buf = bytearray(raw)
    # 1. Inverse of dword XOR (first min(64, len//4) dwords)
    enc_len = min(64, len(buf) // 4)
    k = key0
    d = 0x31746285
    for i in range(enc_len):
        d = ((d >> 4) | (d << 28)) & 0xffffffff
        shift = d & 31
        val = struct.unpack_from('<I', buf, i * 4)[0] ^ k
        struct.pack_into('<I', buf, i * 4, val)
        k = ((k << shift) | (k >> (32 - shift))) & 0xffffffff

    # 2. Inverse of total_crypted nibble swap:
    # dec[i] = ((enc[i] ^ 0x50) >> 4) + (((enc[i] ^ 0xFD) & 0xF) << 4)
    # Inverse: low_nibble = (dec >> 4) ^ 0xD; high_nibble = (dec & 0xF) ^ 0x5
    for i in range(len(buf)):
        dec = buf[i]
        low = (dec >> 4) ^ 0xD
        high = (dec & 0xF) ^ 0x5
        buf[i] = (high << 4) | low
    return bytes(buf)


def decrypt_resource(enc: bytes, key0: int) -> bytes:
    buf = bytearray(enc)
    for i in range(len(buf)):
        b = buf[i]
        buf[i] = ((b ^ 0x50) >> 4) + (((b ^ 0xFD) & 0xF) << 4)
    enc_len = min(64, len(buf) // 4)
    k = key0
    d = 0x31746285
    for i in range(enc_len):
        d = ((d >> 4) | (d << 28)) & 0xffffffff
        shift = d & 31
        val = struct.unpack_from('<I', buf, i * 4)[0] ^ k
        struct.pack_into('<I', buf, i * 4, val)
        k = ((k << shift) | (k >> (32 - shift))) & 0xffffffff
    return bytes(buf)


def build_lpk():
    key0, key1 = derive_script_keys()
    orig = ORIG_LPK.read_bytes()
    idx_len_dec = struct.unpack_from('<I', orig, 4)[0] ^ key1
    flags = idx_len_dec >> 24
    idx_len = idx_len_dec & 0xffffff
    idx_buf = bytearray(orig[8:8 + idx_len])
    crypt_index(idx_buf, key1)

    entries = struct.unpack_from('<I', idx_buf, 0)[0]
    plain_len = idx_buf[4]
    pos = 5 + plain_len
    mode = idx_buf[pos]
    assert mode == 0, f'Unexpected trie mode {mode}'
    letter_len = struct.unpack_from('<I', idx_buf, pos + 1)[0]
    trie_start = pos + 5
    trie_bytes = bytes(idx_buf[trie_start:trie_start + letter_len])
    entry_table_start = trie_start + letter_len

    names = parse_short_trie(trie_bytes, entries)
    data_offset = 8 + idx_len
    payload_chunks = []
    new_entry_table = bytearray(entries * 13)

    cur_offset = data_offset
    for idx in range(entries):
        fname = names[idx]
        sob_path = OUT_SCR / fname
        if not sob_path.exists():
            raise FileNotFoundError(f'Missing {sob_path}')
        raw = sob_path.read_bytes()
        enc = encrypt_resource(raw, key0)
        struct.pack_into('<BIII', new_entry_table, idx * 13, 1, cur_offset, len(enc), 0)
        payload_chunks.append(enc)
        cur_offset += len(enc)

    new_idx_buf = bytearray(idx_buf[:entry_table_start]) + new_entry_table
    assert len(new_idx_buf) == idx_len
    crypt_index(new_idx_buf, key1)

    with OUT_LPK.open('wb') as f:
        f.write(b'LPK1')
        f.write(struct.pack('<I', ((flags << 24) | idx_len) ^ key1))
        f.write(new_idx_buf)
        for chunk in payload_chunks:
            f.write(chunk)

    print(f'LPK build done: {OUT_LPK} ({OUT_LPK.stat().st_size} bytes, {entries} entries)')


def verify_lpk():
    key0, key1 = derive_script_keys()
    data = OUT_LPK.read_bytes()
    assert data[:4] == b'LPK1'
    idx_len_dec = struct.unpack_from('<I', data, 4)[0] ^ key1
    idx_len = idx_len_dec & 0xffffff
    idx_buf = bytearray(data[8:8 + idx_len])
    crypt_index(idx_buf, key1)

    entries = struct.unpack_from('<I', idx_buf, 0)[0]
    plain_len = idx_buf[4]
    pos = 5 + plain_len
    letter_len = struct.unpack_from('<I', idx_buf, pos + 1)[0]
    trie_start = pos + 5
    names = parse_short_trie(bytes(idx_buf[trie_start:trie_start + letter_len]), entries)
    entry_table_start = trie_start + letter_len

    for idx in range(entries):
        is_crypted, offset, comprlen, uncomprlen = struct.unpack_from('<BIII', idx_buf, entry_table_start + idx * 13)
        assert is_crypted == 1 and uncomprlen == 0
        dec = decrypt_resource(data[offset:offset + comprlen], key0)
        expected = (OUT_SCR / names[idx]).read_bytes()
        if hashlib.sha256(dec).digest() != hashlib.sha256(expected).digest():
            raise AssertionError(f'SHA256 mismatch for {names[idx]}')
    print(f'LPK verification passed: all {entries} files match Scr_ru/ byte-for-byte')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--encoding', choices=['ru_f', 'cp932'], default='ru_f')
    parser.add_argument('--nashaversija', action='store_true')
    args = parser.parse_args()
    if args.nashaversija:
        import tempfile
        destination = ROOT.parent / '.nashaversija'
        destination.mkdir(exist_ok=True)
        checksums = {}
        with tempfile.TemporaryDirectory() as work:
            OUT_SCR = Path(work)
            files = build_sob_scripts(args.encoding, legacy=True)
            if not files:
                raise ValueError('No legacy translation rows found')
            for source in files:
                shutil.copyfile(source, destination / source.name)
                checksums[source.name] = hashlib.sha256(source.read_bytes()).hexdigest()
        (destination / 'hashes.json').write_text(json.dumps(checksums, indent=2), encoding='ascii')
        sys.exit(0)
    build_sob_scripts(args.encoding)
    build_lpk()
    verify_lpk()
    # Also stage .sob files into W:\Games\Shuffle EX\patch\ for uif_config file_monitor
    patch_dir = ROOT.parent / 'patch'
    patch_dir.mkdir(exist_ok=True)
    old_lpk = patch_dir / 'SCRIPT.LPK'
    if old_lpk.exists():
        old_lpk.unlink()
    for p in OUT_SCR.iterdir():
        if p.is_file():
            shutil.copy2(p, patch_dir / p.name)
    print(f'Staged {len(list(OUT_SCR.iterdir()))} files into {patch_dir}')
