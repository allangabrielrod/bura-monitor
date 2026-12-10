// The phone setup page (design: SetupPortal). Served offline, so it uses the
// phone's own fonts and inline icons.
#pragma once
#include <pgmspace.h>

static const char PORTAL_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<title>bura</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{background:#0D1117;color:#F8FAFC;font:400 15px/22px 'Plus Jakarta Sans',system-ui,sans-serif;max-width:480px;margin:0 auto;min-height:100vh;display:flex;flex-direction:column}
main{flex:1;padding:20px;display:flex;flex-direction:column;gap:16px}
button,input{font:inherit;color:inherit}
button{cursor:pointer}
.top{display:flex;justify-content:space-between;align-items:center;font:800 20px/24px system-ui;letter-spacing:-.03em}
.top span+span{font:600 12px/16px system-ui;color:#A08E7A;letter-spacing:0}
.bars{display:flex;gap:4px;margin-top:10px}.bars i{flex:1;height:4px;border-radius:9px;background:#2D3748}.bars i.on{background:#F59E0B}
h1{font:800 24px/30px system-ui}.sub{color:#D8C3AD;margin-top:4px}
.list{background:#161B22;border:1px solid #1F242C;border-radius:12px;overflow:hidden}
.row{display:flex;align-items:center;gap:12px;min-height:52px;padding:0 14px;border-bottom:1px solid #1F242C;width:100%;background:none;border-width:0 0 1px;text-align:left}
.row.sel{background:#221E17}.row b{flex:1;font-weight:600;font-size:16px;overflow-wrap:anywhere}
.row small{display:block;font-size:12px;color:#A08E7A}
.pass{padding:0 14px 14px;background:#221E17;display:flex;flex-direction:column;gap:6px;font:600 13px/16px system-ui;color:#D8C3AD}
.field{display:flex;align-items:center;gap:10px;height:48px;flex:none;padding:0 12px;background:#161B22;border:2px solid #2D3748;border-radius:10px}
.field:focus-within{border-color:#F59E0B}
.pass .field{background:#0D1117}
.field input{flex:1;min-width:0;background:none;border:0;outline:0;font-size:16px}
.label{font:700 13px/16px system-ui;color:#D8C3AD}
.chips{display:flex;flex-wrap:wrap;gap:8px}
.chip{height:36px;padding:0 12px;border:1px solid #F59E0B;border-radius:99px;background:#221E17;font:700 14px/18px system-ui}
.chip span{color:#A08E7A;margin-left:8px}
.add{width:40px;height:40px;border:1px solid #2D3748;border-radius:10px;background:#0D1117;color:#F59E0B;font-size:22px}
.seg{display:flex;gap:4px;padding:4px;background:#161B22;border:1px solid #1F242C;border-radius:10px}
.seg button{flex:1;height:40px;border:0;border-radius:8px;background:none;color:#DFE2EB;font:700 14px/18px system-ui}
.seg button.on{background:#F59E0B;color:#0D1117}
.themes{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
.themes button{height:52px;padding:6px;border:2px solid;border-radius:10px;display:flex;flex-direction:column;justify-content:space-between}
.themes i{display:block;height:8px;border-radius:99px}
footer{position:sticky;bottom:0;background:#0D1117;border-top:1px solid #1F242C;padding:12px 20px max(20px,env(safe-area-inset-bottom));display:flex;gap:8px}
.cta{flex:1;height:52px;border:0;border-radius:12px;background:#F59E0B;color:#0D1117;font:800 16px/20px system-ui}
.cta:disabled{opacity:.4}
.topics{display:flex;flex-wrap:wrap;gap:8px}
.topics button{border:1px solid #2D3748;border-radius:999px;background:none;color:inherit;padding:9px 14px;font:inherit}
.topics button.on{border-color:#F59E0B;background:#F59E0B;color:#0D1117;font-weight:700}
.back{width:52px;height:52px;border:1px solid #2D3748;border-radius:12px;background:#161B22;font-size:20px}
.done{flex:1;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:12px;text-align:center}
.done div{width:72px;height:72px;border-radius:99px;background:#10B981;color:#0D1117;font-size:36px;display:flex;align-items:center;justify-content:center}
.done p{color:#D8C3AD;max-width:280px}
</style></head><body><main id="main"></main><footer id="foot"></footer>
<script>
const $ = (tag, props = {}, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
const STRINGS = {
  'Searching for networks…': ['Procurando redes…', 'Buscando redes…'],
  'Password': ['Senha', 'Clave'],
  'Show password': ['Mostrar senha', 'Mostrar clave'],
  'Home Wi-Fi': ['Wi-Fi de casa', 'Wi-Fi de casa'],
  'Choose the network bura will use.': ['Escolha a rede que o bura vai usar.', 'Elige la red que usará bura.'],
  'Add': ['Adicionar', 'Añadir'],
  'Stocks': ['Ações', 'Acciones'],
  'Choose what to follow. Up to 12 assets.': ['Escolha o que acompanhar. Até 12 ativos.', 'Elige qué seguir. Hasta 12 activos.'],
  'Search any stock, fund or currency': ['Buscar ação, fundo ou moeda', 'Buscar acción, fondo o moneda'],
  'Results': ['Resultados', 'Resultados'],
  'Nothing found.': ['Nada encontrado.', 'No se encontró nada.'],
  'Search': ['Buscar', 'Buscar'],
  'Selected': ['Selecionadas', 'Seleccionadas'],
  'Suggestions': ['Sugestões', 'Sugerencias'],
  'City': ['Cidade', 'Ciudad'],
  'For the weather and the clock.': ['Para o tempo e o relógio.', 'Para el tiempo y el reloj.'],
  'Search any city': ['Buscar qualquer cidade', 'Buscar cualquier ciudad'],
  'Searching…': ['Procurando…', 'Buscando…'],
  'Selected city': ['Cidade selecionada', 'Ciudad seleccionada'],
  'The search failed. Type again to retry.': ['A busca falhou. Digite de novo para tentar.', 'La búsqueda falló. Escribe de nuevo para reintentar.'],
  'No city with that name.': ['Nenhuma cidade com esse nome.', 'Ninguna ciudad con ese nombre.'],
  'Connecting…': ['Conectando…', 'Conectando…'],
  'Could not connect. Check the password and try again.': ['Não deu para conectar. Confira a senha e tente de novo.', 'No se pudo conectar. Revisa la clave e inténtalo de nuevo.'],
  'Preferences': ['Preferências', 'Preferencias'],
  'You can change this later on the device.': ['Dá para mudar depois no aparelho.', 'Puedes cambiarlo luego en el aparato.'],
  'Currency': ['Moeda', 'Moneda'],
  'News': ['Notícias', 'Noticias'],
  'Refresh every': ['Atualizar a cada', 'Actualizar cada'],
  'Theme': ['Tema', 'Tema'],
  'Settings sent': ['Configuração enviada', 'Configuración enviada'],
  'Now look at bura. It is connecting to {}, and this network will disappear from your phone. That is normal.': ['Agora olhe para o bura. Ele está se conectando à {}, e esta rede vai sumir do celular. É normal.', 'Ahora mira bura. Se está conectando a {}, y esta red desaparecerá del móvil. Es normal.'],
  'bura is already using the new settings.': ['O bura já está usando os novos ajustes.', 'bura ya usa los nuevos ajustes.'],
  'To change something later, open the address shown in Settings on the device.': ['Para mudar algo depois, abra o endereço que aparece em Ajustes no aparelho.', 'Para cambiar algo luego, abre la dirección que aparece en Ajustes en el aparato.'],
  'Could not send. Check the connection to bura and try again.': ['Não deu para enviar. Confira a conexão com o bura e tente de novo.', 'No se pudo enviar. Revisa la conexión con bura e inténtalo de nuevo.'],
  'Step {} of {}': ['Passo {} de {}', 'Paso {} de {}'],
  'Done': ['Concluído', 'Listo'],
  'Save and Connect': ['Salvar e Conectar', 'Guardar y Conectar'],
  'Save': ['Salvar', 'Guardar'],
  'Continue': ['Continuar', 'Continuar'],
  'Choose the network and type the password (8 characters or more).': ['Escolha a rede e digite a senha (8 caracteres ou mais).', 'Elige la red y escribe la clave (8 caracteres o más).'],
  'Choose at least one asset.': ['Escolha ao menos um ativo.', 'Elige al menos un activo.'],
  'Choose your city from the list.': ['Escolha a cidade na lista.', 'Elige tu ciudad en la lista.'],
  'Back': ['Voltar', 'Volver'],
};
// The English string is the key; C.lang is 0 Portuguese, 1 English, 2 Spanish.
const t = (key, ...values) => {
  const text = C.lang === 1 ? key : STRINGS[key][C.lang ? 1 : 0];
  return values.reduce((out, v) => out.replace('{}', () => v), text);
};
let C, step = 0, first = 0, nets = null, ssid = '', pass = '', query = '';

const title = (h, sub) => $('div', {}, $('h1', { textContent: h }), $('p', { className: 'sub', textContent: sub }));
const label = text => $('span', { className: 'label', textContent: text });
const field = props => $('div', { className: 'field' }, $('input', props));

async function scan() {
  try {
    const r = await (await fetch('/scan')).json();
    if (r.pending) return setTimeout(scan, 1500);
    nets = r.list; render();
  } catch { setTimeout(scan, 3000); }
}

function wifi() {
  const list = $('div', { className: 'list' });
  if (!nets) list.append($('div', { className: 'row', textContent: t('Searching for networks…') }));
  for (const n of nets || []) {
    const sel = n.name === ssid;
    list.append($('button', { className: 'row' + (sel ? ' sel' : ''), onclick: () => { ssid = n.name; pass = ''; render(); } },
      $('b', { textContent: n.name }), $('span', { textContent: n.open ? '' : '🔒' })));
    if (sel && !n.open) {
      const input = field({ type: 'password', value: pass, maxLength: 64, autocomplete: 'off', ariaLabel: t('Password'), oninput: e => pass = e.target.value });
      const eye = $('button', { type: 'button', textContent: '👁', ariaLabel: t('Show password'), style: 'background:none;border:0', onclick: () => { const i = input.firstChild; i.type = i.type === 'password' ? 'text' : 'password'; } });
      input.append(eye);
      list.append($('div', { className: 'pass' }, t('Password'), input));
    }
  }
  return [title(t('Home Wi-Fi'), t('Choose the network bura will use.')), list];
}

let stockHits = null, stockTimer = 0;
async function findAssets(q, list) {
  try {
    const r = await (await fetch('/assets?q=' + encodeURIComponent(q), { headers: { 'X-Bura': '1' } })).json();
    if (q !== query.trim()) return;
    if (!r.pending) { stockHits = r; return list(); }
  } catch (e) { /* the link drops for a moment now and then */ }
  if (q === query.trim()) stockTimer = setTimeout(() => findAssets(q, list), 700);
}
function stocks() {
  const chips = $('div', { className: 'chips' });
  C.assets.forEach((a, i) => chips.append($('button', { className: 'chip', onclick: () => { C.assets.splice(i, 1); render(); } }, a[2], $('span', { textContent: '✕' }))));
  const heading = $('div', {}), list = $('div', { className: 'list' });
  const note = text => $('p', { textContent: text });
  const add = a => {
    C.assets.push(a.slice(0, 3));
    // Back to the suggestions once something is picked.
    query = ''; stockHits = null; clearTimeout(stockTimer); render();
  };
  const row = a => $('div', { className: 'row' }, $('b', {}, a[2], $('small', { textContent: a[3] ? a[1] + ' · ' + a[3] : a[1] })),
    $('button', { className: 'add', textContent: '+', ariaLabel: t('Add') + ' ' + a[2], disabled: C.assets.length >= 12, onclick: () => add(a) }));
  const fill = () => {
    const searching = query.trim().length > 0;
    heading.replaceChildren(label(searching ? t('Results') : t('Suggestions')));
    if (searching && !stockHits) return list.replaceChildren(note(t('Searching…')));
    if (searching && stockHits.error) return list.replaceChildren(note(t('The search failed. Type again to retry.')));
    const rows = (searching ? stockHits.list : C.popular).filter(a => !C.assets.some(b => b[0] === a[0]));
    list.replaceChildren(...(rows.length ? rows.map(row) : [note(t('Nothing found.'))]));
  };
  fill();
  const type = e => {
    query = e.target.value; stockHits = null;
    clearTimeout(stockTimer);
    const q = query.trim();
    if (q) stockTimer = setTimeout(() => findAssets(q, fill), 500);
    fill();
  };
  return [title(t('Stocks'), t('Choose what to follow. Up to 12 assets.')),
    field({ placeholder: t('Search any stock, fund or currency'), value: query, maxLength: 30, ariaLabel: t('Search'), oninput: type }),
    label(t('Selected') + ' (' + C.assets.length + ')'), chips, heading, list];
}

// The device searches for the phone, which may have no internet during setup.
let cityQuery = null, found = null, timer = 0;
async function search(q, list) {
  try {
    const r = await (await fetch('/cities?q=' + encodeURIComponent(q), { headers: { 'X-Bura': '1' } })).json();
    if (q !== cityQuery.trim()) return;
    if (!r.pending) { found = r; return list(); }
  } catch (e) { /* the link drops for a moment now and then */ }
  if (q === cityQuery.trim()) timer = setTimeout(() => search(q, list), 700);
}
function city() {
  if (cityQuery === null) cityQuery = C.city;
  const list = $('div', { className: 'list' });
  const row = (name, region, on, pick) => $('button', { className: 'row' + (on ? ' sel' : ''), onclick: pick }, $('b', { textContent: name }, $('small', { textContent: region })));
  const note = text => $('p', { textContent: text });
  const fill = () => {
    if (!found) return list.replaceChildren(...(cityQuery.trim().length > 1 && !C.picked ? [note(t('Searching…'))] : C.picked ? [row(C.city, C.region || t('Selected city'), true, () => {})] : []));
    if (found.error) return list.replaceChildren(note(t('The search failed. Type again to retry.')));
    if (!found.list.length) return list.replaceChildren(note(t('No city with that name.')));
    list.replaceChildren(...found.list.map(c => row(c.name, c.region, false,
      () => { C.city = cityQuery = c.name; C.region = c.region; C.lat = c.lat; C.lon = c.lon; C.picked = true; found = null; clearTimeout(timer); render(); })));
  };
  fill();
  const type = e => {
    cityQuery = e.target.value; found = null; C.picked = false;
    clearTimeout(timer);
    const q = cityQuery.trim();
    if (q.length > 1) timer = setTimeout(() => search(q, fill), 500);
    fill();
  };
  return [title(t('City'), t('For the weather and the clock.')),
    field({ value: cityQuery, maxLength: 30, placeholder: t('Search any city'), ariaLabel: t('City'), onfocus: e => e.target.select(), oninput: type }), list];
}

function prefs() {
  const seg = (names, key) => $('div', { className: 'seg' }, ...names.map((n, i) => $('button', { className: C[key] === i ? 'on' : '', textContent: n, onclick: () => { C[key] = i; render(); } })));
  const grid = $('div', { className: 'themes' }, ...C.themes.map(([name, bg, card, acc, up, down], i) => {
    const bar = $('i', { style: `width:60%;background:${acc}` });
    const dots = $('span', { style: 'display:flex;gap:4px' }, $('i', { style: `width:8px;background:${up}` }), $('i', { style: `width:8px;background:${down}` }), $('i', { style: `flex:1;background:${card}` }));
    return $('button', { ariaLabel: name, style: `background:${bg};border-color:${i === C.theme ? '#F59E0B' : card}`, onclick: () => { C.theme = i; render(); } }, bar, dots);
  }));
  // At least one category stays selected.
  const topics = $('div', { className: 'topics' }, ...C.topics.map((name, i) => $('button', { className: C.nt >> i & 1 ? 'on' : '', textContent: name, ariaPressed: String(!!(C.nt >> i & 1)), onclick: () => { C.nt = (C.nt ^ 1 << i) || C.nt; render(); } })));
  return [title(t('Preferences'), t('You can change this later on the device.')), label(t('Currency')), seg(['R$', 'US$', '€'], 'cur'),
    label(t('Refresh every')), seg(['1 min', '5 min', '15 min', '30 min'], 'iv'), label(t('Theme') + ' · ' + C.themes[C.theme][0]), grid, label(t('News')), topics];
}

const sent = () => [$('div', { className: 'done' }, $('div', { textContent: '✓' }), $('h1', { textContent: t('Settings sent') }),
  $('p', { textContent: C.setup ? t('Now look at bura. It is connecting to {}, and this network will disappear from your phone. That is normal.', ssid) : t('bura is already using the new settings.') }),
  $('p', { textContent: t('To change something later, open the address shown in Settings on the device.') }))];

const STEPS = [wifi, stocks, city, prefs];

function go(n) {
  step = n; query = '';
  if (C.setup && n < 4) fetch('/step?n=' + n);
  render(); scrollTo(0, 0);
}

// Joins the home network right after the first step: cities are searched
// through it, and a wrong password shows up where it can be fixed.
let joined = '';
async function join(button) {
  const key = ssid + '\n' + pass;
  if (joined === key) return go(1);
  button.disabled = true; button.textContent = t('Connecting…');
  const headers = { 'X-Bura': '1' };
  let state = 'connecting';
  try { await fetch('/join', { method: 'POST', headers, body: new URLSearchParams({ ssid, pass }) }); } catch (e) {}
  for (let i = 0; i < 40 && state === 'connecting'; i++) {
    await new Promise(done => setTimeout(done, 1000));
    try { state = (await (await fetch('/join', { headers })).json()).state; } catch (e) { /* the access point may change channel */ }
  }
  if (state === 'ok') { joined = key; return go(1); }
  render();
  alert(t('Could not connect. Check the password and try again.'));
}
async function send() {
  const body = new URLSearchParams({ ssid, pass, assets: C.assets.map(a => a[0] + '\t' + a[1]).join('\n'), city: C.city.trim(), cur: C.cur, iv: C.iv, theme: C.theme, nt: C.nt });
  if (C.lat !== undefined) { body.set('lat', C.lat); body.set('lon', C.lon); }
  try {
    const r = await fetch('/save', { method: 'POST', headers: { 'X-Bura': '1' }, body });
    if (!r.ok) throw 0;
    go(4);
  } catch { alert(t('Could not send. Check the connection to bura and try again.')); }
}

function render() {
  const main = document.getElementById('main'), foot = document.getElementById('foot');
  const focused = document.activeElement?.getAttribute('aria-label');
  const total = 4 - first;
  const head = $('div', {}, $('div', { className: 'top' }, $('span', { textContent: 'bura' }), $('span', { textContent: step < 4 ? t('Step {} of {}', step - first + 1, total) : t('Done') })),
    $('div', { className: 'bars' }, ...Array.from({ length: total }, (_, k) => $('i', { className: k + first <= step ? 'on' : '' }))));
  main.replaceChildren(head, ...(step < 4 ? STEPS[step]() : sent()));
  if (focused) main.querySelector(`input[aria-label="${focused}"]`)?.focus();
  foot.hidden = step === 4;
  foot.style.display = step === 4 ? 'none' : '';
  const open = nets?.find(n => n.name === ssid)?.open;
  const ok = [() => ssid && (open || pass.length >= 8), () => C.assets.length, () => C.picked, () => true];
  const cta = $('button', { className: 'cta', textContent: step === 3 ? (C.setup ? t('Save and Connect') : t('Save')) : t('Continue'), onclick: () => {
    if (!ok[step]()) return alert(t(['Choose the network and type the password (8 characters or more).', 'Choose at least one asset.', 'Choose your city from the list.'][step]));
    if (step === 0) return join(cta);
    step === 3 ? send() : go(step + 1);
  } });
  foot.replaceChildren(...(step > first ? [$('button', { className: 'back', textContent: '←', ariaLabel: t('Back'), onclick: () => go(step - 1) })] : []), cta);
}

fetch('/config').then(r => r.json()).then(c => {
  C = c;
  C.picked = !!C.city;
  document.documentElement.lang = ['pt-BR', 'en', 'es'][C.lang];
  if (C.setup) scan(); else step = first = 1;
  render();
});
</script></body></html>)HTML";
