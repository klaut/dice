function showViewNote() {
  if (location.hash === '#classic') {
    const note = document.getElementById('classic');
    if (note) note.open = true;
  }
}
showViewNote();
window.addEventListener('hashchange', showViewNote);

// Without JavaScript the pages still show the guide and a native audio player.
const modes = document.querySelectorAll('.modes button');
function showGuide(id) {
  for (const option of modes) {
    const page = document.getElementById(option.getAttribute('aria-controls'));
    page.hidden = page.id !== id;
    option.setAttribute('aria-pressed', String(!page.hidden));
  }
}
if (modes.length) {
  function selectHash() { showGuide(location.hash === '#drum' ? 'drum' : 'synth'); }
  selectHash();
  window.addEventListener('hashchange', () => {
    if (['#synth', '#drum'].includes(location.hash)) selectHash();
  });
  for (const option of modes) option.onclick = () => {
    const id = option.getAttribute('aria-controls');
    showGuide(id);
    history.replaceState(null, '', '#' + id);
  };
  document.querySelector('.quick').classList.add('interactive');
}

function setUpPlayer(root) {
  const get = css => root.querySelector(css);
  const audio = get('audio'), play = get('.play'), select = get('select');
  const slider = get('input'), wave = get('.wave'), clock = get('.clock');
  const mixer = typeof createMixer === 'function' ? createMixer(finish) : null;
  let player = mixer || audio;
  const parts = typeof makePartsView === 'function' && typeof diceParts !== 'undefined'
    ? makePartsView(root, diceParts, mixer) : null;
  const credits = {
    'rain-session': 'Filtered bass, electric piano and a bell.',
    'seven-session': 'Kick, snare and hi-hats. The kick and snare repeat every seven steps.',
    'five-session': 'Plucked string, mallet and two-operator FM.',
    'tide-session': 'Filtered bass, an FM pad and Swarm.'
  };
  const bars = [];
  let title, duration, pendingSeek = 0;
  for (let i = 0; i < 96; i++) {
    const line = document.createElement('i');
    wave.append(line);
    bars.push(line);
  }
  function time(seconds) {
    return Math.floor(seconds/60) + ':' + String(Math.floor(seconds % 60)).padStart(2,'0');
  }
  let frame = 0, lastPaint = -1;
  function paint(current, force = true) {
    parts?.show(current);
    if (!force && Math.abs(current - lastPaint) < .075) return;
    lastPaint = current;
    const ratio = Math.min(1,current / duration);
    clock.textContent = time(current) + ' / ' + time(duration);
    slider.value = Math.round(ratio * 1000);
    slider.setAttribute('aria-valuetext',time(current)+' of '+time(duration));
    bars.forEach((bar,i) => bar.classList.toggle('lit', i < bars.length * ratio));
  }
  function button() {
    play.classList.remove('loading');
    play.setAttribute('aria-label', (player.paused ? 'Play ' : 'Pause ') + title);
    play.classList.toggle('playing', !player.paused);
  }
  function fail() {
    get('.error').textContent = 'The example couldn’t play. Try again or download the offline guide.';
    button();
  }
  function follow() {
    cancelAnimationFrame(frame);
    if (player.paused || document.hidden) return;
    paint(player.currentTime, false);
    frame = requestAnimationFrame(follow);
  }
  function finish() {
    cancelAnimationFrame(frame);
    button();
    paint(0);
  }
  function pause() {
    player.pause();
    cancelAnimationFrame(frame);
    button();
    paint(player.currentTime);
  }
  async function start() {
    get('.error').textContent = '';
    const source = player;
    const ready = source.play();
    button();
    if (source === mixer) play.classList.add('loading');
    try {
      await ready;
      if (player !== source) return;
      button();
      follow();
    } catch (error) {
      if (error.name === 'AbortError') return;
      if (source === audio) return fail();
      // Keep the original stereo recording playable with no Web Audio,
      // or if the browser fails to get or decode any of the parts.
      player = audio;
      parts?.disableMix();
      seek(source.currentTime);
      await start();
      get('.error').textContent ||= 'Only the full mix is available. Reload to try the separate parts again.';
    }
  }
  document.addEventListener('visibilitychange', follow);
  function load(change) {
    const resume = !player.paused;
    const key = select ? select.value : audio.getAttribute('src').split('/').pop().slice(0,-4);
    title = select ? select.selectedOptions[0].textContent : get('.meta span').textContent;
    const [seconds, data] = levels[key];
    document.querySelector('.hint').textContent = 'Twine24 · ' + credits[key];
    duration = seconds;
    pendingSeek = 0;
    bars.forEach((bar,i) => {bar.style.height = data[i] + '%'});
    if (change) {
      player.pause();
      audio.src = 'site/' + key + '.mp3';
      const img = get('.display');
      if (!parts) {
        img.alt = 'Rhythm settings for ' + title;
        img.src = 'site/controls/' + key.replace(/-session$/, '') + '-t1.png?v=21';
      }
      get('.error').textContent = '';
    }
    if (player === mixer) mixer.load(key, duration);
    parts?.load(key, title);
    button();
    paint(0);
    if (resume) start();
  }
  play.onclick = () => player.paused ? start() : pause();
  audio.onplay = () => {if (player === audio) {button(); follow()}};
  audio.onpause = () => {if (player === audio) button()};
  audio.onended = finish;
  audio.onerror = () => {if (player === audio) fail()};
  audio.onloadedmetadata = () => {
    if (pendingSeek) {audio.currentTime = pendingSeek;pendingSeek = 0}
  };
  function seek(t) {
    if (player === mixer || audio.readyState) player.currentTime = t;
    else {pendingSeek = t;audio.preload = 'metadata'}
    paint(t);
  }
  slider.oninput = () => seek(Number(slider.value) / 1000 * duration);
  if (select) {
    // Match the screen and audio on browsers that restore form selections.
    select.value = audio.getAttribute('src').split('/').pop().slice(0,-4);
    select.onchange = () => load(true);
    for (const b of root.querySelectorAll('[data-step]')) b.onclick = () => {
      select.selectedIndex = (select.selectedIndex + Number(b.dataset.step) + select.length) % select.length;
      load(true);
    };
  }
  load(false);
  root.classList.add('ready');
}
for (const player of document.querySelectorAll('.player')) setUpPlayer(player);
