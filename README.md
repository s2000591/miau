# Miau

Kissaäänisyntikka (VST3). Maukaisujen liikeradat on poimittu oikeista kissoista ([CatMeows](https://zenodo.org/records/4008297), 440 äänitettä). Aluksi ääni on kuin oikea kissa, joka maukuu, mouruaa, trillaa, kehrää, sähisee tai murisee. Sitten se venyy, vanuu ja muuttuu oudoksi. Mukana on trancegate, jonka askelilla kissa voi sulkea suunsa.

Ääni syntetisoidaan kokonaan, eikä pluginissa ole näytteitä. Jokainen ääntely on **liikerata**: avainkehyksiä sävelkaarelle, formanteille (vokaaleille), voimakkuudelle, suun asennolle, henkäykselle ja karheudelle. **Toistopää** kulkee liikerataa pitkin. Koska aika on erotettu sävelestä ja vokaaleista, hidastettu *miau* kuulostaa *miiiaaauuu*:lta eikä nauhan hidastukselta.

## Puhtaus 0.8.0

Kokeile **Pehmeä mouru** -asetusta. Puhtaus poistaa automaattisen jaksovuorottelun täydellä arvolla. Liikuta Painetta nollasta täysille ja kuuntele, miten tasainen ääni alkaa horjua. [Vertailu, mittaukset ja toisto](docs/puhtaus.md).

## Paine 0.7.0

**Paine** antaa voimakkaan maukaisun hetkeksi särkyä. Soita sama ääni ensin kevyesti ja sitten kovaa tai nosta säädintä pitkän mourun aikana. Nollassa aiempi sointi säilyy. [Malli ja kuuntelukoe](docs/paine.md).

## Oma sointi 0.6.0

Aiemmassa [kuuntelukokeessa](docs/kuuntelukoe-2026-12-25.md) kissa sai jo oikean sävelkaaren, mutta esimerkiksi lyhyen pyynnön ylä-äänet jäivät liian voimakkaiksi. **Oma sointi** ohjaa nyt kymmentä osasäveltä ja äänen epäsäännöllisyyttä maukaisun edetessä. Kokeile samaa aluketta ensin säädin nollassa ja sitten täysillä. **Oma kaari** voi pysyä täysillä molemmissa.

Vanha projekti säilyttää aiemman sointinsa. Saat uuden ohjauksen käyttöön tuomalla WAV-tiedoston uudelleen. [Toteutus, viisi A/B-paria ja vertailu 13 muuhun kissaan](docs/oma-sointi.md).

## Kissakuoro 0.5.0

Aloita presetistä **Paju ja Rontti**. Paina yhtä kosketinta ja anna kissojen puhua. Kirjoita sitten kenttään `nii? | MRRRau!`. Pystyviiva erottaa repliikit. Kysymysmerkki nostaa loppua ja huutomerkki laskee sitä. Jos vastaukselle ei ole omaa tekstiä, kumpikin käyttää samaa sanaa. Kummallekin on tilaa 40 merkkiä. Sävelkaaren syvyys vaikuttaa myös välimerkkeihin.

| Säädin | Kokeile näin |
|---|---|
| Kissa ja Kaveri | Paju nostaa lopussa ääntään, Rontti vastaa karheasti ja Sumu henkäilee. Kipinä on pieni ja nopea, Mörkö hidas ja raskas. Sirun vibrato on nopea. Oma jättää perusäänen ennalleen. |
| Mieliala | Käännä vasemmalle uneliaisuutta kohti tai oikealle kohti kärsimättömyyttä. Kesto, kaari, käheys ja äänihuulten jännitys muuttuvat yhdessä. Kaveri reagoi päinvastaiseen suuntaan. |
| Keskustelu | Yksin käyttää ensimmäistä kissaa. Vuorotellen vaihtaa kissaa jokaisella uudella alukkeella. Vastaus käynnistää toiselle kissalle oman kertamaukaisun samalla MIDI-sävelellä. |
| Vastaus ja Etäisyys | Aseta viive 0–1,5 sekuntiin nuotin alusta. Nollassa kissat aloittavat yhdessä. Etäisyys levittää kissat vasemmalle ja oikealle. Yläreunan leuat näyttävät avautumisen. |
| Vokaalilukko ja Vokaalikohta | Valitse **Siru sanoo ö** ja raahaa käyrällä. Formantit ja suun asento seuraavat kursoria, sävelkaari ja rytmi jatkavat liikettä. Lukon nollaus vapauttaa vokaalin. Gate ja säksätys voivat edelleen sulkea suun. |
| Säksätys | Valitse **Lintu!** ja pidä kosketinta pohjassa. Leuka värisee epätasaisissa purskeissa. |
| Turkki | Kokeile arvoa 0,8. Noin 5 kHz:n alue korostuu ja ylimmän oktaavin suhina vaimenee. Nolla ohittaa käsittelyn. |

Vastaus käyttää kaksi kahdeksasta äänestä. Kaverin kertamaukaisu kuuluu myös lyhyellä painalluksella. MIDI-paniikki peruu odottavat vastaukset. **1 KISSA** estää päällekkäisen vastauksen ja pitää saman kissan legaton läpi. Uusi teksti, uusi vastauksen viive ja uusi ääntely tulevat käyttöön seuraavalla alukkeella.

### Lainaa oman kissan äänen liike

1. Rajaa yksi mahdollisimman puhdas maukaisu WAV-tiedostoon (mono tai stereo, 8–192 kHz, 0,08–8 s).
2. Pudota tiedosto ikkunaan tai paina **Tuo maukaisu**. Uusi hyväksytty käyrä korvaa edellisen. Epäonnistunut tuonti säilyttää vanhan käyrän.
3. Soita uusi nuotti. **Oma kaari** ja **Oma sointi** ovat tuonnin jälkeen täysillä. Ensimmäinen määrää sävelen liikkeen, voimakkuuden ja keston. Toinen määrää, kuinka paljon osasävelet ja karheus seuraavat tuotua ääntä. **Kerta** sopii kokonaisen maukaisun kuunteluun.
4. Kokeile samaa ääntä eri kissalla tai kirjoita uusi sana. Tehdaspresetin vaihto nollaa molemmat määrät. Nosta haluamasi säädin takaisin. **Poista** tyhjentää tuodut käyrät.

Tiedosto analysoidaan paikallisesti taustasäikeessä. Stereoäänestä käytetään voimakkaampaa kanavaa. Projektiin jäävät kesto ja 48 pistettä kutakin ohjauskäyrää kohden. Tiedostoa ja sen sijaintia ei tallenneta. Käyrä on yhteinen instanssin kaikille lokeroille. MIDI määrää edelleen perussävelen. Kirjoitetun sanan tauot ja painotukset säilyvät.

Tunnistin hakee jaksollisuutta noin 120–1 200 Hz:n alueelta ja arvioi oktaavivirheitä mediaanin avulla. Useat kissat, puhe, taustahäly, matala kehräys ja suuret hypyt voivat tuottaa virhetulkintoja. Tuonti ei tunnista eläinlajia. Se lainaa äänen liikkeen, ja äänenväri syntyy yhä Miaussa.

## Asennus (Windows)

1. Avaa GitHubissa **Actions**-välilehti ja sieltä uusin vihreä *Build*-ajo. Toinen vaihtoehto on **Releases**, jossa on versioitu zip.
2. Lataa **Miau-Windows**-zip ja pura se.
3. Kopioi `Miau.vst3`-kansio kansioon `C:\Program Files\Common Files\VST3\` tai omaan kansioosi (esim. `C:\vst`).
4. Skannaa pluginit uudelleen isäntäohjelmassa.

Zipissä on myös `Miau.exe`, joka toimii ilman isäntäohjelmaa.

## Kirjoitettu maukaisu

Otsikkorivin **Kirjoita**-kenttään voi kirjoittaa maukaisun, esim. `nnjjiaau`, `mrrrAAu` tai `nau`. Kirjaimista rakennetaan liikerata: vokaalit, suun asento, henkäys, karheus ja r-värinä. Sävelkaari tulee valitusta **Ääntelystä**, joten Miau-tyypillä kirjoitettukin maukaisu laulaa kuin kissa. Tyhjä kenttä palauttaa valitun ääntelyn sellaisenaan. Teksti tallentuu projektin mukana.

| Kirjain | Ääni |
|---|---|
| a e i o u y ä ö | vokaalit (kissan mittakaavassa) |
| m, n | nasaalit, suu kiinni. n:ssä F2 on korkealla, joten n → j → i luonnistuu |
| j | korkea F2, kohinaa ja karheutta (maukaisun "nj"-alku) |
| w, l | puolivokaalit |
| r | r-värinä (noin 27 Hz) ja karheus |
| h | henkäys, puoliksi soinniton |
| välilyönti tai `-` | tauko |

Jokainen merkki on yksi aikayksikkö (noin 75 ms, kun Venytys on 1), joten toistettu kirjain on pidempi. **ISO KIRJAIN** = korostus, eli voimakkaampi ja karheampi. Pito-tilat pitävät pisintä vokaalia, joten `njiAAAAu` venyy a:n kohdalta. Toisto-gatella jokainen askel lausuu sanan uudelleen.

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
| ÄÄNTELY | Ääntely | Miau (oikeat kissat), Mouru, Trilli, Kehräys, Sähinä, Murina, Ruokamiau, Harjausmiau, Yksinäinen miau, Piirretty miau |
| | Transp. | Transponointi. Oletus +12, joten C4 soi kuten C5. Oikea kissa maukuu noin D5–A5:n korkeudella |
| | Koko | Pieni = kissanpentu, iso = leijona (formantit) |
| | Vaihtelu | Jokainen nuotti on erilainen: oikeista maukaisuista arvotaan yksi, ja kaari, kesto ja vokaalit vaihtelevat. 0 = sama kuiva erillinen aluke samoilla asetuksilla. Huoneen häntä, keskusteluvuoro ja gaten sijainti voivat vaihtua |
| | Kaari | Sävelkaaren syvyys (0 = tasainen, 2 = liioiteltu) |
| | F-seuranta | Seuraavatko formantit soitettua säveltä. 0 = sama kissa joka korkeudella |
| | Jännitys | Äänihuulten puristus: pehmeä ↔ kirkas ja kireä |
| | Henkäys | Henkäyskohina (0.5 = luonnollinen) |
| | Vibrato | Lisävibrato |
| | Rääkäisy | Maukaisun alku vaiheittain: nn (nasaali, suu kiinni, noin ensimmäiset 10 %) → jj/i (korkea F2, kohinaa ja karheutta, noin 30 %:iin asti) → liikerata. 0 = pehmeä alku. Ei vaikuta kirjoitettuun maukaisuun, jossa teksti määrää alun |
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
| | Nousu | Gate-nousu: gate tulee mukaan pehmeästi nuotin alusta, nousuaika 0–16 s (0 = heti). Toisto-tilassa tavuja alkaa tulla vähitellen tiheämmin. Yksi kissa -legatossa nousu jatkuu, eikä se ala alusta |
| ULOS | Huone | Pieni huonekaiku |
| | Voimakk. | Lopuksi aina kuulon turvaketju (NaN-vahti, DC-esto, limitteri −1 dBFS) |
| | 1 KISSA | Mono. Legato-soitossa liikerata ei ala alusta, vain sävel liukuu, joten mourulla voi soittaa melodian. Pois päältä = kissakuoro, 8 ääntä |
| | Liuku | Liukuaika |

Kaikissa säätimissä on tooltip.

## Morph

Morph liukuu kahden (A–B) tai kolmen (A–B–C) **lokeron** välillä yhdellä säätimellä, jota voi automatisoida. Lokeroon valitaan tehdaspresetti tai **Tallenna nykyiset säädöt tähän**. Lokerot tallentuvat projektin mukana.

Kun Morph on päällä, ääni tulee lokeroista eivätkä muut säätimet vaikuta, paitsi Voimakkuus, Oma kaari ja Oma sointi. Lokeron muokkaus: **→ säätimiin** lataa lokeron säätimiin ja laittaa Morphin pois, jotta muokkaukset kuuluvat. Kun ääni on valmis, valitse lokerosta *Tallenna nykyiset säädöt tähän* ja laita Morph takaisin päälle.

Miten liukuminen toimii:
- **Jatkuvat säätimet** liukuvat tasaisesti. Venytys, Koko ja Pitoalue liukuvat suhteessa (geometrisesti), joten 0.3× → 3× kuulostaa tasaiselta.
- **Ääntelyt sekoittuvat.** Lokeroiden liikeradat (sävelkaari, formantit, voimakkuus, suu…) yhdistetään samassa ajassa, ja formantit sekoitetaan logaritmisesti. Miau voi siis muuttua vähitellen mouruksi. Kehräys sekoittuu vain kehräyksen kanssa, ja muihin se vaihtuu puolivälissä.
- **Transponointi** liukuu, mutta pysyy aina puolisävelaskelissa, joten ääni pysyy vireessä.
- **Valinnat** (Pito, Gate-tila, Tahti, Askelia, Asteikko, 1 KISSA) vaihtuvat puolivälissä.
- **Gate-askeleet** vaihtuvat yksi kerrallaan eri kohdissa, joten kuvio muuttuu vähitellen.
- Jos gate on päällä vain toisessa lokerossa, gate häivytetään syvyyden kautta.
- **Tekstit ovat lokerokohtaisia.** Kirjoita oma sana tai vuoropuhelu, tallenna se lokeroon ja tee sama seuraavalle. Myös presetistä ladattu teksti seuraa mukana. Liikuta Morphia pitkän pidon aikana. Äänellä on omat kopiot alkuperäisistä sanoista. Uusi lokeron sisältö kuuluu seuraavalla alukkeella.
- 0.4-projektin yhteinen teksti kopioidaan vanhoihin lokeroihin latauksen yhteydessä. Liikeratanäyttö esikatselee morphia tyypillisillä varianteilla.

Uuden instanssin lokerot ovat aluksi Kissa, Trancekissa ja Avaruuskissa.

## Tehdaspresetit

Kissa · Ruokaa! · Harjattava kissa · Yksinäinen kissa · Venyvä kissa · Kissa muuttuu oudoksi · Trancekissa · Miau-tavut · Pilkottu mouru · Kiima-ulvonta · Kissakuoro · Kissanpentu · Trilli · Kehräys · Kehräysbasso · Sähinä · Sähisevä virveli · Murina · Leijona · Robottikissa · Putkikissa · Piirroskissa · Kirjoitettu: nnjjiaau · Kirjoitettu: mrrrau · Kirjoitettu: nau nau (gate) · Kirjoitettu: njiiaaauu · Avaruuskissa

**Uudet 0.5.0-presetit**

Paju kysyy · Rontti vastaa · Paju ja Rontti · Kumpi söi tonnikalan? · Sumu ikkunalla · Lintu! · Siru sanoo ö · Pakkasyön portinvartija · Riita kuussa · Radio Mörkö

**Kehräysbasso** soittaa sävelkorkeutta. Transponointi on +36, joten soitettu sävel ja kehräyksen pulssitaajuus osuvat yhteen. Kokeile matalilla koskettimilla.

## Oikeat kissat

**Miau**, **Ruokamiau**, **Harjausmiau** ja **Yksinäinen miau** perustuvat oikeisiin äänitteisiin CatMeows-aineistosta, jossa on 440 maukaisua 21 kissalta kolmessa tilanteessa. `tools/build_real_meows.py` käsittelee aineiston näin:

1. Sävelkaari, voimakkuus, soinnillisuus ja F1/F2 mitataan jokaisesta maukaisusta. Analyysi rajataan soinnilliseen osaan, ja taustakohina vähennetään.
2. Sävelentunnistuksen oktaavivirheet ja lähes soinnittomat äänitteet karsitaan pois.
3. Kunkin tilanteen maukaisut ryhmitellään (k-means) sävelkaaren ja voimakkuuskäyrän muodon mukaan, ja jokaisesta ryhmästä valitaan keskeisin oikea maukaisu. Tuloksena on neljä tyypillistä maukaisua tilannetta kohden, eli yhteensä 12.
4. Tulos kirjoitetaan tiedostoon `Source/RealMeows.h`.

Jokainen nuotti arpoo yhden maukaisun. **Vaihtelu 0** soittaa aina tyypillisimmän. Suurella Vaihtelulla myös kissan oma sävelkorkeus vaikuttaa hieman.

**Formantit** mitataan harmonisten voimakkuuksista (LPC ei toimi näin korkealla äänellä), ja myös formanttien voimakkuudet tallennetaan. Näin esimerkiksi ruokamaukaisun kirkas "nj"-alku (F2 noin 2,5–3 kHz) säilyy.

**Kuuntelupalautteen perusteella** formantit ovat oikeissa maukaisuissa leveämpiä (kapeat soivat), yläpää vaimenee kahden navan suotimella, ja alun nasaali on n eikä m ("muau" → "njau").

**Käheys**: jaksojen välinen epäsäännöllisyys (jitter, shimmer), nopea satunnainen sävelhuojunta ja glottiksen tahdissa sykkivä henkäyskohina. **Pehmeä alku** (15 ms) ja kohinan kulku aina formanttien kautta poistavat alun napsahduksen. 4 kHz:n yläpuolella harmoniset hiipuvat ja kohina korvaa ne.

**Äänenväri on kalibroitu aineistoon.** Ensimmäinen versio käytti ihmisen puhesyntetisaattorista tuttua alipäästökaskadia. Kun keskispektriä verrattiin aineistoon, synteesi osoittautui 2–3 kHz:n alueella lähes 40 dB liian tummaksi. Nyt formantit ovat rinnakkaisia kaistanpäästöjä, ja perustaajuutta heikennetään. Oktaavikaistoittain spektrin muoto vastaa oikeita maukaisuja 0,6–3,8 kHz:n alueella muutaman dB:n tarkkuudella.

CatMeowsin 8 kHz:n näytetaajuus rajoittaa mittaukset alle 4 kHz:iin. Lisäksi formantit ovat harmonisten välein porrastettuja arvioita. Mouru, trilli, kehräys, sähinä ja murina ovat yhä käsin piirrettyjä, ja vanha käsin piirretty maukaisu on tallessa nimellä **Piirretty miau**.

```
pip install librosa numpy scipy
python tools/build_real_meows.py polku/dataset          # uusi RealMeows.h
python tools/extract_trajectory.py --plot maukaisu.wav  # yksittäisen äänitteen käyrät
```

Lähde: Ludovico ym., *CatMeows: A Publicly-Available Dataset of Cat Vocalizations* (2020), [zenodo.org/records/4008297](https://zenodo.org/records/4008297), lisenssi CC-BY-NC-4.0. Pluginissa ei ole näytteitä, vain äänitteistä mitatut käyrät. Ei-kaupalliseen käyttöön.

### Lisäaineistot ja mittaukset

[Viiden synteettisen maukaisun kuuntelukoe 25.12.2026](docs/kuuntelukoe-2026-12-25.md) sisältää kokeen asetukset, vertailun CatMeows-aineistoon ja perustelut seuraaville kokeille.

Turkki-säädön pohjaksi mitattiin 95 CC0-leikettä [FSD50K](https://zenodo.org/records/4060432)-aineistosta (Fonseca ym., Meow-luokka ilman musiikkimerkintää). Aktiivisissa kehyksissä 4–8 kHz:n kaistan mediaanitaso oli −19,3 dB ja 8–12 kHz:n −35,9 dB suhteessa 0,5–4 kHz:iin. Mittaus on suuntaa antava. Tallentimet ja taustaäänet vaikuttavat tulokseen. `python tools/upper_bands.py polku/CC0` toistaa laskennan NumPyllä ja SciPyllä.

WAV-tuonnin kokeessa hyväksyttiin 418/440 CatMeows-tiedostoa, 148/249 FSD50K-tiedostoa, 485/551 [Meow Dataset](https://github.com/haydenroche5/meow_dataset) -tiedostoa ja 38/40 [ESC-50](https://github.com/karolpiczak/ESC-50)-kissaleikettä. Tulos kertoo, mistä tiedostoista saatiin rajojen sisällä oleva käyrä. Sävelarvion osuvuutta ei mitattu käsin merkittyä vertailua vasten. Äänitteitä ei toimiteta lähdekoodin mukana.

## Kääntäminen itse

```
git submodule update --init --recursive
cmake -B build
cmake --build build --config Release
```

JUCE haetaan automaattisesti.

- **Testi**: `cmake -B build -DMI_BUILD_TESTS=ON` ja sen jälkeen `RenderTest`. Testi soittaa jokaisen presetin pluginin läpi, tarkistaa NaN-arvot ja hiljaisuuden ja tallentaa halutessa kuvan käyttöliittymästä (`RenderTest kuva.png`).
- **Kuunteluvertailu**. Aja `RenderTest --meows tyhja-kansio [oma.wav]`. Saat kuusi stereo-WAVia sekä halutessasi seitsemännen, jossa kuullaan saman maukaisun perusversio ja kaksi eri kissaa tuodulla kaarella. Prosessorin turvaketju on käytössä. `RenderTest --inspect kansio1 kansio2` tarkistaa WAV-aineistot samalla lukijalla kuin editori.
- **Moottoritesti**. Aja `g++ -std=c++17 -O2 tests/EngineTest.cpp -o EngineTest && ./EngineTest`. Testi tarkistaa mm. tekstien eliniän, lohkorajat, pidon, stereovastaukset, paniikin, WAV-analyysin ja eri näytetaajuudet.
- **Demot ilman JUCEa**: `g++ -O2 -std=c++17 tools/render.cpp -o render && ./render demot` tekee demokappaleet WAV-tiedostoiksi.
- **pluginval**: VST3 läpäisee tiukimman tason 10 (28.11.2026, v0.3.0, Linux-käännös).
- **Uusi versio**: nosta versiota `CMakeLists.txt`:ssä. Mainin build tekee silloin GitHub-julkaisun automaattisesti.

JUCE on lisensoitu AGPLv3:lla tai JUCEn omalla lisenssillä. Henkilökohtaiseen käyttöön tämä ei vaadi mitään erityistä.
