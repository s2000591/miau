"""Poimii kissaäänitteestä liikeradan Miaun avainkehyksiksi (C++-taulukot).

Käyttö:
    pip install librosa numpy matplotlib
    python tools/extract_trajectory.py maukaisu.wav            # yksi tiedosto
    python tools/extract_trajectory.py --average kansio/*.wav  # mediaanikäyrä monesta
    python tools/extract_trajectory.py --plot maukaisu.wav     # näytä käyrät kuvana

Tulostaa samanmuotoiset taulukot kuin Source/Engine.h:n namespace voc:
sävel (puolisävelaskelia suhteessa mediaaniin), F1–F3 (Hz), voimakkuus,
henkäys (soinnittomuus). Liitä tulos Engine.h:hon ja säädä käsin.

Huom: formanttien arvio on korkealla äänellä (kissa ~600 Hz) epätarkka,
koska harmoniset ovat harvassa. Sävelkaari ja voimakkuus ovat luotettavia;
formanteissa --average useasta tiedostosta auttaa paljon.

CatMeows-aineisto: https://zenodo.org/records/4008297 (CC-BY-NC-4.0).
Tiedostonimen ensimmäinen kirjain kertoo tilanteen: B = harjaus,
F = ruoan odotus, I = yksin vieraassa paikassa.
"""
import argparse
import sys

import numpy as np

try:
    import librosa
except ImportError:
    sys.exit("Tarvitaan librosa:  pip install librosa")

SR = 16000          # riittää formanteille (kissan F3 ~4–5 kHz)
HOP = 160           # 10 ms
POINTS = 100        # aikanormalisoitu käyrä


def formants(frame, order=14):
    """LPC-juurista kolme alinta formanttia (Hz) tai NaN."""
    if np.sqrt(np.mean(frame ** 2)) < 1e-4:
        return [np.nan] * 3
    frame = np.append(frame[0], frame[1:] - 0.94 * frame[:-1]) * np.hamming(len(frame))
    try:
        a = librosa.lpc(frame, order=order)
    except Exception:
        return [np.nan] * 3
    roots = [r for r in np.roots(a) if np.imag(r) > 0]
    cand = []
    for r in roots:
        f = np.angle(r) * SR / (2 * np.pi)
        bw = -np.log(np.abs(r)) * SR / np.pi
        if 250 < f < 7000 and bw < 600:
            cand.append(f)
    cand.sort()
    return (cand + [np.nan] * 3)[:3]


def analyse(path):
    y, _ = librosa.load(path, sr=SR, mono=True)
    y, _ = librosa.effects.trim(y, top_db=35)
    f0, voiced, vprob = librosa.pyin(y, fmin=150, fmax=1600, sr=SR, frame_length=1024, hop_length=HOP)
    rms = librosa.feature.rms(y=y, frame_length=1024, hop_length=HOP)[0]
    n = min(len(f0), len(rms))
    frames = librosa.util.frame(np.pad(y, 512), frame_length=1024, hop_length=HOP).T[:n]
    F = np.array([formants(fr) for fr in frames])
    # LPC hyppii korkealla äänellä: mediaanisuodatus tasoittaa yksittäiset virheet
    from scipy.signal import medfilt
    for i in range(3):
        col = F[:, i]
        ok = np.isfinite(col)
        if ok.sum() > 7:
            col[ok] = medfilt(col[ok], 7)
    f0, vprob, rms = f0[:n], vprob[:n], rms[:n]
    med = np.nanmedian(f0) if np.any(np.isfinite(f0)) else np.nan
    t = np.linspace(0, 1, n)
    out = {
        "dur": len(y) / SR,
        "medianHz": med,
        "pitch": 12 * np.log2(f0 / med) if np.isfinite(med) else np.zeros(n),
        "f1": F[:, 0], "f2": F[:, 1], "f3": F[:, 2],
        "amp": rms / (np.max(rms) + 1e-9),
        "breath": 1 - np.nan_to_num(vprob),
    }
    # aikanormalisointi 0..1, aukot täytetään interpoloimalla
    tt = np.linspace(0, 1, POINTS)
    for k in ("pitch", "f1", "f2", "f3", "amp", "breath"):
        v = np.asarray(out[k], float)
        ok = np.isfinite(v)
        out[k] = np.interp(tt, t[ok], v[ok]) if ok.sum() >= 2 else np.full(POINTS, np.nan)
    return out


def rdp(points, eps):
    """Ramer–Douglas–Peucker: harvennetaan käyrä avainkehyksiksi."""
    if len(points) < 3:
        return points
    a, b = points[0], points[-1]
    ab, ap = b - a, points[1:-1] - a
    d = np.abs(ab[0] * ap[:, 1] - ab[1] * ap[:, 0]) / (np.linalg.norm(ab) + 1e-12)
    i = np.argmax(d)
    if d[i] > eps:
        left = rdp(points[: i + 2], eps)
        return np.vstack([left[:-1], rdp(points[i + 1 :], eps)])
    return np.vstack([a, b])


def keys(name, values, eps, scale=1.0, decimals=2):
    tt = np.linspace(0, 1, len(values))
    pts = rdp(np.column_stack([tt, values / scale]), eps)
    body = ", ".join("{ %sf, %sf }" % (round(t, 3), round(v * scale, decimals)) for t, v in pts)
    return "inline const Key %s[] = { %s };" % (name, body)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("files", nargs="+")
    ap.add_argument("--average", action="store_true", help="mediaanikäyrä kaikista tiedostoista")
    ap.add_argument("--prefix", default="xx", help="taulukoiden etuliite (esim. ru = ruokamaukaisu)")
    ap.add_argument("--plot", action="store_true")
    args = ap.parse_args()

    results = [analyse(f) for f in args.files]
    if args.average:
        res = {k: np.nanmedian([r[k] for r in results], axis=0) for k in ("pitch", "f1", "f2", "f3", "amp", "breath")}
        res["dur"] = float(np.median([r["dur"] for r in results]))
        res["medianHz"] = float(np.nanmedian([r["medianHz"] for r in results]))
        sets = [("mediaani %d tiedostosta" % len(results), res)]
    else:
        sets = list(zip(args.files, results))

    for label, r in sets:
        note = 69 + 12 * np.log2(r["medianHz"] / 440) if np.isfinite(r["medianHz"]) else float("nan")
        p = args.prefix
        print("// %s: kesto %.2f s, mediaani %.0f Hz (MIDI %.1f)" % (label, r["dur"], r["medianHz"], note))
        print(keys(p + "Pitch", r["pitch"], 0.4, decimals=1))
        for i in (1, 2, 3):
            print(keys("%sF%d" % (p, i), r["f%d" % i], 0.05, scale=1000.0, decimals=0))
        print(keys(p + "Amp", r["amp"], 0.05))
        print(keys(p + "Breath", r["breath"], 0.08))
        print("// Vocalization: dur = %.2ff, refNote = %.0f" % (r["dur"], note))
        print()

    if args.plot:
        import matplotlib.pyplot as plt
        fig, ax = plt.subplots(3, 1, figsize=(9, 7), sharex=True)
        tt = np.linspace(0, 1, POINTS)
        for label, r in sets:
            ax[0].plot(tt, r["pitch"], label=label.split("/")[-1])
            ax[1].plot(tt, r["f1"], "C0", tt, r["f2"], "C1", tt, r["f3"], "C2", alpha=0.6)
            ax[2].plot(tt, r["amp"], tt, r["breath"], alpha=0.7)
        ax[0].set_ylabel("sävel (st)")
        ax[1].set_ylabel("F1–F3 (Hz)")
        ax[2].set_ylabel("voimakkuus / henkäys")
        ax[0].legend(fontsize=7)
        plt.tight_layout()
        plt.show()


if __name__ == "__main__":
    main()
