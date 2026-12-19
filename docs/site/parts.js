// The sequencer has three independent gates. Use the recording's own time
// so a pause, a seek or buffering never advances the pattern on its own.
function makePartsView(root, scores, mixer) {
  const get = selector => root.querySelector(selector);
  const head = get('.view-head'), parts = get('#parts'), controlsView = get('#controls');
  const controlsButton = head.querySelector('[aria-controls="controls"]');
  const partsButton = head.querySelector('[aria-controls="parts"]');
  const keys = get('.t-keys'), display = get('.display');
  let track, piece, selected = 0, image;
  const playhead = get('.playhead'), counter = get('.bar-count');
  const names = ['Main', 'Pulse', 'Answer'];
  const pitches = ['C','C♯','D','D♯','E','F','F♯','G','G♯','A','A♯','B'];
  const bar = 96 * 4, span = bar * 2;
  const reduce = window.matchMedia('(prefers-reduced-motion: reduce)');
  let score, lanes, page, position = 0, lastBar;

  const controls = get('.mix-buttons'), help = get('.mix-help'), reset = get('.mix-help button');
  let solo = -1, muted;

  const element = (tag, text) => {
    const node = document.createElement(tag);
    if (text) node.textContent = text;
    return node;
  };

  function addButtons(lane, index) {
    const name = names[index] + ', ' + lane.sound;
    const group = element('div');
    const mute = element('button');
    const listen = element('button');
    mute.setAttribute('aria-label', 'Mute ' + name);
    listen.setAttribute('aria-label', 'Solo ' + name);
    listen.append(element('span', 'Solo'));
    mute.onclick = () => {
      // Coming out of Solo, toggle exactly the row that was tapped.
      if (solo !== -1) muted = lanes.map((_, i) => i !== solo);
      solo = -1;
      muted[index] = !muted[index];
      updateMix();
    };
    listen.onclick = () => {
      solo = solo === index ? -1 : index;
      updateMix();
    };
    group.append(mute, listen);
    controls.append(group);
    return {mute, listen};
  }

  function updateMix() {
    controls.hidden = !mixer;
    parts.classList.toggle('mixable', !!mixer);
    const on = muted.map((off, i) => solo === -1 ? !off : i === solo);
    const all = on.every(Boolean);
    for (const [i, lane] of lanes.entries()) {
      for (const node of [lane.label, lane.reading, lane.row]) {
        node.classList.toggle('silent', !on[i]);
      }
      lane.mute.setAttribute('aria-pressed', String(!on[i]));
      lane.listen.setAttribute('aria-pressed', String(solo === i));
    }
    mixer?.mix(on);
    audible = on;
    lastFrame = null;
    if (score && !controlsView.hidden) show(position);
    help.hidden = !mixer || parts.hidden;
    reset.hidden = all;
    const quiet = names.filter((_, i) => !on[i]);
    get('.mix-help span').textContent = all ? 'Tap a row to mute. Tap Solo to hear it alone.'
      : solo !== -1 ? names[solo] + ' solo' : quiet.length === 3 ? 'All parts muted'
      : quiet.join(' and ') + ' muted';
  }

  function resetMix() {
    solo = -1;
    muted = [false, false, false];
    updateMix();
  }

  reset.onclick = resetMix;

  function pitchName(cents) {
    const note = Math.round(cents / 100);
    return pitches[note % 12] + (Math.floor(note / 12) - 1);
  }

  function createLane(lane, index) {
    const label = element('div');
    label.append(element('b', names[index]), element('span', lane.sound));
    const row = element('div');
    const reading = element('span');
    get('.labels').append(label);
    get('.patterns').append(row);
    get('.readings').append(reading);
    // Keep pitch positions consistent when turning to the next two bars.
    const notes = lane.events.flatMap(e => e.filter((_, i) => i >= 3 && i % 2));
    const high = Math.max(...notes), low = Math.min(...notes);
    const y = pitch => 50 - (pitch - (high + low) / 2) * 58 / Math.max(800, high - low);
    return {label, row, reading, events:lane.events, y, ...addButtons(lane, index)};
  }

  function drawBars(lane, from) {
    const {row, events, y} = lane;
    row.replaceChildren();
    lane.shapes = [];
    lane.active = null;
    for (const event of events) {
      const [start, duration, velocity, pitch] = event;
      if (start >= from + span || start + duration <= from) continue;
      const block = element('span');
      const offset = tick => (tick - from) * 100 / span + '%';
      block.style.left = offset(start);
      block.style.setProperty('--strength', velocity / 127);
      if (score.drums) {
        block.style.height = (14 + 64 * velocity / 127) + '%';
      } else {
        // A held gate can cross a bar boundary or change pitch mid-note.
        // Keep the whole event in both windows and clip the part outside.
        block.style.width = duration * 100 / span + '%';
        for (let i = 3; i < event.length; i += 2) {
          const segment = element('span');
          const at = i === 3 ? 0 : event[i - 1];
          const end = event[i + 1] ?? duration;
          segment.style.left = (100 * at / duration) + '%';
          segment.style.width = (100 * (end - at) / duration) + '%';
          segment.style.top = y(event[i]) + '%';
          block.append(segment);
        }
      }
      row.append(block);
      lane.shapes.push({event, block});
    }
  }

  function centsAt(note, tick) {
    let pitch = note[3];
    for (let i = 4; i < note.length && note[0] + note[i] <= tick; i += 2) pitch = note[i+1];
    return pitch;
  }

  function light(lane, tick) {
    const current = lane.shapes.find(({event:[at, length]}) => tick >= at && tick < at + length);
    if (current !== lane.active) {
      lane.active?.block.classList.remove('lit');
      current?.block.classList.add('lit');
      lane.active = current;
      lane.label.classList.toggle('lit', !!current);
      lane.reading.classList.toggle('lit', !!current);
    }
    if (score.drums) return;
    const text = current ? pitchName(centsAt(current.event, tick)) : '–';
    if (lane.reading.textContent !== text) lane.reading.textContent = text;
  }

  // The recording drives both views. Look up the last event at this time
  // so a seek, even backwards, shows the same picture as uninterrupted play.
  const canvas = get('.motion'), ctx = canvas?.getContext('2d');
  const colours = ['#63baf7', '#f7b552', '#ff694a'];
  const lamps = ['#63baf7', '#d6d6de', '#f7b552'];
  let audible = [true, true, true], lastFrame = null, rings;
  function at(events, tick) {
    let lo = 0, hi = events.length;
    while (lo < hi) {
      const mid = (lo + hi) >> 1;
      if (events[mid][0] <= tick) lo = mid + 1;
      else hi = mid;
    }
    return lo - 1;
  }
  function rect(x, y, w, h, colour) {
    ctx.fillStyle = colour;
    ctx.fillRect(x, y, w, h);
  }
  function dot(x, y, r, colour) {
    ctx.fillStyle = colour;
    ctx.beginPath();
    ctx.arc(x, y, r, 0, Math.PI * 2);
    ctx.fill();
  }

  function rhythm(step, hits) {
    const beat = track === 'rain' || track === 'seven';
    const separate = track === 'tide';
    for (let i = 0; i < 3; i++) {
      const x = separate ? 50 + i * 170 : 20;
      const y = separate ? 92 : 68 + i * 20;
      rect(x - 9, y - 9, 18, 18, 'black');
      dot(x, y, hits[i] ? 7 : 4, hits[i] ? lamps[i] : '#29383f');
      if (hits[i]) dot(x, y, 3, 'white');
    }
    // The seven-step kit wraps before the bar line. Follow the actual beat.
    if (beat) {
      const n = score.drums ? 7 : 8;
      const x = 78 + Math.floor(step * 392 / n), w = Math.floor(392 / n) - 6;
      rect(x, 59, w, 59, '#ffffff25');
      rect(x, 117, w, 3, 'white');
      hits.forEach((hit, i) => {
        if (hit) rect(x, i === 1 ? 86 : 63 + i * 20, w, i === 1 ? 4 : 10, 'white');
      });
    }
  }

  // The space under the knob diagrams shows the last eight notes or hits
  // in each part. Highlight sounding notes and respect the mix.
  function trace(tick, indices) {
    rect(12, 97, 456, 28, 'black');
    for (let i = 0; i < 3; i++) {
      if (!audible[i]) continue;
      const lane = lanes[i], last = indices[i], left = 16 + i * 154;
      for (let j = 0; j < 8 && j <= last; j++) {
        const e = lane.events[last - j];
        const x = left + (7 - j) * 18;
        const active = tick < e[0] + e[1];
        const colour = active ? 'white' : colours[i];
        if (score.drums) {
          const h = Math.round(e[2] * 24 / 127);
          rect(x, 122 - h, 14, h, colour);
        } else {
          const pitch = centsAt(e, tick);
          rect(x, 97 + Math.round(lane.y(pitch) * .23), 14, 4, colour);
        }
      }
    }
  }
  // Dice records Y as a horizontal position. The centre is always zero,
  // even when Bias favours one side or the example only uses part of the range.
  function motion(x) {
    const zero = 240, negative = colours[0], positive = colours[2];
    rect(0, 99, 480, 25, 'black');
    rect(24, 109, 432, 4, '#41535c');
    rect(zero, 109, x - zero, 4, x < zero ? negative : positive);
    // Keep the signs and zero outside the path of the moving dot.
    rect(2, 109, 14, 4, negative);
    rect(464, 109, 14, 4, positive);
    rect(469, 104, 4, 14, positive);
    rect(zero - 4, 82, 8, 17, 'white');
    rect(zero - 7, 85, 14, 11, 'white');
    rect(zero - 4, 85, 8, 11, 'black');
    rect(zero - 2, 101, 4, 21, 'white');
    dot(x, 111, 8, 'black');
    dot(x, 111, 6, 'white');
  }

  function animate(tick) {
    if (!ctx || !score.steps) return;
    canvas.hidden = reduce.matches && selected !== 3;
    if (canvas.hidden) return;
    if (reduce.matches) tick = 0; // Keep the labelled Y scale still.
    const [, step, frame] = score.steps[at(score.steps, tick)];
    const y = selected === 3 ? score.y[at(score.y, tick)][1] : 0;
    // Each view repaints only when its visible values change.
    const indices = selected === 0 || selected === 2 ? lanes.map(l => at(l.events, tick)) : [];
    const hits = indices.map((j, i) => {
      const e = lanes[i].events[j];
      if (!audible[i] || !e || tick >= e[0] + e[1]) return 0;
      return selected === 2 ? centsAt(e, tick) : 1;
    });
    const state = selected === 0 ? [frame, ...hits] : selected === 1 ? [frame]
      : selected === 2 ? [...indices, ...hits] : [y];
    const key = selected + ':' + state.join(',');
    if (lastFrame === key) return;
    lastFrame = key;
    ctx.clearRect(0, 0, 480, 224);
    if (selected === 0) rhythm(step, hits);
    if (selected === 1) {
      if (!rings) {
        rings = new Image();
        rings.onload = () => { lastFrame = null; if (parts.hidden) show(position); };
        rings.src = 'site/controls/loop.png?v=21.1';
      }
      if (rings.complete && rings.naturalWidth) {
        ctx.drawImage(rings, frame % 8 * 100, Math.floor(frame / 8) * 100,
                      100, 100, 190, 25, 100, 100);
      }
    }
    if (selected === 2) trace(tick, indices);
    if (selected === 3) motion(y);
  }

  // The background only changes when a setting changes. The canvas
  // above it follows the performance even when the knobs stay still.
  function showControls(tick) {
    let change = 0;
    if (selected === 0 && (track === 'seven' || track === 'five')) {
      change = [0, 768, 1536, 0][Math.floor(tick / span)];
    } else if (selected === 1) {
      if (track === 'five' && tick >= 480) change = 480;
      if (track === 'tide' && tick >= 768) change = 768;
    }
    const name = track + '-t' + (selected + 1) + (change ? '-' + change : '');
    animate(tick);
    if (image === name) return;
    image = name;
    display.src = 'site/controls/' + name + '.png?v=21';
    const details = [
      score.drums ? 'Rate, Bias, Jitter, Beat' : 'Rate, Bias, Jitter, ' + (track === 'rain' ? 'Beat' : 'Mode'),
      't Rhythm, Déjà Vu, Length, ' + (score.drums ? 'X Hits' : 'X Melody'),
      'Spread, Bias, Steps, ' + (score.drums ? 'Range' : 'Octaves'),
      'Spread, Bias, Steps, Y rate. Y is zero at the centre, negative to the left and positive to the right'
    ];
    display.alt = piece + ', ' + keys.children[selected].getAttribute('aria-label') + '. ' + details[selected] + '.';
  }

  function selectScreen(index) {
    selected = index;
    for (const [i, button] of [...keys.children].entries()) {
      button.setAttribute('aria-pressed', String(i === index));
    }
    show(position);
  }

  function show(seconds) {
    position = seconds;
    if (!score || document.hidden) return;
    const tick = Math.min(8 * bar - .0001, Math.max(0, seconds * score.bpm * 96 / 60 + 1e-8));
    if (parts.hidden) return showControls(tick);
    const measure = Math.floor(tick / bar);
    if (measure !== lastBar) {
      counter.textContent = 'Bar ' + (measure + 1) + ' / 8';
      lastBar = measure;
    }
    const next = Math.floor(tick / span);
    if (next !== page) {
      page = next;
      for (const lane of lanes) drawBars(lane, page * span);
    }
    if (!reduce.matches) playhead.style.left = (tick % span) * 100 / span + '%';
    for (const lane of lanes) light(lane, tick);
  }

  function changeView(showRoll) {
    parts.hidden = !showRoll;
    controlsView.hidden = showRoll;
    controlsButton.setAttribute('aria-pressed', String(!showRoll));
    partsButton.setAttribute('aria-pressed', String(showRoll));
    head.classList.toggle('settings', !showRoll);
    lastFrame = null;
    show(position);
    if (score) updateMix();
  }
  function load(key, title) {
    score = scores[key];
    track = key.replace(/-session$/, '');
    piece = title;
    position = 0;
    lastFrame = null;
    partsButton.textContent = score.drums ? 'Drum grid' : 'Piano roll';
    get('.instrument').textContent = score.drums ? 'Drum' : 'Synth';
    const screens = ['Rhythm', 'Loop', score.drums ? 'Expression' : 'Melody', 'Motion'];
    screens.forEach((label, i) => {
      keys.children[i].setAttribute('aria-label', 'T' + (i + 1) + ' ' + label);
    });
    page = lastBar = -1;
    get('.tempo').textContent = score.bpm + ' bpm';
    for (const col of ['.labels', '.patterns', '.readings', '.mix-buttons']) get(col).replaceChildren();
    lanes = score.lanes.map(createLane);
    parts.classList.toggle('kit', score.drums);
    parts.setAttribute('role', 'group');
    parts.setAttribute('aria-label', title + '. ' +
      score.lanes.map((lane, i) => names[i] + ' plays ' + lane.sound).join('. ') + '. ' +
      (score.drums ? 'Taller bars show stronger hits.' : 'Higher marks show higher notes. Longer marks show longer notes.'));
    resetMix();
    selectScreen(selected);
  }
  controlsButton.onclick = () => changeView(false);
  partsButton.onclick = () => changeView(true);
  document.addEventListener('visibilitychange', () => show(position));
  reduce.addEventListener('change', () => { lastFrame = null; show(position); });
  [...keys.children].forEach((button, i) => {
    button.onclick = () => selectScreen(i);
  });
  keys.hidden = false;
  head.hidden = false;
  // Open on T1 unless the link explicitly requests the roll or drum grid.
  changeView(location.hash === '#parts');
  window.addEventListener('hashchange', () => {
    if (location.hash === '#controls' || location.hash === '#parts') {
      changeView(location.hash === '#parts');
    }
  });
  return {load, show, disableMix() {mixer = null; resetMix()}};
}
