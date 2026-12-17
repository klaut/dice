// All three stereo parts share one clock, even while muted. A short gain
// ramp avoids a click when a part enters or leaves halfway through a note.
function createMixer(ended) {
  const Audio = window.AudioContext || window.webkitAudioContext;
  if (!Audio || location.protocol === 'file:') return null;
  let context, request, buffers, key, duration, playing;
  let enabled = [true, true, true], offset = 0, generation = 0;
  let paused = true;

  function currentTime() {
    if (!playing) return offset;
    return Math.min(duration, offset + Math.max(0, context.currentTime - playing.start));
  }

  function release() {
    if (!playing) return;
    const now = context.currentTime;
    playing.sources[0].onended = null;
    playing.volume.gain.setTargetAtTime(0, now, .003);
    for (const source of playing.sources) source.stop(now + .025);
    playing = null;
  }

  function schedule() {
    if (offset >= duration) {
      paused = true;
      offset = 0;
      ended();
      return;
    }
    const volume = context.createGain();
    volume.connect(context.destination);
    const gains = enabled.map(on => {
      const node = context.createGain();
      node.gain.value = Number(on);
      node.connect(volume);
      return node;
    });
    const sources = buffers.map((buffer, i) => {
      const source = context.createBufferSource();
      source.buffer = buffer;
      source.connect(gains[i]);
      return source;
    });
    const start = context.currentTime + .01;
    if (offset) {
      volume.gain.setValueAtTime(0, start);
      volume.gain.linearRampToValueAtTime(1, start + .008);
    }
    playing = {start, sources, gains, volume};
    sources[0].onended = () => {
      if (playing?.sources !== sources) return;
      playing = null;
      paused = true;
      offset = 0;
      ended();
    };
    for (const source of sources) source.start(start, offset, duration - offset);
  }

  async function fetchPart(name, signal) {
    const file = key.replace(/-session$/, '-' + name);
    const response = await fetch('site/' + file + '.mp3', {signal});
    if (!response.ok) throw Error('Part unavailable');
    const data = await context.decodeAudioData(await response.arrayBuffer());
    if (Math.abs(data.duration - duration) > .08) throw Error('Part length mismatch');
    return data;
  }

  function pause() {
    offset = currentTime();
    paused = true;
    ++generation;
    request?.abort();
    release();
  }

  return {
    load(id, seconds) {
      pause();
      key = id;
      duration = seconds;
      offset = 0;
      buffers = null;
      enabled.fill(true);
    },
    get paused() { return paused; },
    get currentTime() { return currentTime(); },
    set currentTime(time) {
      offset = Math.min(duration, Math.max(0, time));
      if (playing) {
        release();
        schedule();
      }
    },
    pause,
    async play() {
      if (offset >= duration) offset = 0;
      const id = ++generation;
      paused = false;
      try {
        context ??= new Audio();
        await context.resume();
        if (id !== generation) return;
        if (!buffers) {
          request = new AbortController();
          const parts = await Promise.all(['main','pulse','answer'].map(name => fetchPart(name, request.signal)));
          if (id !== generation) return;
          buffers = parts;
        }
        schedule();
      } catch (error) {
        if (id !== generation) return;
        pause();
        throw error;
      }
    },
    mix(on) {
      enabled = on;
      if (!playing) return;
      const now = context.currentTime;
      playing.gains.forEach((node, i) => node.gain.setTargetAtTime(Number(enabled[i]), now, .004));
    }
  };
}
