/**
 * @file web_editor_page.h
 * @brief Page « Éditeur de matrice » (/matrix) : HTML/CSS/JS statique, servi tel quel
 *
 * La page ne contient aucune donnée de l'appareil : tout passe par l'API /api/anim*
 * (voir web_interface.h). Elle est envoyée en deux morceaux autour de WEB_STYLES, la
 * feuille de style du tableau de bord, pour garder le même rendu sans la dupliquer.
 */
#ifndef WEB_EDITOR_PAGE_H
#define WEB_EDITOR_PAGE_H

/// Début du document, jusqu'à l'ouverture de <style> (suivi de WEB_STYLES)
static constexpr const char* EDITOR_PAGE_HEAD =
    "<!DOCTYPE html><html lang='fr'><head><meta charset='utf-8'>"
    "<meta name='viewport' content='width=device-width, initial-scale=1'>"
    "<title>Éditeur de matrice</title><style>";

/// Suite : styles propres à l'éditeur, corps de page et script
static constexpr const char* EDITOR_PAGE_BODY = R"EDITOR(
body{padding-top:24px}
.tabs{display:flex;gap:8px;max-width:900px;margin:0 auto 18px}
.tabs a{flex:1;text-align:center;padding:12px;border-radius:12px 12px 0 0;background:rgba(255,255,255,.55);color:#333;text-decoration:none;font-weight:700}
.tabs a.on{background:#fff;color:#b71c1c}
.card{margin-bottom:18px}
h2{color:#b71c1c;margin-bottom:12px;font-size:1.25em}
.muted{color:#777;font-size:.9em}
.anim-item{display:flex;align-items:center;gap:8px;padding:8px 0;border-bottom:1px solid #eee;flex-wrap:wrap}
.anim-item .nm{flex:1;font-weight:700;min-width:120px}
.anim-item button{padding:6px 10px;font-size:.9em}
.editor{display:flex;gap:18px;flex-wrap:wrap;align-items:flex-start;margin:14px 0}
#grid{display:grid;grid-template-columns:repeat(8,1fr);gap:3px;width:min(86vw,360px);aspect-ratio:1;background:#222;padding:5px;border-radius:10px;touch-action:none;user-select:none}
#grid div{border-radius:4px;border:1px solid rgba(255,255,255,.12);cursor:crosshair}
.side{flex:1;min-width:230px}
.toolbar,.palette,.framebar{display:flex;flex-wrap:wrap;gap:6px;margin-bottom:10px;align-items:center}
.toolbar button,.framebar button,.sw{padding:7px 11px;font-size:.92em}
button.tool{background:#eee;color:#333}
button.tool.on{background:linear-gradient(135deg,#43a047,#66bb6a);color:#fff}
.sw{width:36px;height:36px;border:3px solid #ccc;border-radius:8px;padding:0;background-clip:padding-box}
#picker{width:46px;height:36px;padding:2px;cursor:pointer}
.sw.on{border-color:#1b5e20;box-shadow:0 0 0 2px #a5d6a7}
.sw:hover{transform:none;box-shadow:0 0 0 2px #ccc}
#frames{display:flex;gap:8px;overflow-x:auto;padding:6px 2px 10px}
.fr{flex:0 0 auto;text-align:center;font-size:.8em;cursor:pointer;padding:4px;border:3px solid transparent;border-radius:8px}
.fr.on{border-color:#43a047;background:#e8f5e9}
.fr canvas{display:block;width:56px;height:56px;image-rendering:pixelated;background:#222;border-radius:4px}
#prev{width:96px;height:96px;image-rendering:pixelated;background:#222;border-radius:8px}
label.f{display:flex;gap:8px;align-items:center;margin-bottom:10px;font-weight:700;color:#1b5e20;flex-wrap:wrap}
label.f input[type=text]{flex:1;min-width:160px}
input[type=number]{width:90px}
#toast{position:fixed;left:50%;bottom:20px;transform:translateX(-50%);background:#1b5e20;color:#fff;padding:12px 20px;border-radius:10px;font-weight:700;opacity:0;transition:opacity .25s;pointer-events:none;z-index:99;max-width:90vw}
#toast.err{background:#c62828}#toast.show{opacity:1}
</style></head><body>
<div id='toast'></div>
<nav class='tabs'><a href='/'>📊 Tableau de bord</a><a class='on' href='/matrix'>🎨 Éditeur de matrice</a></nav>
<div class='container'>
<section class='card'>
  <h2>🎞️ Mes animations</h2>
  <div id='list'></div>
  <p class='muted' id='empty' hidden>Aucune animation pour l'instant. Créez-en une ci-dessous !</p>
  <div class='actions' style='justify-content:flex-start'><button id='newBtn'>＋ Nouvelle animation</button></div>
</section>
<section class='card'>
  <h2>✏️ Éditeur <span class='muted' id='dirty'></span></h2>
  <label class='f'>Nom <input type='text' id='name' maxlength='20' placeholder='Ex. : Mon sapin'></label>
  <div class='editor'>
    <div id='grid'></div>
    <div class='side'>
      <div class='toolbar'>
        <button class='tool on' data-tool='pen'>✏️ Crayon</button>
        <button class='tool' data-tool='erase'>🧽 Gomme</button>
        <button class='tool' data-tool='fill'>🪣 Remplir</button>
        <button class='tool' id='clearBtn'>🗑️ Vider</button>
      </div>
      <div class='muted'>Couleurs (la première = éteint)</div>
      <div class='palette' id='palette'></div>
      <div class='toolbar'>
        <input type='color' id='picker' title='Modifier la couleur choisie'>
        <button class='tool' id='addColor'>＋ Couleur</button>
      </div>
      <div class='muted'>Aperçu</div>
      <canvas id='prev' width='8' height='8'></canvas>
      <label class='f' style='margin:10px 0 0;font-weight:400'><input type='checkbox' id='live' checked> 📡 Afficher en direct sur la matrice</label>
    </div>
  </div>
  <div class='muted'>Images (cliquez pour éditer)</div>
  <div id='frames'></div>
  <div class='framebar'>
    <button class='tool' id='addFrame'>＋ Image vide</button>
    <button class='tool' id='dupFrame'>⧉ Dupliquer</button>
    <button class='tool' id='delFrame'>✕ Supprimer</button>
    <button class='tool' id='leftFrame'>◀</button>
    <button class='tool' id='rightFrame'>▶</button>
    <label class='f' style='margin:0 0 0 8px'>Durée <input type='number' id='ms' min='40' max='10000' step='10'> ms</label>
    <button class='tool' id='allMs'>Pour toutes</button>
  </div>
  <div class='actions' style='justify-content:flex-start'>
    <button id='saveBtn'>💾 Enregistrer</button>
    <button id='playBtn' class='apply' style='margin-left:0'>▶ Enregistrer et jouer</button>
    <button id='copyBtn' class='tool'>📄 Enregistrer une copie</button>
    <button id='delBtn' class='danger'>🗑️ Supprimer l'animation</button>
  </div>
</section>
</div>
<script>
'use strict';
const $ = id => document.getElementById(id);
const DEFAULT_PALETTE = ['#000000','#ff0000','#00ff00','#0000ff','#ffff00','#ff00ff','#00ffff','#ffffff'];
const MAX_COLORS = 16, MAX_FRAMES = 32;
let anim, cur = 0, color = 1, tool = 'pen', dirty = false, painting = false, last = -1, liveBusy = false, livePending = false;

const blank = () => new Array(64).fill(0);
const newAnim = () => ({id: null, name: '', palette: DEFAULT_PALETTE.slice(), frames: [{ms: 300, px: blank()}]});

function toast(msg, err) {
  const t = $('toast'); t.textContent = msg; t.className = 'show' + (err ? ' err' : '');
  clearTimeout(toast.h); toast.h = setTimeout(() => t.className = '', 2600);
}
async function api(path, opts) {
  const r = await fetch(path, opts); const txt = await r.text();
  if (!r.ok) throw new Error(txt || r.statusText);
  return txt;
}
function setDirty(v) { dirty = v; $('dirty').textContent = v ? '(modifications non enregistrées)' : ''; }

// --- Liste ---
async function loadList() {
  const list = JSON.parse(await api('/api/anims')); const box = $('list'); box.textContent = '';
  $('empty').hidden = list.length > 0;
  for (const a of list) {
    const row = document.createElement('div'); row.className = 'anim-item';
    const nm = document.createElement('span'); nm.className = 'nm'; nm.textContent = a.name;
    const info = document.createElement('span'); info.className = 'muted'; info.textContent = a.frames + ' image' + (a.frames > 1 ? 's' : '');
    row.append(nm, info, btn('✏️ Modifier', () => edit(a.id)), btn('▶ Jouer', () => play(a.id)), btn('🗑️', () => remove(a.id, a.name), 'danger'));
    box.append(row);
  }
}
function btn(label, fn, cls) { const b = document.createElement('button'); b.textContent = label; if (cls) b.className = cls; b.onclick = fn; return b; }
async function edit(id) {
  if (dirty && !confirm('Abandonner les modifications non enregistrées ?')) return;
  try {
    const a = JSON.parse(await api('/api/anim?id=' + id));
    anim = {id, name: a.name, palette: a.palette, frames: a.frames.map(f => ({ms: f.ms, px: f.px.split('').map(c => parseInt(c, 16))}))};
    cur = 0; color = Math.min(1, anim.palette.length - 1); setDirty(false); renderAll();
    $('name').scrollIntoView({behavior: 'smooth', block: 'center'});
  } catch (e) { toast(e.message, true); }
}
async function play(id) {
  // L'aperçu en direct masquerait l'animation lancée : on le coupe (réactivable via la case)
  if ($('live').checked) { $('live').checked = false; stopLive(); }
  try { await api('/api/anim_play?id=' + id, {method: 'POST'}); toast('▶ Lecture sur la matrice'); } catch (e) { toast(e.message, true); }
}
async function remove(id, name) {
  if (!confirm('Supprimer « ' + name + ' » ? Cette action est définitive.')) return;
  try {
    await api('/api/anim_delete?id=' + id, {method: 'POST'}); toast('Animation supprimée');
    if (anim.id === id) { anim = newAnim(); setDirty(false); renderAll(); }
    loadList();
  } catch (e) { toast(e.message, true); }
}

// --- Enregistrement ---
function serialize() {
  return JSON.stringify({
    name: anim.name.trim(), palette: anim.palette,
    frames: anim.frames.map(f => ({ms: f.ms, px: f.px.map(i => i.toString(16)).join('')}))
  });
}
async function save(asCopy, thenPlay) {
  anim.name = $('name').value;
  const id = asCopy ? null : anim.id;
  try {
    const r = JSON.parse(await api('/api/anim' + (id === null ? '' : '?id=' + id), {method: 'POST', headers: {'Content-Type': 'application/json'}, body: serialize()}));
    anim.id = r.id; setDirty(false); toast('💾 Enregistrée'); await loadList();
    if (thenPlay) await play(r.id);
  } catch (e) { toast(e.message, true); }
}

// --- Rendu de l'éditeur ---
function paintCanvas(cv, px) {
  const ctx = cv.getContext('2d');
  for (let i = 0; i < 64; i++) { ctx.fillStyle = anim.palette[px[i]] || '#000'; ctx.fillRect(i % 8, (i / 8) | 0, 1, 1); }
}
function renderGrid() {
  const g = $('grid'); if (!g.children.length) for (let i = 0; i < 64; i++) { const c = document.createElement('div'); c.dataset.i = i; g.append(c); }
  const px = anim.frames[cur].px;
  for (let i = 0; i < 64; i++) g.children[i].style.background = anim.palette[px[i]];
  pushLive();
}
function renderPalette() {
  const p = $('palette'); p.textContent = '';
  anim.palette.forEach((c, i) => {
    const b = document.createElement('button'); b.className = 'sw' + (i === color ? ' on' : ''); b.style.background = c; b.title = i === 0 ? 'Éteint' : c;
    b.onclick = () => { color = i; if (tool === 'erase') setTool('pen'); renderPalette(); }; p.append(b);
  });
  $('picker').value = anim.palette[color]; $('picker').disabled = color === 0; $('addColor').disabled = anim.palette.length >= MAX_COLORS;
}
function renderFrames() {
  const box = $('frames'); box.textContent = '';
  anim.frames.forEach((f, i) => {
    const d = document.createElement('div'); d.className = 'fr' + (i === cur ? ' on' : '');
    const cv = document.createElement('canvas'); cv.width = cv.height = 8; paintCanvas(cv, f.px);
    d.append(cv, document.createTextNode((i + 1) + ' · ' + f.ms + ' ms')); d.onclick = () => { cur = i; renderAll(); }; box.append(d);
  });
  $('ms').value = anim.frames[cur].ms;
  $('addFrame').disabled = $('dupFrame').disabled = anim.frames.length >= MAX_FRAMES;
  $('delFrame').disabled = anim.frames.length <= 1; $('leftFrame').disabled = cur === 0; $('rightFrame').disabled = cur === anim.frames.length - 1;
}
function renderAll() { $('name').value = anim.name; renderGrid(); renderPalette(); renderFrames(); }

// --- Dessin ---
function setTool(t) { tool = t; document.querySelectorAll('[data-tool]').forEach(b => b.classList.toggle('on', b.dataset.tool === t)); }
function fill(px, i, to) {
  const from = px[i]; if (from === to) return; const st = [i];
  while (st.length) {
    const k = st.pop(); if (px[k] !== from) continue; px[k] = to; const x = k % 8, y = (k / 8) | 0;
    if (x > 0) st.push(k - 1); if (x < 7) st.push(k + 1); if (y > 0) st.push(k - 8); if (y < 7) st.push(k + 8);
  }
}
function touch(i) {
  const px = anim.frames[cur].px;
  if (tool === 'fill') fill(px, i, color);
  else {
    // Relie la case précédente à celle-ci : un glissé rapide ne laisse pas de trous
    const v = tool === 'erase' ? 0 : color, from = last < 0 ? i : last;
    let x = from % 8, y = (from / 8) | 0; const x1 = i % 8, y1 = (i / 8) | 0;
    const n = Math.max(Math.abs(x1 - x), Math.abs(y1 - y));
    for (let s = 0; s <= n; s++) px[Math.round(y + (y1 - y) * s / (n || 1)) * 8 + Math.round(x + (x1 - x) * s / (n || 1))] = v;
  }
  last = i; setDirty(true); renderGrid(); renderFrames();
}
function cellAt(e) { const el = document.elementFromPoint(e.clientX, e.clientY); return el && el.parentElement === $('grid') ? +el.dataset.i : -1; }
$('grid').addEventListener('pointerdown', e => { e.preventDefault(); const i = cellAt(e); if (i < 0) return; painting = tool !== 'fill'; last = -1; touch(i); });
$('grid').addEventListener('pointermove', e => { if (!painting) return; const i = cellAt(e); if (i >= 0 && i !== last) touch(i); });
addEventListener('pointerup', () => { painting = false; last = -1; });

document.querySelectorAll('[data-tool]').forEach(b => b.onclick = () => setTool(b.dataset.tool));
$('clearBtn').onclick = () => { anim.frames[cur].px = blank(); setDirty(true); renderAll(); };
$('picker').oninput = e => { anim.palette[color] = e.target.value; setDirty(true); renderAll(); };
$('addColor').onclick = () => { anim.palette.push('#ffffff'); color = anim.palette.length - 1; setDirty(true); renderAll(); };
$('name').oninput = e => { anim.name = e.target.value; setDirty(true); };

// --- Images ---
const insertFrame = (f, at) => { anim.frames.splice(at, 0, f); cur = at; setDirty(true); renderAll(); };
$('addFrame').onclick = () => insertFrame({ms: anim.frames[cur].ms, px: blank()}, cur + 1);
$('dupFrame').onclick = () => insertFrame({ms: anim.frames[cur].ms, px: anim.frames[cur].px.slice()}, cur + 1);
$('delFrame').onclick = () => { anim.frames.splice(cur, 1); cur = Math.min(cur, anim.frames.length - 1); setDirty(true); renderAll(); };
function move(d) { const f = anim.frames; [f[cur], f[cur + d]] = [f[cur + d], f[cur]]; cur += d; setDirty(true); renderAll(); }
$('leftFrame').onclick = () => move(-1); $('rightFrame').onclick = () => move(1);
$('ms').onchange = e => { anim.frames[cur].ms = Math.max(40, Math.min(10000, +e.target.value || 300)); setDirty(true); renderFrames(); };
$('allMs').onclick = () => { const ms = anim.frames[cur].ms; anim.frames.forEach(f => f.ms = ms); setDirty(true); renderFrames(); toast('Durée appliquée à toutes les images'); };

$('newBtn').onclick = () => { if (dirty && !confirm('Abandonner les modifications non enregistrées ?')) return; anim = newAnim(); cur = 0; color = 1; setDirty(false); renderAll(); };
$('saveBtn').onclick = () => save(false, false);
$('playBtn').onclick = () => save(false, true);
$('copyBtn').onclick = () => save(true, false);
$('delBtn').onclick = () => anim.id === null ? toast('Cette animation n\'est pas encore enregistrée', true) : remove(anim.id, anim.name);
addEventListener('beforeunload', e => { if (dirty) { e.preventDefault(); e.returnValue = ''; } });

anim = newAnim(); renderAll(); loadList().catch(e => toast(e.message, true));

// --- Aperçu en boucle (même cadence que sur la matrice) ---
// --- Affichage en direct sur la matrice ---
// L'image en cours d'édition est envoyée à chaque changement (au plus une requête à la fois),
// puis renvoyée toutes les 1,5 s : l'appareil arrête l'aperçu de lui-même après 4 s de silence.
function pushLive() {
  if (!$('live').checked) return;
  if (liveBusy) { livePending = true; return; }
  liveBusy = true;
  fetch('/api/preview', {method: 'POST', headers: {'Content-Type': 'application/json'},
    body: JSON.stringify({palette: anim.palette, px: anim.frames[cur].px.map(i => i.toString(16)).join('')})})
    .catch(() => {}).finally(() => { liveBusy = false; if (livePending) { livePending = false; pushLive(); } });
}
function stopLive() { navigator.sendBeacon('/api/preview_stop'); }
$('live').onchange = () => $('live').checked ? pushLive() : stopLive();
setInterval(pushLive, 1500);
addEventListener('pagehide', stopLive);

let pv = 0;
(function tick() {
  const f = anim.frames[pv % anim.frames.length]; paintCanvas($('prev'), f.px);
  pv = (pv + 1) % anim.frames.length; setTimeout(tick, f.ms);
})();
</script></body></html>
)EDITOR";

#endif // WEB_EDITOR_PAGE_H
