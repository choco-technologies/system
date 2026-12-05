#!/usr/bin/env python3
"""Generate views/system.html, the 480 × 700 view rented from PhoneUI."""

TABS = ['Przegląd', 'Pamięć', 'Dyski', 'Moduły', 'Informacje']
CPU_SAMPLES = 16
MEMORY_ROWS = 6
DISK_ROWS = 4
MODULE_ROWS = 12

print('''<!doctype html>
<html lang="pl">
<head>
<meta charset="utf-8">
<title>System</title>
<link rel="stylesheet" href="fonts/inter.css">
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{background:#0d1926;color:#edf6fd;font:16px Inter,sans-serif}
#screen{position:relative;width:480px;height:700px;overflow:hidden;background:#0d1926}
.title{position:absolute;left:24px;top:17px;width:432px;height:43px;font-size:32px;font-weight:600;line-height:43px}
.tab{position:absolute;top:75px;width:83px;height:46px;border-radius:12px;background:#172b3b;text-align:center;line-height:46px;color:#bad0df;font-size:12px;font-weight:600}
.tab.selected,.tab:active{background:#24514f;color:#c3ffe8}
.page{position:absolute;left:20px;top:143px;width:440px;height:535px}
.inactive{opacity:0;pointer-events:none}
.card,.row{position:absolute;left:0;width:440px;border-radius:16px;background:#142839;border:1px solid #264153}
.caption,.label,.muted,.large,.detail{position:absolute;white-space:nowrap;overflow:hidden}
.caption{height:20px;font-size:12px;font-weight:600;line-height:19px;color:#a6c1d2}
.label{height:26px;font-size:18px;font-weight:600;line-height:25px}
.muted{height:22px;font-size:13px;line-height:21px;color:#a6c1d2}
.large{height:42px;font-size:29px;font-weight:600;line-height:41px}
.detail{height:23px;font-size:15px;line-height:22px;color:#d4e5ef}
.graph-cell{position:absolute;width:18px;height:12px;border-radius:3px;background:#203d4b}
.graph-cell.on{background:#60e0b8}
.meter{position:absolute;top:89px;width:35px;height:7px;border-radius:3px;background:#284355}
.meter.on{background:#60e0b8}
.row{height:70px}
.toolbar{position:absolute;left:0;top:0;width:440px;height:41px}
.action{position:absolute;width:100px;height:37px;border-radius:11px;background:#224256;text-align:center;font-size:13px;font-weight:600;line-height:37px}
.action:active{background:#356e6c}
.action.disabled{opacity:.42}
#module-list{position:absolute;left:0;top:47px;width:440px;height:419px;overflow-y:auto;overflow-x:hidden}
.module-content{position:relative;width:440px;height:660px}
.module-row{height:51px}
</style>
</head>
<body>
<div id="screen">
<div class="title">System</div>''')
for i, tab in enumerate(TABS):
    print(f'<div id="tab{i}" class="tab{" selected" if i == 0 else ""}" style="left:{20 + i * 89}px">{tab}</div>')

print('''<div class="page" id="page0">
  <div class="card" style="top:0;height:218px">
    <div class="caption" style="left:19px;top:15px;width:260px">OBCIĄŻENIE CPU</div>
    <div class="large" id="cpu-value" style="left:19px;top:36px;width:200px">—</div>
    <div class="muted" style="left:19px;top:82px;width:395px">100% odpowiada jednemu w pełni zajętemu rdzeniowi</div>''')
for i in range(CPU_SAMPLES):
    for level in range(5):
        print(f'    <div class="graph-cell" id="g{i}-{level}" style="left:{19 + i * 25}px;top:{183 - level * 14}px"></div>')
print('''  </div>
  <div class="card" style="top:232px;height:114px">
    <div class="caption" style="left:19px;top:14px;width:360px">UŻYCIE PAMIĘCI ALOKATORA</div>
    <div class="large" id="mem-total" style="left:19px;top:34px;width:398px">Brak danych</div>''')
for i in range(10):
    print(f'    <div class="meter" id="meter{i}" style="left:{19 + i * 40}px"></div>')
print('''  </div>
  <div class="card" style="top:360px;height:94px">
    <div class="caption" style="left:19px;top:13px;width:280px">CZAS PRACY</div>
    <div class="large" id="overview-uptime" style="left:19px;top:33px;width:398px">0h 00m 00s</div>
  </div>
</div>''')

print('<div class="page inactive" id="page1">')
print('  <div class="label" id="mem-status" style="left:12px;top:3px;width:410px">Brak dostępnych statystyk pamięci</div>')
for i in range(MEMORY_ROWS):
    print(f'''  <div class="row inactive" id="mem{i}" style="top:{i * 82}px">
    <div class="label" id="mem{i}-name" style="left:16px;top:6px;width:392px">Pula pamięci</div>
    <div class="detail" id="mem{i}-value" style="left:16px;top:29px;width:220px">0 KiB wolne z 0 KiB</div>
    <div class="muted" id="mem{i}-detail" style="left:16px;top:47px;width:400px">Największy wolny blok  0 KiB</div>
  </div>''')
print('</div>')

print('''<div class="page inactive" id="page2">
  <div class="toolbar">
    <div class="label" style="left:4px;top:6px;width:320px">Zamontowane nośniki</div>
    <div class="action" id="disk-refresh" style="left:340px;top:0">Odśwież</div>
  </div>
  <div class="muted" id="disk-status" style="left:12px;top:57px;width:412px">Brak zamontowanych nośników</div>''')
for i in range(DISK_ROWS):
    print(f'''  <div class="row inactive" id="disk{i}" style="top:{48 + i * 102}px;height:88px">
    <div class="label" id="disk{i}-name" style="left:16px;top:10px;width:392px">/mnt/vol</div>
    <div class="detail" id="disk{i}-value" style="left:16px;top:35px;width:408px">0 MiB wolne z 0 MiB</div>
    <div class="muted" id="disk{i}-detail" style="left:16px;top:55px;width:408px">0% zajęte  ·  blok 4096 B</div>
  </div>''')
print('</div>')

print('''<div class="page inactive" id="page3">
  <div class="toolbar">
    <div class="label" style="left:4px;top:6px;width:260px">Katalog modułów</div>
    <div class="muted" id="module-range" style="left:260px;top:9px;width:176px;text-align:right">Odczyt modułów…</div>
  </div>
  <div id="module-list"><div class="module-content">''')
for i in range(MODULE_ROWS):
    print(f'''    <div class="row module-row inactive" id="mod{i}" style="top:{i * 55}px">
      <div class="label" id="mod{i}-name" style="left:15px;top:2px;width:401px">system</div>
      <div class="muted" id="mod{i}-detail" style="left:15px;top:24px;width:401px">0.1.0  ·  załadowany</div>
    </div>''')
print('''  </div></div>
  <div class="action disabled" id="module-prev" style="left:0;top:478px">← Wstecz</div>
  <div class="action disabled" id="module-next" style="left:340px;top:478px">Dalej →</div>
</div>''')

print('<div class="page inactive" id="page4">')
info = [
    ('board', 'Płyta'), ('mcu', 'Procesor'), ('build', 'Identyfikator obrazu'),
    ('dmod', 'Wersja DMOD'), ('app', 'Wersja aplikacji System'), ('uptime', 'Czas pracy'),
]
for i, (key, title) in enumerate(info):
    print(f'''  <div class="row" style="top:{i * 81}px">
    <div class="caption" style="left:16px;top:8px;width:400px">{title}</div>
    <div class="label" id="info-{key}" style="left:16px;top:30px;width:407px">Brak danych</div>
  </div>''')
print('''</div>
</div>
<script src="dmod.js"></script>
<script>
/* Runtime strings use this glyph set in addition to the text in the HTML. */
const CHARS = ' 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz!#$%&()*+,-./:;=?@[]_{}…·—–←→ĄĆĘŁŃÓŚŹŻąćęłńóśźż';
function shown(element, visible) {
    if (visible) element.classList.remove('inactive');
    else element.classList.add('inactive');
}
function selected(element, active) {
    if (active) element.classList.add('on');
    else element.classList.remove('on');
}
function text(id, property, initial) {
    const element = document.getElementById(id);
    dmod.prop(property, initial);
    dmod.onchange(property, () => element.innerText = dmod.get(property));
}
function button(id, event, value) {
    document.getElementById(id).addEventListener('click', () => dmod.emit(event, value));
}
function dataRow(id) {
    const element = document.getElementById(id);
    dmod.prop(id + '.on', 0);
    dmod.onchange(id + '.on', () => shown(element, dmod.get(id + '.on')));
    text(id + '-name', id + '.name', '');
    text(id + '-detail', id + '.detail', '');
}

dmod.prop('page', 0);
function bindTab(i) {
    const tab = document.getElementById('tab' + i);
    const page = document.getElementById('page' + i);
    tab.addEventListener('click', () => dmod.emit('tab', i));
    dmod.onchange('page', () => {
        const active = dmod.get('page') === i;
        shown(page, active);
        if (active) tab.classList.add('selected');
        else tab.classList.remove('selected');
    });
}''')
for i in range(len(TABS)):
    print(f'bindTab({i});')

print('''
text('cpu-value', 'cpu.value', '—');
text('mem-total', 'mem.total', 'Brak danych');
dmod.prop('uptime', '0h 00m 00s');
dmod.onchange('uptime', () => {
    const value = dmod.get('uptime');
    document.getElementById('overview-uptime').innerText = value;
    document.getElementById('info-uptime').innerText = value;
});

function bindSample(i) {
    const property = 'cpu' + i + '.value';
    dmod.prop(property, 0);
    for (let level = 0; level < 5; level++) {
        const cell = document.getElementById('g' + i + '-' + level);
        const threshold = level * 20 + 1;
        dmod.onchange(property, () => selected(cell, dmod.get(property) >= threshold));
    }
}
function bindMeter(i) {
    const cell = document.getElementById('meter' + i);
    const threshold = i * 10 + 1;
    dmod.onchange('mem.percent', () => selected(cell, dmod.get('mem.percent') >= threshold));
}
dmod.prop('mem.percent', 0);''')
for i in range(CPU_SAMPLES):
    print(f'bindSample({i});')
for i in range(10):
    print(f'bindMeter({i});')
print('''
text('mem-status', 'mem.status', 'Brak dostępnych statystyk pamięci');
text('disk-status', 'disk.status', 'Brak zamontowanych nośników');
button('disk-refresh', 'disk.refresh', 0);''')
for prefix, count in [('mem', MEMORY_ROWS), ('disk', DISK_ROWS), ('mod', MODULE_ROWS)]:
    for i in range(count):
        idv = f'{prefix}{i}'
        print(f"dataRow('{idv}');")
        if prefix != 'mod':
            print(f"text('{idv}-value', '{idv}.value', '');")
print('''
text('module-range', 'module.range', 'Odczyt modułów…');
dmod.prop('module.start', 0);
dmod.onchange('module.start', () => document.getElementById('module-list').scrollTop = 0);
function bindPager(id, direction) {
    const element = document.getElementById('module-' + id);
    const property = 'module.' + id;
    dmod.prop(property, 0);
    dmod.onchange(property, () => {
        if (dmod.get(property)) element.classList.remove('disabled');
        else element.classList.add('disabled');
    });
    element.addEventListener('click', () => {
        if (dmod.get(property)) dmod.emit('module.page', direction);
    });
}
bindPager('prev', -1);
bindPager('next', 1);
''')
for key, _ in info[:-1]:
    print(f"text('info-{key}', 'info.{key}', 'Brak danych');")
print('</script>\n</body>\n</html>')
