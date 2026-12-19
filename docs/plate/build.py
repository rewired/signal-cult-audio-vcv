"""Build the self-contained Plate chapter from Rack panels."""
from pathlib import Path
import base64

def build(site=None):
    here = Path(__file__).resolve().parent
    page = (here / 'guide.in.html').read_text(encoding='utf-8')
    for theme in ('light', 'dark'):
        data = base64.b64encode((here / (theme + '.png')).read_bytes()).decode()
        page = page.replace('@@' + theme + '@@', 'data:image/png;base64,' + data)
    if site:
        dest = site / 'plate/index.html'
        dest.parent.mkdir(exist_ok=True, parents=True)
        page = page.replace('Drift.html#', '../drift/#').replace('FilterCult.html#', '../filtercult/#')
    else:
        dest = here.parents[1] / 'Plate.html'
    dest.write_text(page, encoding='utf-8')

if __name__ == '__main__':
    build()
