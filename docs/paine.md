# Paine · 0.7.0

Vanha Karheus korostaa joka toista värähdystä. Se toimii tarkan alisävelen tekemiseen,
mutta jatkuva vuorottelu voi tuoda eri kissoihin saman pörinän. Paine kokeilee,
miten ääni särkyy vain hetkittäin voimakkaan maukaisun aikana.

## Toteutus

Jokaisella äänellä on oma paine. Sitä ohjaavat säätimen lisäksi amplitudikäyrä,
soinnillisuus ja MIDI-voimakkuus. Ensimmäiset 20 ms saavat soida rauhassa.
Ohjaus avautuu pehmeästi 180 ms:iin mennessä. Paine kasvaa 62 ms:n ja hellittää
35 ms:n aikavakiolla. Äänihuulen aukioloaika lyhenee. Jokaisen jakson alussa
hidas satunnainen huojunta ohjaa lyhyitä vuorottelupurskeita, ja pienempi nopea
vaihtelu muuttaa jakson pituutta ja voimakkuutta. Kyseessä on kuuntelukoe.
Mallin kertoimia ei ole mitattu kissan äänihuulista.

Oma sointi seuraa saman lähteen vaihetta. Kehräys ja sähinä ohittavat paineen.
Paine tallentuu Morph-lokeroihin ja liukuu niiden välillä. Oletusarvo on nolla.
Uusi satunnaisjono ei kuluta aiemman lähteen satunnaislukuja.

## Vertailu

Molemmissa pareissa A on Paine 0. B käyttää samaa nuottia, voimakkuutta (0,96),
ajoitusta ja muita asetuksia. Vaihtelu on pois. Ajetaan 48 kHz:n stereona
128 näytteen lohkoissa. Huone 0,07, Rääkäisy 0,07, Turkki 0,73, Henkäys 0,34,
F-seuranta 0, Pito Kerta. MP3-tiedostot ovat yksityisessä Koekuuntelussa.

- **Kolme kissaa**. Kutsu, Matala ja Karhea alkavat 0, 2 ja 4 sekunnin kohdalla.
  Aiemmat synteettiset 0.6.0 B-näytteet analysoitiin uudelleen Oma kaari- ja
  Oma sointi -ohjauksiksi. Lähdeääntä ei miksattu mukaan. MIDI 79, 66, 71,
  tyypit 8, 8, 7, Venytys 1,48. B:n Paine 0,96.
- **Pitkä mouru**. Moottorin oma Mouru, MIDI 68, Koko 1,24, Venytys 1,02,
  Jännitys 0,33 ja Vibrato 0,15. Sama veto alkaa 3,2 sekunnin välein.
  B:ssä Paine nousee pehmeästi nollasta arvoihin 0,55, 0,775 ja 1,00
  kunkin vedon aikana noin 0,12–1,15 sekunnissa.

EngineTest tarkistaa vaikutuksen myös Oma sointi -äänellä, alukkeen säilymisen,
lohkokoon riippumattomuuden sekä kehräyksen ja sähinän ohituksen.
Vertailu kertoo säätimen vaikutuksesta. Aitous jää kuuntelijan arvioitavaksi.
