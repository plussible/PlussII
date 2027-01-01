"""Run with python3 EditorRecoveryTest.py /path/to/pluss-bi."""
import json
import http.cookiejar
import subprocess
import sys
import tempfile
import zipfile
from contextlib import contextmanager
from pathlib import Path
from urllib.request import Request, build_opener, HTTPCookieProcessor
from urllib.error import HTTPError
from urllib.parse import urlencode


@contextmanager
def editor(path, *flags):
    with subprocess.Popen([sys.argv[1], '--no-browser', *flags, path], stdout=subprocess.PIPE, text=True) as child:
        try:
            url = child.stdout.readline().strip().split()[-1]
            origin, token = url.split('/?token=')
            browser = build_opener(HTTPCookieProcessor(http.cookiejar.CookieJar()))
            with browser.open(url, timeout=10) as page:
                assert 'SameSite=Strict' in page.headers['Set-Cookie']
                assert 'HttpOnly' in page.headers['Set-Cookie']
                assert 'frame-ancestors' in page.headers['Content-Security-Policy']
            def call(route, data=None, status=200, recovery=None, **extra):
                headers = {'X-PlussBI-Client':'editor', 'Origin':origin, 'X-PlussBI-Filename':'sales.csv', **extra}
                body = urlencode(data).encode() if isinstance(data, dict) else data
                try:
                    with browser.open(Request(origin+'/api/'+route, body, headers), timeout=15) as response:
                        assert status == response.status, route
                        if recovery:
                            assert response.headers['X-PlussBI-Recovery'] == recovery
                        return json.load(response)
                except HTTPError as err:
                    assert err.code == status, (route, err.code, err.read())
            yield call
        finally:
            child.terminate()
            child.wait(timeout=5)


def rejected(path):
    with subprocess.Popen([sys.argv[1], '--no-browser', path], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True) as proc:
        try:
            output, error = proc.communicate(timeout=4)
            assert proc.returncode == 1 and 'pluss bi:' in error, (output, error)
        finally:
            if proc.poll() is None:
                proc.terminate()


with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    path = root/'Sales.pbw'
    workspace = json.dumps({'ribbon':'view', 'draft':'[value] * 2'}).encode()
    with editor(path) as call:
        call('state', status=403, Host='invalid.local')
        call('save', {}, 403, Origin='https://example.org')
        call('state', status=403, **{'X-PlussBI-Client':'', 'X-PlussBI-Token':'wrong'})
        call('import', b'code,cost\nA,2.5\nB,4.0\n', **{'X-PlussBI-Filename':'costs.csv'})
        call('import', b'region,value\nEast,10\nWest,20\n')
        call('formula/column', {'name':'amount','expression':'[value] * 2'})
        call('report', {'action':'bind','index':0,'group':'region','measure':'amount'})
        call('save', workspace)
    # Reopen the same assets with a version 6 single-plot manifest.
    legacy = json.loads(path.read_text())
    legacy['version'] = 6
    page = legacy['report']['pages'][0]
    page.update(page.pop('visuals')[0])
    for field in ('selected', 'width', 'height', 'columns', 'rows', 'cell'):
        del page[field]
    path.write_text(json.dumps(legacy))
    with editor(path) as call:
        migrated = call('report')
        assert float(migrated['summary']['total']) == 60
        assert len(migrated['report']['pages'][0]['visuals']) == 1
        call('report', {'action':'insert','index':0,'group':'region','measure':'value','plot':'line'})
        call('report', {'action':'resizeVisual','index':0,'visual':1,'width':4,'height':28})
        call('report', {'action':'moveVisual','index':0,'visual':1,'to':0})
        call('report', {'action':'layout','index':0,'columns':2,'rows':2})
        call('report', {'action':'placeVisual','index':0,'visual':1,'to':4})
        call('report', {'action':'rename','index':0,'name':'Recovered'})
    # Answered at launch: --resume opens the unsaved changes with no question, --discard drops them.
    kept = Path(str(path)+'.recovery')
    saved_changes = kept.read_bytes()
    with editor(path, '--resume') as call:
        assert call('start')['status'] == 'ready'
        assert call('report')['report']['pages'][0]['name'] == 'Recovered'
    kept.write_bytes(saved_changes)
    with editor(path, '--discard') as call:
        assert call('start')['status'] == 'ready'
        assert call('report')['report']['pages'][0]['name'] != 'Recovered'
    assert not kept.exists()
    kept.write_bytes(saved_changes)
    with editor(path) as call:
        assert call('start')['status'] == 'recovery'
        call('state', status=409)
        assert call('start', {'decision':'restore'})['status'] == 'ready'
        assert call('report')['report']['pages'][0]['name'] == 'Recovered'
        assert call('report')['report']['pages'][0]['selected'] == '1'
        assert call('state')['workspace'] == workspace.decode()
        assert len(call('state')['tables']) == 2
        assert 'amount' not in call('undo', {})['columns']
        assert 'amount' in call('redo', {})['columns']
        package = Path(call('convert', workspace)['path'])
        call('save', workspace)
    assert not Path(str(path)+'.recovery').exists()
    assert package.suffix == '.pbi'
    with zipfile.ZipFile(package) as archive:
        assert archive.read('data/0.parquet').startswith(b'PAR1')
        assert b'.assets' not in archive.read('project.json')
    moved = root/'moved'/'portable.pbi'
    moved.parent.mkdir()
    package.rename(moved)
    with editor(moved) as call:
        plots = call('report')
        assert float(plots['summary']['total']) == 60
        assert float(plots['others']['0']['summary']['total']) == 30
        restored = plots['report']['pages'][0]
        assert restored['columns'] == restored['rows'] == '2' and restored['visuals'][1]['cell'] == '4'
        first = plots['report']['pages'][0]['visuals'][0]
        assert first['plot'] == 'line' and first['width'] == '4' and first['height'] == '28'
        assert len(call('state')['tables']) == 2
        call('report', {'action':'rename','index':0,'name':'Portable'})
    with editor(moved) as call:
        assert call('start', {'decision':'restore'})['status'] == 'ready'
        call('save', workspace)
    with editor(moved) as call:
        assert call('report')['report']['pages'][0]['name'] == 'Portable'
        unpacked = Path(call('convert', workspace)['path'])
    with editor(unpacked) as call:
        assert float(call('report')['summary']['total']) == 60
        call('report', {'action':'rename','index':0,'name':'Discard'})
    with editor(unpacked) as call:
        assert call('start', {'decision':'saved'})['status'] == 'ready'
        assert call('report')['report']['pages'][0]['name'] == 'Portable'
    shared = root/'shared.pbw'
    shared.write_bytes(path.read_bytes())
    with editor(shared) as call:
        prompt = call('start')
        assert prompt['status'] == 'source'
        call('start', {'decision':'allow','path':'not requested'}, 400)
        prompt = call('start', {'decision':'allow','path':prompt['path']})
        assert prompt['status'] == 'source'
        assert call('start', {'decision':'allow','path':prompt['path']})['status'] == 'ready'
        call('save', workspace)
    with editor(shared) as call:
        assert call('start')['status'] == 'source'
    with editor(root/'blocked.pbw') as call:
        blocked = root/'blocked.pbw.recovery'
        blocked.mkdir()
        change = call('report', {'action':'add','index':0}, recovery='failed')
        assert len(change['report']['pages']) == 2
        blocked.rmdir()
        call('save', workspace)
    with editor(root/'blocked.pbw') as call:
        assert len(call('report')['report']['pages']) == 2
    with editor(root/'draft.pbw') as call:
        call('workspace', workspace)
    with editor(root/'draft.pbw') as call:
        assert call('start', {'decision':'restore'})['status'] == 'ready'
        assert call('state')['workspace'] == workspace.decode()
    damaged = root / 'incomplete.pbi'
    damaged.write_bytes(moved.read_bytes()[:32])
    rejected(damaged)
    with zipfile.ZipFile(moved) as archive, zipfile.ZipFile(damaged, 'w') as copy:
        for entry in archive.namelist():
            copy.writestr(entry if entry != 'data/0.parquet' else 'unexpected.parquet', archive.read(entry))
    rejected(damaged)
    broken = root / 'unknown.pbw'
    broken.write_text(json.dumps({'version': -1}))
    rejected(broken)
    # The project keeps its table as parquet; a stored file that is no longer that table is refused.
    next((root / 'Sales.pbw.assets' / 'tables').glob('sales.*')).write_bytes(b'not the saved table')
    rejected(path)
    print('Restart, undo, recovery, package, unpack, session and approval checks passed.')
