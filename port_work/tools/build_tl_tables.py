"""Generate clean translation tables (tl_tables/) and markup tables (markup_tables/).

Usage: python tools/build_tl_tables.py
Reads md_tables/*.md, splits each JP string into PREFIX, JP_TEXT, POSTFIX, MEDFIX,
writes markup_tables/<name>.md and tl_tables/<name>.md (preserving any existing TL/TLE),
and verifies 100% lossless round-trip reconstruction of JP.
"""
from pathlib import Path
import html
import re

ROOT = Path(__file__).resolve().parents[1]
MD_DIR = ROOT / 'md_tables'
TL_DIR = ROOT / 'translation' / 'tl_tables'
MARKUP_DIR = ROOT / 'markup_tables'

# Patterns for prefix, postfix, and in-body control sequences
HEADER_RE = re.compile(r'(#[^\\$]+(?:\\[A-Za-z0-9_]+)?\$&)')
TAG_RE = re.compile(r'(<[^>]+>\\?)')
MEDFIX_RE = re.compile(r'(#[^\\$]+(?:\\[A-Za-z0-9_]+)?\$&|<[^>]+>\\?|\\　|\\(?=[「『（(])|\\)')


def esc(text: str) -> str:
    """Escape Markdown table special characters and HTML entities consistently."""
    s = html.escape(text, quote=False)
    s = s.replace('\\', '&#92;').replace('|', '&#124;').replace('\n', '&#10;')
    s = s.replace('\u3000', '&#12288;') if s.startswith('\u3000') else s
    return s


def esc_full(text: str) -> str:
    """Escape text for Markdown table cell, keeping Japanese fullwidth spaces readable except leading."""
    s = html.escape(text, quote=False)
    s = s.replace('\\', '&#92;').replace('|', '&#124;').replace('\n', '&#10;')
    return s


def split_jp(jp: str, is_choice: bool):
    if is_choice:
        return '', jp, '', ''

    pos = 0
    prefix_parts = []

    # 1. Speaker/voice header at start
    m = HEADER_RE.match(jp, pos)
    if m:
        prefix_parts.append(m.group(1))
        pos = m.end()

    # 2. Leading control tags like <8>\ or <-4>\
    while True:
        m = TAG_RE.match(jp, pos)
        if not m:
            break
        prefix_parts.append(m.group(1))
        pos = m.end()

    # 3. Leading fullwidth space indent
    while pos < len(jp) and jp[pos] == '\u3000':
        prefix_parts.append('\u3000')
        pos += 1

    prefix = ''.join(prefix_parts)

    # 4. Trailing $
    end = len(jp)
    postfix = ''
    if end > pos and jp[end - 1] == '$':
        postfix = '$'
        end -= 1

    middle = jp[pos:end]

    # 5. Extract medfixes from middle
    clean_parts = []
    medfixes = []
    last = 0
    clean_len = 0
    for m in MEDFIX_RE.finditer(middle):
        chunk = middle[last:m.start()]
        clean_parts.append(chunk)
        clean_len += len(chunk)
        medfixes.append((clean_len, m.group(0)))
        last = m.end()
    clean_parts.append(middle[last:])
    jp_text = ''.join(clean_parts)

    medfix_str = '; '.join(f'@{idx}:{tok}' for idx, tok in medfixes)
    return prefix, jp_text, postfix, medfix_str


def reconstruct_jp(prefix: str, jp_text: str, postfix: str, medfix_str: str) -> str:
    if not medfix_str:
        return prefix + jp_text + postfix
    items = []
    for part in medfix_str.split('; '):
        at_idx, tok = part.split(':', 1)
        items.append((int(at_idx[1:]), tok))
    out = []
    last = 0
    for idx, tok in items:
        out.append(jp_text[last:idx])
        out.append(tok)
        last = idx
    out.append(jp_text[last:])
    return prefix + ''.join(out) + postfix


def extract_speaker(prefix: str) -> str:
    """Extract speaker name (and optional volume/size tags) from JP prefix."""
    if not prefix:
        return ''
    parts = []
    m = HEADER_RE.match(prefix)
    if m:
        header = m.group(1)
        # Strip leading '#' and trailing '$&' (and optional '\VOICE_ID')
        name = header[1:-2].split('\\', 1)[0]
        parts.append(name)
    tags = TAG_RE.findall(prefix)
    if tags:
        clean_tags = ' '.join(t.rstrip('\\') for t in tags)
        parts.append(clean_tags)
    return ' '.join(parts)


def process_all():
    TL_DIR.mkdir(exist_ok=True)
    MARKUP_DIR.mkdir(exist_ok=True)

    total_rows = 0
    tl_preserved = 0
    tle_preserved = 0
    medfix_rows = 0

    for md_path in sorted(MD_DIR.glob('*.md')):
        lines = md_path.read_text(encoding='utf8').splitlines()
        title = lines[0] if lines and lines[0].startswith('#') else f'# {md_path.stem}.sob'

        tl_lines = [
            title,
            '',
            'Очищенный японский текст (`Original` = `JP_TEXT`). Управляющие символы вынесены в `markup_tables/`.',
            '',
            '| Speaker | Original | TL | TLE |',
            '| --- | --- | --- | --- |',
        ]
        mk_lines = [
            title,
            '',
            'Разбор управляющих конструкций `JP`: `PREFIX` + `JP_TEXT` (с `MEDFIX`) + `POSTFIX`.',
            '',
            '| PREFIX | JP_TEXT | POSTFIX | MEDFIX |',
            '| --- | --- | --- | --- |',
        ]

        for line in lines:
            m = re.search(r'<!-- id:([^ ]+) -->', line)
            if not m:
                continue
            ident = m.group(1)
            cells = line.split('|')[1:-1]
            assert len(cells) == 5, f'{md_path}: expected 5 columns'
            jp_raw = cells[0].strip().split('-->', 1)[1].lstrip(' ')
            jp = html.unescape(jp_raw)
            tl = html.unescape(cells[3].strip())
            tle = html.unescape(cells[4].strip())

            is_choice = ':choice:' in ident
            prefix, jp_text, postfix, medfix_str = split_jp(jp, is_choice)

            # Verify lossless round-trip
            rebuilt = reconstruct_jp(prefix, jp_text, postfix, medfix_str)
            assert rebuilt == jp, f'Round-trip mismatch in {ident}: {rebuilt!r} != {jp!r}'

            total_rows += 1
            if tl:
                tl_preserved += 1
            if tle:
                tle_preserved += 1
            if medfix_str:
                medfix_rows += 1

            id_tag = f'<!-- id:{ident} -->'
            # Prefix cell in markup table: escape leading fullwidth spaces as &#12288;
            prefix_esc = esc_full(prefix).replace('\u3000', '&#12288;')
            jp_text_esc = esc_full(jp_text)
            postfix_esc = esc_full(postfix)
            medfix_esc = esc_full(medfix_str).replace('\u3000', '&#12288;')

            speaker_esc = esc_full(extract_speaker(prefix))
            tl_esc = esc_full(tl)
            tle_esc = esc_full(tle)

            tl_lines.append(f'| {speaker_esc} | {jp_text_esc} | {tl_esc} | {tle_esc} |')
            mk_lines.append(f'| {id_tag} {prefix_esc} | {jp_text_esc} | {postfix_esc} | {medfix_esc} |')

        (TL_DIR / md_path.name).write_text('\n'.join(tl_lines) + '\n', encoding='utf8')
        (MARKUP_DIR / md_path.name).write_text('\n'.join(mk_lines) + '\n', encoding='utf8')

    print(f'Processed {total_rows} rows across {len(list(MD_DIR.glob("*.md")))} files.')
    print(f'Preserved TL: {tl_preserved}, TLE: {tle_preserved}. Rows with MEDFIX: {medfix_rows}.')
    print('100% lossless JP round-trip verified!')


if __name__ == '__main__':
    process_all()
