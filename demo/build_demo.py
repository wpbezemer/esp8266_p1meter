#!/usr/bin/env python3
"""Maakt de live demo: de echte webinterface uit webui.h met een nep-API (mock.js).

Gebruik: python3 demo/build_demo.py <uitvoer.html> <versie>
"""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def patch(html, old, new):
    if html.count(old) != 1:
        sys.exit(f'build_demo: verwacht precies 1x {old!r} in de webinterface')
    return html.replace(old, new)


def main():
    out, version = sys.argv[1], sys.argv[2]
    src = open(os.path.join(ROOT, 'esp8266_p1meter', 'webui.h'), encoding='utf-8').read()
    html = src.split('R"rawliteral(', 1)[1].split(')rawliteral"', 1)[0]
    mock = open(os.path.join(ROOT, 'demo', 'mock.js'), encoding='utf-8').read().replace('__VERSION__', version)

    # Routes via # in plaats van het pad (GitHub Pages kent /info, /settings ... niet)
    html = patch(html, "let p=location.pathname.replace(/\\/$/,'')||'/';", "let p=location.hash.slice(1)||'/';")
    html = patch(html, "history.pushState(0,'',a.getAttribute('href'));route()", "location.hash=a.getAttribute('href')")
    html = patch(html, "window.onpopstate=route;", "window.onhashchange=route;")
    html = patch(html, '<title>P1 Meter</title>', '<meta name="robots" content="noindex"><title>Demo · P1 Meter</title>')

    banner = ('<div style="background:#4f46e5;color:#fff;text-align:center;padding:8px 16px;font-size:14px">'
              '<b>Demo</b> · <span data-nl="Nepgegevens, dit is geen echte P1 meter." data-en="Simulated data, this is not a real P1 meter.">'
              'Nepgegevens, dit is geen echte P1 meter.</span> '
              '<a style="color:#fff" href="https://wpbezemer.github.io/esp8266_p1meter/">Installeren</a> · '
              '<a style="color:#fff" href="https://github.com/wpbezemer/esp8266_p1meter">GitHub</a></div>')
    html = patch(html, '<body>', '<body>' + banner)
    html = patch(html, '<script>', '<script>\n' + mock + '\n</script>\n<script>')
    # Bannertekst in de taal van de pagina
    html = html.replace('</body>', '<script>document.querySelectorAll("[data-en]").forEach(e=>{if(LANG=="en")e.textContent=e.dataset.en})</script></body>', 1)

    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    open(out, 'w', encoding='utf-8').write(html)
    print(f'demo: {out} ({len(html)} bytes, v{version})')


if __name__ == '__main__':
    main()
