// The sequencer has three independent gates. Use the recording's own time
// so a pause, a seek or buffering never advances the pattern on its own.
function makePartsView(root, scores, mixer) {
  const get = selector => root.querySelector(selector);
  const head = get('.view-head'), parts = get('#parts'), controlsView = get('#controls');
  const buttons = head.querySelectorAll('button');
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
    let text = '–';
    if (current) {
      const note = current.event;
      let pitch = note[3];
      for (let i = 4; i < note.length && note[0] + note[i] <= tick; i += 2) pitch = note[i + 1];
      text = pitchName(pitch);
    }
    if (lane.reading.textContent !== text) lane.reading.textContent = text;
  }

  // These are captures from Dice's own display renderer. Change only
  // when the performance changes a control on the selected page.
  function showControls(tick) {
    let change = 0;
    if (selected === 0 && (track === 'seven' || track === 'five')) {
      change = [0, 768, 1536, 0][Math.floor(tick / span)];
    } else if (selected === 1) {
      if (track === 'five' && tick >= 480) change = 480;
      if (track === 'tide' && tick >= 768) change = 768;
    }
    const name = track + '-t' + (selected + 1) + (change ? '-' + change : '');
    if (image === name) return;
    image = name;
    display.src = 'site/controls/' + name + '.png?v=21';
    const details = [
      score.drums ? 'Rate, Bias, Jitter, Beat' : 'Rate, Bias, Jitter, ' + (track === 'rain' ? 'Beat' : 'Mode'),
      't Rhythm, Déjà Vu, Length, ' + (score.drums ? 'X Hits' : 'X Melody'),
      'Spread, Bias, Steps, ' + (score.drums ? 'Range' : 'Octaves'),
      'Spread, Bias, Steps, Y rate'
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
    buttons[0].setAttribute('aria-pressed', String(showRoll));
    buttons[1].setAttribute('aria-pressed', String(!showRoll));
    head.classList.toggle('settings', !showRoll);
    show(position);
    if (score) updateMix();
  }
  function load(key, title) {
    score = scores[key];
    track = key.replace(/-session$/, '');
    piece = title;
    position = 0;
    buttons[0].textContent = score.drums ? 'Drum grid' : 'Piano roll';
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
  buttons[0].onclick = () => changeView(true);
  buttons[1].onclick = () => changeView(false);
  document.addEventListener('visibilitychange', () => show(position));
  reduce.addEventListener('change', () => show(position));
  [...keys.children].forEach((button, i) => {
    button.onclick = () => selectScreen(i);
  });
  keys.hidden = false;
  head.hidden = false;
  // A link to the control panel should open the screen it points to.
  changeView(location.hash !== '#controls');
  window.addEventListener('hashchange', () => {
    if (location.hash === '#controls' || location.hash === '#parts') {
      changeView(location.hash === '#parts');
    }
  });
  return {load, show, disableMix() {mixer = null; resetMix()}};
}
