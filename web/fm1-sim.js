/* ==========================================================================
   M-VAVE FM-1 — Unified WebAssembly Hardware Simulator Engine
   Drives all 11 standalone Projeto Primata AudioTech FM-1 firmwares
   Canonical physical hardware mapping:
     Buttons 0..13 : OCT-, OCT+, FX, SEL, ENV, LFO, EDIT, GLO, HOME, SAVE, ARP, SEQ, PLAY/STOP, REC
     Encoders 0..6 : KNOB1(0), KNOB2(1), KNOB3(2), KNOB4(3), ALGORITHM(4), PRESETS(5), SELECT(6)
     Master Pot    : Analog master output gain
     Keys 0..26    : 27 silicone capsule keys (F3..G5)
   ========================================================================== */
(function () {
  'use strict';

  const SIM_LIST = [
    { slug: 'moonacid',    name: 'MOONACID' },
    { slug: 'moonhop',     name: 'MOONHOP' },
    { slug: 'moonambient', name: 'MOONAMBIENT' },
    { slug: 'moondub',     name: 'MOONDUB' },
    { slug: 'moonchip',    name: 'MOONCHIP' },
    { slug: 'moondnb',     name: 'MOONDNB' },
    { slug: 'moonhouse',   name: 'MOONHOUSE' },
    { slug: 'moontrap',    name: 'MOONTRAP' },
    { slug: 'moonwave',    name: 'MOONWAVE' },
    { slug: 'moontechno',  name: 'MOONTECHNO' },
    { slug: 'submatrix',   name: 'SUBMATRIX' }
  ];

  /* Exact M-VAVE FM-1 27-key layout (F3..G5): 16 lower + 11 upper keys */
  const KEY_NAMES  = ['F','F#','G','G#','A','A#','B','C','C#','D','D#','E'];
  const KEY_UPPER  = [0, 1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0];
  /* Secondary EDIT-mode labels printed under the first 10 upper keys on the real FM-1 */
  const EDIT_LABELS = ['OP1', 'OP2', 'OP3', 'OP4', 'OP5', 'OP6', 'PIT', 'GLO', 'MONO', 'POLY', ''];

  /* PC keyboard -> FM-1 27-key mapping (F3..G5 across 2 rows) */
  const PC_KEY_MAP = {
    'z': 0,  's': 1,  'x': 2,  'd': 3,  'c': 4,  'f': 5,  'v': 6,
    'b': 7,  'h': 8,  'n': 9,  'j': 10, 'm': 11, ',': 12, 'l': 13, '.': 14, ';': 15, '/': 16,
    'q': 12, '2': 13, 'w': 14, '3': 15, 'e': 16, '4': 17, 'r': 18,
    't': 19, '6': 20, 'y': 21, '7': 22, 'u': 23, 'i': 24, '9': 25, 'o': 26
  };

  function hexToRgbTuple(hex) {
    const clean = (hex || '#39ff7a').replace('#', '');
    if (clean.length !== 6) return '57, 255, 122';
    const r = parseInt(clean.slice(0, 2), 16);
    const g = parseInt(clean.slice(2, 4), 16);
    const b = parseInt(clean.slice(4, 6), 16);
    return `${r}, ${g}, ${b}`;
  }

  function escapeHtml(s) {
    return String(s || '')
      .replace(/&/g, '&amp;')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;');
  }

  function buildHardwareMarkup(cfg) {
    const hints = cfg.hints || {};
    const bh = hints.buttons || {};
    const eh = hints.encoders || {};

    const switcherLinks = SIM_LIST.map((item) => {
      const cls = item.slug === cfg.slug ? 'current' : '';
      return `<a class="${cls}" href="../${item.slug}/">${item.name}</a>`;
    }).join('');

    const controlsHtml = (cfg.controls || []).map((c) =>
      `<li><code>${escapeHtml(c[0])}</code><span>${escapeHtml(c[1])}</span></li>`
    ).join('');

    const hubBtn = cfg.hubSlug
      ? `<a class="btn-secondary" href="https://thefirmwarehub.com/firmware/${encodeURIComponent(cfg.hubSlug)}/" target="_blank" rel="noopener">Instalar via The Firmware Hub ↗</a>`
      : `<a class="btn-secondary" href="https://thefirmwarehub.com/" target="_blank" rel="noopener">The Firmware Hub ↗</a>`;

    return `
      <div class="sim-switcher" aria-label="Trocar simulador FM-1">
        <span class="sim-switcher-lbl">FM-1 SIMULADORES:</span>
        ${switcherLinks}
      </div>

      <header class="sim-topbar">
        <div class="sim-title-block">
          <h1>
            <span>${escapeHtml(cfg.title)}</span>
            <span class="sim-badge">${escapeHtml(cfg.version)} · ${escapeHtml(cfg.ident)} · WASM REAL</span>
          </h1>
          <p>${escapeHtml(cfg.subtitle)}</p>
        </div>
        <div class="sim-toolbar">
          <button type="button" class="sim-pill audio-btn" id="btn-audio-toggle">● ATIVAR ÁUDIO &amp; TOCAR</button>
          <button type="button" class="sim-pill" id="btn-overlay-toggle" aria-pressed="false">Legenda do Firmware</button>
          <button type="button" class="sim-pill" id="btn-midi-in">WebMIDI IN</button>
        </div>
      </header>

      <section class="fm1-stage" aria-label="Simulador Físico M-VAVE FM-1">
        <!-- Rear Edge Connectors (exact left-to-right physical order) -->
        <div class="fm1-rear-edge" aria-hidden="true">
          <div class="fm1-rear-group">
            <div class="fm1-jack"><span>AUDIO OUT</span><span class="fm1-jack-nub"></span></div>
            <div class="fm1-jack"><span>MIDI IN</span><span class="fm1-jack-nub"></span></div>
          </div>
          <div class="fm1-rear-group">
            <div class="fm1-jack"><span>USB-C</span><span class="fm1-jack-nub usbc"></span></div>
            <div class="fm1-jack"><span>POWER</span><span class="fm1-jack-nub pwr"></span></div>
          </div>
        </div>

        <div class="fm1-unit" id="fm1-unit">
          <div class="fm1-upper">
            <!-- LEFT ZONE: 2x2 Knobs + OCT-/OCT+ -->
            <div class="fm1-left-zone">
              <div class="fm1-left-knobs">
                <div class="fm1-knob-cell">
                  <span class="fm1-knob-hwlbl">MASTER</span>
                  <div class="fm1-knob is-master" data-kind="master" data-angle="40" title="MASTER Volume (arraste ou scroll)">
                    <div class="fm1-knob-cap"><div class="fm1-knob-tick"></div></div>
                  </div>
                  <span class="fm1-fw-hint" id="hint-master">VOL 85%</span>
                </div>

                <div class="fm1-knob-cell">
                  <span class="fm1-knob-hwlbl">SELECT</span>
                  <div class="fm1-knob" data-kind="enc" data-enc="6" data-angle="0" title="SELECT Encoder (ENC 6)">
                    <div class="fm1-knob-cap"><div class="fm1-knob-tick"></div></div>
                  </div>
                  <span class="fm1-fw-hint">${escapeHtml(eh[6] || 'TRACK/PAGE')}</span>
                </div>

                <div class="fm1-knob-cell">
                  <span class="fm1-knob-hwlbl">PRESETS</span>
                  <div class="fm1-knob" data-kind="enc" data-enc="5" data-angle="0" title="PRESETS Encoder (ENC 5)">
                    <div class="fm1-knob-cap"><div class="fm1-knob-tick"></div></div>
                  </div>
                  <span class="fm1-fw-hint">${escapeHtml(eh[5] || 'PRESET')}</span>
                </div>

                <div class="fm1-knob-cell">
                  <span class="fm1-knob-hwlbl">ALGORITHM</span>
                  <div class="fm1-knob" data-kind="enc" data-enc="4" data-angle="0" title="ALGORITHM Encoder (ENC 4)">
                    <div class="fm1-knob-cap"><div class="fm1-knob-tick"></div></div>
                  </div>
                  <span class="fm1-fw-hint">${escapeHtml(eh[4] || 'ALG/FLT')}</span>
                </div>
              </div>

              <div class="fm1-oct-box">
                <button type="button" class="fm1-btn oct-btn" data-btn="0" id="fm1-btn-0" title="OCT- (Botão 0)">
                  <span class="btn-led-bar"></span>
                  <span class="btn-hw">OCT-</span>
                  <span class="fm1-fw-hint">${escapeHtml(bh[0] || '')}</span>
                </button>
                <button type="button" class="fm1-btn oct-btn" data-btn="1" id="fm1-btn-1" title="OCT+ (Botão 1)">
                  <span class="btn-led-bar"></span>
                  <span class="btn-hw">OCT+</span>
                  <span class="fm1-fw-hint">${escapeHtml(bh[1] || '')}</span>
                </button>
              </div>
            </div>

            <!-- CENTER-LEFT ZONE: 1.54" 240x240 TFT Display + M-VAVE Wordmark -->
            <div class="fm1-screen-zone">
              <div class="fm1-screen-bezel" id="fm1-screen-bezel" title="Tela TFT 240x240 do M-VAVE FM-1 (clique para ativar áudio)">
                <div class="fm1-screen-glass">
                  <canvas id="fm1-screen" width="240" height="240" oncontextmenu="event.preventDefault()"></canvas>
                  <div class="fm1-screen-overlay" id="fm1-loading">
                    <span>CARREGANDO WASM…</span>
                    <span style="opacity:0.7;font-size:0.64rem;">${escapeHtml(cfg.title)} (${escapeHtml(cfg.ident)})</span>
                  </div>
                </div>
              </div>
              <div class="fm1-brand-stamp" aria-label="M-VAVE FM-1">
                <span>M-VAVE</span>
                <span class="fm1-model">FM-1</span>
              </div>
            </div>

            <!-- RIGHT ZONE: 1x4 Parameter Encoders + 2x6 Function Buttons -->
            <div class="fm1-right-zone">
              <div class="fm1-right-knobs">
                <div class="fm1-knob-cell">
                  <span class="fm1-knob-hwlbl">KNOB1</span>
                  <div class="fm1-knob" data-kind="enc" data-enc="0" data-angle="0" title="KNOB1 (ENC 0)">
                    <div class="fm1-knob-cap"><div class="fm1-knob-tick"></div></div>
                  </div>
                  <span class="fm1-fw-hint">${escapeHtml(eh[0] || 'K1')}</span>
                </div>
                <div class="fm1-knob-cell">
                  <span class="fm1-knob-hwlbl">KNOB2</span>
                  <div class="fm1-knob" data-kind="enc" data-enc="1" data-angle="0" title="KNOB2 (ENC 1)">
                    <div class="fm1-knob-cap"><div class="fm1-knob-tick"></div></div>
                  </div>
                  <span class="fm1-fw-hint">${escapeHtml(eh[1] || 'K2')}</span>
                </div>
                <div class="fm1-knob-cell">
                  <span class="fm1-knob-hwlbl">KNOB3</span>
                  <div class="fm1-knob" data-kind="enc" data-enc="2" data-angle="0" title="KNOB3 (ENC 2)">
                    <div class="fm1-knob-cap"><div class="fm1-knob-tick"></div></div>
                  </div>
                  <span class="fm1-fw-hint">${escapeHtml(eh[2] || 'K3')}</span>
                </div>
                <div class="fm1-knob-cell">
                  <span class="fm1-knob-hwlbl">KNOB4</span>
                  <div class="fm1-knob" data-kind="enc" data-enc="3" data-angle="0" title="KNOB4 (ENC 3)">
                    <div class="fm1-knob-cap"><div class="fm1-knob-tick"></div></div>
                  </div>
                  <span class="fm1-fw-hint">${escapeHtml(eh[3] || 'K4')}</span>
                </div>
              </div>

              <div class="fm1-btn-matrix">
                <span class="fm1-pinhole-led" id="fm1-pinhole-led" aria-hidden="true"></span>
                <button type="button" class="fm1-btn" data-btn="2" id="fm1-btn-2"><span class="btn-led-bar"></span><span class="btn-hw">FX</span><span class="fm1-fw-hint">${escapeHtml(bh[2] || '')}</span></button>
                <button type="button" class="fm1-btn" data-btn="3" id="fm1-btn-3"><span class="btn-led-bar"></span><span class="btn-hw">SEL</span><span class="fm1-fw-hint">${escapeHtml(bh[3] || '')}</span></button>
                <button type="button" class="fm1-btn" data-btn="4" id="fm1-btn-4"><span class="btn-led-bar"></span><span class="btn-hw">ENV</span><span class="fm1-fw-hint">${escapeHtml(bh[4] || '')}</span></button>
                <button type="button" class="fm1-btn" data-btn="5" id="fm1-btn-5"><span class="btn-led-bar"></span><span class="btn-hw">LFO</span><span class="fm1-fw-hint">${escapeHtml(bh[5] || '')}</span></button>
                <button type="button" class="fm1-btn" data-btn="6" id="fm1-btn-6"><span class="btn-led-bar"></span><span class="btn-hw">EDIT</span><span class="fm1-fw-hint">${escapeHtml(bh[6] || '')}</span></button>
                <button type="button" class="fm1-btn" data-btn="7" id="fm1-btn-7"><span class="btn-led-bar"></span><span class="btn-hw">GLO</span><span class="fm1-fw-hint">${escapeHtml(bh[7] || '')}</span></button>

                <button type="button" class="fm1-btn" data-btn="8" id="fm1-btn-8"><span class="btn-led-bar"></span><span class="btn-hw">HOME</span><span class="fm1-fw-hint">${escapeHtml(bh[8] || '')}</span></button>
                <button type="button" class="fm1-btn" data-btn="9" id="fm1-btn-9"><span class="btn-led-bar"></span><span class="btn-hw">SAVE</span><span class="fm1-fw-hint">${escapeHtml(bh[9] || '')}</span></button>
                <button type="button" class="fm1-btn" data-btn="10" id="fm1-btn-10"><span class="btn-led-bar"></span><span class="btn-hw">ARP</span><span class="fm1-fw-hint">${escapeHtml(bh[10] || '')}</span></button>
                <button type="button" class="fm1-btn" data-btn="11" id="fm1-btn-11"><span class="btn-led-bar"></span><span class="btn-hw">SEQ</span><span class="fm1-fw-hint">${escapeHtml(bh[11] || '')}</span></button>
                <button type="button" class="fm1-btn" data-btn="12" id="fm1-btn-12"><span class="btn-led-bar"></span><span class="btn-hw btn-hw-sm">PLAY/STOP</span><span class="fm1-fw-hint">${escapeHtml(bh[12] || '')}</span></button>
                <button type="button" class="fm1-btn" data-btn="13" id="fm1-btn-13"><span class="btn-led-bar"></span><span class="btn-hw">REC</span><span class="fm1-fw-hint">${escapeHtml(bh[13] || '')}</span></button>
              </div>
            </div>
          </div>

          <!-- LOWER HALF: 27 All-Black Silicone Capsule Keys (F3..G5) -->
          <div class="fm1-keybed-frame">
            <div class="fm1-keybed" id="fm1-keybed" aria-label="Teclado de silicone de 27 teclas do M-VAVE FM-1 (F3 a G5)">
              <div class="fm1-keys-upper" id="fm1-keys-upper"></div>
              <div class="fm1-edit-labels" id="fm1-edit-labels" aria-hidden="true"></div>
              <div class="fm1-keys-lower" id="fm1-keys-lower"></div>
            </div>
          </div>
        </div>
      </section>

      <section class="sim-cards-grid" id="download">
        <article class="sim-info-card">
          <h2>Controles do ${escapeHtml(cfg.title)} no M-VAVE FM-1</h2>
          <p>${escapeHtml(cfg.description)}</p>
          <ul class="sim-controls-list">${controlsHtml}</ul>
        </article>

        <article class="sim-info-card">
          <h2>Instalar no Hardware M-VAVE FM-1</h2>
          <p>
            Este simulador executa exatamente o mesmo código <strong>C11</strong> compilado para WebAssembly que roda no
            chip <code>pi32v2</code> do <strong>M-VAVE FM-1</strong>.
            Mantenha sempre backup dos seus presets originais antes de instalar no aparelho real.
          </p>
          <p style="font-family:'IBM Plex Mono',monospace;font-size:0.74rem;color:#dce3f4;">
            Identidade USB: <strong>${escapeHtml(cfg.ident)}</strong> · Versão: <strong>${escapeHtml(cfg.version)}</strong> · Licença: <strong>GPL-3.0</strong>
          </p>
          <div class="sim-dl-actions">
            <a class="btn-primary" href="${escapeHtml(cfg.releaseDownload)}" target="_blank" rel="noopener">Baixar ${escapeHtml(cfg.slug)}.fwsc (${escapeHtml(cfg.version)})</a>
            ${hubBtn}
            <a class="btn-ghost" href="${escapeHtml(cfg.repoUrl)}" target="_blank" rel="noopener">Código-Fonte GitHub ↗</a>
          </div>
          <p style="margin-top:12px;font-size:0.74rem;opacity:0.78;">
            <strong>Atalhos no PC:</strong> <code>ESPAÇO</code> = OCT+ (Play/Stop) · <code>Arrastar / Scroll</code> nos 8 knobs ·
            <code>Segurar</code> nos botões dispara ações de hold · <code>Z–/</code> e <code>Q–O</code> tocam as 27 teclas (F3–G5).
          </p>
        </article>
      </section>
    `;
  }

  function buildKeybed(keyEls, onKeyChange) {
    const upperWrap = document.getElementById('fm1-keys-upper');
    const lowerWrap = document.getElementById('fm1-keys-lower');
    const editWrap  = document.getElementById('fm1-edit-labels');
    if (!upperWrap || !lowerWrap || !editWrap) return;

    const totalLower = 16;
    let lowerIdx = 0;
    let upperIdx = 0;

    for (let k = 0; k < 27; k++) {
      const m = k % 12;
      const isUpper = KEY_UPPER[m] === 1;
      const keyEl = document.createElement('div');
      keyEl.className = isUpper ? 'fm1-key is-upper' : 'fm1-key is-lower';
      keyEl.dataset.key = String(k);
      keyEl.title = `Tecla ${k + 1} (${KEY_NAMES[m]})`;

      const slot = document.createElement('span');
      slot.className = 'fm1-key-slot';
      const hint = document.createElement('span');
      hint.className = 'fm1-key-hint';
      hint.textContent = `${k + 1}`;

      keyEl.appendChild(slot);
      keyEl.appendChild(hint);

      if (!isUpper) {
        lowerWrap.appendChild(keyEl);
        lowerIdx++;
      } else {
        /* Center upper capsule cleanly in the gap between adjacent lower keys */
        const centerPct = (lowerIdx / totalLower) * 100;
        const widthPct  = (0.76 / totalLower) * 100;
        keyEl.style.left  = (centerPct - widthPct / 2).toFixed(3) + '%';
        keyEl.style.width = widthPct.toFixed(3) + '%';
        upperWrap.appendChild(keyEl);

        const editText = EDIT_LABELS[upperIdx] || '';
        if (editText) {
          const lbl = document.createElement('span');
          lbl.className = 'fm1-edit-lbl';
          lbl.style.left = centerPct.toFixed(3) + '%';
          lbl.textContent = editText;
          editWrap.appendChild(lbl);
        }
        upperIdx++;
      }

      keyEls[k] = keyEl;

      keyEl.addEventListener('pointerdown', (e) => {
        e.preventDefault();
        try { keyEl.setPointerCapture(e.pointerId); } catch (_) {}
        if (!keyEl.classList.contains('down')) {
          keyEl.classList.add('down');
          onKeyChange(k, true);
        }
      });
      const release = () => {
        if (keyEl.classList.contains('down')) {
          keyEl.classList.remove('down');
          onKeyChange(k, false);
        }
      };
      keyEl.addEventListener('pointerup', release);
      keyEl.addEventListener('pointercancel', release);
      keyEl.addEventListener('lostpointercapture', release);
    }
  }

  window.initFM1Simulator = async function initFM1Simulator(cfg) {
    const mount = document.getElementById('fm1-sim-root');
    if (!mount) return;

    /* Apply firmware accent color to LED slots & active borders */
    const accent = cfg.color || '#39ff7a';
    document.documentElement.style.setProperty('--fm1-accent', accent);
    document.documentElement.style.setProperty('--fm1-led-rgb', hexToRgbTuple(accent));

    mount.innerHTML = buildHardwareMarkup(cfg);

    const canvas = document.getElementById('fm1-screen');
    const ctx2d = canvas.getContext('2d');
    const imgData = ctx2d.createImageData(240, 240);
    const loadingEl = document.getElementById('fm1-loading');
    const audioBtn = document.getElementById('btn-audio-toggle');
    const overlayBtn = document.getElementById('btn-overlay-toggle');
    const midiBtn = document.getElementById('btn-midi-in');
    const unitEl = document.getElementById('fm1-unit');
    const pinholeEl = document.getElementById('fm1-pinhole-led');

    const btnEls = new Array(14);
    for (let b = 0; b < 14; b++) btnEls[b] = document.getElementById(`fm1-btn-${b}`);
    const keyEls = new Array(27);

    let mod = null;
    let fn = null;
    let audioCtx = null;
    let gainNode = null;
    let scriptNode = null;
    let audioBufPtr = 0;
    let audioRunning = false;
    let masterGain = 0.85;
    let initialized = false;
    const AUDIO_FRAMES = 512;

    function ensureAudio() {
      if (!mod || !initialized) return;
      if (!audioCtx) {
        const AC = window.AudioContext || window.webkitAudioContext;
        if (!AC) return;
        audioCtx = new AC({ sampleRate: 44100 });
        gainNode = audioCtx.createGain();
        gainNode.gain.value = masterGain;

        audioBufPtr = mod._malloc(AUDIO_FRAMES * 2 * 4);
        scriptNode = audioCtx.createScriptProcessor(AUDIO_FRAMES, 0, 2);
        scriptNode.onaudioprocess = (ev) => {
          const outL = ev.outputBuffer.getChannelData(0);
          const outR = ev.outputBuffer.getChannelData(1);
          const n = outL.length;
          if (!mod || !audioBufPtr || !audioRunning) {
            outL.fill(0);
            outR.fill(0);
            return;
          }
          fn.process(audioBufPtr, n);
          const heap = mod.HEAPF32;
          const base = audioBufPtr >> 2;
          for (let i = 0; i < n; i++) {
            const l = heap[base + i * 2];
            const r = heap[base + i * 2 + 1];
            outL[i] = Number.isFinite(l) ? Math.max(-1, Math.min(1, l)) : 0;
            outR[i] = Number.isFinite(r) ? Math.max(-1, Math.min(1, r)) : 0;
          }
        };
        scriptNode.connect(gainNode);
        gainNode.connect(audioCtx.destination);
      }
      if (audioCtx.state === 'suspended') {
        audioCtx.resume().catch(() => {});
      }
      if (!audioRunning) {
        audioRunning = true;
        if (audioBtn) {
          audioBtn.textContent = '● ÁUDIO LIVE (44.1 kHz)';
          audioBtn.classList.add('live');
        }
        if (pinholeEl) pinholeEl.classList.add('on');
      }
    }

    function sendButton(id, pressed) {
      ensureAudio();
      if (fn) fn.button(id, pressed ? 1 : 0);
    }

    function sendKey(id, pressed) {
      ensureAudio();
      if (fn) fn.key(id, pressed ? 1 : 0);
    }

    function sendEncoder(id, delta) {
      ensureAudio();
      if (fn && delta !== 0) fn.encoder(id, delta);
    }

    /* Wire 27 silicone capsule keys */
    buildKeybed(keyEls, sendKey);

    /* Wire 14 hardware buttons with true Press & Hold semantics */
    for (let b = 0; b < 14; b++) {
      const el = btnEls[b];
      if (!el) continue;
      el.addEventListener('pointerdown', (e) => {
        e.preventDefault();
        try { el.setPointerCapture(e.pointerId); } catch (_) {}
        if (!el.classList.contains('pressed')) {
          el.classList.add('pressed');
          sendButton(b, true);
        }
      });
      const release = () => {
        if (el.classList.contains('pressed')) {
          el.classList.remove('pressed');
          sendButton(b, false);
        }
      };
      el.addEventListener('pointerup', release);
      el.addEventListener('pointercancel', release);
      el.addEventListener('lostpointercapture', release);
    }

    /* Wire all 8 rotary knobs (MASTER pot + 7 endless encoders) */
    unitEl.querySelectorAll('.fm1-knob').forEach((knob) => {
      const cap = knob.querySelector('.fm1-knob-cap');
      const isMaster = knob.dataset.kind === 'master';
      const encId = isMaster ? -1 : parseInt(knob.dataset.enc, 10);
      let angle = parseFloat(knob.dataset.angle || '0');
      let dragY = null;
      let dragX = null;
      let accum = 0;
      let activePid = null;

      const setAngle = (deg) => {
        angle = deg;
        if (cap) cap.style.transform = `rotate(${angle}deg)`;
      };
      setAngle(angle);

      const applySteps = (steps) => {
        if (!steps) return;
        if (isMaster) {
          ensureAudio();
          masterGain = Math.max(0.0, Math.min(1.25, masterGain + steps * 0.04));
          if (gainNode) gainNode.gain.value = masterGain;
          setAngle(-135 + (masterGain / 1.25) * 270);
          const hint = document.getElementById('hint-master');
          if (hint) hint.textContent = `VOL ${Math.round((masterGain / 1.25) * 100)}%`;
        } else {
          setAngle(angle + steps * 18);
          sendEncoder(encId, steps);
        }
      };

      knob.addEventListener('pointerdown', (e) => {
        e.preventDefault();
        activePid = e.pointerId;
        try { knob.setPointerCapture(e.pointerId); } catch (_) {}
        knob.classList.add('dragging');
        dragX = e.clientX;
        dragY = e.clientY;
        accum = 0;
      });
      knob.addEventListener('pointermove', (e) => {
        if (dragY === null || e.pointerId !== activePid) return;
        const dy = dragY - e.clientY;
        const dx = (e.clientX - dragX) * 0.65;
        dragX = e.clientX;
        dragY = e.clientY;
        accum += Math.abs(dy) >= Math.abs(dx) ? dy : dx;
        const pxPerStep = (encId === 6 || encId === 5) ? 12 : 6;
        if (Math.abs(accum) >= pxPerStep) {
          const steps = Math.trunc(accum / pxPerStep);
          accum -= steps * pxPerStep;
          applySteps(steps);
        }
      });
      const endDrag = (e) => {
        if (dragY === null) return;
        if (e && activePid !== null && e.pointerId !== activePid) return;
        activePid = null;
        dragX = null;
        dragY = null;
        accum = 0;
        knob.classList.remove('dragging');
      };
      knob.addEventListener('pointerup', endDrag);
      knob.addEventListener('pointercancel', endDrag);
      knob.addEventListener('lostpointercapture', endDrag);
      knob.addEventListener('wheel', (e) => {
        e.preventDefault();
        applySteps(e.deltaY < 0 ? 1 : -1);
      }, { passive: false });
    });

    /* Screen tap activates audio & wakes splash */
    const bezel = document.getElementById('fm1-screen-bezel');
    if (bezel) {
      bezel.addEventListener('pointerdown', () => {
        ensureAudio();
        sendButton(8, true);
        setTimeout(() => sendButton(8, false), 50);
      });
    }

    /* Toolbar buttons */
    if (audioBtn) {
      audioBtn.addEventListener('click', () => {
        ensureAudio();
        /* Also press OCT+ once if user clicks the top audio button to start playback immediately */
        if (fn) {
          fn.button(1, 1);
          setTimeout(() => fn.button(1, 0), 60);
        }
      });
    }
    if (overlayBtn) {
      overlayBtn.addEventListener('click', () => {
        const on = unitEl.classList.toggle('show-overlay');
        overlayBtn.classList.toggle('active', on);
        overlayBtn.setAttribute('aria-pressed', String(on));
      });
    }
    if (midiBtn) {
      midiBtn.addEventListener('click', async () => {
        if (!navigator.requestMIDIAccess) {
          midiBtn.textContent = 'WebMIDI indisponível';
          return;
        }
        try {
          const access = await navigator.requestMIDIAccess();
          let count = 0;
          access.inputs.forEach((inp) => {
            count++;
            inp.onmidimessage = (msg) => {
              const [st, d1, d2] = msg.data;
              const cmd = st & 0xf0;
              const keyIdx = d1 - 53; /* F3 = MIDI 53 -> FM-1 key 0 */
              if (keyIdx < 0 || keyIdx >= 27) return;
              if (cmd === 0x90 && d2 > 0) {
                if (keyEls[keyIdx]) keyEls[keyIdx].classList.add('down');
                sendKey(keyIdx, true);
              } else if (cmd === 0x80 || (cmd === 0x90 && d2 === 0)) {
                if (keyEls[keyIdx]) keyEls[keyIdx].classList.remove('down');
                sendKey(keyIdx, false);
              }
            };
          });
          midiBtn.textContent = count > 0 ? `WebMIDI ON (${count})` : 'WebMIDI: sem dispositivo';
          midiBtn.classList.toggle('active', count > 0);
        } catch (_) {
          midiBtn.textContent = 'WebMIDI negado';
        }
      });
    }

    /* PC Keyboard shortcuts */
    const downKeys = new Set();
    window.addEventListener('keydown', (e) => {
      if (e.target && (e.target.tagName === 'INPUT' || e.target.tagName === 'SELECT' || e.target.tagName === 'TEXTAREA')) return;
      if (e.repeat) return;
      if (e.code === 'Space') {
        e.preventDefault();
        if (btnEls[1]) btnEls[1].classList.add('pressed');
        sendButton(1, true);
        return;
      }
      const k = e.key.toLowerCase();
      if (Object.prototype.hasOwnProperty.call(PC_KEY_MAP, k) && !downKeys.has(k)) {
        downKeys.add(k);
        const idx = PC_KEY_MAP[k];
        if (keyEls[idx]) keyEls[idx].classList.add('down');
        sendKey(idx, true);
      }
    });
    window.addEventListener('keyup', (e) => {
      if (e.code === 'Space') {
        if (btnEls[1]) btnEls[1].classList.remove('pressed');
        sendButton(1, false);
        return;
      }
      const k = e.key.toLowerCase();
      if (downKeys.has(k)) {
        downKeys.delete(k);
        const idx = PC_KEY_MAP[k];
        if (keyEls[idx]) keyEls[idx].classList.remove('down');
        sendKey(idx, false);
      }
    });

    /* Load WASM module factory */
    try {
      const factory = window[cfg.moduleName];
      if (typeof factory !== 'function') {
        throw new Error(`Módulo WASM ${cfg.moduleName} não encontrado.`);
      }
      mod = await factory({
        locateFile: (path) => `../wasm/${path}?v=12`
      });
      const p = cfg.prefix;
      fn = {
        init:    mod[`_${p}_web_init`],
        process: mod[`_${p}_web_process`],
        service: mod[`_${p}_web_service`],
        render:  mod[`_${p}_web_render`],
        fbRgba:  mod[`_${p}_web_fb_rgba`],
        button:  mod[`_${p}_web_button`],
        key:     mod[`_${p}_web_key`],
        encoder: mod[`_${p}_web_encoder`],
        btnLed:  mod[`_${p}_web_btn_led`],
        keyLed:  mod[`_${p}_web_key_led`]
      };

      fn.init(44100);
      fn.render();
      initialized = true;
      if (loadingEl) loadingEl.classList.add('hidden');

      /* 60fps UI service + 240x240 RGBA framebuffer blit + 41-LED hardware sync */
      let lastTs = performance.now();
      const prevBtnLed = new Int8Array(14).fill(-1);
      const prevKeyLed = new Int8Array(27).fill(-1);

      function frame(now) {
        const dt = Math.min(50, Math.max(1, Math.round(now - lastTs)));
        lastTs = now;

        fn.service(dt);
        fn.render();

        const ptr = fn.fbRgba();
        const bytes = mod.HEAPU8.subarray(ptr, ptr + 240 * 240 * 4);
        imgData.data.set(bytes);
        ctx2d.putImageData(imgData, 0, 0);

        for (let b = 0; b < 14; b++) {
          const lv = fn.btnLed(b) & 3;
          if (lv !== prevBtnLed[b]) {
            prevBtnLed[b] = lv;
            const el = btnEls[b];
            if (el) {
              el.classList.remove('led-1', 'led-2', 'led-3');
              if (lv > 0) el.classList.add(`led-${lv}`);
            }
          }
        }
        for (let k = 0; k < 27; k++) {
          const lv = fn.keyLed(k) & 3;
          if (lv !== prevKeyLed[k]) {
            prevKeyLed[k] = lv;
            const el = keyEls[k];
            if (el) {
              el.classList.remove('led-1', 'led-2', 'led-3');
              if (lv > 0) el.classList.add(`led-${lv}`);
            }
          }
        }

        requestAnimationFrame(frame);
      }
      requestAnimationFrame(frame);
    } catch (err) {
      if (loadingEl) {
        loadingEl.innerHTML = `<span style="color:#ff5577;">ERRO AO CARREGAR WASM</span><span style="font-size:0.62rem;opacity:0.8;">${escapeHtml(err.message)}</span>`;
      }
      console.error('FM-1 Simulator init error:', err);
    }
  };
})();
