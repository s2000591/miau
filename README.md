# Miau

Kissaäänisyntikka (VST3). Aluksi ääni on kuin oikea kissa, joka maukuu, mouruaa, trillaa, kehrää, sähisee tai murisee. Sitten se venyy, vanuu ja muuttuu oudoksi. Mukana on trancegate, jonka askelilla kissa voi sulkea suunsa.

Ääni syntetisoidaan kokonaan, eikä pluginissa ole näytteitä. Jokainen ääntely on **liikerata**: avainkehyksiä sävelkaarelle, formanteille (vokaaleille), voimakkuudelle, suun asennolle, henkäykselle ja karheudelle. **Toistopää** kulkee liikerataa pitkin. Koska aika on erotettu sävelestä ja vokaaleista, hidastettu *miau* kuulostaa *miiiaaauuu*:lta eikä nauhan hidastukselta.

## Asennus (Windows)

1. Avaa GitHubissa **Actions**-välilehti ja sieltä uusin vihreä *Build*-ajo. Toinen vaihtoehto on **Releases**, jossa on versioitu zip.
2. Lataa **Miau-Windows**-zip ja pura se.
3. Kopioi `Miau.vst3`-kansio kansioon `C:\Program Files\Common Files\VST3\` tai omaan kansioosi (esim. `C:\vst`).
4. Skannaa pluginit uudelleen isäntäohjelmassa.

Zipissä on myös `Miau.exe`, joka toimii ilman isäntäohjelmaa.

## Miten se toimii

```
liikerata ──> toistopää (Venytys, Pito, Selaus, Venyminen, gate)
                 │
äänihuulet: Rosenberg-pulssi (polyBLEP) + jitter + alisävel + kaaos + kaksoisääni
           + glottiksen tahdissa sykkivä henkäyskohina
                 │
F1–F3 kaskadina + F4/F5 rinnakkain ─> kampa ─> tasonhallinta ─> suu (m-sulku) ─> huone
```

- **Formantit** ovat kissan mittakaavassa: lyhyempi ääntöväylä kuin ihmisellä, joten F1 ≈ 400–1100 Hz, F2 ≈ 1100–3000 Hz.
- **Suu**: arvo 1 tarkoittaa suljettua suuta (*m*). Formantit siirtyvät m-asentoon, yläpää vaimenee ja taso laskee. Gate käyttää tätä Suu-, Pilko- ja Toisto-tiloissa, joten askelten väliin tulee *m* eikä hiljaisuutta.
- **Kehräys** on eri mekanismi: noin 25 Hz:n pulssit, joita seuraa kohinapurske, sekä ulos- ja sisäänhengitys omina vaiheinaan. Pulssitaajuus on soitettu sävel jaettuna kahdeksalla, joten A3 kehrää noin 27 Hz:n tahdissa.
- **Sähinä** on kohinaa, joka kulkee suurelta osin kaskadin ohi korkeiden formanttien kautta. Soitettu sävel siirtää sen formantteja.

## Säätimet

| Osio | Säädin | Mitä tekee |
|---|---|---|
| ÄÄNTELY | Ääntely | Miau, Mouru, Trilli, Kehräys, Sähinä, Murina |
| | Transp. | Transponointi. Oletus +12, joten C4 soi kuten C5. Oikea kissa maukuu noin D5–A5:n korkeudella |
| | Koko | Pieni = kissanpentu, iso = leijona (formantit) |
| | Vaihtelu | Jokainen nuotti on erilainen: kaari, kesto ja vokaalit. 0 = täsmälleen sama joka kerta |
| | Kaari | Sävelkaaren syvyys (0 = tasainen, 2 = liioiteltu) |
| | F-seuranta | Seuraavatko formantit soitettua säveltä. 0 = sama kissa joka korkeudella |
| | Jännitys | Äänihuulten puristus: pehmeä ↔ kirkas ja kireä |
| | Henkäys | Henkäyskohina (0.5 = luonnollinen) |
| | Vibrato | Lisävibrato |
| AIKA | Venytys | Liikeradan kesto (0.1×–16×) |
| | Pito | **Kerta**: soi aina kokonaan. **Pysäytä**: jää pitokohtaan. **Edestakaisin** / **Luuppi**: liikkuu pitoalueella. Kun kosketin irrotetaan, liikerata jatkuu loppuun (miau → *u*) |
| | Pitokohta, Pitoalue | Pitoalueen paikka ja leveys (vihreä alue näytössä) |
| | Venyminen | Toistopää hidastuu sitä mukaa kuin Outous kasvaa |
| | Selaus, Sel. nop. | LFO selaa toistopäätä edestakaisin |
| OUTOUS | Outous | Päämakro. Vokaalit ylittävät sen, mihin oikea suu pystyy, resonanssit kapenevat ja huojuvat, ja kaaos, karheus, kaksoisääni ja kampa lisääntyvät. **Modulaatiopyörä lisää outoutta** |
| | Muutosaika | Kuinka monessa sekunnissa nuotti kasvaa normaalista kissasta Outous-asentoon |
| | Kaaos | Kaoottinen värähtely (logistinen kuvaus) jaksojen välillä |
| | Karheus | Alisävel: joka toinen jakso on voimakkaampi |
| | 2-ääni | Kaksoisääni: toinen lähde epäharmonisessa suhteessa |
| | F-siirto | Siirtää kaikkia formantteja |
| | Kvantisoi, Asteikko | Pakottaa liukuvan sävelkaaren asteikkoon, jolloin liuku muuttuu melodiaksi |
| | Kampa, Kampavire | Takaisinkytketty kampasuodin: putki- tai robottisävy |
| TRANCEGATE | GATE | Päälle/pois. Tahti seuraa isännän tempoa ja paikkaa |
| | Tila | **Voimakkuus**: tavallinen gate. **Suu**: suu sulkeutuu askelten välissä. **Pilko**: toistopää etenee vain gaten ollessa auki, joten yksi maukaisu pilkkoutuu tahdin mitalle. **Toisto**: jokainen askel aloittaa oman pienen maukaisun |
| | Tahti, Pituus, Pehmeys, Syvyys, Swing, Askelia | Kuten trancegatessa yleensä. Kuvio näytön alareunassa, soiva askel korostettuna |
| ULOS | Huone | Pieni huonekaiku |
| | Voimakk. | Lopuksi aina kuulon turvaketju (NaN-vahti, DC-esto, limitteri −1 dBFS) |
| | 1 KISSA | Mono. Legato-soitossa liikerata ei ala alusta, vain sävel liukuu, joten mourulla voi soittaa melodian. Pois päältä = kissakuoro, 8 ääntä |
| | Liuku | Liukuaika |

Kaikissa säätimissä on tooltip.

## Tehdaspresetit

Kissa · Venyvä kissa · Kissa muuttuu oudoksi · Trancekissa · Miau-tavut · Pilkottu mouru · Kiima-ulvonta · Kissakuoro · Kissanpentu · Trilli · Kehräys · Kehräysbasso · Sähinä · Sähisevä virveli · Murina · Leijona · Robottikissa · Putkikissa · Avaruuskissa

**Kehräysbasso** soittaa sävelkorkeutta. Transponointi on +36, joten soitettu sävel ja kehräyksen pulssitaajuus osuvat yhteen. Kokeile matalilla koskettimilla.

## Oikeat kissat: liikeratojen poiminta

Nykyiset liikeradat on piirretty käsin kissan ääntelyn tunnettujen piirteiden pohjalta. `tools/extract_trajectory.py` poimii äänitteestä samanmuotoiset taulukot:

```
pip install librosa numpy scipy matplotlib
python tools/extract_trajectory.py --plot maukaisu.wav
python tools/extract_trajectory.py --average --prefix ru CatMeows/F_*.wav
```

Tulosteen voi liittää `Source/Engine.h`:n `namespace voc` -osioon. Sävelkaari ja voimakkuus ovat luotettavia. Formanttien arvio on korkealla äänellä epätarkka, joten `--average` auttaa.

Lähdeaineisto: [CatMeows](https://zenodo.org/records/4008297) (440 maukaisua, CC-BY-NC-4.0). Tiedostonimen alkukirjain kertoo tilanteen: B = harjaus, F = ruoan odotus, I = yksin vieraassa paikassa.

## Kääntäminen itse

```
cmake -B build
cmake --build build --config Release
```

JUCE haetaan automaattisesti.

- **Testi**: `cmake -B build -DMI_BUILD_TESTS=ON` ja sen jälkeen `RenderTest`. Testi soittaa jokaisen presetin pluginin läpi, tarkistaa NaN-arvot ja hiljaisuuden ja tallentaa halutessa kuvan käyttöliittymästä (`RenderTest kuva.png`).
- **Demot ilman JUCEa**: `g++ -O2 -std=c++17 tools/render.cpp -o render && ./render demot` tekee yhdeksän demokappaletta WAV-tiedostoiksi.
- **pluginval**: VST3 läpäisee tiukimman tason 10 (28.11.2026, Linux-käännös).
- **Uusi versio**: nosta versiota `CMakeLists.txt`:ssä. Mainin build tekee silloin GitHub-julkaisun automaattisesti.

JUCE on lisensoitu AGPLv3:lla tai JUCEn omalla lisenssillä. Henkilökohtaiseen käyttöön tämä ei vaadi mitään erityistä.
