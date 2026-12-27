"""将内置章节导出为离线可检索的通读本。只使用 Python 标准库。"""
from base64 import b64encode
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
chapters = sorted((json.loads(f.read_text(encoding="utf-8-sig")) for f in
    (ROOT / 'story/chapters').glob('*.json')), key=lambda chapter: chapter['order'])
assert len(set(c['id'] for c in chapters)) == len(chapters)
payload = json.dumps(chapters, ensure_ascii=False, separators=(',', ':')).replace('<', r'\u003c')
icon = b64encode((ROOT / 'art/gouzu.png').read_bytes()).decode()
html = (ROOT / 'tools/reader.html').read_text(encoding='utf8')
output = ROOT / 'outputs/Gouzu-Story.html'
output.parent.mkdir(exist_ok=True)
output.write_text(html.replace('__EMBLEM__',icon).replace('__SCRIPT__',payload), encoding='utf8')
print(output)
