#!/usr/bin/env python3
"""从上传的 Chromium PDF 中提取正文（Type3 子集字体 + ToUnicode CMap）。
不依赖第三方库，仅用标准库 zlib/re。输出 UTF-8 文本，供剧情改编使用。"""
import re, sys, zlib, os, json

def parse_objects(data):
    objs = {}
    for m in re.finditer(rb'(?m)^(\d+)\s+0\s+obj\b', data):
        num = int(m.group(1)); start = m.end()
        s_pos = data.find(b'stream', start, start + 30000)
        e_pos = data.find(b'endobj', start)
        if s_pos != -1 and (e_pos == -1 or s_pos < e_pos):
            head = data[start:s_pos].rstrip()
            lm = re.search(rb'/Length\s+(\d+)(?!\s+\d+\s+R)', head)
            ds = s_pos + 6
            if data[ds:ds+2] == b'\r\n': ds += 2
            elif data[ds:ds+1] in (b'\n', b'\r'): ds += 1
            if lm:
                raw = data[ds:ds + int(lm.group(1))]
            else:
                lm2 = re.search(rb'/Length\s+(\d+)\s+0\s+R', head)
                if lm2:
                    ln = int(objs[int(lm2.group(1))]['head'].strip())
                    raw = data[ds:ds + ln]
                else:
                    raw = data[ds:data.find(b'endstream', ds)]
            objs[num] = {'head': head, 'stream': raw}
        else:
            objs[num] = {'head': (data[start:e_pos] if e_pos != -1 else data[start:start+2000]).strip(), 'stream': None}
    return objs

def decode_stream(obj):
    raw = obj.get('stream')
    if raw is None: return b''
    if b'FlateDecode' in obj['head']:
        try: return zlib.decompress(raw)
        except Exception: return b''
    return raw

def parse_tounicode(txt):
    mp = {}
    def hx_to_str(h):
        if len(h) % 4 == 0 and len(h) >= 4:
            return ''.join(chr(int(h[i:i+4], 16)) for i in range(0, len(h), 4))
        if len(h) % 2 == 0:
            return ''.join(chr(int(h[i:i+2], 16)) for i in range(0, len(h), 2))
        return ''
    for m in re.finditer(rb'beginbfchar(.*?)endbfchar', txt, re.S):
        for a, b in re.findall(rb'<([0-9A-Fa-f]+)>\s*<([0-9A-Fa-f]+)>', m.group(1)):
            mp[a.decode().upper()] = hx_to_str(b.decode())
    for m in re.finditer(rb'beginbfrange(.*?)endbfrange', txt, re.S):
        body = m.group(1)
        for a, b, c in re.findall(rb'<([0-9A-Fa-f]+)>\s*<([0-9A-Fa-f]+)>\s*<([0-9A-Fa-f]+)>', body):
            lo, hi = int(a, 16), int(b, 16)
            base = int(c, 16); width = len(c)
            for k in range(lo, hi + 1):
                try: ch = chr(base + (k - lo))
                except ValueError: ch = ''
                mp[format(k, '0%dx' % len(a)) .upper()] = ch
        # bfrange arrays are rare in this PDF; ignore gracefully
    return mp

def unescape_pdf_string(s):
    out = bytearray(); i = 0
    while i < len(s):
        c = s[i]
        if c == 0x5c and i + 1 < len(s):
            i += 1; n = s[i]
            mp = {ord('n'):10, ord('r'):13, ord('t'):9, ord('b'):8, ord('f'):12, ord('('):40, ord(')'):41, ord('\\'):92}
            if n in mp: out.append(mp[n]); i += 1
            elif 48 <= n <= 55:
                oct_digits = bytes([n]); i += 1
                for _ in range(2):
                    if i < len(s) and 48 <= s[i] <= 55: oct_digits += bytes([s[i]]); i += 1
                    else: break
                out.append(int(oct_digits, 8) & 255)
            elif n == 13:
                i += 1
                if i < len(s) and s[i] == 10: i += 1
            elif n == 10: i += 1
            else: out.append(n); i += 1
        else:
            out.append(c); i += 1
    return bytes(out)

def extract(pdf_path, out_path):
    data = open(pdf_path, 'rb').read()
    objs = parse_objects(data)
    # page tree walk
    root_ref = int(re.search(rb'/Root\s+(\d+)\s+0\s+R', data[data.rfind(b'trailer'):]).group(1))
    pages_obj = int(re.search(rb'/Pages\s+(\d+)\s+0\s+R', objs[root_ref]['head']).group(1))
    page_ids = []
    def walk(n):
        h = objs[n]['head']
        km = re.search(rb'/Kids\s*\[([^\]]+)\]', h)
        if km:
            for r in re.findall(rb'(\d+)\s+0\s+R', km.group(1)): walk(int(r))
        elif re.search(rb'/Type\s*/Page\b', h): page_ids.append(n)
    walk(pages_obj)
    font_cache = {}
    def get_font_map(obj_id):
        if obj_id in font_cache: return font_cache[obj_id]
        h = objs[obj_id]['head']
        m = re.search(rb'/ToUnicode\s+(\d+)\s+0\s+R', h)
        mp = {}
        if m:
            txt = decode_stream(objs[int(m.group(1))])
            mp = parse_tounicode(txt)
        font_cache[obj_id] = mp
        return mp
    pages_text = []
    all_glyphs = []
    tok_re = re.compile(rb'/(F\d+)\s+([-\d.]+)\s+Tf|([-\d.]+)\s+([-\d.]+)\s+([-\d.]+)\s+([-\d.]+)\s+([-\d.]+)\s+([-\d.]+)\s+Tm|([-\d.]+)\s+([-\d.]+)\s+Td|<([0-9A-Fa-f\s]+)>\s*Tj|\(((?:\\.|[^\\)])*)\)\s*Tj')
    for pi, pid in enumerate(page_ids):
        ph = objs[pid]['head']
        # font map from page resources: /Fname obj 0 R
        fonts = {m.group(1).decode(): int(m.group(2)) for m in re.finditer(rb'/(F\d+)\s+(\d+)\s+0\s+R', ph)}
        cm = re.search(rb'/Contents\s+(\d+)\s+0\s+R', ph)
        if not cm: continue
        content = decode_stream(objs[int(cm.group(1))])
        glyphs = []
        cur_font = None
        for bm in re.finditer(rb'BT(.*?)ET', content, re.S):
            block = bm.group(1)
            lx = ly = 0.0; size = 12.0; font_name = cur_font
            for t in tok_re.finditer(block):
                s = t.group(0)
                if t.group(1):
                    font_name = t.group(1).decode(); size = abs(float(t.group(2)))
                elif t.group(3) is not None:
                    a, b, c, d, e, f = [float(t.group(i)) for i in range(3, 9)]
                    lx, ly = e, f
                elif t.group(9) is not None:
                    lx += float(t.group(9)); ly += float(t.group(10))
                elif t.group(11) is not None:
                    if not font_name: continue
                    fobj = fonts.get(font_name)
                    if fobj is None: continue
                    mp = get_font_map(fobj)
                    hx = re.sub(rb'\s+', b'', t.group(11)).decode().upper()
                    # codespace is 1-byte for the Type3 subsets in this PDF
                    text = ''
                    for i in range(0, len(hx), 2):
                        code = hx[i:i+2]
                        ch = mp.get(code)
                        if ch is None:
                            ch = mp.get(code.lstrip('0') or '0', '')
                        text += ch
                    if text:
                        glyphs.append({'x': lx, 'y': ly, 'size': size, 'text': text, 'font': font_name})
                    cur_font = font_name
                elif t.group(12) is not None:
                    if not font_name: continue
                    fobj = fonts.get(font_name)
                    if fobj is None: continue
                    mp = get_font_map(fobj)
                    raw = unescape_pdf_string(t.group(12))
                    text = ''.join(mp.get(format(b, '02X'), '') for b in raw)
                    if text:
                        glyphs.append({'x': lx, 'y': ly, 'size': size, 'text': text, 'font': font_name})
                    cur_font = font_name
        # 去重（有些文本带描边/阴影会重复绘制），并聚类为行
        seen = set(); uniq = []
        for g in glyphs:
            k = (round(g['x'], 1), round(g['y'], 1), g['text'])
            if k in seen: continue
            seen.add(k); uniq.append(g)
        # 按 y 聚类（容差 4）
        uniq.sort(key=lambda g: (g['y'], g['x']))
        lines = []
        for g in uniq:
            if lines and abs(g['y'] - lines[-1]['y']) <= max(2.5, g['size'] * 0.22):
                lines[-1]['g'].append(g)
            else:
                lines.append({'y': g['y'], 'g': [g]})
        out_lines = []
        for ln in lines:
            gs = sorted(ln['g'], key=lambda g: g['x'])
            # 去掉因粗体渲染导致的近似重叠
            ded = []
            for g in gs:
                if ded and abs(g['x'] - ded[-1]['x']) < 1.0 and g['text'] == ded[-1]['text']: continue
                ded.append(g)
            txt = ''.join(g['text'] for g in ded).strip()
            if txt: out_lines.append((round(ln['y'], 1), txt))
        pages_text.append((pi + 1, out_lines))
        all_glyphs.append(glyphs)
    with open(out_path, 'w', encoding='utf-8') as f:
        for pno, lines in pages_text:
            f.write('\n\n==================== 第 %d 页 ====================\n' % pno)
            for y, txt in lines:
                f.write(txt + '\n')
    return pages_text, all_glyphs

if __name__ == '__main__':
    pdf = sys.argv[1] if len(sys.argv) > 1 else 'uploads/狗族_工附晨曦 (1)-1798035273673.pdf'
    out = sys.argv[2] if len(sys.argv) > 2 else 'novel_extracted.txt'
    pages, glyphs = extract(pdf, out)
    print('pages', len(pages), 'glyph runs', sum(len(g) for g in glyphs), 'lines', sum(len(l) for _, l in pages))
    for pno, lines in pages[:2]:
        print('\n--- page', pno, 'lines', len(lines), '---')
        for y, t in lines[:30]: print('%7.1f %s' % (y, t[:120]))
