(function () {
  const PAGE_ENC_LABELS = {
    1:  ['NOTE',  'VEL',   'MICRO', 'BPM'],
    2:  ['SMPL',  'PITCH', 'START', 'TONE'],
    3:  ['SCALE', 'VOICE', 'STRUM', 'PROG'],
    4:  ['SWING', 'JITTR', 'LAYBK', 'QUANT'],
    5:  ['TYPE',  'DENS',  'TONE',  'DUCK'],
    6:  ['JOG',   'SMPL',  'MACRO', 'TORQ'],
    7:  ['WOW',   'CRUSH', 'D.MIX', 'R.MIX'],
    8:  ['TRACK', 'VOL',   'SEND',  'SC'],
    9:  ['BANK',  'PAT',   'BPM',   'LEN'],
    10: ['VIEW',  '—',     '—',     '—']
  };
  const TRACK_NAMES = ['T1:KICK', 'T2:SNARE', 'T3:HATS', 'T4:CHOP', 'T5:BASS', 'T6:CHORD', 'T7:LEAD', 'T8:DECK'];

  let audioUnlocked = false;
  let currentPage = 0;
  let statePtr = 0;
  let masterVol = 1.0;
  let faderCutHeld = false;

  function markAudioLive() {
    if (!audioUnlocked) {
      audioUnlocked = true;
      const pill = document.getElementById('audio-pill');
      if (pill) {
        pill.textContent = '● LO-FI AUDIO ENGINE LIVE';
        pill.classList.add('live');
      }
    }
  }

  window.mlfBtn = (id) => {
    markAudioLive();
    if (window.Module && Module._mlf_web_btn) Module._mlf_web_btn(id);
  };
  window.mlfKey = (id) => {
    markAudioLive();
    if (window.Module && Module._mlf_web_key) Module._mlf_web_key(id);
  };
  window.mlfKeyUp = (id) => {
    if (window.Module && Module._mlf_web_key_up) Module._mlf_web_key_up(id);
  };
  window.mlfEnc = (id, delta) => {
    markAudioLive();
    if (window.Module && Module._mlf_web_enc) Module._mlf_web_enc(id, delta);
  };
  window.mlfSetPage = (pageId) => {
    markAudioLive();
    if (window.Module && Module._mlf_web_set_page) Module._mlf_web_set_page(pageId);
  };

  /* Direct Mouse / Touch Vinyl Platter Scratching on the 240x240 Screen! */
  const bezel = document.getElementById('screen-bezel');
  const canvas = document.getElementById('canvas');
  let scrActive = false;
  let scrLastX = 0;
  let scrLastY = 0;
  let scrLastT = 0;

  if (canvas) {
    canvas.addEventListener('pointerdown', (e) => {
      markAudioLive();
      if (currentPage === 6) {
        e.preventDefault();
        scrActive = true;
        scrLastX = e.clientX;
        scrLastY = e.clientY;
        scrLastT = performance.now();
        try { canvas.setPointerCapture(e.pointerId); } catch (_) {}
        if (window.Module && Module._mlf_web_scratch_touch) {
          Module._mlf_web_scratch_touch(1, 0.0, faderCutHeld ? 1 : 0);
        }
      } else if (window.Module && Module._mlf_web_wake) {
        Module._mlf_web_wake();
      }
    });

    canvas.addEventListener('pointermove', (e) => {
      if (!scrActive || currentPage !== 6) return;
      e.preventDefault();
      const now = performance.now();
      const dt = Math.max(8, now - scrLastT);
      const dx = e.clientX - scrLastX;
      const dy = scrLastY - e.clientY;
      scrLastX = e.clientX;
      scrLastY = e.clientY;
      scrLastT = now;
      /* Map drag velocity smoothly into turntable speed (-4.0 .. +4.0) */
      const delta = (Math.abs(dy) >= Math.abs(dx)) ? dy : dx;
      const vel = Math.max(-4.0, Math.min(4.0, (delta / dt) * 14.0));
      if (window.Module && Module._mlf_web_scratch_touch) {
        Module._mlf_web_scratch_touch(1, vel, faderCutHeld ? 1 : 0);
      }
    });

    const endScratch = () => {
      if (!scrActive) return;
      scrActive = false;
      if (window.Module && Module._mlf_web_scratch_touch) {
        Module._mlf_web_scratch_touch(0, 0.0, faderCutHeld ? 1 : 0);
      }
    };
    canvas.addEventListener('pointerup', endScratch);
    canvas.addEventListener('pointercancel', endScratch);
  }

  /* Tactile Crossfader Cut Pad */
  const cutPad = document.getElementById('btn-xfader-cut');
  if (cutPad) {
    const setCut = (isCut) => {
      markAudioLive();
      faderCutHeld = isCut;
      cutPad.classList.toggle('down', isCut);
      if (window.Module && Module._mlf_web_scratch_touch) {
        Module._mlf_web_scratch_touch(scrActive ? 1 : 0, 0.0, isCut ? 1 : 0);
      }
    };
    cutPad.addEventListener('pointerdown', (e) => { e.preventDefault(); setCut(true); });
    cutPad.addEventListener('pointerup', () => setCut(false));
    cutPad.addEventListener('pointerleave', () => { if (faderCutHeld) setCut(false); });
    cutPad.addEventListener('pointercancel', () => setCut(false));
  }

  /* Hardware Panel Buttons */
  document.querySelectorAll('.hw-btn').forEach((btn) => {
    btn.addEventListener('pointerdown', (e) => {
      e.preventDefault();
      btn.classList.add('pressed');
      if (btn.dataset.page !== undefined) {
        window.mlfSetPage(parseInt(btn.dataset.page, 10));
      } else if (btn.dataset.btn !== undefined) {
        window.mlfBtn(parseInt(btn.dataset.btn, 10));
      }
    });
    const rel = () => btn.classList.remove('pressed');
    btn.addEventListener('pointerup', rel);
    btn.addEventListener('pointerleave', rel);
    btn.addEventListener('pointercancel', rel);
  });

  /* 8 Rotary Knobs (MASTER pot + 7 endless encoders) */
  document.querySelectorAll('.knob').forEach((knob) => {
    const cap = knob.querySelector('.knob-cap');
    const isMaster = (knob.dataset.kind === 'master');
    let angle = parseFloat(knob.dataset.angle || '0');
    let dragX = null, dragY = null, accum = 0, activePointerId = null;

    const setAngle = (deg) => { angle = deg; if (cap) cap.style.transform = `rotate(${angle}deg)`; };
    setAngle(angle);

    const applyDeltaSteps = (steps) => {
      if (steps === 0) return;
      markAudioLive();
      if (isMaster) {
        masterVol = Math.max(0.0, Math.min(1.4, masterVol + steps * 0.04));
        const pct = Math.round((masterVol / 1.4) * 100);
        setAngle(-135 + (masterVol / 1.4) * 270);
        const lbl = document.getElementById('lbl-master');
        if (lbl) lbl.textContent = pct + '%';
        if (window.Module && Module._mlf_web_set_master) Module._mlf_web_set_master(masterVol);
      } else {
        const encId = parseInt(knob.dataset.enc, 10);
        setAngle(angle + steps * 18);
        window.mlfEnc(encId, steps);
      }
    };

    knob.addEventListener('pointerdown', (e) => {
      e.preventDefault();
      activePointerId = e.pointerId;
      try { knob.setPointerCapture(e.pointerId); } catch (_) {}
      knob.classList.add('dragging');
      dragX = e.clientX; dragY = e.clientY; accum = 0;
    });
    window.addEventListener('pointermove', (e) => {
      if (dragY === null || (activePointerId !== null && e.pointerId !== activePointerId)) return;
      const dy = dragY - e.clientY;
      const dx = (e.clientX - dragX) * 0.65;
      dragX = e.clientX; dragY = e.clientY;
      accum += (Math.abs(dy) >= Math.abs(dx)) ? dy : dx;
      const encId = isMaster ? -1 : parseInt(knob.dataset.enc, 10);
      const isDiscrete = (encId === 6) || (encId === 0 && (currentPage === 2 || currentPage === 3 || currentPage === 5 || currentPage === 8));
      const pxPerStep = isDiscrete ? 14 : 5;
      if (Math.abs(accum) >= pxPerStep) {
        const steps = Math.trunc(accum / pxPerStep);
        accum -= steps * pxPerStep;
        applyDeltaSteps(steps);
      }
    });
    const endDrag = (e) => {
      if (dragY === null || (e && activePointerId !== null && e.pointerId !== undefined && e.pointerId !== activePointerId)) return;
      activePointerId = null; dragX = null; dragY = null; accum = 0;
      knob.classList.remove('dragging');
    };
    window.addEventListener('pointerup', endDrag);
    window.addEventListener('pointercancel', endDrag);
    knob.addEventListener('wheel', (e) => {
      e.preventDefault();
      applyDeltaSteps(e.deltaY < 0 ? 1 : -1);
    }, { passive: false });
  });

  /* 27 Silicone Keys (F3..G5: 16 white + 11 black) */
  const piano = document.getElementById('fm1-piano');
  const keyLedEls = new Array(27);
  if (piano) {
    const NAMES = ['F','F#','G','G#','A','A#','B','C','C#','D','D#','E'];
    const IS_BLACK = [0,1,0,1,0,1,0,0,1,0,1,0];
    let whiteCount = 0;
    for (let k = 0; k < 27; k++) {
      const m = k % 12;
      if (!IS_BLACK[m]) {
        const el = document.createElement('div');
        el.className = 's-key-white'; el.dataset.key = String(k);
        const led = document.createElement('span'); led.className = 'key-led';
        const num = document.createElement('span'); num.className = 'key-num'; num.textContent = k < 16 ? String(k + 1) : '';
        const note = document.createElement('span'); note.className = 'key-note'; note.textContent = NAMES[m];
        el.append(led, num, note); piano.appendChild(el);
        keyLedEls[k] = led; whiteCount++;
      }
    }
    let wPos = 0;
    for (let k = 0; k < 27; k++) {
      const m = k % 12;
      if (!IS_BLACK[m]) { wPos++; }
      else {
        const el = document.createElement('div');
        el.className = 's-key-black'; el.dataset.key = String(k);
        el.style.left = (((wPos - 0.34) / whiteCount) * 100).toFixed(3) + '%';
        el.style.width = ((0.68 / whiteCount) * 100).toFixed(3) + '%';
        const led = document.createElement('span'); led.className = 'key-led';
        const num = document.createElement('span'); num.className = 'key-num'; num.textContent = k < 16 ? String(k + 1) : '';
        el.append(led, num); piano.appendChild(el);
        keyLedEls[k] = led;
      }
    }
    piano.querySelectorAll('.s-key-white, .s-key-black').forEach((kEl) => {
      const kid = parseInt(kEl.dataset.key, 10);
      kEl.addEventListener('pointerdown', (e) => { e.preventDefault(); kEl.classList.add('down'); window.mlfKey(kid); });
      const up = () => { if (kEl.classList.contains('down')) { kEl.classList.remove('down'); window.mlfKeyUp(kid); } };
      kEl.addEventListener('pointerup', up); kEl.addEventListener('pointerleave', up); kEl.addEventListener('pointercancel', up);
    });
  }

  /* Companion Studio Controls */
  window.mlfGenChords = () => {
    markAudioLive();
    if (!window.Module || !Module._mlf_web_gen_chords) return;
    Module._mlf_web_gen_chords(
      parseInt(document.getElementById('ch-style').value, 10),
      parseInt(document.getElementById('ch-voicing').value, 10),
      parseInt(document.getElementById('ch-scale').value, 10)
    );
  };
  window.mlfGrooveCfg = () => {
    markAudioLive();
    if (!window.Module || !Module._mlf_web_set_groove) return;
    Module._mlf_web_set_groove(
      parseInt(document.getElementById('gr-swing').value, 10),
      parseInt(document.getElementById('gr-jitter').value, 10),
      parseInt(document.getElementById('gr-layback').value, 10),
      parseInt(document.getElementById('gr-quant').value, 10)
    );
  };
  window.mlfTexCfg = () => {
    markAudioLive();
    if (!window.Module || !Module._mlf_web_set_texture) return;
    Module._mlf_web_set_texture(
      parseInt(document.getElementById('tx-type').value, 10),
      parseInt(document.getElementById('tx-dens').value, 10),
      parseInt(document.getElementById('tx-tone').value, 10),
      parseInt(document.getElementById('tx-lvl').value, 10),
      parseInt(document.getElementById('tx-duck').value, 10)
    );
  };

  /* PC Keyboard Shortcuts */
  window.addEventListener('keydown', (e) => {
    if (e.target && (e.target.tagName === 'INPUT' || e.target.tagName === 'SELECT')) return;
    if (e.repeat) return;
    const k = e.key.toLowerCase();
    if (e.code === 'Space') { e.preventDefault(); window.mlfBtn(0); }
    else if (e.key === 'ArrowRight') { e.preventDefault(); window.mlfBtn(1); }
    else if (e.key === 'ArrowLeft')  { e.preventDefault(); window.mlfBtn(2); }
    else if (e.key === 'Tab')        { e.preventDefault(); window.mlfBtn(3); }
    else if (k === 'g') window.mlfBtn(6);
    else if (k === 'j') window.mlfBtn(7);
    else if (k === 'r') window.mlfBtn(4);
    else if (k === 'h') window.mlfBtn(10);
    else if (k === 'q') window.mlfEnc(4, -2);
    else if (k === 'w') window.mlfEnc(4, 2);
    else if (k === 'a') window.mlfEnc(5, -2);
    else if (k === 's') window.mlfEnc(5, 2);
    else if (k >= '1' && k <= '8') window.mlfKey(parseInt(k, 10) - 1);
    else if ('zxcvbnm,'.includes(k)) window.mlfKey(8 + 'zxcvbnm,'.indexOf(k));
  });
  window.addEventListener('keyup', (e) => {
    const k = e.key.toLowerCase();
    if (k >= '1' && k <= '8') window.mlfKeyUp(parseInt(k, 10) - 1);
    else if ('zxcvbnm,'.includes(k)) window.mlfKeyUp(8 + 'zxcvbnm,'.indexOf(k));
  });

  /* Live 30 FPS Hardware LED & HUD Sync */
  function syncHardwarePanel() {
    if (window.Module && Module._mlf_web_get_state && Module.HEAP32) {
      if (!statePtr) statePtr = Module._malloc(48);
      Module._mlf_web_get_state(statePtr);
      const base = statePtr >> 2;
      const playing  = Module.HEAP32[base + 0];
      const page     = Module.HEAP32[base + 1];
      const trk      = Module.HEAP32[base + 2];
      const noteMode = Module.HEAP32[base + 3];
      const playhead = Module.HEAP32[base + 4];
      const actMask  = Module.HEAP32[base + 5];
      const hiMask   = Module.HEAP32[base + 6];
      const micMask  = Module.HEAP32[base + 7];
      const peakPct  = Module.HEAP32[base + 8];
      const bpm      = Module.HEAP32[base + 9];
      const rec      = Module.HEAP32[base + 10];
      const stepPg   = Module.HEAP32[base + 11];

      currentPage = page;

      const pwr = document.getElementById('pwr-led');
      if (pwr) pwr.classList.toggle('on', peakPct > 8 || playing === 1);

      const hud = document.getElementById('hud-readout');
      if (hud) {
        hud.textContent = `TRACK: ${TRACK_NAMES[trk] || 'T1'} · BPM: ${bpm} · BAR ${stepPg + 1}/4 · ${noteMode ? 'LIVE' : 'STEPS'}`;
      }

      const barBtn = document.getElementById('btn-bar-page');
      if (barBtn) barBtn.textContent = `BAR ${stepPg + 1}/4`;
      const nBtn = document.getElementById('btn-notes-mode');
      if (nBtn) {
        nBtn.textContent = noteMode ? 'KEYS: LIVE' : 'KEYS: STEPS';
        nBtn.classList.toggle('active', noteMode === 1);
      }

      const lbls = PAGE_ENC_LABELS[page] || ['P1', 'P2', 'P3', 'P4'];
      for (let i = 0; i < 4; i++) {
        const el = document.getElementById(`enc${i}-lbl`);
        if (el) el.textContent = lbls[i];
      }
      const e4 = document.getElementById('enc4-lbl');
      if (e4) e4.textContent = (page === 6) ? 'VINYL JOG' : 'TONE';

      if (bezel) bezel.classList.toggle('scratch-mode', page === 6);
      const cap = document.getElementById('bezel-caption');
      if (cap) {
        cap.textContent = (page === 6) ? '● DRAG DIRECTLY ON VINYL TO SCRATCH!' : 'ST7789 · 240×240 RGB565';
        cap.classList.toggle('scratch-hint', page === 6);
      }

      [1, 2, 3, 4, 5, 6, 7, 8, 9, 10].forEach((pid) => {
        const b = document.getElementById(`pbtn-${pid}`);
        if (b) {
          b.classList.toggle('active-amber', page === pid);
          b.classList.toggle('active', page === pid && b.classList.contains('mini-pill'));
        }
      });

      const pBtn = document.getElementById('fbtn-play');
      if (pBtn) pBtn.classList.toggle('active-mint', playing === 1);
      const rBtn = document.getElementById('fbtn-rec');
      if (rBtn) rBtn.classList.toggle('active-coral', rec === 1);

      for (let k = 0; k < 16; k++) {
        const led = keyLedEls[k];
        if (!led) continue;
        led.className = 'key-led';
        if (page === 6) {
          if (k < 8) led.classList.add('step-on');
          else if (k === 8 || k === 9) led.classList.add('step-acc');
          else led.classList.add('step-micro');
        } else if (!noteMode && page !== 3) {
          if (k === playhead) led.classList.add('playhead');
          else if (actMask & (1 << k)) {
            if (hiMask & (1 << k)) led.classList.add('step-acc');
            else if (micMask & (1 << k)) led.classList.add('step-micro');
            else led.classList.add('step-on');
          }
        }
      }
    }
    requestAnimationFrame(syncHardwarePanel);
  }
  requestAnimationFrame(syncHardwarePanel);

  /* Dialog & SHA-256 Copy */
  const dlg = document.getElementById('flash-guide-dialog');
  const openG = document.getElementById('btn-open-guide');
  const closeG = document.getElementById('btn-close-guide');
  if (openG && dlg) openG.onclick = () => dlg.showModal();
  if (closeG && dlg) closeG.onclick = () => dlg.close();
  const copyBtn = document.getElementById('btn-copy-sha');
  if (copyBtn) {
    copyBtn.onclick = () => {
      const box = document.getElementById('fwsc-sha-box');
      if (box && box.dataset.sha && navigator.clipboard) {
        navigator.clipboard.writeText(box.dataset.sha);
        copyBtn.textContent = 'Copiado!';
        setTimeout(() => { copyBtn.textContent = 'Copiar SHA-256'; }, 1500);
      }
    };
  }

  /* SysEx & WebMIDI */
  let midiOut = null, fwBytes = null;
  const midiStatus = document.getElementById('midi-status');
  const flashBtn = document.getElementById('btn-flash');
  const flashStatus = document.getElementById('flash-status');

  document.getElementById('btn-midi-connect').onclick = async () => {
    if (!navigator.requestMIDIAccess) { midiStatus.textContent = 'WebMIDI not supported in this browser.'; return; }
    try {
      const access = await navigator.requestMIDIAccess({ sysex: true });
      const outs = Array.from(access.outputs.values());
      if (!outs.length) { midiStatus.textContent = 'WebMIDI enabled, no MIDI outputs found.'; return; }
      midiOut = outs[0]; midiStatus.textContent = 'Connected to: ' + midiOut.name;
      if (fwBytes) flashBtn.disabled = false;
    } catch (err) { midiStatus.textContent = 'WebMIDI permission denied: ' + err.message; }
  };

  document.getElementById('btn-export-syx').onclick = () => {
    if (!window.Module || !Module._mlf_web_export_sysex) return;
    const maxLen = Module._mlf_web_get_sysex_max();
    const ptr = Module._malloc(maxLen);
    const len = Module._mlf_web_export_sysex(ptr, maxLen);
    const bytes = new Uint8Array(Module.HEAPU8.buffer, ptr, len).slice();
    Module._free(ptr);
    const a = document.createElement('a');
    a.href = URL.createObjectURL(new Blob([bytes], { type: 'application/octet-stream' }));
    a.download = 'moonlofi_project.syx';
    a.click();
  };

  document.getElementById('file-syx').onchange = async (e) => {
    const file = e.target.files[0];
    if (!file || !window.Module || !Module._mlf_web_import_sysex) return;
    const buf = new Uint8Array(await file.arrayBuffer());
    const ptr = Module._malloc(buf.length);
    Module.HEAPU8.set(buf, ptr);
    const ok = Module._mlf_web_import_sysex(ptr, buf.length);
    Module._free(ptr);
    midiStatus.textContent = ok ? 'MOONLOFI project imported into simulator!' : 'Invalid or corrupted .syx file.';
  };

  document.getElementById('file-fwsc').onchange = async (e) => {
    const file = e.target.files[0];
    if (!file) return;
    fwBytes = new Uint8Array(await file.arrayBuffer());
    const digest = await crypto.subtle.digest('SHA-256', fwBytes);
    const hex = Array.from(new Uint8Array(digest)).map(b => b.toString(16).padStart(2, '0')).join('');
    flashStatus.textContent = `${file.name} (${fwBytes.length} bytes) SHA-256: ${hex.slice(0, 16)}...`;
    if (midiOut) flashBtn.disabled = false;
  };

  flashBtn.onclick = () => {
    if (!fwBytes || !midiOut) return;
    if (!confirm('Flash MOONLOFI firmware to connected FM-1? Ensure you backed up factory presets first.')) return;
    flashStatus.textContent = 'Ready: use felucca-bsp / M-UPGRADE compatible SysEx loader protocol.';
  };
})();
