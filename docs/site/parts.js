// The sequencer has three independent gates. Use the recording's own time
// so a pause, a seek or buffering never advances the pattern on its own.
function makePartsView(root, audio, scores) {
  const get = selector => root.querySelector(selector);
  const head = get('.view-head'), parts = get('#parts'), rhythm = get('#rhythm');
  const buttons = head.querySelectorAll('button');
  const playhead = get('.playhead'), counter = get('.bar-count');
  const names = ['Main', 'Pulse', 'Answer'];
  const pitches = ['C','C♯','D','D♯','E','F','F♯','G','G♯','A','A♯','B'];
  const bar = 96 * 4, span = bar * 2;
  const reduce = window.matchMedia('(prefers-reduced-motion: reduce)');
  let score, lanes, page, frame = 0, position = 0, lastBar;

  const element = (tag, text) => {
    const node = document.createElement(tag);
    if (text) node.textContent = text;
    return node;
  };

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
    return {label, row, reading, events:lane.events, y};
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

  function show(seconds) {
    position = seconds;
    if (!score || parts.hidden || document.hidden) return;
    const tick = Math.min(8 * bar - .0001, Math.max(0, seconds * score.bpm * 96 / 60 + 1e-8));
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
    playhead.style.left = (tick % span) * 100 / span + '%';
    for (const lane of lanes) light(lane, tick);
  }

  function stop() {
    cancelAnimationFrame(frame);
    frame = 0;
  }
  function run() {
    stop();
    if (parts.hidden || audio.paused || audio.ended || document.hidden) return;
    show(audio.currentTime);
    if (!reduce.matches) frame = requestAnimationFrame(run);
  }
  function changeView(showRoll) {
    parts.hidden = !showRoll;
    rhythm.hidden = showRoll;
    buttons[0].setAttribute('aria-pressed', String(showRoll));
    buttons[1].setAttribute('aria-pressed', String(!showRoll));
    head.classList.toggle('settings', !showRoll);
    if (showRoll) show(position);
    run();
  }
  function load(key, title) {
    stop();
    score = scores[key];
    page = lastBar = -1;
    get('.tempo').textContent = score.bpm + ' bpm';
    for (const col of ['.labels', '.patterns', '.readings']) get(col).replaceChildren();
    lanes = score.lanes.map(createLane);
    parts.classList.toggle('kit', score.drums);
    parts.setAttribute('role', 'img');
    parts.setAttribute('aria-label', title + '. ' +
      score.lanes.map((lane, i) => names[i] + ' plays ' + lane.sound).join('. ') + '. ' +
      (score.drums ? 'Taller bars show stronger hits.' : 'Higher marks show higher notes. Longer marks show longer notes.'));
    show(0);
  }
  buttons[0].onclick = () => changeView(true);
  buttons[1].onclick = () => changeView(false);
  audio.addEventListener('playing', run);
  audio.addEventListener('waiting', stop);
  audio.addEventListener('pause', () => {stop(); show(audio.ended ? 0 : audio.currentTime)});
  audio.addEventListener('seeked', () => show(audio.currentTime));
  document.addEventListener('visibilitychange', () => {show(position);run()});
  reduce.addEventListener('change', run);
  head.hidden = false;
  changeView(true);
  return {load, show};
}
