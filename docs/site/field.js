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
  const parts = typeof makePartsView === 'function' && typeof diceParts !== 'undefined'
    ? makePartsView(root, audio, diceParts) : null;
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
  function paint(current) {
    parts?.show(current);
    const ratio = Math.min(1,current / duration);
    clock.textContent = time(current) + ' / ' + time(duration);
    slider.value = Math.round(ratio * 1000);
    slider.setAttribute('aria-valuetext',time(current)+' of '+time(duration));
    bars.forEach((bar,i) => bar.classList.toggle('lit', i < bars.length * ratio));
  }
  function button() {
    play.setAttribute('aria-label', (audio.paused ? 'Play ' : 'Pause ') + title);
    play.classList.toggle('playing', !audio.paused);
  }
  function fail() {
    get('.error').textContent = 'The example couldn’t play. Try again or download the offline guide.';
    button();
  }
  function start() {
    for (const other of document.querySelectorAll('audio')) if (other !== audio) other.pause();
    get('.error').textContent = '';
    audio.play().catch(e => {if (e.name !== 'AbortError') fail()});
  }
  function load(change) {
    const resume = !audio.paused;
    const key = select ? select.value : audio.getAttribute('src').split('/').pop().slice(0,-4);
    title = select ? select.selectedOptions[0].textContent : get('.meta span').textContent;
    const [seconds, data] = levels[key];
    document.querySelector('.hint').textContent = 'Twine24 · ' + credits[key];
    duration = seconds;
    pendingSeek = 0;
    bars.forEach((bar,i) => {bar.style.height = data[i] + '%'});
    if (change) {
      audio.pause();
      audio.src = 'site/' + key + '.mp3';
      const img = get('.display');
      img.alt = (document.body.classList.contains('dice') ? 'Rhythm settings for ' : 'T1 controls for ') + title;
      img.src = 'site/' + key.replace(/-session$/, '') + '.png';
      get('.error').textContent = '';
    }
    parts?.load(key, title);
    button();
    paint(0);
    if (resume) start();
  }
  play.onclick = () => audio.paused ? start() : audio.pause();
  audio.onplay = audio.onpause = button;
  audio.ontimeupdate = () => paint(audio.currentTime);
  audio.onended = () => {button();paint(0)};
  audio.onerror = fail;
  audio.onloadedmetadata = () => {
    if (pendingSeek) {audio.currentTime = pendingSeek;pendingSeek = 0}
  };
  slider.oninput = () => {
    const t = Number(slider.value) / 1000 * duration;
    if (audio.readyState) audio.currentTime = t;
    else {pendingSeek = t;audio.preload = 'metadata'}
    paint(t);
  };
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
