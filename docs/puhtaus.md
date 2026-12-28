# Puhtaus · Miau 0.8.0

## Miksi

Kaikissa aiemmissa pitkissä mouruissa kuului pörinää myös Paine nollassa.
Mourun oma karheuskäyrä vaihteli välillä 0,2–0,6 ja vahvisti joka toista jaksoa,
vaikka Karheus-säädin oli nollassa. Ensimmäisen vedon kokeessa vuorottelun
poistaminen muutti puolikkaiden harmonisten suhteellisen tason −8,0 desibelistä
−24,1 desibeliin. Pelkän kaaoksen poisto tuotti −8,2 dB.

## Mitä muuttui

Puhtaus vaimentaa automaattista karheutta, nopeaa virehuojuntaa ja jaksoittaista
satunnaisvaihtelua. Arvo seuraa automaatiota 12 ms:n aikavakiolla. Täysillä
säännöllistä vuorottelua saa edelleen Karheus-säätimestä. Paine tuottaa tällöin
epäsäännöllistä värähtelyä. Kun sisäinen paine ylittää 0,65 ja satunnainen huojunta
käy riittävän korkealla, jakso venyy hetkeksi ja heikkenee. Tämä on synteesikoe.
Kehräys ja sähinä ohittavat muutoksen. Vanhoissa projekteissa Puhtaus on nolla.

## Kuuntelukoe

Avaa Pehmeä mouru. Soita MIDI 68, 73 ja 63 voimakkuudella 0,96. Sama järjestys
toistuu kussakin 9,6 sekunnin näytteessä. Alut ovat 0, 3,2 ja 6,4 sekuntia.
Ensimmäinen A-veto vastasi ennen pakkausta tavu tarkasti 0.7.0:n Pitkä mouru A:n alkua.

| Versio | Puhtaus | Paine | MIDI 68 | MIDI 73 | MIDI 63 |
|---|---:|---:|---:|---:|---:|
| A Vanha | 0 | 0 | −8,0 | −7,9 | −6,8 |
| B Puhdas | 1 | 0 | −37,4 | −32,8 | −40,6 |
| C Pehmeä | 1 | 0,55 | −34,1 | −31,2 | −35,5 |
| D Murtuva | 1 | 1 | −22,9 | −23,3 | −22,0 |

Luvut ovat puolikkaiden harmonisten kaistojen energioiden summan suhde
kokonaisten harmonisten kaistojen vastaavaan summaan desibeleinä. Mittaus
seurasi moottorin perustaajuutta ennen jaksokohtaisia poikkeamia. Monoääni
näytteistettiin 32 pisteeseen jaksoa kohti. Käytössä oli 32 jakson Hann-ikkuna,
kahdeksan kaistaa kummassakin ryhmässä ja ±3 FFT-lokeroa keskitaajuudesta.
Kaksi ensimmäistä ja kaksi viimeistä kokonaista ikkunaa jätettiin pois.
Mittari kuvaa yhtä pörinän mahdollista osatekijää. Se ei mittaa aitoutta.

## Toisto

Aja juurihakemistossa. Vaihda numeroa välillä 0–3 (A–D).

```sh
g++ -std=c++17 -O3 tools/mouru.cpp -o mouru
./mouru 2 | ffmpeg -f f32le -ar 48000 -ac 2 -i - -c:a libmp3lame -b:a 320k pehmea.mp3
```

EngineTest tarkistaa kolmen uuden äänen erottumisen, lohkorajat, Morph-liu'un
ja kehräyksen sekä sähinän säilymisen. Testi läpäistiin Linuxilla myös
AddressSanitizerin ja UndefinedBehaviorSanitizerin kanssa ilman vuototarkistusta.
