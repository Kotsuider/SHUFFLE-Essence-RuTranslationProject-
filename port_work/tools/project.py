"""Read-only checks of the SHUFFLE port; writes verification.json only.

Usage: python tools/project.py
Uses Python's standard library. Does not modify tables or game files.
"""
from pathlib import Path
import csv
import hashlib
import html
import json
import re
import struct

ROOT = Path(__file__).resolve().parents[1]
JP = ROOT.parent / 'Scr'
EN = ROOT.parent.parent / 'Shuffle!' / 'data1000'
RU = ROOT.parent.parent / 'Shuffle!' / 'Script' / 'CVTD'


def load(path):
    return json.loads(path.read_text(encoding='utf8'))


def csvrows(path):
    with path.open(encoding='utf-8-sig', newline='') as stream:
        return list(csv.DictReader(stream, delimiter=';'))


def require(condition, message):
    if not condition:
        raise ValueError(message)


def mdrows(path):
    for number, line in enumerate(path.read_text(encoding='utf8').splitlines(), 1):
        match = re.search(r'<!-- id:([^ ]+) -->', line)
        if not match:
            continue
        cells = line.split('|')[1:-1]
        require(len(cells) == 5, f'{path}:{number}: expected five columns')
        values = [html.unescape(cell.strip()) for cell in cells]
        values[0] = html.unescape(cells[0].strip().split('-->', 1)[1].lstrip(' '))
        yield match[1], values


def oldrows(path, encoding):
    """BGI display call: five typed arguments followed by CALL 320."""
    data = path.read_bytes()
    def u32(offset):
        return struct.unpack_from('<I', data, offset)[0]
    def string(offset):
        end = data.find(b'\0', offset)
        require(end >= 0, f'{path}: unterminated string')
        return data[offset:end].decode(encoding, errors='replace')
    boundary = u32(24)
    require(16 <= boundary <= len(data), f'{path}: invalid code boundary')
    result = []
    source_line = None
    for offset in range(16, boundary - 8, 4):
        tag = u32(offset)
        if tag == 127:
            pointer = u32(offset + 4)
            if boundary <= pointer < len(data) and string(pointer).lower().endswith('.bss'):
                source_line = u32(offset + 8)
        if tag != 63 or u32(offset + 4) != 5 or u32(offset + 8) != 320:
            continue
        start = offset - 40
        require(start >= 16 and u32(start) == 3, f'{path}: invalid text argument')
        pointer = u32(start + 4)
        require(boundary <= pointer < len(data), f'{path}: invalid text pointer')
        speaker_tag, speaker_value = u32(start + 8), u32(start + 12)
        require((speaker_tag == 3 and boundary <= speaker_value < len(data)) or
                (speaker_tag == speaker_value == 0), f'{path}: invalid speaker argument')
        result.append(dict(operand=start + 4, line=source_line, text=string(pointer)))
    return result


def main():
    metadata = load(ROOT / 'table_metadata.json')
    choices = {row['id']: row for row in load(ROOT / 'data' / 'choice_mapping.json')}
    expected = {}
    rows = []
    for path in sorted((ROOT / 'text_port').glob('*.json')):
        for row in load(path):
            ident = f'{path.stem}:text:{row["jp_offset"]:08X}'
            require(ident not in expected, f'duplicate JSON ID {ident}')
            expected[ident] = [row['jp'], row['en'], row['ru']]
            rows.append(row)
    for ident, meta in metadata.items():
        if meta['kind'] == 'choice_candidate':
            match = choices.get(ident, {})
            expected[ident] = [bytes.fromhex(meta['raw_hex']).decode('cp932'),
                               match.get('en', ''), match.get('ru', '')]
    seen = {}
    for path in sorted((ROOT / 'md_tables').glob('*.md')):
        for ident, values in mdrows(path):
            require(ident not in seen, f'duplicate Markdown ID {ident}')
            require(ident in expected and values[:3] == expected[ident],
                    f'Markdown/JSON mismatch: {ident}')
            seen[ident] = values
    require(set(seen) == set(expected) == set(metadata), 'ID coverage differs')
    for name in {ident.split(':')[0] for ident in metadata}:
        original = (JP / (name + '.sob')).read_bytes()
        sha = hashlib.sha256(original).hexdigest()
        for ident, meta in metadata.items():
            if ident.startswith(name + ':'):
                require(meta['original_sha256'] == sha, f'JP hash differs: {name}')
                if meta['kind'] == 'text':
                    raw = bytes.fromhex(meta['raw_hex'])
                    offset = meta['text_offset']
                    require(original[offset:offset + len(raw)] == raw,
                            f'JP payload differs: {ident}')
    catalogs = {lang: {path.name: oldrows(path, enc)
                       for path in folder.iterdir() if path.is_file()}
                for lang, folder, enc in [('en', EN, 'cp1252'), ('ru', RU, 'cp1251')]}
    # Resolve both languages against EN argument positions, as in the original mapping.
    used = {'en': set(), 'ru': set()}
    for row in rows:
        if not row.get('source_file'):
            continue
        refs = row.get('source_refs') or [dict(source_file=row['source_file'],
                    source_operand=row.get('source_operand'), source_line=row.get('source_line'))]
        for lang in used:
            if not row.get(lang):
                continue
            for ref in refs:
                if not ref.get(lang + '_mapped', True):
                    continue
                candidates = [entry for entry in catalogs['en'][ref['source_file']]
                              if (entry['operand'] == ref['source_operand']
                                  if isinstance(ref.get('source_operand'), int)
                                  else entry['line'] == ref['source_line'])]
                require(len(candidates) == 1, f'ambiguous source: {ref}')
                key = (ref['source_file'], candidates[0]['operand'])
                require(any(x['operand'] == key[1] for x in catalogs[lang][key[0]]),
                        f'missing {lang} display call: {key}')
                used[lang].add(key)
    report_dir = ROOT / 'reports' / '2026-11-28'
    summary = load(report_dir / 'summary.json')
    result = dict(main_files=len(list((ROOT / 'md_tables').glob('*.md'))),
                  main_rows=len(seen), text_rows=len(rows), mapped_choice_rows=len(choices),
                  markdown_matches_json=True, original_sob_hashes_unchanged=True,
                  original_text_payloads_unchanged=True,
                  TL_filled=sum(bool(v[3].strip()) for v in seen.values()),
                  TLE_filled=sum(bool(v[4].strip()) for v in seen.values()))
    require(len(seen) == summary['all_main_rows'], 'main row count differs')
    require(len(rows) == summary['text_rows'], 'text row count differs')
    for lang, label in [('en', 'english'), ('ru', 'russian')]:
        residual = {(name, row['operand']): row for name, entries in catalogs[lang].items()
                    for row in entries if (name, row['operand']) not in used[lang]}
        exported = csvrows(report_dir / f'unmatched_{label}.csv')
        require(set(residual) == {(r['source_file'], int(r['operand'])) for r in exported},
                f'{lang}: unmatched CSV differs from current mappings')
        count = sum(bool(row['text'].strip()) for row in residual.values())
        require(count == summary[lang + '_without_jp_nonempty'], f'{lang}: residual count differs')
        result[lang + '_without_jp_nonempty'] = count
        require(sum(not v[1 if lang == 'en' else 2].strip() for v in seen.values()) ==
                summary['all_main_empty_' + lang], f'{lang}: empty count differs')
    for ident, values in seen.items():
        require(values[1] not in ('Date_hide', 'Date_show') and
                values[2] not in ('Date_hide', 'Date_show'), f'resource used as dialogue: {ident}')
    extras = sum(1 for folder in ['additional_jp_md', 'ascii_labels_md']
                 for path in (ROOT / 'extras' / folder).glob('*.md') for _ in mdrows(path))
    require(extras == summary['additional_jp_rows'] + summary['additional_ascii_rows'],
            'extra row count differs')
    result['extra_rows'] = extras
    result['choice_table_rows'] = len(seen) - len(rows)
    result['status'] = 'passed'
    (ROOT / 'reports' / 'verification.json').write_text(
        json.dumps(result, ensure_ascii=False, indent=2) + '\n', encoding='utf8')
    print(json.dumps(result, ensure_ascii=False, indent=2))


if __name__ == '__main__':
    main()
