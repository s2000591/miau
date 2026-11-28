"""Rakentaa Source/RealMeows.h:n CatMeows-aineistosta.

    pip install librosa numpy scipy
    python tools/build_real_meows.py polku/dataset  [--k 4]

Jokaisesta tilanteesta (B = harjaus, F = ruoka, I = yksin) etsitään k
tyypillistä maukaisua: sävelkaaret ja voimakkuuskäyrät ryhmitellään
k-means-menetelmällä, ja jokaisesta ryhmästä valitaan sen keskeisin OIKEA
maukaisu (medoidi). Sen liikerata harvennetaan avainkehyksiksi.

Huom: aineisto on 8 kHz, joten 4 kHz:n yläpuolta ei voi mitata. Formantit
arvioidaan harmonisten voimakkuuksista (LPC ei toimi näin korkealla äänellä),
joten ne ovat harmonisten välein "porrastettuja" mutta oikeassa paikassa. Sävelkaari, kesto,
voimakkuus ja soinnillisuus ovat luotettavia.

Aineisto: CatMeows, https://zenodo.org/records/4008297 (CC-BY-NC-4.0)
Ludovico ym. (2020).
"""
import argparse
import glob
import os
import sys

import numpy as np

try:
    import librosa
    from scipy.cluster.vq import kmeans2
    from scipy.signal import medfilt
except ImportError:
    sys.exit("Tarvitaan: pip install librosa numpy scipy")

SR = 8000
HOP = 80
N = 100
CONTEXTS = {"B": "harjaus", "F": "ruoka", "I": "yksin"}


def harmonic_formants(frame, f0):
    """Formantit harmonisten voimakkuuksista: korkealla äänellä (kissa ~600 Hz)
    harmonisia on 4 kHz:iin asti vain muutama, eikä LPC toimi. Harmonisten
    dB-arvot interpoloidaan verhokäyräksi, ja sen kolme voimakkainta huippua
    (paraabeli-interpoloituna) ovat F1–F3. Palauttaa (taajuudet, dB)."""
    if not np.isfinite(f0) or np.sqrt(np.mean(frame ** 2)) < 1e-3:
        return [np.nan] * 3, [np.nan] * 3
    spec = np.abs(np.fft.rfft(frame * np.hanning(len(frame)), 2048))
    fr = np.fft.rfftfreq(2048, 1 / SR)
    ks = np.arange(1, int(3900 // f0) + 1)
    amps = []
    for k in ks:
        m = (fr > k * f0 * 0.93) & (fr < k * f0 * 1.07)
        amps.append(20 * np.log10(spec[m].max() + 1e-9) if m.any() else -120)
    amps = np.array(amps)
    hf = ks * f0
    grid = np.linspace(300, 3900, 361)
    env = np.interp(grid, hf, amps, left=amps[0] - 12, right=amps[-1] - 12)
    # paikalliset huiput, voimakkain ensin
    pk = [i for i in range(1, len(env) - 1) if env[i] >= env[i - 1] and env[i] > env[i + 1]]
    pk = sorted(pk, key=lambda i: -env[i])
    chosen = []
    for i in pk:
        if all(abs(grid[i] - grid[j]) > 450 for j in chosen):
            chosen.append(i)
        if len(chosen) == 3:
            break
    chosen.sort()
    fs = [grid[i] for i in chosen] + [np.nan] * (3 - len(chosen))
    ds = [env[i] for i in chosen] + [np.nan] * (3 - len(chosen))
    return fs, ds


def analyse(path):
    y, _ = librosa.load(path, sr=SR)
    y, _ = librosa.effects.trim(y, top_db=30)
    if len(y) < SR * 0.15:
        return None
    f0, _, vp = librosa.pyin(y, fmin=150, fmax=1800, sr=SR, frame_length=512, hop_length=HOP)
    rms = librosa.feature.rms(y=y, frame_length=512, hop_length=HOP)[0]
    n = min(len(f0), len(rms))
    frames = librosa.util.frame(np.pad(y, 256), frame_length=512, hop_length=HOP).T[:n]
    f0, vp, rms = f0[:n], vp[:n], rms[:n]
    if np.isfinite(f0).sum() < 5:
        return None
    est = [harmonic_formants(frames[i], f0[i]) for i in range(n)]
    F = np.array([e[0] for e in est], float)
    D = np.array([e[1] for e in est], float)
    for M in (F, D):
        for i in range(3):
            col = M[:, i]
            ok = np.isfinite(col)
            if ok.sum() > 7:
                col[ok] = medfilt(col[ok], 7)
    # rajataan soinnilliseen osaan (+50 ms): äänitteiden alussa ja lopussa on
    # usein pelkkää taustakohinaa, joka muuten venyttäisi liikerataa
    floor = np.percentile(rms, 10)
    voiced_idx = np.where((np.nan_to_num(vp) > 0.3) & np.isfinite(f0))[0]
    if len(voiced_idx) < 5:
        return None
    a0, a1 = max(0, voiced_idx[0] - 5), min(n, voiced_idx[-1] + 6)
    f0, vp, rms, F, D = f0[a0:a1], vp[a0:a1], rms[a0:a1], F[a0:a1], D[a0:a1]
    n = a1 - a0
    rms = np.clip(rms - floor, 0, None)
    y = y[a0 * HOP: a1 * HOP]
    med = np.nanmedian(f0)
    t, tt = np.linspace(0, 1, n), np.linspace(0, 1, N)

    def norm(v):
        v = np.asarray(v, float)
        ok = np.isfinite(v)
        return np.interp(tt, t[ok], v[ok]) if ok.sum() >= 2 else np.full(N, np.nan)

    voiced = float(np.mean(np.isfinite(f0)))
    return dict(dur=len(y) / SR, med=med, voiced=voiced, pitch=norm(12 * np.log2(f0 / med)),
                f1=norm(F[:, 0]), f2=norm(F[:, 1]), f3=norm(F[:, 2]),
                d1=norm(D[:, 0]), d2=norm(D[:, 1]), d3=norm(D[:, 2]),
                amp=norm(rms / (rms.max() + 1e-9)), unvoiced=norm(1 - np.nan_to_num(vp)))


def rdp(points, eps):
    if len(points) < 3:
        return points
    a, b = points[0], points[-1]
    ab, ap = b - a, points[1:-1] - a
    d = np.abs(ab[0] * ap[:, 1] - ab[1] * ap[:, 0]) / (np.linalg.norm(ab) + 1e-12)
    i = int(np.argmax(d))
    if d[i] > eps:
        left = rdp(points[: i + 2], eps)
        return np.vstack([left[:-1], rdp(points[i + 1:], eps)])
    return np.vstack([a, b])


def smooth(v, k=9):
    return np.convolve(np.pad(v, k // 2, mode="edge"), np.ones(k) / k, mode="valid")


def keys(name, v, eps, scale=1.0):
    tt = np.linspace(0, 1, len(v))
    pts = rdp(np.column_stack([tt, np.asarray(v) / scale]), eps)
    body = ", ".join("{ %.3ff, %.3ff }" % (t, x * scale) for t, x in pts)
    return "inline const Key %s[] = { %s };" % (name, body)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("dataset")
    ap.add_argument("--k", type=int, default=4)
    ap.add_argument("--out", default=os.path.join(os.path.dirname(__file__), "..", "Source", "RealMeows.h"))
    args = ap.parse_args()

    files = sorted(glob.glob(os.path.join(args.dataset, "*.wav")))
    if not files:
        sys.exit("Ei wav-tiedostoja: " + args.dataset)
    data = {}
    for i, f in enumerate(files):
        r = analyse(f)
        if r is not None:
            data[os.path.basename(f)] = r
        if i % 50 == 0:
            print("analysoitu %d/%d" % (i, len(files)), file=sys.stderr)

    out = ["#pragma once",
           "// GENEROITU: tools/build_real_meows.py – älä muokkaa käsin.",
           "// Lähde: CatMeows (Ludovico ym. 2020), https://zenodo.org/records/4008297, CC-BY-NC-4.0.",
           "// Jokainen variantti on yhden oikean maukaisun liikerata (ryhmänsä medoidi).",
           "// Sävel: puolisävelaskelia suhteessa maukaisun mediaanisäveleen.",
           "",
           "namespace miau::real",
           "{"]
    entries = []
    rng = np.random.default_rng(7)
    for code, name in CONTEXTS.items():
        # pois: sävelentunnistuksen oktaavivirheet ja lähes soinnittomat
        ks = [k for k in data if k[0] == code and 300 < data[k]["med"] < 1300 and data[k]["voiced"] >= 0.35
              and np.nanmax(data[k]["pitch"]) - np.nanmin(data[k]["pitch"]) <= 14]
        dd = np.array([data[k]["dur"] for k in ks])
        print("%s: %d maukaisua, soinnillinen kesto mediaani %.2f s (kvartiilit %.2f–%.2f)"
              % (name, len(ks), np.median(dd), *np.percentile(dd, [25, 75])), file=sys.stderr)
        P = np.array([data[k]["pitch"] for k in ks])
        A = np.array([data[k]["amp"] for k in ks])
        X = np.hstack([P / 3.0, A * 2.0])  # sävel ja voimakkuus samaan mittakaavaan
        X = np.nan_to_num(X)
        np.random.seed(7)
        kk = args.k + 2  # ylimääräiset ryhmät imevät poikkeavat maukaisut
        cent, lab = kmeans2(X, kk, minit="++", seed=rng)
        sizes = [int(np.sum(lab == c)) for c in range(kk)]
        order = [c for c in np.argsort([-z for z in sizes]) if sizes[c] >= max(5, 0.03 * len(ks))][: args.k]
        for rank, c in enumerate(order):
            idx = np.where(lab == c)[0]
            if len(idx) == 0:
                continue
            # medoidi, mutta vain tavallisen mittaisista (ei lyhyitä piipahduksia)
            lo, hi = np.percentile(dd, [35, 90])
            cand = np.array([i for i in idx if lo <= dd[i] <= hi]) if any(lo <= dd[i] <= hi for i in idx) else idx
            j = cand[np.argmin(np.linalg.norm(X[cand] - cent[c], axis=1))]
            k = ks[j]
            r = data[k]
            p = "%s%d" % (code.lower(), rank)
            f1 = np.clip(smooth(np.nan_to_num(r["f1"], nan=900.0)), 400, 2000)
            f2 = np.clip(smooth(np.nan_to_num(r["f2"], nan=1800.0)), 900, 3500)
            f3 = np.clip(smooth(np.nan_to_num(r["f3"], nan=3000.0)), 1500, 3900)
            f2 = np.maximum(f2, f1 + 350)
            f3 = np.maximum(f3, f2 + 350)
            # formanttien voimakkuudet (lineaarinen, suurin kehyksittäin = 1)
            D = np.vstack([np.nan_to_num(r[k], nan=-40.0) for k in ("d1", "d2", "d3")])
            D = D - D.max(axis=0, keepdims=True)
            G = 10 ** (np.clip(D, -30, 0) / 20)
            g1, g2, g3 = (np.clip(smooth(G[i], 7), 0.03, 1) for i in range(3))
            amp = np.clip(smooth(r["amp"], 5), 0, 1)
            amp[0] = amp[-1] = 0.0
            # suu: kiinni hiljaisissa päissä, auki voimakkaimmillaan
            mouth = np.clip(1.0 - 1.8 * amp, 0, 1) * 0.85
            breath = 0.08 + 0.35 * np.clip(smooth(r["unvoiced"], 5), 0, 1)
            out.append("// %s: %s, ryhmässä %d maukaisua, kesto %.2f s, mediaani %.0f Hz"
                       % (k, name, len(idx), r["dur"], r["med"]))
            out.append(keys(p + "Pitch", np.nan_to_num(smooth(r["pitch"], 5)), 0.25, 1.0))
            out.append(keys(p + "F1", f1, 0.04, 1000.0))
            out.append(keys(p + "F2", f2, 0.04, 1000.0))
            out.append(keys(p + "F3", f3, 0.04, 1000.0))
            out.append(keys(p + "G1", g1, 0.05))
            out.append(keys(p + "G2", g2, 0.05))
            out.append(keys(p + "G3", g3, 0.05))
            out.append(keys(p + "Amp", amp, 0.03))
            out.append(keys(p + "Mouth", mouth, 0.04))
            out.append(keys(p + "Breath", breath, 0.04))
            # pitoalue: yhtenäinen alue huipun ympärillä, jossa voimakkuus >= 60 % huipusta
            pk = int(np.argmax(amp))
            lo = pk
            while lo > 0 and amp[lo - 1] >= 0.6 * amp[pk]:
                lo -= 1
            hi = pk
            while hi < N - 1 and amp[hi + 1] >= 0.6 * amp[pk]:
                hi += 1
            hold_c, hold_len = (lo + hi) / 2 / (N - 1), max(0.08, (hi - lo) / (N - 1))
            entries.append((code, p, r["dur"], 69 + 12 * np.log2(r["med"] / 440), hold_c, hold_len, name))
        out.append("")
    out.append("// tilanne (B/F/I), kesto, mediaanisävel (MIDI), pitoalueen keskikohta ja leveys")
    out.append("struct Variant { char context; float dur, refNote, holdPos, holdLen; Track pitch, f1, f2, f3, amp, mouth, breath, g1, g2, g3; };")
    out.append("inline const Variant variants[] = {")
    for code, p, dur, note, hc, hl, name in entries:
        out.append("    { '%s', %.3ff, %.2ff, %.3ff, %.3ff, track (%sPitch), track (%sF1), track (%sF2), track (%sF3), "
                   "track (%sAmp), track (%sMouth), track (%sBreath), track (%sG1), track (%sG2), track (%sG3) }, // %s"
                   % (code, dur, note, hc, hl, p, p, p, p, p, p, p, p, p, p, name))
    out.append("};")
    out.append("inline constexpr int numVariants = %d;" % len(entries))
    out.append("} // namespace miau::real")
    with open(args.out, "w", encoding="utf-8") as fh:
        fh.write("\n".join(out) + "\n")
    print("kirjoitettu", args.out, "(%d varianttia)" % len(entries))


if __name__ == "__main__":
    main()
