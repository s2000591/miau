"""Rakentaa Source/RealMeows.h:n CatMeows-aineistosta.

    pip install librosa numpy scipy
    python tools/build_real_meows.py polku/dataset  [--k 4]

Jokaisesta tilanteesta (B = harjaus, F = ruoka, I = yksin) etsitään k
tyypillistä maukaisua: sävelkaaret ja voimakkuuskäyrät ryhmitellään
k-means-menetelmällä, ja jokaisesta ryhmästä valitaan sen keskeisin OIKEA
maukaisu (medoidi). Sen liikerata harvennetaan avainkehyksiksi.

Huom: aineisto on 8 kHz, joten F3:a ei voi mitata (Nyquist 4 kHz) ja
F1/F2-arviot ovat korkealla äänellä suuntaa-antavia. Sävelkaari, kesto,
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


def lpc_formants(fr, order=10):
    if np.sqrt(np.mean(fr ** 2)) < 1e-3:
        return [np.nan] * 2
    fr = np.append(fr[0], fr[1:] - 0.9 * fr[:-1]) * np.hamming(len(fr))
    try:
        a = librosa.lpc(fr, order=order)
    except Exception:
        return [np.nan] * 2
    c = []
    for r in np.roots(a):
        if np.imag(r) <= 0:
            continue
        f = np.angle(r) * SR / (2 * np.pi)
        bw = -np.log(abs(r)) * SR / np.pi
        if 250 < f < 3800 and bw < 500:
            c.append(f)
    c.sort()
    return (c + [np.nan] * 2)[:2]


def analyse(path):
    y, _ = librosa.load(path, sr=SR)
    y, _ = librosa.effects.trim(y, top_db=30)
    if len(y) < SR * 0.15:
        return None
    f0, _, vp = librosa.pyin(y, fmin=150, fmax=1800, sr=SR, frame_length=512, hop_length=HOP)
    rms = librosa.feature.rms(y=y, frame_length=512, hop_length=HOP)[0]
    n = min(len(f0), len(rms))
    frames = librosa.util.frame(np.pad(y, 256), frame_length=512, hop_length=HOP).T[:n]
    F = np.array([lpc_formants(f) for f in frames])
    for i in range(2):
        col = F[:, i]
        ok = np.isfinite(col)
        if ok.sum() > 9:
            col[ok] = medfilt(col[ok], 9)
    f0, vp, rms = f0[:n], vp[:n], rms[:n]
    if np.isfinite(f0).sum() < 5:
        return None
    # rajataan soinnilliseen osaan (+50 ms): äänitteiden alussa ja lopussa on
    # usein pelkkää taustakohinaa, joka muuten venyttäisi liikerataa
    floor = np.percentile(rms, 10)
    voiced_idx = np.where((np.nan_to_num(vp) > 0.3) & np.isfinite(f0))[0]
    if len(voiced_idx) < 5:
        return None
    a0, a1 = max(0, voiced_idx[0] - 5), min(n, voiced_idx[-1] + 6)
    f0, vp, rms, F = f0[a0:a1], vp[a0:a1], rms[a0:a1], F[a0:a1]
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
    return dict(dur=len(y) / SR, med=med, voiced=voiced, pitch=norm(12 * np.log2(f0 / med)), f1=norm(F[:, 0]),
                f2=norm(F[:, 1]), amp=norm(rms / (rms.max() + 1e-9)), unvoiced=norm(1 - np.nan_to_num(vp)))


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
            # LPC lukittuu korkealla äänellä helposti perustaajuuteen: F1 vähintään
            # 1.6 × mediaanisävel (keskispektrin mukaan kissan F1 on 0.8–1.3 kHz)
            f1 = np.clip(smooth(np.nan_to_num(r["f1"], nan=900.0)), max(600, 1.6 * r["med"]), 1500)
            f2 = np.clip(smooth(np.nan_to_num(r["f2"], nan=1600.0)), 1000, 3200)
            f2 = np.maximum(f2, f1 + 500)
            f3 = np.maximum(f2 + 1300, 3700)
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
            out.append(keys(p + "F3", f3, 0.05, 1000.0))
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
    out.append("struct Variant { char context; float dur, refNote, holdPos, holdLen; Track pitch, f1, f2, f3, amp, mouth, breath; };")
    out.append("inline const Variant variants[] = {")
    for code, p, dur, note, hc, hl, name in entries:
        out.append("    { '%s', %.3ff, %.2ff, %.3ff, %.3ff, track (%sPitch), track (%sF1), track (%sF2), track (%sF3), "
                   "track (%sAmp), track (%sMouth), track (%sBreath) }, // %s"
                   % (code, dur, note, hc, hl, p, p, p, p, p, p, p, name))
    out.append("};")
    out.append("inline constexpr int numVariants = %d;" % len(entries))
    out.append("} // namespace miau::real")
    with open(args.out, "w", encoding="utf-8") as fh:
        fh.write("\n".join(out) + "\n")
    print("kirjoitettu", args.out, "(%d varianttia)" % len(entries))


if __name__ == "__main__":
    main()
