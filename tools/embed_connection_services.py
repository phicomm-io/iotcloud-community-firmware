"""Mount the connection settings using the locked page's command transport."""
from pathlib import Path

EXTENSION = Path(__file__).resolve().parents[1] / 'common/web/connection_services.js'


def embed_connection_services(page, before=None):
    script = b'<script>' + EXTENSION.read_bytes() + b'</script>'
    if before is not None:
        position = before
    elif page.count(b'UI.start(') == 1:
        position = page.rfind(b'<script>', 0, page.index(b'UI.start('))
    else:
        position = page.rfind(b'</body>')
    if position < 0:
        raise ValueError('Missing connection settings insertion point')
    return page[:position] + script + page[position:]
