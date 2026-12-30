// web_out/sound.js
// Procedural Web Audio API sound effects (no external audio assets required)

export class SoundFX {
    constructor() {
        this.ctx = null;
        this.muted = localStorage.getItem('genius_square_muted') === '1';
    }

    ensureContext() {
        if (this.muted) return null;
        if (!this.ctx) {
            const AudioCtx = window.AudioContext || window.webkitAudioContext;
            if (!AudioCtx) return null;
            this.ctx = new AudioCtx();
        }
        if (this.ctx.state === 'suspended') {
            this.ctx.resume().catch(() => {});
        }
        return this.ctx;
    }

    setMuted(muted) {
        this.muted = !!muted;
        localStorage.setItem('genius_square_muted', this.muted ? '1' : '0');
    }

    toggleMute() {
        this.setMuted(!this.muted);
        if (!this.muted) this.playRotate();
        return this.muted;
    }

    playSweep(startFreq, endFreq, durationSec, volume = 0.2, type = 'sine', delay = 0) {
        const ctx = this.ensureContext();
        if (!ctx) return;

        const now = ctx.currentTime + delay;
        const osc = ctx.createOscillator();
        const gain = ctx.createGain();

        osc.type = type;
        osc.frequency.setValueAtTime(startFreq, now);
        osc.frequency.linearRampToValueAtTime(endFreq, now + durationSec);

        gain.gain.setValueAtTime(0.0001, now);
        gain.gain.linearRampToValueAtTime(volume, now + 0.008);
        gain.gain.exponentialRampToValueAtTime(0.0001, now + durationSec);

        osc.connect(gain);
        gain.connect(ctx.destination);

        osc.start(now);
        osc.stop(now + durationSec + 0.02);
    }

    playPlace() {
        this.playSweep(380, 580, 0.09, 0.22, 'sine');
    }

    playRotate() {
        this.playSweep(520, 460, 0.055, 0.14, 'triangle');
    }

    playInvalid() {
        this.playSweep(220, 145, 0.15, 0.2, 'sawtooth');
    }

    playRoll() {
        // Light wooden dice cascade
        this.playSweep(310, 420, 0.05, 0.11, 'triangle', 0);
        this.playSweep(380, 490, 0.05, 0.11, 'triangle', 0.055);
        this.playSweep(450, 580, 0.06, 0.13, 'triangle', 0.11);
    }

    playWin() {
        // Bright ascending major arpeggio
        const notes = [523.25, 659.25, 783.99, 1046.5];
        notes.forEach((freq, idx) => {
            this.playSweep(freq, freq * 1.02, 0.26, 0.18, 'sine', idx * 0.085);
        });
    }
}
