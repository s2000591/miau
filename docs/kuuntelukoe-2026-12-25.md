# Kuuntelukoe 25.12.2026 – kuinka lähelle oikeaa kissaa Miau pääsee?

**Versio 0.5.0, haara `kokeilu/kissakuoro`, commit `44b0ee5c`.** Kokeessa etsittiin viisi mahdollisimman luontevaa maukaisua [nykyisellä moottorilla](../Source/Engine.h). Moottori, tehdaspresetit ja [valmiit liikeradat](../Source/RealMeows.h) jäivät ennalleen.

## Tulos

Kokeilisin ensin **Kutsua** ja lyhyttä **Pyyntöä**. Niissä kaari ja kesto antavat jo vahvan vaikutelman kissasta. **Matalassa** on vielä puhallinmaista sointia. **Karheassa** voiman nousu onnistuu, mutta äänenväri ei avaudu keskellä yhtä selvästi kuin alkuperäisessä. Nämä ovat kuunteluhavaintoja. Tunnistettavuutta ei ole mitattu sokkokokeella.

Koko moottoria ei tässä vaiheessa kannata vaihtaa. Seuraava kokeilu kannattaa kohdistaa siihen, miten suu sulkeutuu ja ylä-äänet vaimenevat juuri kyseisen eläimen maukaisun lopussa.

## Koejärjestely

[CatMeows-aineistosta](https://zenodo.org/records/4008297) käytiin läpi kaikki 440 äänitettä. Valintaa varten vaadittiin [Oma kaari -analyysin](../Source/Imprint.h) lisäksi 0,25–1,6 sekunnin kesto ja energialtaan selvän jakson keston osuminen 0,11 sekunnin sisään tunnistetusta kestosta. Näillä ehdoilla jäi 285 ehdokasta. Tämä on kuuntelukokeen rajaus. WAV-tuonnin yleinen hyväksyntätulos löytyy [README:stä](../README.md#lisäaineistot-ja-mittaukset).

Valittiin 14 erilaista kaarta. Jokaiselle kokeiltiin 144 asetusta eri puolilta säätöaluetta ja 90 muunnelmaa lupaavimmista asetuksista. Vertailussa painotettiin lyhyiden aikaikkunoiden spektrin muotoa, koko äänen spektriä, voimakkuuden kehitystä ja spektrin painopistettä. Pelkkä keskimääräinen taajuusjakauma voisi peittää esimerkiksi väärällä hetkellä aukeavan suun. Lopulliset asetukset pyöristettiin kahteen desimaaliin ennen renderöintiä.

Alkuperäisestä äänitteestä otettiin Oma kaari -toiminnolla suhteellinen sävelkaari, voimakkuuskäyrä ja kesto. Perussävel valittiin erikseen mittauksen perusteella. Äänitettä ei sekoitettu synteesiin. Vertailuaineistoa käytettiin sekä säätämiseen että arviointiin, joten luvut kuvaavat sovitusta näihin viiteen tapaukseen.

## Toistoasetukset

Koosteen `Miau-Kissat.wav` järjestys on alla. Tiedostonimet tunnistavat kokeen erilliset kuuntelunäytteet. Äänitiedostoja ei ole lisätty repoon.

| Näyte | CatMeows-tiedosto | MIDI | Ääntely | Kesto |
|---|---|---:|---|---:|
| Miau-Kaari.wav | B_CAN01_EU_FN_GIA01_311.wav | 73 | Harjausmiau | 0,734 s |
| Miau-Matala.wav | I_CLE01_EU_FN_FER01_102.wav | 66 | Yksinäinen miau | 0,754 s |
| Miau-Kutsu.wav | F_IND01_EU_FN_ELI01_302.wav | 79 | Yksinäinen miau | 0,754 s |
| Miau-Pyynto.wav | F_IND01_EU_FN_ELI01_102.wav | 79 | Yksinäinen miau | 0,434 s |
| Miau-Karhea.wav | B_CAN01_EU_FN_GIA01_203.wav | 71 | Harjausmiau | 0,704 s |

Kesto tarkoittaa tuodun käyrän kestoa. Kutsussa ja Pyynnössä ruokaa odottavan kissan kaari sopi parhaiten Yksinäinen miau -tyypin äänenväriin.

Aloita uudesta instanssista. Valitse **Kissa = Oma**, **Keskustelu = Yksin**, **Pito = Kerta**, **Transponointi = 0** (pluginin oletus on +12), **Vaihtelu = 0**, **F-seuranta = 0**, **Huone = 0,10**, **Voimakkuus = −6 dB**. Kirjoita-kenttä on tyhjä, Morph ja Gate pois, modulaatiopyörä nollassa. Tuo taulukon WAV, aseta **Oma kaari = 1** ja anna yksi aluke voimakkuudella 0,8 (MIDI noin 102). Muut arvot ovat oletuksia.

| Näyte | Koko | Jännitys | Henkäys | Rääkäisy | Karheus | Turkki | Kaari | Vokaalilukko | Vokaalikohta |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Kaari | 0,74 | 0,55 | 0,62 | 0,23 | 0,00 | 0,84 | 1,03 | 0,65 | 0,85 |
| Matala | 1,41 | 0,41 | 0,58 | 0,07 | 0,06 | 0,67 | 0,98 | 0,02 | 0,50 |
| Kutsu | 0,90 | 0,41 | 0,56 | 0,12 | 0,06 | 0,77 | 1,04 | 0,67 | 0,85 |
| Pyyntö | 1,49 | 0,43 | 0,24 | 0,85 | 0,00 | 0,74 | 1,05 | 0,40 | 0,84 |
| Karhea | 1,03 | 0,87 | 0,33 | 0,43 | 0,09 | 0,73 | 0,99 | 0,59 | 0,25 |

Äänet renderöitiin suoraan C++-moottorista 48 kHz:n stereona 256 näytteen lohkoissa turvaketjun läpi. Kuuntelutiedostojen tasot yhtenäistettiin aktiivisen jakson RMS-arvoon 0,061. Alussa on 100 ms hiljaisuutta ja lopussa 350 ms tilaa huoneelle, josta viimeiset 100 ms häivytettiin. Tallennusmuoto on 16-bittinen WAV.

## Mitä mittaus paljasti?

Synteesi summattiin monoksi ja muunnettiin vertailuäänitteiden 8 kHz:n näytetaajuuteen. Alkuperäisen jakson alku kohdistettiin voimakkuuskäyrän perusteella. Mittauksessa käytettiin 30 ms Hann-ikkunaa, 8 ms:n askelta ja aluetta 125 Hz:stä alle 3,8 kHz:iin. Painopiste laskettiin 75 Hz:n kaistojen energioista. Viimeinen sarake kertoo 2–3,8 kHz:n energian suhteen 125 Hz–2 kHz:n energiaan synteesissä verrattuna alkuperäiseen.

| Näyte | Voimakkuuskäyrien korrelaatio | Painopiste, äänite | Painopiste, Miau | Yläkaistan ero |
|---|---:|---:|---:|---:|
| Kaari | 0,958 | 857 Hz | 850 Hz | +0,35 dB |
| Matala | 0,943 | 782 Hz | 775 Hz | −1,59 dB |
| Kutsu | 0,963 | 1 031 Hz | 1 002 Hz | +8,62 dB |
| Pyyntö | 0,963 | 1 239 Hz | 1 196 Hz | +10,02 dB |
| Karhea | 0,976 | 1 277 Hz | 1 166 Hz | −3,73 dB |

Korkea korrelaatio oli odotettavissa, koska synteesi käyttää vertailuäänitteen voimakkuuskäyrää. **Pyyntö** näyttää, miksi sama mittari ei riitä äänenvärin arvioimiseen. Painopisteiden ero koko äänessä on 43 Hz, mutta viimeisellä neljänneksellä alkuperäisen painopiste on noin 868 Hz ja synteesin 1 050 Hz. **Karheassa** virhe kulkee toiseen suuntaan. Kolmannella neljänneksellä alkuperäinen saavuttaa noin 1 580 Hz, synteesi noin 1 292 Hz. Kaikkien maukaisujen yhteinen yläpään vaimennus parantaisi yhtä tapausta ja huonontaisi toista.

## Seuraavat kokeet tärkeysjärjestyksessä

1. **Kokeile ensin nykyisiä säätimiä.** Automatisoi Pyynnön viimeisellä neljänneksellä Vokaalilukkoa ja Vokaalikohtaa kohti suljetumpaa suuta. Vertaa samalla voimakkuudella. Kokeile Karheassa päinvastaista liikettä keskellä ääntä.
2. **Jos ero jää, kokeile Oma kaari -tuontiin yhtä uutta ohjauskäyrää.** Mittaa 2–3,8 kHz:n suhteellinen energia, tasoita se ja anna käyttäjän säätää, paljonko se ohjaa suun vaimennusta ja formanttien voimakkuutta. Säilytä vanha käytös arvolla nolla.
3. **Varmista vaikutus uusilla kissoilla.** Pidä testikissat erillään säätöön käytetyistä. Vertaa ensin, tunnistaako kuulija äänen kissaksi ja vasta sitten kumpi kahdesta mallista on uskottavampi. Yli 4 kHz:n arviointiin tarvitaan laajakaistaisemmat äänitteet.

Lähde on Ludovico ym., [CatMeows: A Publicly-Available Dataset of Cat Vocalizations](https://zenodo.org/records/4008297) (2020), CC BY-NC 4.0. Kokeessa käytettiin siitä mitattuja ohjauskäyriä ei-kaupalliseen vertailuun.
