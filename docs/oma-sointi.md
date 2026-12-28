# Oma sointi 0.6.0

## Mitä muuttui

[Edellisessä kokeessa](kuuntelukoe-2026-12-25.md) sama suun liike ei sopinut kaikille kissoille. Lyhyessä Pyynnössä ylemmät osasävelet kuuluivat liian voimakkaina ja Karheassa ne jäivät liian hiljaisiksi. Yhteinen diskanttisäätö olisi auttanut vain toista.

[WAV-tuonti](../Source/Imprint.h) mittaa sävelen ja äänekkyyden lisäksi enintään kymmenen osasävelen keskinäiset voimakkuudet 48 kohdassa. Jokaisessa kohdassa analyysi katsoo 26 millisekunnin Hann-ikkunasta osasävelen keskitaajuuden ja kaksi läheistä taajuutta. Se lopettaa 7,6 kHz:iin tai 48 prosenttiin näytetaajuudesta sen mukaan, kumpi raja tulee ensin vastaan. Osasävelten tehon normalisointi erottaa soinnin voimakkuuskäyrästä. Jakson viiveellä mitattu suhteellinen erotus ohjaa käheyttä ja henkäystä. Myös huojunta ja huoneen häly voivat nostaa tätä arviota.

[Äänimoottorissa](../Source/Engine.h) osasävelet seuraavat saman synteettisen äänihuulen vaihetta ja epäsäännöllistä jaksoa kuin tuttu formanttisynteesi. Niiden voimakkuudet pehmenevät neljän millisekunnin aikavakiolla. Lähellä Nyquistin taajuutta korkeat osasävelet vaimenevat. Kun Oma sointi kasvaa, vanhan suukäyrän suodatus ja automaattinen tasonsäätö kevenevät. Muuten suu sulkeutuisi kahteen kertaan ja voimakkuus voisi pumpata. Täydellä säädöllä vanhaan malliin jää neljän prosentin osuus ennen yhteistä jälkikäsittelyä.

**Oma kaari** ja **Oma sointi** ovat erillisiä. Sävelen ja keston voi lainata yhdellä säätimellä, äänenvärin toisella. Molemmat ovat yhteisiä Morph-lokeroille. Kirjoitetussa sanassa uuden ohjauksen määrä rajataan 35 prosenttiin, jotta kirjaimet erottuvat. Kehräys ja sähinä ohittavat sointimallin. Gate ja säksätys voivat yhä sulkea suun. Täydellä sointilainalla alkuperäisiä formantteja muokkaavat säätimet vaikuttavat enää vähän.

[Projektin tilassa](../Source/PluginProcessor.cpp) lisätiedot ovat vapaaehtoisia. Tuonti asettaa molemmat säätimet täysille. Vanha kaari toimii ilman uusia tietoja ja puuttuva osasävelpiste poistaa vain uuden sointiohjauksen. Vanhaankin projektiin saa uuden soinnin tuomalla alkuperäisen WAV-tiedoston uudelleen. Ääninäytteitä, vaiheita ja tiedostopolkuja ei tallenneta.

## Viisi kuunteluparia

Käytin [samoja tiedostoja, MIDI-korkeuksia ja pyöristettyjä arvoja](kuuntelukoe-2026-12-25.md) kuin versiossa 0.5.0. Molemmat versiot syntyivät 0.6.0:n moottorissa samalla ajoituksella, Oma kaari täysillä. A:ssa Oma sointi on nollassa ja B:ssä täysillä. Molemmissa aktiivisen jakson RMS on sovitettu samaan tasoon. MP3-versiot ovat 48 kHz:n stereota ja bittinopeus on kiinteä 320 kbit/s. Aineiston ääntä ei sekoitettu mukaan.

Taulukossa näkyy 2 000–3 800 Hz:n ja 125–2 000 Hz:n kaistojen tehosuhteen poikkeama vertailuäänestä ennen MP3-pakkausta. Positiivisessa tuloksessa ylä-ääniä on suhteellisesti liikaa. Kuuntele Pyynnön sulkeutumista ja Karhean keskikohtaa.

| Pari | A | B |
|---|---:|---:|
| Kaari | +0,35 dB | +0,05 dB |
| Matala | −1,59 dB | −0,90 dB |
| Kutsu | +8,62 dB | −1,54 dB |
| Pyyntö | +10,02 dB | −0,48 dB |
| Karhea | −3,73 dB | −0,46 dB |

## Kokeilu muilla kissoilla

Aiemman kokeen 285 kesto- ja energiarajauksen läpäisseestä äänitteestä jätin pois kaikki kahdeksan kissaa, joilta oli valittu 14 säätöesimerkkiä. Jäljelle jäi 149 maukaisua 13 kissalta. Jokainen toi oman kaarensa. Ääntelytyyppi valittiin tiedoston tilanteesta ja MIDI-korkeus lähimmältä puolisävelaskeleelta sävelkaaren harmonisen energian perusteella. A ja B käyttivät samaa asetusta. Koko ja Kaari olivat 1, Jännitys, Henkäys, Rääkäisy, Turkki ja Vokaalikohta 0,5 sekä Karheus, Vokaalilukko, F-seuranta ja Vaihtelu 0. Pito oli Kerta, Huone 0,10 ja alukkeen voimakkuus 0,8.

Muunnetut 8 kHz:n monoäänet kohdistettiin voimakkuuden avulla. Mittasin tehospektrin painopisteen 125–3 800 Hz:n alueella 75 Hz:n kaistoissa, 30 ms:n Hann-ikkunalla ja 8 ms:n askeleella. Laskin kullekin maukaisulle absoluuttisen eron keskiarvon painottaen aikaikkunoita vertailuäänen RMS-tasolla. Tulokset ovat tiedostokohtaisia mediaaneja.

| Mittari | A | B |
|---|---:|---:|
| Painopisteen ajallinen virhe | 394 Hz | 91 Hz |
| Voimakkuuskäyrän korrelaatio | 0,857 | 0,945 |

Painopistevirhe pieneni 136 tapauksessa 149:stä. Kokeessa mitattiin sovitusta samaan ääneen, josta ohjauskäyrät saatiin. Luvuista ei voi päätellä, kuinka moni pitäisi ääntä aitona sokkokuuntelussa. Korkeilla sävelillä 8 kHz:n lähteestä saadaan vain muutama osasävel. Äänen epäsäännöllisyyden tai matalan murinan yksityiskohdat voivat jäädä karkeiksi.

## Tarkistukset

- EngineTest tarkistaa normalisoinnin, näytetaajuusrajan, lohkokoon riippumattomuuden ja vanhan kaaren toiminnan. Ajo onnistui myös AddressSanitizerilla ja UndefinedBehaviorSanitizerilla.
- JUCE RenderTest tarkistaa tehdaspresetit ja projektin palautuksen myös puuttuvan osasävelpisteen tapauksessa. `RenderTest --inspect <hakemisto>` tarkistaa uusien käyrien rajat. CatMeows-aineistosta hyväksyttiin edelleen 418 tiedostoa 440:stä.
- Kuuntelutiedostot tarkistettiin purkamalla ne kokonaan ja kokeilemalla hakua puoliväliin.

Lähde on Ludovico ym. (2020), [CatMeows, A Publicly-Available Dataset of Cat Vocalizations](https://zenodo.org/records/4008297), [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/). Käyttö on ei-kaupallista. Kokeen ääniä tai uusia aineistotiedostoja ei lisätty repoon.
