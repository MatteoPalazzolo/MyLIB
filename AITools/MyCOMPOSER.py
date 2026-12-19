"""
Compositore per:   struct Chunk { uint8_t note; uint8_t time; };
                   struct Chunk song[128];

Codifica usata (modificala qui sotto se la tua libreria è diversa):
  note = numero MIDI (60 = C4, 69 = A4 = 440 Hz), 0 = pausa
  time = durata in "tick"; 1 tick = TICK_MS millisecondi (regolabile da GUI)

Anteprima audio: winsound (Windows). Altrove l'anteprima è disattivata.
"""
import io
import math
import os
import re
import struct
import tempfile
import wave
import tkinter as tk
from tkinter import filedialog, messagebox

try:
    import winsound
except ImportError:
    winsound = None

MAX_CHUNKS = 128
FIRST_NOTE, LAST_NOTE = 48, 84          # C3 .. C6 mostrati sulla tastiera
NAMES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
BLACK = {1, 3, 6, 8, 10}


# ---- codifica: cambia qui se la tua tabella note è diversa -----------------
def note_to_value(midi):
    return midi            # valore scritto nel campo `note` (0 = pausa)

def value_to_note(v):
    return v
# ---------------------------------------------------------------------------


def note_name(m):
    return "PAUSA" if m == 0 else f"{NAMES[m % 12]}{m // 12 - 1}"


def freq(m):
    return 440.0 * 2 ** ((m - 69) / 12)


RATE = 22050


def render_wav(chunks, tick_ms):
    """Genera in memoria un WAV mono 16 bit (onda quadra morbida) per i chunk dati."""
    frames = bytearray()
    for m, t in chunks:
        n = int(RATE * t * tick_ms / 1000)
        if m == 0:
            frames += b"\x00\x00" * n
            continue
        f = freq(m)
        fade = min(n // 2, int(RATE * 0.005))
        for i in range(n):
            a = 0.3
            if fade and i < fade:
                a *= i / fade
            elif fade and i > n - fade:
                a *= (n - i) / fade
            v = 1.0 if math.sin(2 * math.pi * f * i / RATE) >= 0 else -1.0
            frames += struct.pack("<h", int(32767 * a * v))
    buf = io.BytesIO()
    with wave.open(buf, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(bytes(frames))
    return buf.getvalue()


class App:
    def __init__(self, root):
        self.root = root
        root.title("Song composer - struct Chunk")
        self.song = []                  # lista di (midi, tick)
        self.playing = False
        self._jobs = []
        self._tmp = tempfile.mkdtemp(prefix="composer_")
        self._n = 0

        top = tk.Frame(root); top.pack(fill="x", padx=8, pady=6)
        tk.Label(top, text="Durata (tick):").pack(side="left")
        self.dur = tk.IntVar(value=4)
        for label, v in [("1", 1), ("2", 2), ("4", 4), ("8", 8), ("16", 16)]:
            tk.Radiobutton(top, text=label, variable=self.dur, value=v,
                           indicatoron=False, width=3).pack(side="left", padx=1)
        tk.Label(top, text=" custom:").pack(side="left")
        tk.Spinbox(top, from_=1, to=255, width=4, textvariable=self.dur).pack(side="left")
        tk.Label(top, text="   1 tick (ms):").pack(side="left")
        self.tick_ms = tk.IntVar(value=100)
        tk.Spinbox(top, from_=10, to=1000, increment=10, width=5,
                   textvariable=self.tick_ms).pack(side="left")
        tk.Button(top, text="Pausa", command=lambda: self.add(0)).pack(side="left", padx=10)

        # tastiera
        W, H = 28, 130
        n_white = sum(1 for m in range(FIRST_NOTE, LAST_NOTE + 1) if m % 12 not in BLACK)
        self.kb = tk.Canvas(root, width=n_white * W, height=H, bg="gray")
        self.kb.pack(padx=8)
        x = 0
        pos = {}
        for m in range(FIRST_NOTE, LAST_NOTE + 1):
            if m % 12 not in BLACK:
                r = self.kb.create_rectangle(x, 0, x + W, H, fill="white", outline="black")
                self.kb.create_text(x + W / 2, H - 10, text=note_name(m), font=("Arial", 7))
                self.kb.tag_bind(r, "<Button-1>", lambda e, m=m: self.add(m))
                pos[m] = x
                x += W
        for m in range(FIRST_NOTE, LAST_NOTE + 1):
            if m % 12 in BLACK:
                bx = pos[m - 1] + W - 9
                r = self.kb.create_rectangle(bx, 0, bx + 18, H * 0.6, fill="black")
                self.kb.tag_bind(r, "<Button-1>", lambda e, m=m: self.add(m))

        # lista
        mid = tk.Frame(root); mid.pack(fill="both", expand=True, padx=8, pady=6)
        self.lb = tk.Listbox(mid, height=14, font=("Consolas", 10), selectmode="extended")
        sb = tk.Scrollbar(mid, command=self.lb.yview)
        self.lb.config(yscrollcommand=sb.set)
        self.lb.pack(side="left", fill="both", expand=True); sb.pack(side="left", fill="y")

        btns = tk.Frame(mid); btns.pack(side="left", padx=6, anchor="n")
        for text, cmd in [("▶ Play", self.play), ("■ Stop", self.stop),
                          ("Elimina", self.delete), ("Su", lambda: self.move(-1)),
                          ("Giù", lambda: self.move(1)), ("Svuota", self.clear),
                          ("Esporta .h", self.export), ("Importa .h", self.load)]:
            tk.Button(btns, text=text, width=12, command=cmd).pack(pady=2)

        self.status = tk.Label(root, anchor="w"); self.status.pack(fill="x", padx=8)
        self.refresh()

    # --- modifica ---
    def add(self, midi):
        if len(self.song) >= MAX_CHUNKS:
            messagebox.showwarning("Pieno", f"Massimo {MAX_CHUNKS} chunk.")
            return
        try:
            t = max(1, min(255, int(self.dur.get())))
        except (tk.TclError, ValueError):
            t = 4
        self.song.append((midi, t))
        self.refresh()
        self.lb.see("end")
        if midi and winsound and not self.playing:
            self._play_wav(render_wav([(midi, 2)], 100))

    def delete(self):
        for i in reversed(self.lb.curselection()):
            del self.song[i]
        self.refresh()

    def move(self, d):
        sel = self.lb.curselection()
        if len(sel) != 1:
            return
        i, j = sel[0], sel[0] + d
        if 0 <= j < len(self.song):
            self.song[i], self.song[j] = self.song[j], self.song[i]
            self.refresh(); self.lb.selection_set(j)

    def clear(self):
        if messagebox.askyesno("Svuota", "Cancellare tutta la canzone?"):
            self.song.clear(); self.refresh()

    def refresh(self):
        self.lb.delete(0, "end")
        for i, (m, t) in enumerate(self.song):
            self.lb.insert("end", f"{i:3d}  {note_name(m):6s} note={note_to_value(m):3d}  time={t}")
        total = sum(t for _, t in self.song)
        self.status.config(text=f"{len(self.song)}/{MAX_CHUNKS} chunk  |  {total} tick "
                                f"(~{total * self.tick_ms.get() / 1000:.1f} s)")

    # --- riproduzione ---
    def play(self):
        if not winsound:
            messagebox.showinfo("Audio", "Anteprima disponibile solo su Windows (winsound).")
            return
        if not self.song:
            return
        self.stop()
        tick = self.tick_ms.get()
        self._play_wav(render_wav(self.song, tick))
        self.playing = True
        start = 0
        for i, (_, t) in enumerate(self.song):
            self._jobs.append(self.root.after(start * tick, lambda i=i: self._show(i)))
            start += t
        self._jobs.append(self.root.after(start * tick, lambda: setattr(self, "playing", False)))

    def _play_wav(self, data):
        """winsound non permette memoria+async: uso un file temporaneo."""
        self._n += 1
        path = os.path.join(self._tmp, f"s{self._n}.wav")
        with open(path, "wb") as f:
            f.write(data)
        winsound.PlaySound(path, winsound.SND_FILENAME | winsound.SND_ASYNC)
        try:
            os.remove(os.path.join(self._tmp, f"s{self._n - 3}.wav"))
        except OSError:
            pass

    def _show(self, i):
        self.lb.selection_clear(0, "end")
        self.lb.selection_set(i)
        self.lb.see(i)

    def stop(self):
        for j in self._jobs:
            self.root.after_cancel(j)
        self._jobs.clear()
        self.playing = False
        if winsound:
            winsound.PlaySound(None, winsound.SND_PURGE)

    # --- file ---
    def export(self):
        path = filedialog.asksaveasfilename(defaultextension=".h", initialfile="song.h",
                                            filetypes=[("Header C", "*.h"), ("Tutti", "*.*")])
        if not path:
            return
        rows = [f"\t{{{note_to_value(m)}, {t}}}" for m, t in self.song]
        body = ",\n".join(rows)
        with open(path, "w", encoding="utf-8") as f:
            f.write(f"#define SONG_LEN {len(self.song)}\n\n")
            f.write(f"struct Chunk song[{MAX_CHUNKS}] = {{\n{body}\n}};\n")
            f.write("/* le posizioni oltre SONG_LEN sono azzerate dal compilatore */\n")

    def load(self):
        path = filedialog.askopenfilename(filetypes=[("Header C", "*.h"), ("Tutti", "*.*")])
        if not path:
            return
        text = open(path, encoding="utf-8").read()
        pairs = re.findall(r"\{\s*(\d+)\s*,\s*(\d+)\s*\}", text)
        self.song = [(value_to_note(int(n)), int(t)) for n, t in pairs][:MAX_CHUNKS]
        self.refresh()


if __name__ == "__main__":
    root = tk.Tk()
    App(root)
    root.mainloop()
