// Browser side of SfmlAudio.cpp: sound effects go through Web Audio, music through <audio>
// elements so that a track is streamed instead of being loaded with the game.

addToLibrary({
  $ODAudio: {
    context: null,
    masterGain: null,
    globalVolume: 1,
    nextId: 1,
    buffers: {},
    sounds: {},
    musics: {},

    getContext: () => {
      if (!ODAudio.context) {
        ODAudio.context = new AudioContext();
        ODAudio.masterGain = ODAudio.context.createGain();
        ODAudio.masterGain.gain.value = ODAudio.globalVolume;
        ODAudio.masterGain.connect(ODAudio.context.destination);
        // Browsers keep a page silent until the user interacts with it
        const unlock = () => {
          if (ODAudio.context.state === 'suspended') {
            ODAudio.context.resume();
          }
          for (const music of Object.values(ODAudio.musics)) {
            if (music.wanted && music.element.paused) {
              music.element.play().catch(() => {});
            }
          }
        };
        for (const type of ['pointerdown', 'keydown']) {
          window.addEventListener(type, unlock, true);
        }
      }
      return ODAudio.context;
    },

    // Resolves to the decoded sound. A sound the browser cannot decode stays silent.
    decode: (buffer) => {
      if (!buffer.decoded) {
        const content = FS.readFile(buffer.filename);
        buffer.decoded = ODAudio.getContext().decodeAudioData(content.buffer).catch((error) => {
          err('Cannot decode ' + buffer.filename + ': ' + error);
          return null;
        });
      }
      return buffer.decoded;
    },

    stopSound: (sound) => {
      // Also makes a sound still being decoded forget about starting
      sound.playId++;
      sound.playing = false;
      if (sound.source) {
        sound.source.onended = null;
        sound.source.stop();
        sound.source.disconnect();
        sound.source = null;
      }
    },
  },

  odAudioSetListenerPosition__deps: ['$ODAudio'],
  odAudioSetListenerPosition: (x, y, z) => {
    const listener = ODAudio.getContext().listener;
    if (listener.positionX) {
      listener.positionX.value = x;
      listener.positionY.value = y;
      listener.positionZ.value = z;
    } else {
      listener.setPosition(x, y, z);
    }
  },

  odAudioSetListenerDirection__deps: ['$ODAudio'],
  odAudioSetListenerDirection: (x, y, z) => {
    const listener = ODAudio.getContext().listener;
    // SFML always uses the Y axis as the up vector
    if (listener.forwardX) {
      listener.forwardX.value = x;
      listener.forwardY.value = y;
      listener.forwardZ.value = z;
      listener.upX.value = 0;
      listener.upY.value = 1;
      listener.upZ.value = 0;
    } else {
      listener.setOrientation(x, y, z, 0, 1, 0);
    }
  },

  odAudioSetGlobalVolume__deps: ['$ODAudio'],
  odAudioSetGlobalVolume: (volume) => {
    ODAudio.globalVolume = volume / 100;
    if (ODAudio.masterGain) {
      ODAudio.masterGain.gain.value = ODAudio.globalVolume;
    }
    for (const music of Object.values(ODAudio.musics)) {
      music.element.volume = music.volume * ODAudio.globalVolume;
    }
  },

  odAudioCreateBuffer__deps: ['$ODAudio', '$FS'],
  odAudioCreateBuffer: (filename) => {
    const id = ODAudio.nextId++;
    ODAudio.buffers[id] = { filename: UTF8ToString(filename), decoded: null };
    return id;
  },

  odAudioDestroyBuffer__deps: ['$ODAudio'],
  odAudioDestroyBuffer: (id) => {
    delete ODAudio.buffers[id];
  },

  odAudioCreateSound__deps: ['$ODAudio'],
  odAudioCreateSound: () => {
    const id = ODAudio.nextId++;
    ODAudio.sounds[id] = { source: null, playing: false, playId: 0 };
    return id;
  },

  odAudioDestroySound__deps: ['$ODAudio'],
  odAudioDestroySound: (id) => {
    ODAudio.stopSound(ODAudio.sounds[id]);
    delete ODAudio.sounds[id];
  },

  odAudioPlaySound__deps: ['$ODAudio'],
  odAudioPlaySound: (id, bufferId, loop, relative, volume, attenuation, minDistance, x, y, z) => {
    const context = ODAudio.getContext();
    const sound = ODAudio.sounds[id];
    const buffer = ODAudio.buffers[bufferId];
    ODAudio.stopSound(sound);
    // While the page is silenced, sounds would pile up and all start with the first click
    if (!buffer || context.state !== 'running') {
      return;
    }

    sound.playing = true;
    const playId = sound.playId;
    ODAudio.decode(buffer).then((decoded) => {
      if (sound.playId !== playId) {
        return;
      }
      if (!decoded) {
        sound.playing = false;
        return;
      }

      const source = context.createBufferSource();
      source.buffer = decoded;
      source.loop = !!loop;
      const gain = context.createGain();
      gain.gain.value = volume / 100;
      source.connect(gain);
      if (relative || attenuation === 0) {
        gain.connect(ODAudio.masterGain);
      } else {
        const panner = new PannerNode(context, {
          panningModel: 'equalpower',
          distanceModel: 'inverse',
          refDistance: minDistance,
          rolloffFactor: attenuation,
          positionX: x,
          positionY: y,
          positionZ: z,
        });
        gain.connect(panner);
        panner.connect(ODAudio.masterGain);
      }
      source.onended = () => {
        sound.source = null;
        sound.playing = false;
      };
      sound.source = source;
      source.start();
    });
  },

  odAudioStopSound__deps: ['$ODAudio'],
  odAudioStopSound: (id) => {
    ODAudio.stopSound(ODAudio.sounds[id]);
  },

  odAudioIsSoundPlaying__deps: ['$ODAudio'],
  odAudioIsSoundPlaying: (id) => ODAudio.sounds[id].playing ? 1 : 0,

  odAudioCreateMusic__deps: ['$ODAudio'],
  odAudioCreateMusic: (filename) => {
    const id = ODAudio.nextId++;
    const element = new Audio();
    element.preload = 'none';
    // The game only sees an empty file: the actual one is next to the page
    const name = UTF8ToString(filename).split('/').pop();
    element.src = 'music/' + encodeURIComponent(name);
    ODAudio.musics[id] = { element: element, volume: 1, wanted: false };
    return id;
  },

  odAudioDestroyMusic__deps: ['$ODAudio'],
  odAudioDestroyMusic: (id) => {
    ODAudio.musics[id].element.pause();
    delete ODAudio.musics[id];
  },

  odAudioSetMusicVolume__deps: ['$ODAudio'],
  odAudioSetMusicVolume: (id, volume) => {
    const music = ODAudio.musics[id];
    music.volume = volume / 100;
    music.element.volume = Math.min(1, Math.max(0, music.volume * ODAudio.globalVolume));
  },

  odAudioSetMusicLoop__deps: ['$ODAudio'],
  odAudioSetMusicLoop: (id, loop) => {
    ODAudio.musics[id].element.loop = !!loop;
  },

  odAudioPlayMusic__deps: ['$ODAudio'],
  odAudioPlayMusic: (id) => {
    // Also installs what resumes the music once the browser allows it
    ODAudio.getContext();
    const music = ODAudio.musics[id];
    music.wanted = true;
    music.element.play().catch(() => {});
  },

  odAudioStopMusic__deps: ['$ODAudio'],
  odAudioStopMusic: (id) => {
    const music = ODAudio.musics[id];
    music.wanted = false;
    music.element.pause();
    music.element.currentTime = 0;
  },
});
