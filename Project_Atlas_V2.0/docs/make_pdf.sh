#!/bin/bash
# Regenerate docs/USER_MANUAL.pdf from USER_MANUAL.md.
# Requires: python3 + python3-markdown, libreoffice (soffice).
set -e
cd "$(dirname "$0")"

python3 - << 'PYEOF'
import markdown
md = open('USER_MANUAL.md', encoding='utf-8').read()
body = markdown.markdown(md, extensions=['tables', 'fenced_code', 'sane_lists'])
html = f"""<!DOCTYPE html>
<html><head><meta charset="utf-8">
<style>
  body {{ font-family: 'DejaVu Sans', sans-serif; font-size: 10pt; margin: 2cm; line-height: 1.45; color: #111; }}
  h1 {{ color: #0b4f8a; border-bottom: 2px solid #0b4f8a; padding-bottom: 4px; font-size: 16pt; }}
  h2 {{ color: #0b4f8a; font-size: 13pt; margin-top: 18px; }}
  h3 {{ font-size: 11pt; }}
  table {{ border-collapse: collapse; width: 100%; margin: 10px 0; }}
  th, td {{ border: 1px solid #999; padding: 5px 8px; text-align: left; vertical-align: top; }}
  th {{ background: #e8f0f8; }}
  code {{ font-family: 'DejaVu Sans Mono', monospace; background: #f2f2f2; padding: 0 3px; }}
  pre {{ background: #f2f2f2; padding: 8px; border: 1px solid #ddd; }}
  hr {{ border: none; border-top: 1px solid #bbb; margin: 14px 0; }}
  ul, ol {{ margin: 6px 0 6px 20px; }}
</style></head>
<body>{body}</body></html>"""
open('/tmp/atlas_manual.html', 'w', encoding='utf-8').write(html)
PYEOF

soffice --headless --convert-to pdf /tmp/atlas_manual.html --outdir "$PWD" >/dev/null
mv -f atlas_manual.pdf USER_MANUAL.pdf
echo "Wrote $PWD/USER_MANUAL.pdf"
