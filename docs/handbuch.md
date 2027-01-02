# Tafflyns · Handbuch

![Tafflyns: kleine Wesen mit eigenem Kopf](bilder/marke/tafflyns.png)

> Stand: **Tafflyns 1.17.1** und **TafflynOS 0.5.46** · Die runden Bilder sind **echte Screenshots der Firmware**, aufgenommen am PC (derselbe Code wie auf dem Gerät, 30 Tage im Zeitraffer). Auf echter Hardware laufen bisher T-Embed, T-Deck Plus, die einfache Basis und TafflynOS auf einem Raspberry Pi 4 mit Funkbrücke. Alles andere ist am PC geprüft, was das heißt, steht jeweils dabei. Ausprobieren kannst du alles schon jetzt mit der [Tafflyns-App](#14-tafflyns-app-ausprobieren-ohne-hardware).

**Schnell zum Ziel**

| Ich möchte … | Dorthin |
|---|---|
| mein erstes Tafflyn schlüpfen lassen | [Erster Start](#1-erster-start-das-ei) |
| es ohne Gerät am PC ausprobieren | [Tafflyns-App](#14-tafflyns-app-ausprobieren-ohne-hardware) |
| ein Gerät bauen ([Bauanleitung](bauanleitung.md), [Teile](bestellliste.md)) und Firmware aufspielen | [Fertige Boards](#17-probelauf-mit-fertigen-boards) |
| eine Basis einrichten | [Einrichten mit dem Handy](#einrichten-mit-dem-handy) |
| einen Raspberry Pi als Basis nehmen | [TafflynOS](#22-tafflynos-die-basis-auf-dem-raspberry-pi) |
| Updates bekommen | [Die Basis und Updates](#11-die-basis-und-updates-am-tafflyn) |
| mein ausgewachsenes Tafflyn ausziehen lassen | [Ausziehen in Tafflyns Welt](#ausziehen-in-tafflyns-welt) |
| ein Tafflyn aus Tafflyns Welt zurückholen | [Zurückholen aus Tafflyns Welt](#zurückholen-aus-tafflyns-welt) |
| mein Tafflyn aufs Handy oder die Uhr holen | [Umziehen mit dem Handy](#20-umziehen-mit-dem-handy) |
| Briefe verschicken, Post und Archiv nutzen | [Post, Archiv und Display-Basis](#21-post-archiv-und-display-basis) |
| etwas reparieren | [Problemlösung](#13-problemlösung) |

![Alle Bildschirme](bilder/firmware/uebersicht.png)

## Willkommen

Dein Tafflyn ist ein kleines Wesen, das in deiner Hand lebt. Es schlüpft aus einem Ei, will gefüttert, gepflegt und bespielt werden – und es **lernt**: deine Stimme, Wörter, deinen Tagesablauf, die Räume deiner Wohnung und andere Tafflyns in der Nähe. Wie es aussieht und wer es wird, hängt davon ab, wie es aufwächst.

---

## 1. Erster Start: Das Ei

<img src="bilder/firmware/ei_wahl.png" width="220" align="right"> <img src="bilder/firmware/ei.png" width="220" align="right">

- Gerät einschalten (PWR-Taste lang drücken).
- **Ei aussuchen:** Das Gerät würfelt dir eine frische Auswahl Eier (meist 5). Jedes ist ein Einzelstück: Farbe und Muster der Schale sind die des späteren Wesens, darunter steht seine Neigung (z. B. „neugierig · nachtaktiv“). Wische durch die Eier (oder tippe links/rechts) und **drücke lang**, um eins zu wählen. Gefällt dir keins, blättere zum **Würfel** am Ende und tippe ihn an (so oft du willst, vor Version 1.4.0 höchstens zweimal). Ganz selten ist ein funkelndes **Schimmerei** dabei.
- Das Ei erscheint. Im Ring zeigt der linke Bogen mit dem aufgebrochenen Ei, wie weit es bis zum Schlupf ist, der rechte den Akku. Es dauert höchstens 12 Stunden, warm gehalten etwa die Hälfte (vor Version 1.6.0 doppelt so lange).
- **Halte das Ei warm:** in der Hand halten, sanft streicheln. Sprich mit ihm – die erste Stimme, die es oft hört, prägt es („Prägung“). Wird es zu kalt, meldet es sich, am Gerät mit einem Ton, sonst über die App oder die Basis. Das passiert höchstens alle drei Stunden und nie nachts.
- **Nach dem Schlupf sucht ihr zusammen einen Namen:** Zuerst sagst du, ob du **Papa** oder **Mama** bist (oder tippst auf „später“). Dann lallt dein Tafflyn Vorschläge. Das geht am Gerät und in der Tafflyns-App:
  - **Ja!** heißt: So heißt es ab jetzt. **anders** bringt einen neuen Vorschlag.
  - Tippst du auf eine **Silbe**, bekommt sie ein Herz und bleibt beim nächsten Vorschlag stehen.
  - **selbst** öffnet das Buchstabenrad. Ein Name hat 2 bis 12 Zeichen, ä, ö, ü und ß zählen dabei doppelt.
  - Keine Zeit? Nach unten wischen. Später geht es unter Gedächtnis → **Über mich** mit langem Drücken weiter.

<br clear="right">

<img src="bilder/firmware/name_1.png" width="200"> <img src="bilder/firmware/name_2.png" width="200"> <img src="bilder/firmware/name_3.png" width="200">

*So sehen gewürfelte Eier aus (zufällig gewürfelt, von der App gezeichnet):*

<img src="bilder/firmware/eier.png" width="100%">

## 2. Der Startbildschirm

<img src="bilder/firmware/home.png" width="260" align="right">

Oben in der Mitte steht die **Uhr**, beim Wechsel der Minute rollen ihre Ziffern weiter. Rundherum zeigen fünf Bögen, wie es steht. Jeder beginnt mit seinem Zeichen, im Uhrzeigersinn:

| Zeichen | Farbe | Bedeutung |
|---|---|---|
| Akku | ab 50 % grün, ab 20 % orange, darunter rot, am Kabel gold | **Ladestand** |
| Badewanne | türkis | **Pflege/Hygiene** |
| Napf | orange | **Hunger** |
| Gesicht | gelb | **Laune** |
| blauer Blitz | blau | **Energie** |

Wird etwas knapp, pocht der leere Teil seines Bogens rot. Ohne Akku, zum Beispiel in der App, fehlt dessen Bogen.

Unten sagt dein Tafflyn in einem Satz, wie es ihm geht, zum Beispiel „Ich habe Hunger!“. Sprechblasen zeigen, was es gerade möchte (z. B. „Ball?“). Streicheln: langsam über das Tafflyn wischen.

Ein **Häuschen neben dem Wochentag** heißt: Deine Basis ist in der Nähe. Ein **gelber Punkt** daran heißt: Sie hat eine neue Firmware (Kapitel 11).

<br clear="right">

**Laden:** Steckst du das Kabel an, geht der Ladebildschirm auf. Der Ring füllt sich im Uhrzeigersinn, oben steht die Uhr, unten der Ladestand in Prozent. Ein Tipp bringt dich zurück zu deinem Tafflyn. Nach 15 Sekunden ohne Berührung wird der Bildschirm dunkler, bleibt aber an, solange das Kabel steckt. Der erste Tipp macht ihn wieder hell. In der Nachtruhe geht er nach der eingestellten Zeit ganz aus.

![Statusring auf dem runden Gerät: Akku grün, orange, rot und am Kabel gold, dazu Laden und Ei](bilder/firmware/statusring.png)

### Ausschalten und neu starten

<img src="bilder/firmware/power.png" width="260" align="right">

Halte **PWR** (rundes Gerät) oder **Zurück** (T-Embed) etwa eine Sekunde. Das geht auf jeder Seite und auch bei dunklem Bildschirm. Am T-Deck drückst du **Q**.

| Gerät | Ausschalten | Wieder einschalten |
|---|---|---|
| Waveshare (rund) | trennt den Akku | PWR halten |
| T-Embed | Tiefschlaf | Zurück oder OK drücken |
| T-Deck | Tiefschlaf, oder der Schalter am Gerät | auf die Rollkugel drücken |
| Board ohne Display | Tiefschlaf | BOOT drücken |

Dein Tafflyn speichert vorher. Klappt das nicht, fragt es noch einmal nach. Solange ein Update lädt oder ein Umzug läuft, sind Ausschalten und Neustart gesperrt.

Das T-Embed braucht im Tiefschlaf noch etwas Strom. Bleibt es wochenlang liegen, lade es vorher auf. Es hat keine Uhr mit Batterie und holt sich die Zeit nach dem Einschalten von der Basis oder einem Artgenossen.

**Werkseinstellungen** steht darunter. Damit beginnt das Gerät wie am ersten Tag: Dein Tafflyn, alles Gelernte, Freunde, Einstellungen und WLAN sind weg. Es fragt noch einmal nach, vorgewählt ist dabei **Zurück**. Willst du dein Tafflyn behalten, [sichere es vorher](#ein-tafflyn-aus-der-ferne-steuern-pflegen-und-warten) oder zieh mit ihm um.

> Das Power-Menü ist am PC getestet, auf echter Hardware noch nicht.

<br clear="right">

## 3. Das Ring-Menü

<img src="bilder/firmware/menu.png" width="260" align="right">

**Lange drücken** oder vom Rand zur Mitte wischen öffnet das Menü. Nach rechts oder unten wischen = zurück. Drehen mit dem Finger am Rand, Antippen wählt.

- **Füttern** – Mahlzeit, Obst oder Glimmerkeks (zu viel Süßes macht rund!)
- **Spielen** – das Spiel seiner Wesensklasse, Glimmer fangen, Nachsingen, Gedankenlesen oder **Hobbys** ([Kapitel 16](#hobbys-schätze-und-wissen))
- **Erziehen** – loben, „Nein!“ sagen oder **Künste** üben
- **Pflegen** – waschen, Medizin, Licht aus, **Stil** ([Kapitel 16](#stylen-haare-kleidung-und-make-up)) und **Einstellen**: Helligkeit, Ton, Lautstärke, Mikrofontest ([Kapitel 10](#helligkeit-lautstärke-und-mikrofontest))
- **Lernen** – Wörter beibringen
- **Karte** – der Lebensraum
- **Freunde** – Tafflyns in der Nähe
- **Gedächtnis** – Tagebuch, Lieblings-Erinnerungen, Statistik und **Köpfchen**
- **Basis** – das Feld in der Mitte, nur solange eine Basis in Reichweite ist

<img src="bilder/firmware/menu_schlaeft.png" width="260" align="right" alt="Ringmenü, während das Tafflyn schläft: Füttern, Spielen und Erziehen sind grau">

**Grau heißt: geht gerade nicht.** Tippst du einen grauen Knopf an, steht da, warum.

- **Im Ei** kannst du es nur wärmen und streicheln.
- **Schläft es,** gehen Streicheln, das Licht und Medizin, wenn es krank oder geschwächt ist. Füttern, Spielen, Erziehen, Waschen, Lernen und Stil warten, bis es wach ist.
- **Ist es wach,** geht alles. Medizin gibt es nur, wenn es sie braucht, und zum Spielen darf es nicht zu müde sein.
- **Als Baby** ist es für Hobbys noch zu klein.

Genauso ist es in der App und auf der Startseite der Basis.

<br clear="right">

<br clear="right">

## 4. Wörter beibringen

<img src="bilder/firmware/lernen_aufnahme.png" width="260" align="right">

1. Menü → **Lernen** → Ding auswählen (z. B. Ball) oder „Neues Wort“.
2. Sag das Wort **3× deutlich**, wenn die Wellen erscheinen.
3. Fertig! Sag das Wort später im Alltag – erkennt es das Wort, reagiert es (z. B. freut sich auf den Ball).
4. Legt es den Kopf schief und fragt „Ball?“, war es sich unsicher. Antippen oder „Ja“ sagen heißt „richtig“, dann lernt es dazu.

Am Anfang plappert es nur nach. Je älter, desto mehr Wörter versteht es und benutzt sie selbst – in seiner eigenen Stimme.

<br clear="right">

### ♀ oder ♂ vor dem Namen

Vor dem Namen steht ein kleines Zeichen: rosa ♀ für weiblich, blau ♂ für männlich, auf E-Ink-Displays schwarz. Du siehst es auf dem Startbildschirm, bei Freunden und Sammelkarten, in der App, in TafflynOS, in TafflynOS Mini und in Tafflyns Welt.

Das Geschlecht steht mit dem Ei fest und ändert sich nie. Es folgt aus den Genen, darum haben es auch Tafflyns, die schon lange bei dir leben, und überall dasselbe. Es ist nur ein Zeichen: Wesen und Aussehen hängen nicht davon ab, und zwei Tafflyns können in jeder Verbindung ein Ei legen. Ein Ei verrät es noch nicht.

Das gibt es ab Tafflyns 1.27.0 und TafflynOS 0.5.62. Fehlt das Zeichen bei einem Tafflyn, hat sein Gerät noch eine ältere Version.

## 5. Freunde und Mesh

<img src="bilder/firmware/freunde.png" width="260" align="right">

Tafflyns in Funkreichweite (ca. bis 100 m, je nach Wänden) finden sich automatisch – ganz ohne Internet.

- Das Radar zeigt, wer in der Nähe ist, und die **Bindung** in Prozent.
- Antippen → zusammen spielen, Geschenk schicken, Wörter austauschen.
- Oft getroffene Tafflyns werden **Freunde** (du bestätigst die Freundschaft).
- Sehr enge Freunde können später gemeinsam ein **Ei** bekommen.
- Taucht ein Artgenosse auf, schaut dein Tafflyn auf, spitzt die Fühler und wackelt vor Freude. Ängstliche verstecken sich erst. Geht ein guter Freund, wird er kurz vermisst.

**Funkkanal:** Tafflyns bleiben nicht auf einem festen Kanal. Ist eine Basis in der Nähe, folgen sie ihr, auch wenn der Router den Kanal wechselt. Unterwegs sehen sie sich jede Minute kurz auf allen Kanälen um und ziehen dorthin, wo die meisten Artgenossen sind. Meist dauert das ein bis drei Minuten, bei verstellten Uhren bis etwa eine Viertelstunde.

<br clear="right">

## 6. Der Lebensraum (Karte)

<img src="bilder/firmware/karte.png" width="260" align="right">

Trag dein Tafflyn ruhig herum! Es erkennt Räume an den Funksignalen in der Umgebung und baut daraus eine Karte.

- Kreise = Orte (größer = öfter dort), Linien = Wege.
- Gestrichelt = nur einmal besucht.
- Ort antippen → Namen geben (sprechen oder auswählen).
- Neue Orte machen neugierig, Lieblingsorte beruhigen.

<br clear="right">

## 7. Status und Entwicklung

<img src="bilder/firmware/status.png" width="260" align="right">

Hier siehst du Name und Stufe, darunter den **Artnamen** (z. B. „Blau-Ritter mit Hörnern“: Farbe oder Muster, Familie, Anhang), die Charakterzüge und ganz unten den **Aufsatz-Code**. Wie du dich kümmerst, bestimmt, wie es sich weiterentwickelt.

**Schon erwachsen, aber 0 Tage alt?** Bis Version 0.9.0 ließ sich die Entwicklung auch am Gerät zum Testen beschleunigen. Das gibt es nur noch in der PC-App. Auf Geräten sind Tafflyns nach 25 Tagen erwachsen, dort läuft die Zeit immer normal.

**Die letzte Stufe heißt „Ausgewachsen“.** Sie kommt mit 35 Tagen. Du erkennst sie am Schal und am Leuchten. Danach möchte dein Tafflyn ausziehen, siehe [Ausziehen in Tafflyns Welt](#ausziehen-in-tafflyns-welt).

**Jedes Wesen sieht anders aus.** Form, Farbe, Muster und Anhänge kommen aus seinen Genen und zeigen sich mit jeder Stufe deutlicher. Es gibt keine zwei gleichen.

<img src="bilder/wachstum.png" width="100%">

*16 zufällig gewürfelte Eier, als Erwachsene gezeichnet – echte Firmware-Grafik:*

<img src="bilder/firmware/vielfalt.png" width="100%">

### Drachen, Dinos und andere Verwandte

Seit Version 1.5.0 steckt in vielen Eiern noch jemand anderes: Feuer-, Eis-, Wasser-, Luft-, Erd- und Magiedrachen, Dinos, Vögel, Bären, Frettchen, Wasserschweine, Schnabeltiere und Insekten.

<img src="bilder/genpool/arten.png" width="100%">

- **Alles mischt sich.** Ein Drache und ein Bär haben zusammen ein Kind mit Flügeln und Fell. Dazu kommen Oberflächen wie Schuppen, Moos oder Perlmutt, Muster, Schattierungen und Farben. Gleiche gibt es praktisch nie.
- **Das Ei verrät es ein bisschen:** Es heißt dann zum Beispiel Drachenei, Urzeit-Ei oder Pelzei.
- **Manches überspringt eine Generation.** Hat dein Tafflyn einen Drachen als Großvater, kann erst das Enkelkind Flügel haben.
- **Kleidung, Uniformen und Gefühle** passen allen.
- **Dein jetziges Tafflyn bleibt, wie es ist.** Neue Arten kommen nur aus neuen Eiern.

*60 zufällig ausgewürfelte Tafflyns:*

<img src="bilder/genpool/wuerfel.png" width="100%">

> **Ehrlicher Stand:** am PC geprüft, auf echten Geräten noch nicht. Ein Gerät mit älterer Version zeigt solche Besucher als gewöhnliches Tafflyn.

### In 3D: in der App, auf den Geräten und auf der Basis

Ab Version 1.10.0 siehst du dein Tafflyn in der App als echten Körper mit Fell, Schuppen, Federn und Kleidung, am PC und auf dem Handy. Es ist dasselbe Tafflyn mit denselben Genen, Farben und Mustern. Ist dein Rechner oder Handy zu langsam, wird das Bild von selbst etwas weicher, damit es flüssig bleibt.

Ab Version 1.11.0 gilt das auch für das runde Gerät, das T-Deck und das T-Embed. Nach dem Einschalten siehst du dort erst kurz die gezeichnete Fassung, bis der Körper fertig gerechnet ist. Auf allen anderen Boards bleiben die Tafflyns gezeichnet. Stürzt das Gerät zweimal ab, zeigt es von selbst wieder die gezeichnete Fassung, bis du es ganz ausschaltest.

Ab Version 1.22.0 sind die Tafflyns auf diesen drei Geräten **so scharf wie das Display**, mit klaren Mustern, Schuppen und Fell. Vorher wurden sie kleiner gerechnet und vergrößert, am runden Gerät nur halb so groß. Schafft ein Gerät das nicht schnell genug, rechnet es von selbst etwas gröber.

<img src="bilder/geraete/schaerfer-rund.jpg" width="100%">

<img src="bilder/geraete/schaerfer-t-deck.jpg" width="100%">

*Ausschnitte vom runden Gerät und vom T-Deck, vergrößert. Am PC aufgenommen, auf echten Geräten noch nicht geprüft.*

Ab Version 1.18.0 sind auch die **Eier** räumlich, überall dort, wo die Tafflyns es sind, in TafflynOS ab 0.5.48. Die Schale zeigt, was darin steckt: Schuppen, Fell, Kristall oder Glut. Das Ei wendet sich langsam hin und her, so siehst du mehr vom Muster. Kurz vor dem Schlupf bekommt es Risse, erst einen, dann mehr, und zuletzt leuchtet es golden heraus.

Ab Version 1.16.0 sind auf diesen drei Geräten auch die kleinen Ansichten räumlich und bewegt: Freunde-Radar, Freundesliste, Sammelkarten, Karte, Tagebuch und Menü. Alle Wesen haben weichere Kanten. Fasst du das Gerät eine halbe Minute nicht an, stehen die Kleinen auf ruhigen Seiten fast still, das spart Akku. Sind sehr viele Freunde da, bleiben einige gezeichnet, je nach freiem Speicher.

<img src="bilder/firmware/klein-3d.png" width="100%">

*Oben das runde Gerät, unten T-Deck und T-Embed. Am PC aufgenommen, auf echten Geräten noch nicht geprüft.*

Ab TafflynOS 0.5.36 und Tafflyns 1.15.0 sind auch die Tafflyns im Browser räumlich: auf der Startseite, im Stammbaum, im Glossar und bei der Post von TafflynOS und auf allen Seiten von TafflynOS Mini. Gerechnet wird in deinem Browser, die Basis hat damit keine Arbeit. Ist dein Handy langsam, wird das Bild etwas weicher. Im Kino bleiben die Umrisse vor der Leinwand gezeichnet.

![Startseite von TafflynOS mit räumlichen Tafflyns](bilder/tafflynos/basis.png)

> Im Browser am PC geprüft, auf echten Geräten und Handys noch nicht.

<img src="bilder/app/wesen-3d.jpg" width="100%">
<img src="bilder/app/app-3d.jpg" width="100%">

### So sieht dein Tafflyn aus

<img src="bilder/firmware/aussehen_animation.gif" width="220" align="right">

Die Firmware zeichnet die Wesen weich und plastisch, damit sie auf dem schwarzen AMOLED leuchten:

- **Licht und Schatten:** Jedes Wesen hat einen Farbverlauf mit warmem Licht oben links und kühlem Schatten unten, einen Glanzpunkt (je gepflegter, desto stärker) und einen weichen Bauch.
- **Feine farbige Umrisse** statt dicker schwarzer Ränder. Muster bleiben im Körper und laufen sauber über den Rand.
- **Große, glänzende Augen** mit farbiger Iris oder als dunkle Knopfaugen (das entscheiden die Gene), zwei Lichtpunkte, Wimpernbogen. Babys haben die größten Augen.
- **Mimik:** Freude zeigt lachende Augen und offenen Mund mit Zunge, Traurigkeit hochgezogene Brauen und eine Träne, Müdigkeit schwere Lider. Dazu rosa Wangen.
- **Lebendig im Ruhezustand:** atmen, blinzeln, Fühler und Ohren wippen, der Schweif wedelt, Leuchtpunkte pulsieren. Beim Hüpfen und Tanzen winkt es mit den Ärmchen, der Schatten wird kleiner, wenn es abhebt.
- **Blinzeln und Licht:** Das Lid geht weich zu und wieder auf, auf allen Geräten, in der App und auf der Basis gleich. Machst du unter **Pflegen** das **Licht aus**, wird das Bild dunkel, auch auf dem Display der Basis. **Licht an** macht es wieder normal hell.

  ![Oben blinzelt ein Tafflyn, darunter drei Displays mit Licht an und Licht aus](bilder/geraete/blinzeln-und-licht.png)

- **Farben:** Die Gene wählen weiter frei den Farbton, aber Sättigung und Helligkeit bleiben in einem freundlichen Bereich, damit kein Wesen schmutzig oder matschig wirkt.

Es gibt 10 Muster, 12 Anhänge und viele stufenlose Gene.

<br clear="right">

*Gefühle: zufrieden, froh, traurig, müde:*

<img src="bilder/firmware/aussehen_mimik.png" width="100%">

**Passenden Aufsatz drucken:** Unter **Status** steht der **Aufsatz-Code** (5 Zeichen, z. B. `6B781`). Für jede der 12 Grundformen liegt ein Beispiel im [Ordner „aufsaetze“](../druck/gehaeuse/aufsaetze), nimm das ähnlichste. Jede Datei enthält beide Aufsätze (links und rechts) auf einer Platte. Stehend drucken, Zapfen nach unten, ohne Stützen, und oben in die zwei Buchsen stecken.

![Sechs Kapseln mit verschiedenen Aufsätzen: Hörner, Fühler, Ohren, Spiralen, Kristalle, Pilzkappe](bilder/gehaeuse/aufsaetze.jpg)

*Alle 12 Grundformen:*

<img src="bilder/gehaeuse/aufsaetze_galerie.png" width="100%">

<br clear="right">

## 8. Tagebuch (Gedächtnis)

<img src="bilder/firmware/tagebuch.png" width="260" align="right">

Was es erlebt hat, mit Uhrzeit und Gefühl (Farbe). Mit ★ markierte Erinnerungen sind besonders wichtig und werden nie vergessen. Unwichtiges verblasst mit der Zeit – genau wie bei uns.

Nachts „träumt“ es: Dann ordnet es seine Erinnerungen. Ausführlich, mit Gedanken, Träumen und allem Gelernten, liest du das im [Tagebuch der Basis](#das-tagebuch-lesen).

<br clear="right">

## 9. Wiedersehen, Sammelkarten und Statistik

<img src="bilder/screen_wiedersehen.png" width="260" align="right" title="Entwurf – dieser Bildschirm fehlt in der Firmware noch">

Trifft dein Tafflyn einen Bekannten wieder, erzählen sich beide, **was seit dem letzten Treffen passiert ist**: neue Wörter, neue Orte, Entwicklungen, andere Freunde. Danach siehst du die Zusammenfassung. Manchmal übernimmt dein Tafflyn dabei ein Wort, ein Lied oder einen Trick.

<br clear="right">

<img src="bilder/firmware/album.png" width="200"> <img src="bilder/firmware/statistik.png" width="200"> <img src="bilder/firmware/traum.png" width="200">

- Für jede neue Kreatur gibt es eine **Sammelkarte** (mit Seltenheit ★–★★★★★). Die Karte wächst mit, wenn sich der Freund weiterentwickelt.
- Im **Album** siehst du alle Karten, fehlende sind mit „?“ markiert. Karten bekommt man nur durch echte Begegnungen.
- Die **Statistik** zeigt Begegnungen pro Tag, Freunde, getauschte Wörter und den engsten Freund.

### Nachwuchs und Familie

Zwei erwachsene Tafflyns, die sich sehr mögen und oft beieinander sind, legen irgendwann zusammen ein **Ei**. Das passiert selten und ganz von selbst, danach ist mindestens drei Wochen Pause. Das Kind hat Anlagen von beiden: Farbe, Muster, Hörner und Charakter.

- **Ein drittes Tafflyn passt auf das Ei auf.** Ist keins in der Nähe, tragen die Eltern es so lange bei sich.
- **Am Gerät** liegt es dort in der Ei-Auswahl, sobald du auf diesem Gerät ein **neues Ei** beginnst. Das Tafflyn, das dort wohnt, gibst du damit auf. Hol es vorher aufs Handy oder in die App.
- **In der Tafflyns-App am PC** geht es ohne Abschied: Unter **Welt**, **Familie** das Ei antippen und **Hier ausbrüten** wählen, oder oben **Ei legen**. Dort steht es an erster Stelle.
- Eltern erkennen ihr Kind, wenn sie es treffen, und merken sich seinen Namen.

![Stammbaum mit drei Generationen](bilder/familie/hell.png)

Der **Stammbaum** steht in der App am PC und auf dem Handy unter **Welt**, **Familie**. Ziehen verschiebt, zwei Finger oder das Mausrad vergrößern. Tippst du auf ein Tafflyn, siehst du, wo es wohnt und wer zu ihm gehört. Das Haus heißt: wohnt hier. Der Koffer: ausgezogen. Die Funkwellen: wohnt woanders, war aber schon zu Besuch. Das Fragezeichen: Hier hat es noch niemand getroffen.

Tafflyns aus der Ei-Auswahl beim ersten Start haben keine Eltern. Eier aus der Zeit vor 1.1.0 kennt der Stammbaum nicht. Auf dem Handy treffen sich die Tafflyns, die dort wohnen, und über [TafflynOS](#zu-besuch-auf-der-basis) auch die auf deinen Geräten.

> **Ehrlicher Stand:** am PC geprüft, auch mit gestörtem Funk und alten Spielständen. Zwischen echten Geräten ist noch kein Ei gelegt worden. Alle beteiligten Geräte brauchen mindestens 1.1.0.

## 10. Aufladen & Pflege des Geräts

- Laden über **USB-C** (5 V). Den Ladestand zeigt der T-Embed unten auf dem Startbildschirm, sonst siehst du ihn im Webinterface der Basis.
- Der T-Embed lädt bis 100 % (4,2 V, höchstens 512 mA) und hört dann von selbst auf. Ganz leer dauert das rund drei bis vier Stunden.
- **Akku fast leer?** Ab 5 % geht der Bildschirm an und zeigt zehn Sekunden lang die Warnung, dazu rotes Licht und ein kurzer Ton. Tippen oder eine Taste schließt sie. Sie kommt alle fünf Minuten wieder, bis das Ladekabel steckt. In der Nachtruhe oder mit abgeschaltetem Ton bleibt sie still. Unter 3 % speichert das Gerät alles und schaltet sich aus. TafflynOS und TafflynOS Mini zeigen es auf der Startseite.

  ![Akkuwarnung auf rundem Gerät, T-Deck und T-Embed](bilder/akkuwarnung.png)

- Akku ganz leer? Die Kreatur „schläft“ – nichts geht verloren (Gedächtnis auf SD-Karte und im Flash).
- SD-Karte nicht im Betrieb entfernen.

### Helligkeit, Lautstärke und Mikrofontest

<img src="bilder/firmware/einstellungen.png" width="220" align="right"> <img src="bilder/firmware/mikrofontest.png" width="220" align="right">

| Gerät | Dorthin kommst du über |
|---|---|
| Rundes Gerät | Pflegen → **Einstellen** |
| T-Embed, T-Deck | Menü → **Einstellungen** |
| Basis | Webinterface → **System → Ton** und **Anzeige und Licht** ([Kapitel 18](#18-webinterface-der-basis)), am bekannten Tafflyn unter Basis → Einstellungen oder per USB in der Tafflyns-App unter **HomeStation** |
| Tafflyn aus der Ferne | Webinterface → Tafflyn oben auswählen → **Einstellungen** |
| Handy | Tafflyns-App → **Einstellungen → Ton und Mikrofon** |

**Auf rundem Gerät, T-Deck und T-Embed** sind die Einstellungen ab Version 1.24.0 in vier Gruppen geordnet: **Anzeige**, **Ton**, **Uhr** und **Gerät**.

- **Rundes Gerät und T-Deck:** Tipp auf eines der vier großen Felder. Dahinter stellst du mit **−** und **+** und mit Schaltern direkt um. Am T-Deck kannst du den Balken auch ziehen, am runden Gerät öffnet ein Tipp auf die Zahl den großen Ring. Zurück geht es mit einem Tipp auf die Überschrift oder mit Wischen nach rechts.
- **T-Embed:** Alles steht auf einer kleinen Seite, und das Rad läuft durch alle Gruppen. OK schaltet einen Schalter sofort um. Bei einem Wert drückst du OK, drehst und drückst noch einmal.

![Einstellungen am runden Gerät](bilder/geraete/einstellungen-rundes-geraet.png)
![Einstellungen am T-Deck](bilder/geraete/einstellungen-t-deck.png)
![Einstellungen am T-Embed](bilder/geraete/einstellungen-t-embed.png)

**Startwerte ab Version 1.27.0:** Helligkeit 30 %, Lautstärke 30 %, LED-Licht 15 %. Beim Funk hört dein Tafflyn 6 Sekunden je Minute zu und meldet sich dabei alle 30 Sekunden mit „Ich bin da“. Sie gelten für neue und zurückgesetzte Geräte. Hat dein Gerät schon Einstellungen gespeichert, bleiben sie, wie sie sind.

**Entwickler (ab Version 1.27.0):** Unter **Gerät → Entwickler** liegen zwei Dinge nur für Entwickler, beide hinter dem **DEV-PIN** mit sieben Zeichen:

- **Bedürfnisse:** wie schnell Hunger, Müdigkeit und Langeweile kommen, von 0,5-fach bis 24-fach.
- **Nächste Stufe:** Dein Tafflyn wächst sofort eine Stufe weiter, zum Beispiel vom Kind zum Teen. Danach geht es im normalen Tempo weiter. Vorher fragt das Gerät einmal nach, denn zurück geht es nicht.

Den PIN tippst du am runden Gerät und am T-Deck an, am T-Deck geht auch die Tastatur. Am T-Embed wählst du die Zeichen mit dem Rad und OK. Verlässt du die Einstellungen, ist alles wieder gesperrt.

![Startwerte, DEV-PIN und Sprung am runden Gerät](bilder/geraete/entwickler-rundes-geraet.png)
![Startwerte, DEV-PIN und Sprung am T-Deck](bilder/geraete/entwickler-t-deck.png)
![Startwerte, DEV-PIN und Sprung am T-Embed](bilder/geraete/entwickler-t-embed.png)

- **Jede Änderung wirkt sofort** und ist kurz nach dem Loslassen gespeichert. Du musst nichts bestätigen, und sie bleibt auch nach dem Ausschalten.
- **Lautstärke:** Danach sagt dein Tafflyn „Hallo“, damit du hörst, wie laut das ist. Die Display-Basis spielt einen Klang.
- **Mikrofontest:** Sprich drei Sekunden. Dein Tafflyn zeigt, wie laut es dich hört, spielt es dir vor und sagt, ob das reicht. Die Aufnahme wird danach sofort gelöscht. Der Test geht auch, wenn **Zuhören** aus ist.
- **LED-Licht** (an der Basis **LED-Helligkeit**): für das Statuslicht. 0 % heißt aus. Beim Verstellen leuchtet es kurz zur Probe.
- **LED-Animationen** (nur am T-Embed, ab 1.36.0): was der Ring beim Laden, bei Updates, beim Abgleich und beim Umzug zeigt, siehe [LED-Animationen](#led-animationen).
- Du siehst nur, was dein Gerät wirklich hat. Dem runden Gerät fehlt zum Beispiel die LED.

> Am PC geprüft. Auf echten Geräten sind Mikrofontest, LED-Licht und die neuen Gruppen noch nicht ausprobiert.

<br clear="right">

## 11. Die Basis und Updates am Tafflyn

<img src="bilder/firmware/basis.png" width="220" align="right"> <img src="bilder/firmware/menu_basis.png" width="220" align="right">

Ist eine Basis in Reichweite, erscheint sie im Menü. Das gilt für das runde Gerät, das T-Embed und das T-Deck.

**Bekannt machen (einmal):** Menü → Basis → **Bekannt machen**. Tafflyn und Basis zeigen dieselbe vierstellige Zahl. Ist sie gleich, sagst du auf beiden Seiten Ja: am Tafflyn und im Webinterface oder in der App (oder mit einem kurzen Druck auf BOOT an der Basis). So kann kein fremdes Gerät dazwischenfunken.

**Einstellungen der Basis:** Danach kannst du sie direkt am Tafflyn ändern, aber nur solange die Basis in Reichweite ist. Welche es gibt, sagt die Basis selbst. Bei der Display-Basis sind auch Lautstärke, Bildschirm und LED dabei.

<br clear="right">

<img src="bilder/firmware/basis_zahl.png" width="180"> <img src="bilder/firmware/basis_einstellungen.png" width="180"> <img src="bilder/firmware/update_da.png" width="180"> <img src="bilder/firmware/update_laedt.png" width="180">

**Update! Neue Firmware ist ein Geschenk:** Die Basis sieht jede volle Stunde nach, ob es eine neue Version gibt, und bringt sie den bekannten Tafflyns mit. Dein Tafflyn freut sich, hüpft und zeigt groß **Update** mit der neuen Version. Nachts und im Schlaf wartet es damit. Eingespielt wird nichts, bevor du zustimmst.

1. Mit **Jetzt** oder **Los!** auspacken. Mit **Später** bleibt der gelbe Punkt stehen, das Update wartet dann im Menü.
2. Bleib ein paar Minuten bei der Basis. Der Bildschirm zeigt, wie weit es ist, abbrechen kannst du jederzeit.
3. Danach prüft dein Tafflyn die Datei, speichert und startet neu. Gedächtnis und Charakter bleiben erhalten.

Der Akku braucht mindestens 50 %, sonst häng es ans Ladekabel. Geht unterwegs etwas schief, bleibt die alte Firmware. Startet die neue nicht richtig, kehrt das Gerät zur alten zurück. Während des Ladens fährt dein Tafflyn nicht.

Auch die Basis kehrt zur alten Version zurück, wenn die neue in den ersten Minuten neu startet oder kein WLAN findet. Ab Version 1.10.1 steht unter **Updates** der Grund dabei, zum Beispiel „zu wenig Strom“. Dann hilft ein anderes Kabel oder ein Netzteil.

> Mit zwei Basen erprobt, für die es inzwischen keine neue Firmware mehr gibt: Beide fanden die neue Version selbst. Die Tafflyns hatten sie nach ein bis zwei Minuten. Mit den anderen Basen steht das noch aus.

### Sicherungen und Zurückholen

Geht ein Gerät kaputt, ist dein Tafflyn nicht weg. Die Basis sichert jedes Tafflyn, das mit ihr bekannt ist, von selbst: alle paar Stunden, am Ladekabel stündlich und immer gleich vor einem Update. Nach dem Einschalten zeigt es kurz, wann das zuletzt war.

![Zurückholen am neuen Gerät](bilder/firmware/zurueckholen.png)

**Zurückholen:** Schalte das neue oder leere Gerät in der Nähe der Basis ein. Solange kein Ei ausgesucht ist, sieht es ein paar Sekunden nach, ob dort Sicherungen liegen. Das kannst du überspringen, ohne Basis geht es von selbst weiter.

1. **Ja** antippen. Kennt die Basis das Gerät noch nicht, vergleichst du wie beim Bekanntmachen die vierstellige Zahl.
2. Tafflyn aussuchen und **Zurückholen** bestätigen.
3. Bleib bei der Basis, bis es fertig ist. Danach startet das Gerät neu, und dein Tafflyn ist mit dem Stand der letzten Sicherung wieder da.

Hol es nur zurück, wenn das alte Gerät wirklich defekt oder verloren ist. Taucht das alte wieder auf, fragt es bei der Basis nach und lässt dich wählen, welches bleibt. Ein bewohntes Gerät wird nie überschrieben.

Im Webinterface unter **System → Tafflyns** und in der Tafflyns-App auf der Seite **HomeStation** zeigt die Karte **Sicherungen**, was auf der Basis liegt. Dort kannst du sofort sichern oder eine Sicherung löschen.

![Sicherungen im Webinterface](bilder/webinterface/sicherungen.png)

Tafflyn und Basis brauchen beide die neue Firmware. Die Basis bekommt sie beim ersten Mal per USB ([Tafflyns Flasher](flasher.md), **Aktualisieren, Spielstand behalten**), danach aktualisiert sie sich selbst. Nimm dafür die neueste Fassung: Sie behält dabei die Einstellungen, weil die Firmware den Speicher der Basis neu aufteilt.

> Am PC mit gestörtem Funk und Stromausfall an jeder Stelle geprüft. Das Sichern läuft auch zwischen echten Geräten, das Zurückholen ist dort noch nicht erprobt.

## 12. Gehäuse öffnen

Das gilt für das gedruckte Gehäuse des runden Geräts. Nur mit dem gedruckten Werkzeug: Gabel in die 2 Schlitze der Standfläche drücken, Rückschale unten abziehen, oben aushängen. Details in der [Bauanleitung](bauanleitung.md).

## 13. Problemlösung

| Problem | Lösung |
|---|---|
| Reagiert nicht | Eine Sekunde PWR oder Zurück halten und **Neustart** wählen. Tut sich nichts: RESET am Board drücken oder USB ab- und wieder anstecken |
| Versteht Wörter schlecht | Leiser Raum, Wort erneut 3× beibringen, „Hä?“ mit Antippen bestätigen |
| Findet keine Freunde | Gleiches Gruppen-Passwort in den Einstellungen? Näher zusammen? Den Kanal finden sie von selbst, das kann ein paar Minuten dauern |
| Akku hält kurz | Helligkeit runter, Nachtmodus an |
| Gerät defekt oder verloren | Tafflyn auf einem anderen Gerät [zurückholen](#sicherungen-und-zurückholen) |
| Umzug aufs Handy klappt nicht | Siehe [Kapitel 20](#20-umziehen-mit-dem-handy) |
| Anfrage eines Tafflyns erscheint nicht in TafflynOS | TafflynOS spricht nur mit einer Funkbrücke. Läuft noch eine zweite, zieh sie ab, warte vier Minuten und starte die Anfrage am Tafflyn neu. Sie steht dann etwa zwei Minuten auf der Seite **Basis** |
| Funkbrücke startet immer wieder neu | Ihr fehlt beim Einschalten des Funks Strom. Sie sendet dann von selbst schwächer. Hilft das nicht: kurzes USB-Kabel, direkt am PC statt am Hub, oder ein Netzteil mit 5 V und mindestens 1 A. Nach dem Umstecken sendet sie wieder mit voller Leistung |
| Die Mini-Basis läuft, ist aber im WLAN nicht zu finden | Meist reicht der Strom beim Einschalten nicht: anderes Netzteil oder kürzeres Kabel nehmen. Ab Version 1.17.1 versucht sie es nach zehn Minuten von selbst noch einmal |
| „Ich kann nicht speichern“ | Nicht ausschalten. Erst eine Sicherung machen: an der Basis ([Sicherungen](#sicherungen-und-zurückholen)) oder am PC. Danach neu starten |

### Wenn der Speicher beschädigt ist

![Meldungen zum Speicher](bilder/firmware/speicher.png)

Dein Tafflyn liegt zweimal im Gerät, an getrennten Stellen. Die zweite Kopie wird alle 30 Minuten erneuert, dazu bei einem neuen Namen und vor dem Ausschalten. Fällt der Strom genau beim Speichern aus, holt das Gerät es beim nächsten Start von selbst zurück und sagt dir Bescheid. Höchstens die letzte halbe Stunde fehlt dann.

Lassen sich beide Kopien nicht lesen, legt das Gerät kein neues Ei hin. Es meldet, dass der Speicher nicht lesbar ist, und ändert nichts daran. Du kannst:

1. **Neu starten**, manchmal hilft das schon.
2. Den Speicher am PC sichern ([Tafflyns Flasher](flasher.md), **Sicherung machen**). Alte Stände lassen sich daraus oft noch retten.
3. Erst danach den Speicher **löschen** und dein Tafflyn von der Basis [zurückholen](#sicherungen-und-zurückholen) oder ein neues Ei aussuchen.

## 14. Tafflyns-App: ausprobieren ohne Hardware

![Tafflyns App: dein Zuhause für alle Tafflyns](bilder/marke/app.png)

Bis zur Testreihe vor 1.1.0 hieß sie Companion-App.

In der Tafflyns-App leben Tafflyns auf deinem PC, mit **derselben Firmware** wie auf den Geräten. Du brauchst also kein Gerät, um anzufangen. Download: im neuesten [Release](https://github.com/dhartmann1979/Tafflyns/releases). Am PC gibt es sie für Linux, Windows und macOS. Die Fassungen für Windows und macOS sind noch auf keinem echten Rechner erprobt. Beide Systeme warnen beim ersten Start, weil die App kein gekauftes Zertifikat hat: unter Windows auf „Weitere Informationen“ und „Trotzdem ausführen“ klicken, am Mac unter „Systemeinstellungen → Datenschutz & Sicherheit“ auf „Dennoch öffnen“. Die Tafflyns-App fürs **Android-Handy** nimmt Tafflyns auf, die bei dir einziehen: [Kapitel 20](#20-umziehen-mit-dem-handy).

Die Wesen gehören zur Gattung der **Tafflyns**. Die App trägt immer die Farbe des Tafflyns, das du gerade ausgewählt hast. Oben zeigt ein kleines Gesicht, wer schläft, wem es gut geht und wem etwas fehlt. Am Handy ist **Ei legen** der Knopf mit dem Ei.

![Tafflyns-App: Zustand](bilder/app/zustand.png)

**So geht's:**

1. App starten. Ein neues Tafflyn beginnt mit der **Ei-Auswahl** auf dem runden Display: links oder rechts tippen zum Blättern, das Ei in der Mitte **lange drücken** (Maus gedrückt halten).
2. Bedienen wie am Gerät: Maus oder Finger auf dem Display, **PWR** am Rand (kurz = Bildschirm an/aus, lang = speichern und Power-Menü; „Ausschalten“ macht in der App nur den Bildschirm dunkel).
3. Unter dem Gerät: **Ladekabel** anstecken, **bewegen** (Schütteln, Hochheben, Herumtragen …) und **sprechen** (Knopf halten, oder ein Wort „Vorsprechen“ lassen).
4. Oben: Tafflyn auswählen. Ein Klick auf die **Uhr** öffnet den **Zeitraffer** bis 1 Stunde pro Sekunde und das **Vorspulen** um 1 h, 1 Tag oder 1 Woche. Das Menü mit den drei Punkten überträgt Tafflyns auf ein Gerät, speichert, lädt und entfernt sie.
5. **Ei legen** bringt weitere Tafflyns dazu. In derselben Wohnung treffen sie sich per Funk, tauschen Erlebnisse und Wörter und bekommen Sammelkarten.

| | |
|---|---|
| ![Ei-Auswahl](bilder/app/ei-auswahl.png) **Erster Start:** Ei am Display aussuchen | ![Ei legen](bilder/app/ei-legen.png) **Ei legen:** weitere Tafflyns |

### Die Seiten

![Beim ersten Start: App-Modus oder Basis-Modus](bilder/app/erster-start.png)

Beim ersten Start fragt die App, womit du anfangen möchtest. Wechseln kannst du jederzeit oben auf jeder Seite, verloren geht dabei nichts:

- **App-Modus:** Dein Tafflyn lebt in der App oder auf einem Gerät am USB-Kabel.
- **Basis-Modus:** Die App sucht deine Basis im Heimnetz und zeigt alle ihre Seiten, ob Raspberry Pi mit TafflynOS oder ESP32 mit TafflynOS Mini. [Mehr dazu](#der-basis-modus). Eine Basis mit ESP32 am USB-Kabel richtest du unter **Einstellungen → HomeStation** ein.

Links steht das Menü, auf dem Handy unten. Die Seiten eines Bereichs wählst du oben als Reiter: **Pflege** (Zustand, Charakter) · **Lernen** (Lernkurve, Köpfchen, Üben, Tagebuch) · **Freizeit** (Spielen, Stil, Hobbys) · **Welt** (Menschen, Freunde, Familie, Entdeckungen, Lebensraum) · **Draußen** (Tafflyns Welt, Himmel, Zeitung, Radio). Lange Seiten sind in Abschnitte geteilt, damit du kaum blättern musst. Am Handy blätterst du auch mit einem Wisch zur Seite durch die Reiter.

**Alles Übrige steht unter Einstellungen in einer Liste.** Oben suchst du, zum Beispiel nach „Hunger“ oder „Kanal“. Unter jedem Punkt steht klein, was gerade gilt, und ein farbiger Punkt zeigt, wo etwas auf dich wartet, zum Beispiel ein Update.

| Gruppe | Was dort ist |
|---|---|
| **Name deines Tafflyns** | Schlaf. Am PC auch Ton und Mikrofon, Bildschirm, Funk, Entwicklungstempo und Bedürfnis-Tempo zum Ausprobieren, Übertragen und Zurücksetzen. Bei mehreren Tafflyns wählst du daneben, um wessen Einstellungen es geht |
| **App** | Aussehen, mit oder ohne Basis, Ort und Internet, Updates, Über die App. Am PC auch Im Hintergrund, Bildschirmschoner, Bewegter Hintergrund und Berechtigungen, am Handy Ton und Mikrofon sowie Bescheid sagen und Besuch |
| **Geräte und Technik** | Umziehen, Protokoll. Am PC auch HomeStation, am Handy die Uhr |

| | |
|---|---|
| ![Zustand, hell](bilder/app/zustand-hell.png) **Zustand:** wie es ihm geht, was es jetzt braucht, Pflege-Knöpfe, Bedürfnisse, Gefühl, Persönlichkeit und wohin es sich entwickelt. Voller Balken = gut versorgt. | ![Lernen](bilder/app/lernen.png) **Üben:** Künste rufen und innerhalb von 12 Sekunden belohnen, Wörter beibringen, Sätze sagen. |
| ![Lernkurve](bilder/app/lernkurve-hell.png) **Lernkurve:** wie es Tag für Tag klüger wird ([Kapitel 18](#die-lernkurve)). | ![Köpfchen](bilder/app/koepfchen.png) **Köpfchen:** was es gelernt hat und womit es das verknüpft ([Kapitel 16](#wie-viel-köpfchen-hat-mein-tafflyn)). |
| ![Lebensraum](bilder/app/karte.png) **Lebensraum:** Zimmer anklicken oder Tafflyn ziehen, um es dorthin zu tragen. Zeigt, wer wen hört und welche Orte es kennt. | ![Freunde](bilder/app/freunde.png) **Freunde:** Artgenossen, Bindung, Sammelkarten. Hören sich zwei nicht, steht der Grund dabei. |
| ![Spielen](bilder/app/spielen.png) **Spielen:** Partien gegen dein Tafflyn ([Kapitel 16](#spiel-gegen-dein-tafflyn)). | ![Vier in Reihe](bilder/app/spielen-vier.png) **Vier in Reihe:** eins von vier Spielen. Mit jeder Partie wird es besser. |
| ![Stil](bilder/app/stil.png) **Stil:** Haare, Kleidung, Schmuck und Make-up vorschlagen ([Kapitel 16](#stylen-haare-kleidung-und-make-up)). | ![Hobbys](bilder/app/hobbys.png) **Hobbys:** Können, Werke, Schätze und Wissen ([Kapitel 16](#hobbys-schätze-und-wissen)). |
| ![Einstellungen](bilder/app/einstellungen.png) **Einstellungen:** alles in einer Liste mit Suche, Änderungen wirken sofort. Geänderte Werte sind markiert und einzeln zurücksetzbar. | ![Protokoll](bilder/app/protokoll.png) **Protokoll:** alles, was passiert, mit Suche und Filter, als Textdatei speicherbar. |
| ![Tagebuch](bilder/app/tagebuch.png) **Tagebuch:** jeder Tag als Forschungsprotokoll, siehe [Das Tagebuch lesen](#das-tagebuch-lesen). | ![HomeStation](bilder/app/station.png) **HomeStation:** die Basis mit ESP32 am USB-Kabel, zu finden in den **Einstellungen**. Werte lesen und senden, sichern. |
| ![Zeitraffer](bilder/app/zeit.png) **Zeit:** Zeitraffer und Vorspulen öffnen sich mit einem Klick auf die Uhr. | ![Familie](bilder/familie/dunkel.png) **Familie:** der Stammbaum mit Eltern, Geschwistern und Kindern ([Kapitel 9](#nachwuchs-und-familie)). |

<img src="bilder/app/zustand-handy.png" width="240"> <img src="bilder/app/station-handy.png" width="240"> <img src="bilder/app/spielen-tictactoe-handy.png" width="240">

### Draußen: Tafflyns Welt, Himmel, Zeitung und Radio

Ab Tafflyns 1.18.0 geht das alles auch ohne Basis, am PC wie am Handy.

![Tafflyns Welt in der App](bilder/app/draussen-welt.png)

- **Tafflyns Welt:** Deine Tafflyns laufen dort herum, sobald sie geschlüpft sind. Tipp auf ein Haus oder ein Schild, um hinzugehen, und auf ein Tafflyn, um ihm zu folgen. Der Kompass unten links zeigt die Himmelsrichtung, antippen dreht nach Norden. Über den Knopf oben rechts probierst du Uhrzeit, Wetter und Feste aus. Wetter, Zeitung und Landschaft wie bei dir zu Hause gibt es, sobald du der App das Internet erlaubst. **Landschaft holen** lädt sie einmal, danach bleibt sie auf deinem Gerät.
- **Himmel:** wo Sonne, Mond und Planeten gerade stehen, dazu Wetter und die Flugzeuge im Umkreis von 50 km.
- **Zeitung:** amtliche Warnungen, Wetter und Schlagzeilen deiner Zeitungen. Schlagzeilen, die nichts für Kinder sind, bleiben weg. Ein Klick öffnet den Artikel bei der Zeitung. Das ersetzt keine Warn-App.
- **Radio:** Sender suchen, in deiner Nähe finden und bis zu acht merken. Am Handy spielt es bei dunklem Bildschirm weiter, ausschalten kannst du es auch in der Benachrichtigung.

| | |
|---|---|
| ![Himmel](bilder/app/draussen-himmel.png) **Himmel** mit Sonnenbahn, Mond, Planeten und Flugzeugen | ![Flugzeuge](bilder/app/draussen-flugzeuge.png) **Flugzeuge** auf dem Radar und als Liste |
| ![Zeitung](bilder/app/draussen-zeitung.png) **Zeitung** mit Warnung und Schlagzeilen | ![Radio](bilder/app/draussen-radio.png) **Radio** mit gemerkten Sendern |

<img src="bilder/handy/welt.png" width="240" alt="Tafflyns Welt am Handy"> <img src="bilder/handy/himmel.png" width="240" alt="Himmel am Handy"> <img src="bilder/handy/radio.png" width="240" alt="Radio am Handy">

**Das Internet ist ab Werk aus.** Einschalten kannst du es unter **Einstellungen → Ort und Internet**:

1. **Internet für Wetter, Himmel, Zeitung und Radio** einschalten.
2. Stadt oder Dorf eintippen, **Suchen** drücken und den richtigen Ort wählen.
3. Wer mag, trägt darunter die Adresse einer Zeitung oder des Rathauses ein. Wer keine Zeitung will, schaltet sie dort aus.

![Ort und Internet](bilder/app/draussen-internet.png)

Die Dienste sehen die Internetadresse deines Anschlusses und deinen Ort auf etwa zehn Kilometer genau, mehr nicht. Bei der Ortssuche geht der eingetippte Name an photon.komoot.io. Es fragen: Bright Sky (Deutscher Wetterdienst), der Warndienst des Bundes, adsb.fi, radio-browser.info, für Nordlichter und Satelliten NOAA und CelesTrak, für die Landschaft OpenFreeMap und Amazon.

**Weiter nur mit Basis:** Musik von der NAS, Kino, Lautsprecher im Netz, Funkland und Post. Sie brauchen Geräte oder einen Rechner, der immer läuft. Die App zeigt sie im [Basis-Modus](#der-basis-modus).

### Ausbrüten und Großziehen

Unter dem runden Display steht **Ausbrüten**, solange dein Tafflyn im Ei ist, danach **Großziehen**. Der Knopf blendet alles andere aus. Zu sehen sind nur noch das Display und die Werte: hochkant darunter, im Querformat rechts daneben.

![Ausbrüten und Großziehen am PC](bilder/app/kapsel.png)

- **Das Display** bedienst du wie am Gerät: tippen, streicheln, wischen, lange drücken.
- **Der Weg** zeigt, wie weit es vom Ei bis zur letzten Stufe ist.
- **Der Rat** sagt, was es gerade braucht, mit dem passenden Knopf dazu, etwa **Ei wärmen**.
- **Die Werte:** beim Ei die Wärme, danach Bedürfnisse, Gesundheit und wie selbstständig es schon ist. Darunter steht, was es als Nächstes allein kann, wenn der Platz reicht.

Zurück geht es mit dem Kreuz, am PC auch mit **Esc**, am Handy mit der Zurück-Geste.

![Großziehen auf dem Handy, hochkant und quer](bilder/handy/kapsel.png)

### Zu Besuch auf der Basis

Steht im selben Heimnetz ein Raspberry Pi mit TafflynOS, findet ihn die App von selbst. Oben am **Basis-Modus** steht dann **gefunden, zu Besuch**. Deine Tafflyns aus der App sind auf der Basis zu sehen und treffen über die Funkbrücke die Tafflyns auf den Geräten. Anmelden musst du dafür nichts. Zu Besuch sind sie in beiden Modi, auch dort leben sie weiter.

Bewohner der Basis werden sie, wenn sie ausgewachsen sind und du sie ziehen lässt, siehe [Ausziehen in Tafflyns Welt](#ausziehen-in-tafflyns-welt).

**Von der Basis aus bedienen:** Tipp auf der Startseite der Basis auf das runde Display eines Tafflyns aus der App. Dann füttern, spielen, erziehen, pflegen und die Werte ansehen wie bei einem Tafflyn auf einem Gerät. Die Antwort kommt nach etwa einer Sekunde, und was du tust, passiert in der App. Das geht mit TafflynOS ab 0.5.29 und der Tafflyns-App ab 1.11.0, solange das Tafflyn zu Besuch ist. Name, Einstellungen, Sicherungen und Updates bleiben in der App.

![Ein Tafflyn aus der App, bedient auf der Startseite der Basis](bilder/tafflynos/app-tafflyn.png)

Im Heimnetz weist sich die Basis gegenüber der App nicht aus. Darum lässt die App nur diese Handgriffe zu und erzählt der Basis nicht, welche Menschen dein Tafflyn kennt.

- **Am PC** gilt das, solange die App läuft, auch mit geschlossenem Fenster. Im Zeitraffer funken sie nicht mit.
- **Am Handy** gilt das bei offener App. Mit **Einstellungen → Bescheid sagen und Besuch → Immer zu Besuch** bleiben sie auch bei geschlossener App dort. Das braucht mehr Akku und ist ab Werk aus. Android zeigt solange eine Mitteilung.

### Der Basis-Modus

![Übersicht der Basis und Tafflyns Welt im Basis-Modus](bilder/app/basis-modus.png)

Oben bleibt der Umschalter **App-Modus | Basis-Modus**, darunter füllen die Seiten deiner Basis das Fenster. Es sind dieselben wie im Browser, mit allem, was die Basis kann.

1. Tippe oben auf **Basis-Modus**. Die App sucht im Heimnetz nach TafflynOS und nach Basen mit ESP32 zugleich und zeigt nur, was sie findet.
2. Ist nur eine Basis da, geht es gleich dort hinein. Sind es mehrere, tippst du auf die gewünschte. Am PC öffnet eine Basis mit ESP32 ein eigenes Fenster, auf einen Klick und nie von selbst.
3. Gib beim ersten Mal das Passwort der Basis ein. Die App merkt sich danach nur ihren eigenen Zugang, nicht das Passwort.
4. Der Knopf neben dem Umschalter öffnet die Einstellungen der App. Noch einmal tippen führt zurück zur Basis.

![Gefundene Basen im Basis-Modus](bilder/app/basen.png)

- **Andere Basis:** In den Einstellungen der App steht unter **Mit oder ohne Basis** die Karte **Deine Basis**. **Andere Basis** führt zurück zur Liste und sucht neu.
- **Eine Basis fehlt in der Liste?** Hat sie Strom, und ist sie im selben WLAN? Sonst hilft **Adresse eintragen**, zum Beispiel `192.168.178.40`. Sie steht in deinem Router und bei einer Basis mit ESP32 auch unter **HomeStation**. Was du einträgst, findet die App künftig mit.
- **Noch keine Basis?** [Kapitel 22](#22-tafflynos-die-basis-auf-dem-raspberry-pi) führt dich von der leeren SD-Karte bis zur fertigen Basis.
- **Bleibt das Bild am PC leer,** bietet die App nach ein paar Sekunden **Eigenes Fenster öffnen** an.

> **Ehrlicher Stand:** Mit einer nachgestellten Basis unter Linux geprüft, noch nicht mit echtem Raspberry Pi, echtem Handy, Windows oder macOS.

### Einstellungen, Ton und Dateien

**Einstellungen:** Zeitzone, Nachtruhe, Helligkeit, Bildschirm-aus-Zeit, Ton, Lautstärke, Mikrofontest, Funk an/aus, Gruppen-Passwort (nur Tafflyns mit gleichem Passwort verstehen sich), Funkkanal, Funkfenster und nur in der PC-App das Entwicklungstempo (24 = ein Tag dauert eine Stunde). Auf Geräten wachsen Tafflyns immer in Echtzeit. **einstellungen.bin** ist genau die Datei, die das Gerät beim Start liest.

**Bedürfnis-Tempo:** wie schnell Hunger, Müdigkeit und Langeweile kommen, für jedes Tafflyn von 0,1-fach bis 24-fach. Normal ist 1. Bei 24-fach hat es nach einer halben bis ganzen Stunde wieder Hunger. Damit ihm das nicht schadet, gilt ab mehr als 3-fach: Im Schlaf vergeht alles höchstens so schnell wie bei 3-fach, es ruht sich schneller aus, wird vom Warten nicht krank und meldet sich im Hintergrund nicht mit Hunger. Wie schnell es wächst, ändert sich nicht. Geräte brauchen dafür Version 1.4.0, ältere bleiben bei höchstens 10-fach.

**DEV-PIN:** Das Bedürfnis-Tempo und **Nächste Stufe** sind ab Version 1.27.0 nur mit dem DEV-PIN zu ändern, am PC unter **Zum Ausprobieren**, am Handy unter **Schlaf**. Einmal eingegeben, gilt er, bis die App neu startet. Bei einem Gerät prüft das Tafflyn den PIN selbst, auch wenn der Auftrag aus dem Webinterface der Basis kommt. Aus einer Datei, beim Übertragen und mit **Alles auf Standard** ändert sich das Bedürfnis-Tempo ohne den PIN nicht. **Nächste Stufe** springt sofort zum Beispiel vom Kind zum Teen und stellt das Entwicklungstempo dabei wieder auf normal.

<img src="bilder/app/zum-ausprobieren.png" width="720" alt="Zum Ausprobieren in der Tafflyns-App, freigeschaltet mit dem DEV-PIN">

**Ton testen** und **Mikrofon testen** prüfen hier Lautsprecher und Mikrofon deines Computers.

<img src="bilder/app/mikrofontest.png" width="520" alt="Lautstärke und Mikrofontest in der Tafflyns-App">

**Dateien** (`.tafflyn`-Spielstände, Sicherungen, Einstellungen, Protokoll) legt die Desktop-App in deinen Ordner **Downloads** und zeigt den Pfad an. Vorhandene Dateien werden nicht überschrieben.

**Ist die App am PC ganz beendet, steht die Zeit still.** Dein Tafflyn wartet genau so, wie du es verlassen hast. Das Fenster zu schließen beendet sie noch nicht:

**Im Hintergrund:** Schließt du am PC das Fenster, leben deine Tafflyns weiter. Zurück kommst du über das Symbol in der Leiste neben der Uhr oder indem du die App noch einmal startest. Hat eines Hunger, ist es krank oder vermisst es dich, meldet es sich, höchstens alle drei Stunden und nie nachts. Unter **Einstellungen → Im Hintergrund** schaltest du beides ab, dort und im Menü des Symbols beendest du die App auch ganz. Dann steht die Zeit still. Manche Linux-Oberflächen zeigen solche Symbole nicht an, etwa GNOME ohne Erweiterung.

![Im Hintergrund](bilder/app/hintergrund.png)

**Bildschirmschoner:** Läuft die App in der Leiste und du bist eine Weile nicht am PC, spazieren deine Tafflyns über den Bildschirm. Unter **Einstellungen → Bildschirmschoner** wählst du **Aus**, 5, 10, 20 oder 30 Minuten, **Jetzt ansehen** zeigt ihn gleich. Jede Taste und jede Mausbewegung beendet ihn. Bei Filmen und Vorträgen bleibt er weg. Manche Linux-Oberflächen verraten der App nicht, wann du weg bist, dann sagt sie es dir dort.

![Der Bildschirmschoner](bilder/app/bildschirmschoner.jpg)

**Bewegter Hintergrund:** Tafflyns Welt kann hinter deinen Fenstern und Symbolen laufen, mit deinen Tafflyns, Tag und Nacht und langsamer Kamerafahrt. Eier sind dort noch nicht zu sehen.

![Tafflyns Welt auf dem Schreibtisch](bilder/app/bewegter-hintergrund.jpg)

- **Am PC** schaltest du ihn unter **Einstellungen → Bewegter Hintergrund** ein. **Sparsam**, **Normal** und **Flüssig** heißt 15, 30 oder 60 Bilder in der Sekunde. Verdeckt ein Fenster den ganzen Bildschirm, steht die Welt still und braucht fast keine Leistung. Zu sehen ist sie, solange die App läuft, auch als Symbol in der Leiste.
- **Mehrere Bildschirme:** Unter dem Schalter siehst du sie, wie sie bei dir stehen. Tippe an, wo die Welt laufen soll. Auf den anderen bleibt dein eigenes Bild. Ein neu angesteckter Bildschirm macht von selbst mit.
- **Einzeln oder erweitert:** Bei **Einzeln** zeigt jeder Bildschirm seine eigene Fahrt durch die Welt. Bei **Erweitert** läuft ein großes Bild über alle gewählten. Stehen sie auf deinem Tisch anders, als das System es weiß, zieh sie im Bild zurecht, sie rasten aneinander ein. **Anordnung vom System übernehmen** stellt es zurück. An deinen Bildschirmeinstellungen ändert das nichts. Erweitert gibt es unter Windows, GNOME und X11, noch nicht unter macOS und KDE Plasma. GNOME braucht dafür nach dem Update einmal Ab- und Anmelden.

  ![Bildschirme wählen und anordnen](bilder/app/hintergrund-bildschirme.png)

- **KDE Plasma:** Hier läuft der Hintergrund auch ohne die App weiter. Er braucht das Paket Qt WebEngine (`qt6-webengine`), fehlt es, sagt die App Bescheid. Beim Ausschalten kommt dein altes Bild zurück.
- **GNOME:** Die App richtet beim Einschalten eine kleine Erweiterung ein. Melde dich danach einmal ab und wieder an und öffne die App.
- **Andere Linux-Desktops:** Unter X11 geht es, dort kann die Welt aber über den Symbolen auf dem Schreibtisch liegen. Unter Wayland geht es nur mit KDE und GNOME.
- **Am Handy** öffnest du **Einstellungen → Aussehen** und tippst bei **Bewegter Hintergrund** auf **Ansehen und einstellen**. Android fragt, ob er auf den Startbildschirm, den Sperrbildschirm oder beide soll. Bei ausgeschaltetem Bildschirm und hinter Apps steht er still. Zum Abschalten wählst du in Android ein anderes Hintergrundbild.

Wetter und Sterne wie bei dir gibt es am PC, wenn beim Bildschirmschoner **Echter Himmel** mit Ort eingeschaltet ist.

Über der Wiese steht der Himmel zur aktuellen Uhrzeit: Sonne, Mond mit seiner Phase, Planeten, Sterne und Sternbilder, auch Finsternisse. Sonne und Mond sind größer gezeichnet, als sie sind. Zwischendurch schwenkt die Kamera zu dem, was gerade zu sehen ist.

**Echter Himmel** holt dazu Wetter, Flugzeuge, Raumstation und andere Satelliten, Polarlicht und Kometen aus dem Internet. Schalte ihn an derselben Stelle ein und suche deinen Ort. Die Dienste erfahren den Ort nur auf etwa zehn Kilometer genau. Ohne den Schalter fragt niemand etwas ab, dann gilt der Himmel über der Mitte Deutschlands. Die einzelnen Sternschnuppen sind gewürfelt, aber so häufig und aus der Richtung, wie es für die Nacht zu erwarten ist. **Sternbilder zeigen** blendet Linien und Namen ein oder aus.

![Echter Himmel einstellen](bilder/app/echter-himmel.png)

Kann der PC die 3D-Wiese nicht zeichnen, kommt eine einfachere, flache Wiese ohne echten Himmel.

**Gespeichert wird von selbst,** alle 20 Sekunden und beim Schließen. Wann zuletzt, steht unten im Menü mit den drei Punkten. Im Browser liegt der Spielstand nur in diesem Browser und unter genau dieser Adresse: Öffnest du die Seite über einen anderen Namen oder die IP-Adresse, beginnt dort ein neues Ei. Sind zwei Fenster offen, speichert nur das zuletzt geöffnete.

**Akku:** Die Anzeige unter dem Display ist geschätzt, wie bei einem Gerät mit 2000 mAh: ruhend etwa 1,5 % pro Stunde, mit
eingeschaltetem Bildschirm zusätzlich etwa 8,5 % pro *echter* Stunde. Ein Tag Zeitraffer kostet also gut ein
Drittel. Mit **Ladekabel** lädt er wieder (50 % pro Stunde). Unter 5 % kommt das Kabel
von selbst dran und bei vollem Akku wieder ab.

### Vom PC auf ein Gerät

Ein Tafflyn aus der PC-App zieht per **USB-Kabel** auf ein Mainmodul um und lebt dort weiter: mit Aussehen, Namen, Erinnerungen, Wörtern, Künsten und Freunden. Zurück geht es genauso. Es wird nicht kopiert, danach wohnt es nur noch auf dem Gerät. Du brauchst die Desktop-App, WLAN und Basis sind nicht nötig.

1. Stecke das Gerät mit dem USB-Kabel an den PC.
2. Wähle oben in der App das Tafflyn aus und im Menü mit den drei Punkten **… auf ein Gerät übertragen**. Das öffnet die Seite **Umziehen**.
3. Wähle den Anschluss und drücke **Verbinden**.
4. Öffne am Gerät **Einziehen lassen** (ist es ganz neu: in der Ei-Auswahl der Koffer an letzter Stelle). Wohnt dort schon jemand: **Pflegen → Umziehen → Koffer packen**. Sobald der QR-Code zu sehen ist, meldet sich das Gerät in der App.
5. Drücke **… auf … übertragen**. Das Gerät startet danach neu.

![Seite Umziehen: Das Gerät ist frei](bilder/umzug/uebertragen.png)
![Angekommen](bilder/umzug/angekommen.png)
![Ein Tafflyn auf dem Gerät ersetzen](bilder/umzug/ersetzen.png)

- In ein Gerät passt nur ein Tafflyn. Wohnt dort schon eins, drücke **… durch … ersetzen**. Nach einer Rückfrage zieht das bisherige in die App, wird zusätzlich als Datei in deinem Ordner **Downloads** gesichert, und das neue zieht in derselben Verbindung ein. Gelöscht wird keins.
- Lebt dein Tafflyn **im Browser**, geht der Umzug über eine Datei: Im Menü mit den drei Punkten **… auf ein Gerät übertragen** speichert es, in der PC-App lädst du es auf der Seite **Umziehen** mit **Tafflyn aus Datei laden**.
- Die Räume aus der App bleiben zurück. Dein Zuhause lernt es neu kennen.
- Auf dem Gerät vergeht die Zeit immer normal, auch wenn in der App ein schnelleres Entwicklungstempo eingestellt war.
- Reißt die Verbindung ab, verbinde dieselben beiden noch einmal. Es geht nichts verloren und nichts doppelt.
- Gerät und App brauchen beide **mindestens 0.10.0**. Ersetzen in einem Schritt geht erst mit einer neueren Version. Bricht es mit 0.10.0 am Gerät ab, wohnen beide in der App: Öffne am Gerät **Einziehen lassen** und übertrage das neue Tafflyn dann einzeln.

> **Ehrlicher Stand:** am PC mit der echten Umzugs-Software geprüft, auch mit gestörtem Kabel. Mit einem echten Gerät ist es noch nicht gelaufen. Sichere vorher den Spielstand des Geräts ([Tafflyns Flasher](flasher.md)).

### Den Namen finden

![Namen finden](bilder/app/name-finden.png)

Ist dein Tafflyn geschlüpft, fragt es auf der Seite **Zustand** nach seinem Namen. Tippe auf eine Silbe, dann bleibt
sie beim nächsten Vorschlag. Mit **Ja, so heißt du** steht der Name fest. Ändern kannst du ihn später ganz unten auf
derselben Seite unter **Name ändern**.

### Tafflyn und Basis bekannt machen

Damit ein Tafflyn Updates von der Basis holen und ihre Einstellungen ändern darf, machen sich beide einmal bekannt. So kann kein fremdes Gerät dazwischenfunken.

1. Die Basis per USB anstecken, in der App unter **Einstellungen → HomeStation** auf **Verbinden** klicken.
2. Am Tafflyn im Menü die Basis und dort „Bekannt machen“ wählen.
3. Vergleiche die vierstellige Zahl auf beiden Seiten. Nur wenn sie gleich ist, **Ja, dieselbe Zahl** wählen.

![Anfrage mit vierstelliger Zahl](bilder/app/bekannt.png)

Neue Firmware holt die Basis selbst von GitHub und bietet sie den bekannten Tafflyns per Funk an, das Update startest du am Tafflyn. Die Karte **Updates für deine Geräte** zeigt, was bereitsteht und wer gerade lädt.

Zwei Dinge gehen nur per USB mit dem [Tafflyns Flasher](flasher.md): Tafflyns mit Firmware bis 0.7.0 das erste Mal aktualisieren und eine Basis, die sich noch nicht selbst aktualisiert, einmal umstellen.

> Bekanntmachen und Verteilen sind mit einer Basis und einem T-Embed erprobt.

### Berechtigungen und Updates

Beim Start prüft die App, ob sie alles darf, was sie braucht: **Mikrofon**, **Bewegungssensor** (Handy),
**USB** zur HomeStation, **Internet** für Updates und **Speicher** für Spielstände. Fehlt etwas,
erscheint oben eine Leiste. Unter **Einstellungen → Berechtigungen** steht dann, wofür es gebraucht wird, mit einem Knopf zum
Erlauben oder einer Anleitung (z. B. unter Linux `sudo usermod -aG dialout $USER` für USB-Geräte).

**Updates** sucht die App selbst in den GitHub-Releases. Unter Linux ersetzt sich das AppImage selbst, `.deb`
und `.rpm` öffnen sich in der Paketverwaltung. Jede Datei wird vorher gegen ihre Prüfsumme geprüft, Pakete ohne
Prüfsumme lehnt die App ab. Was eine neue Version bringt, steht darunter unter **Was ist neu in …?**. Ein GitHub-Konto brauchst du dafür nicht. Hattest du bis v0.8.0 einen GitHub-Token
eingetragen, löscht die App ihn. Du kannst ihn auch [bei GitHub entfernen](https://github.com/settings/personal-access-tokens).

## 15. Geräte ohne neue Firmware

Neue Firmware gibt es für das runde Gerät, T-Embed, T-Deck, das ESP32-S3-Board N16R8, das ESP32-Entwicklerboard und den MINI D1 ESP32 als Basis, das runde Display mit ESP32-C6 und die TafflynMesh-Modems. Alles andere behält seine letzte Fassung.

**Seit Tafflyns 1.20.0 und TafflynOS 0.5.54 eingestellt:**

| Nicht mehr dabei | Letzte Fassung | Stattdessen |
|---|---|---|
| MINI D1 ESP32 und ESP32-Entwicklerboard als Funkbrücke | TafflynOS 0.5.53 | ESP32-S3 N16R8 oder [rundes Display](#funkbrücke-mit-rundem-display) |
| Smartwatch und Speicherbasis an einer Basis mit 4 MB (ESP32-Entwicklerboard, MINI D1 ESP32) | Tafflyns 1.24.1 | Smartwatch: ESP32-S3 N16R8 oder TafflynOS |
| Display-Basis mit 3,5 Zoll, Speicherbasis | Tafflyns 1.19.0 | [TafflynOS](#22-tafflynos-die-basis-auf-dem-raspberry-pi) |
| Poststelle mit Heltec V3, V4, T190, E290 | Tafflyns 1.19.0 | dasselbe Heltec als TafflynMesh-Modem an TafflynOS |
| Postkasten mit M5Stack AtomS3 Lite | Tafflyns 1.19.0 | vorerst nichts |
| Tafflyn ohne Display, Sprachstation | Tafflyns 1.19.0 | T-Embed, T-Deck oder das runde Gerät |

**Schon seit Tafflyns 1.13.0 eingestellt:**

| Nicht mehr dabei | Stattdessen |
|---|---|
| TV-Basis (Nerdminer TV) | ein ESP32-S3 N16R8 als Basis oder [TafflynOS](#22-tafflynos-die-basis-auf-dem-raspberry-pi) |
| Büro-Basis auf dem LILYGO T7 | ESP32-S3 N16R8 als Basis |
| Luftsensor BME680 und die Suche nach I²C-Sensoren | nichts, Sensoren unterstützt die Basis nicht mehr. Die Büro-Basis auf dem ESP32-Entwicklerboard läuft als einfache Basis weiter, Adresse und Einstellungen bleiben |
| CYD 2,8 Zoll | T-Embed oder T-Deck |
| ESP32-Entwicklerboard ohne Display | T-Embed oder T-Deck |
| Postkasten mit kleinem Display (Postamt) | vorerst nichts |
| Fahrmodul, Brücke zur Reisekapsel | vorerst nichts |
| Funkbrücke auf Nerdminer TV oder ESP32-C3 | ESP32-S3 N16R8 oder rundes Display |

**Hast du so ein Gerät?** Es läuft mit seiner jetzigen Version weiter, bekommt aber keine Updates mehr. Tafflyns mit neuerer Firmware verstehen sich vorerst weiter mit ihm.

**So wechselst du die Basis:**

1. Öffne das Webinterface der alten Basis und lade unter **Sicherungen** alle Tafflyns als Datei herunter.
2. Richte die [neue Basis](#17-probelauf-mit-fertigen-boards) ein und mach deine Tafflyns [mit ihr bekannt](#tafflyns-mit-der-basis-bekannt-machen).
3. Schalte die alte Basis erst aus, wenn auf der neuen alle da sind.

Alle alten Fassungen bleiben bei den [Releases auf GitHub](https://github.com/dhartmann1979/Tafflyns/releases) liegen. Im [Tafflyns Flasher](flasher.md) spielst du sie als **Eigene Datei** auf.

## 16. Wesen, Künste und Köpfchen

Ein Tafflyn ist kein Haustier, das Befehle befolgt, sondern ein kleines Wesen mit eigenem Kopf: Es merkt, wie es dir geht, kennt die Menschen im Haus an der Stimme, freut sich auf das, was nach bestimmten Wörtern oder Uhrzeiten kommt, lernt Künste, denkt und träumt vor sich hin und bildet kleine Sätze.

### Wesensklassen

Aus welchem Ei dein Tafflyn kommt, prägt es ein Leben lang. Jede Klasse hat zwei eigene Künste (die zweite, die Meisterkunst, ab dem Teen-Alter), ein eigenes Spiel und eigene Gedanken.

| Klasse | aus dem | so ist es | eigene Künste | eigenes Spiel |
|---|---|---|---|---|
| **Moosling** | Waldei | mag es ruhig, grün und gesellig | Wurzeln, Rascheln | Blätterregen (Takt) |
| **Sternling** | Sternenei | träumt viel und lernt am Abend am besten | Funkeln, Sternschnuppe | Sternbild (Merken) |
| **Fünkling** | Funkenei | ist schnell, wild und selten lange still | Funkenflug, Zischen | Funkentakt (schneller Takt) |
| **Tröpfling** | Wasserei | ist weich, anhänglich und voller Lieder | Welle, Blubbern | Wellenreiten (Takt) |
| **Kiesling** | Steinei | ist gelassen, treu und vergisst nichts | Fels, Beben | Steinklang (Merken) |
| **Wölkling** | Wolkenei | ist verträumt, leicht und kuschelt gern | Schweben, Nieseln | Wolkenspringen (langsamer Takt) |
| **Schimmerling** | Schimmerei | ist selten, eigen und jeden Tag ein wenig anders | Farbspiel, Unsichtbar | Farbenecho (Merken) |
| **Echoling** | Mesh-Ei | hat zwei Tafflyn-Eltern und hört Funk wie Musik | Echo, Doppelgänger | Gedankenfunk (Gedankenlesen) |

Dein bisheriges Tafflyn behält seinen Spielstand. Seine Klasse ergibt sich aus dem Ei, aus dem es damals geschlüpft ist.

### Gedanken und Träume

<img src="bilder/firmware/gedanke.png" width="240" align="right">

Alle paar Minuten steigt auf dem Startbildschirm eine **Denkblase** auf, im Schlaf ein **Traum**. Das ist kein zufälliger Text: Dein Tafflyn denkt an Menschen, Freunde, Orte, Künste und Uhrzeiten, die es wirklich kennt. In seinen Träumen würfelt es sie wild durcheinander („Es hat Glimmerkeks geregnet. Stundenlang.“). Babys denken noch in einzelnen Wörtern.

In der Tafflyns-App und im Webinterface der Basis steht der letzte Gedanke auf der Seite **Zustand**.

<br clear="right">

### Spiele

![Die acht Klassenspiele](bilder/firmware/klassenspiele.png)

Menü → **Spielen**. Oben steht das Spiel seiner Klasse, das macht ihm am meisten Spaß.

- **Merken** (Sternbild, Steinklang, Farbenecho, Nachsingen): Dein Tafflyn zeigt eine Folge, du tippst sie nach. Jede Runde wird sie eins länger.
- **Takt** (Blätterregen, Funkentakt, Wellenreiten, Wolkenspringen): Der große Ring zieht sich zusammen. Tippe, wenn er auf dem kleinen liegt.
- **Gedankenlesen** und **Gedankenfunk:** Versteck einen Keks unter einem Feld, dein Tafflyn rät, wo er liegt. Es merkt sich deine Gewohnheiten und wird von Spiel zu Spiel besser. Wechsle deine Muster, dann legst du es herein.
- **Glimmer fangen:** Der Glimmer springt herum, tippe ihn an.

Am T-Embed wählst du mit dem Drehrad und tippst mit OK.

### Singen, Witze und Spielen mit Freunden

![Ball, Verstecken, Suchen, Fangen, Singen und Witze](bilder/firmware/zuzweit.png)

Dein Tafflyn wartet nicht darauf, dass du es beschäftigst. Tagsüber fällt ihm alle paar Minuten selbst etwas ein:

- **Singen:** Jedes Tafflyn hat sein eigenes Lied. Es klingt immer gleich, du erkennst es also daran.
- **Witze:** Es kennt 28 Witze, gute und sehr schlechte.
- **Ball, Verstecken, Fangen:** Ist ein bekanntes Tafflyn in Funkweite, lädt es dieses ein. Beide Geräte zeigen dann dasselbe Spiel, jedes aus seiner Sicht: Wirft das eine den Ball, fliegt er beim anderen herein. Sie singen auch zusammen und erzählen sich gegenseitig Witze.

**Lob oder schimpf** innerhalb einer Minute, dann weiß es, was dir gefällt, und macht das öfter oder seltener. Nach dem Schimpfen ist eine Stunde Ruhe, nachts ohnehin. Beide Geräte brauchen mindestens die Version nach 0.10.0. Zwischen zwei echten Geräten ist das noch nicht erprobt.

### Was es allein treibt

![Zeitung, Spaziergang, Küche und Kreisel](bilder/firmware/zeitvertreib.png)

Lässt du es eine Weile in Ruhe, sucht sich dein Tafflyn selbst etwas, je nach Lust und Laune:

- **Zeitung lesen:** Die Schlagzeilen liest es dir vor. Manchmal steht ein Freund darin, und oft lernt es etwas dazu.
- **Spazieren gehen:** Es läuft los, findet etwas und kommt wieder heim.
- **Ball und Kreisel:** Der Kreisel kippt am Ende um, dann noch mal von vorn.
- **Hobbys und Schatztouren:** siehe [weiter unten](#hobbys-schätze-und-wissen).
- **Kochen:** Es stöbert im Kühlschrank, schneidet zwei Zutaten klein, rührt im Topf und isst. Was ihm am besten schmeckt, wird sein Leibgericht. Das ist nur ein Happen, höchstens alle vier Stunden. Füttern musst du es weiterhin.

Dabei siehst du sein Zuhause: von außen ein Schneckenhaus, kaum größer als es selbst, innen eine riesige Halle mit Küche, Lesezimmer und Spielzimmer.

![Vom Häuschen in die Küche](bilder/firmware/zeitvertreib.gif)

Fass es an, und es ist sofort wieder für dich da. **Lobst du es dabei**, macht es das öfter, schimpfst du, seltener. Babys spielen nur mit Ball und Kreisel. Zu sehen ist das auch im Webinterface auf der Seite **Basis**, und in der Tafflyns-App am PC und auf dem Handy. Auf echten Geräten ist es noch nicht erprobt.

### Mehr Freizeit mit Modulen

![Erkunden, Schatzfahrt, Streife und ein Brief in die Ferne](bilder/firmware/freizeit.png)

Je mehr Module da sind, desto mehr kann dein Tafflyn unternehmen. Ist ein neues dabei, erzählt es dir davon.

- **Postamt an der Basis:** Es schreibt seinen Freunden in der Ferne, etwa einmal am Tag, und antwortet auf ihre Briefe. Die Basis holt den Brief ab und verschickt ihn. Namen von Menschen schreibt es nie hinein. Aus Briefen lernt es [neue Wörter, Künste und Sätze](#brieffreunde-und-andere-meshcore-nutzer).
- **Basis mit Internet:** Es schlägt öfter etwas nach und liest den Wetterbericht für euren Ort.

![Karte „Mehr mit Modulen“ auf der Seite Hobbys](bilder/app/freizeit-module.png)

Was gerade da ist, steht auf der Seite **Hobbys** unter **Mehr mit Modulen**. Auf echten Geräten ist das alles noch nicht erprobt.

### Baden, Duschen und Schwimmbad

![Dusche, Wanne, Planschen, Wasserbombe, Rutsche, Spritzen](bilder/firmware/baden.png)

- **Babys und Kinder** planschen in der Wanne, wenn du sie wäschst. Von selbst waschen sie sich noch nicht.
- **Ab Teen** entscheidet dein Tafflyn selbst: Fühlt es sich schmutzig, duscht oder badet es, höchstens alle acht Stunden. Was es lieber mag, ist angeboren. **Lob oder schimpf**, dann merkt es sich das.
- **Waschen bleibt deine Aufgabe:** Allein wird es nur zu gut zwei Dritteln sauber. Blitzblank machst nur du es.
- **Schwimmbad:** Ist ein bekanntes Tafflyn in Funkweite und sind beide mindestens Teen, lädt es das andere manchmal ein. Beide Geräte zeigen dann dasselbe Becken mit beiden Tafflyns: Wasserbombe, Rutsche, Tauchen und Spritzen. Danach sind beide sauberer und bessere Freunde.

Vorschlagen kannst du alles im Webinterface der Basis unter **Fernsteuern**. Für das Schwimmbad brauchen beide Geräte diese Version. Auf echten Geräten ist es noch nicht erprobt.

### Stylen: Haare, Kleidung und Make-up

![Sechs Tafflyns, jedes mit eigenem Stil](bilder/firmware/stil.png)

Am Gerät öffnest du **Pflegen**, dann **Stil**. In der Tafflyns-App am PC, auf dem Handy und im Webinterface der Basis gibt es dafür die Seite **Stil**.

![Pflegen, Vorschau, noch gesperrt, Antwort](bilder/firmware/stil_geraet.png)

- **Aussuchen:** Die Pfeile blättern durch die Teile, Wischen nach links oder rechts wechselt zwischen Haaren, Kopf, Hals, Kleidung, Brille und Make-up. Du siehst gleich, wie es aussähe.
- **Vorschlagen:** Der Haken schlägt das Teil vor, und dein Tafflyn sagt, was es davon hält. Manches will es nicht. Bleibst du dran, lässt es sich beim dritten Mal überreden. Noch einmal tippen zieht das Teil wieder aus.
- **Farbe:** Der farbige Kreis wechselt die Farbe.
- **Such dir was aus:** Beim Würfel entscheidet dein Tafflyn selbst.

Am T-Embed ist es eine Liste mit denselben Möglichkeiten.

Dein Tafflyn hat seinen **eigenen Geschmack** und zieht sich ab und zu von selbst um, im Winter gern wärmer, an Festtagen gern schick. Was du ausgesucht hast, lässt es einen Tag lang an. **Lob oder schimpf** gleich nach dem Umziehen, dann merkt es sich das. Auch was gute Freunde tragen, gefällt ihm mit der Zeit.

**Neue Teile** kommen mit dem Alter und mit dem, was ihr erlebt. In Klammern steht, ab wann:

| | Teile |
|---|---|
| **Haare** | Wuschelhaare (Baby), Pony (Kind), Zöpfe (Kind + 5 Spielen), Irokese (Teen + 4 sicheren Künsten), Locken (Kind), Lange Haare (Teen), Dutt (Erwachsen) |
| **Kopf** | Schleife (Baby), Blume (Baby), Mütze (Kind + 2 Orten), Krone (Erwachsen + 5 gewonnenen Partien), Kopfhörer (Teen + 3 Liedern), Entdeckerhut (Schatztour) |
| **Hals** | Schal (Kind + 1 Freund), Perlenkette (Kind + 10 Spielen), Fliege (Erwachsen + 5 gelernten Wörtern), Sternanhänger (Teen + 2 Freunden), Muschelkette (Schatztour) |
| **Kleidung** | Pulli (Kind), Latzhose (Kind + 15 Spielen), Kleidchen (Kind), Umhang (Erwachsen + 8 sicheren Künsten), Schürze (Kind + 2 Gerichten) |
| **Brille** | Runde Brille (Kind + 3 gelernten Wörtern), Sonnenbrille (Teen + 4 Orten), Sternbrille (Schatztour) |
| **Make-up** | Wimpern (Teen), Lidschatten (Teen), Rouge (Teen), Lippenstift (Teen), Glitzer (Teen + 5 Liedern), Sommersprossen (Kind + 3 Orten) |

Gerichte und Lieder zählen erst ab dieser Version, Künste, sobald sie sicher sitzen. Freunde sehen, was es trägt, wenn beide Geräte diese Version haben. Auf echten Geräten ist das noch nicht erprobt.

### Hobbys, Schätze und Wissen

![Stricken, Malen, Modellbau, Basteln und Schatzsuche](bilder/firmware/hobbys.png)

Ab dem Kindesalter entwickelt dein Tafflyn **Hobbys**: Stricken, Malen, Modellbau, Basteln und Singen. Was ihm liegt, ist angeboren und bei jedem anders. Es übt von selbst, wenn es Zeit hat, und wird vom **Anfänger** über **Geübt** und **Könner** zum **Meister**.

Am Gerät öffnest du **Spielen**, dann **Hobbys**. In der Tafflyns-App am PC, auf dem Handy und im Webinterface der Basis gibt es dafür die Seite **Hobbys**.

![Hobbys, Werke und Schätze am Gerät](bilder/firmware/hobbys_geraet.png)

- **Vorschlagen:** Tippe auf ein Hobby. Hat es Lust, legt es gleich los. Was ihm nicht liegt, lehnt es auch mal ab. **Lob**, während es dabei ist, macht das Hobby beliebter.
- **Werke:** Ein Werk braucht mehrere Sitzungen. Wischen nach links zeigt, was fertig ist. Je mehr Übung, desto besser gelingt es. Schal, Mütze, Pulli, Perlenkette, Sternanhänger und Krone kann es danach anziehen, auch wenn sie sonst noch gesperrt wären.
- **Verschenken:** Treffen sich zwei gute Freunde, bekommt der andere manchmal ein Werk. Beide Geräte brauchen dafür diese Version.
- **Schatztour:** Neugierige Tafflyns sind Entdecker. Sie ziehen von selbst los oder wenn du es vorschlägst, höchstens alle drei Stunden, und bringen immer etwas mit: Kleidung, die es nur dort gibt, Material für die Hobbys oder eines von zwölf Sammlerstücken. Mit Material geht das nächste Werk schneller und gelingt besser.
- **Zeitung:** Beim Lesen merkt es sich oft etwas Neues, zum Beispiel „Kraken haben drei Herzen.“ Später erzählt es dir davon. Es kennt bis zu 32 Tatsachen, und sie stimmen alle. Mit einer Basis im WLAN kommt ständig Neues dazu, siehe unten.

**Lesen und Hobbys machen klüger:** Im Köpfchen gibt es dafür den Balken **Wissen**.

![Fertige Werke in der Tafflyns-App](bilder/app/hobbys-werke.png)

Am T-Embed ist es eine Liste mit denselben Möglichkeiten. Auf echten Geräten ist das noch nicht erprobt.

#### Frisch nachgeschlagen

Ist deine Basis im WLAN, schlägt sie für jedes Tafflyn in der Nähe etwa alle zwei Stunden etwas im Internet nach: Nachrichten, Wissenswertes, Rezepte, Musik, etwas zu seinem Lieblingshobby oder das Wetter von morgen. Worauf es neugierig ist, sagt es ihr selbst. Beim nächsten Zeitunglesen liest es dir den Text vor, lernt daraus und erzählt später davon. Ein Rezept nimmt es mit in die Küche.

![Frisch nachgeschlagen auf der Seite Zuhause](bilder/webinterface/nachgeschlagen.png)

- **Nachlesen:** Im Webinterface der Basis stehen auf der Seite **Basis** die letzten sechs Funde mit Link zur Quelle. Mit **Für … nachschlagen** geht es sofort.
- **Ausschalten:** unter **System → Nachschlagen**. Wieder einschalten: **System → Hinzufügen**.
- **Für Kinder:** Meldungen über Krieg, Gewalt und Unglücke sortiert die Basis nach einer Wortliste aus. Das klappt meistens, aber nicht immer.

Die Texte kommen aus Wikipedia und dem Kochbuch von Wikibooks. Basis und Tafflyn brauchen beide diese Version. Das Bild stammt aus dem Emulator mit erfundenen Texten, auf echten Geräten ist die Funktion noch nicht erprobt.

#### Die Zeitung

Deine Hauptbasis macht zusätzlich eine kleine Zeitung für die Tafflyns: amtliche Warnungen für euren Landkreis, das Wetter und die Schlagzeilen aus eurer Gegend. Will ein Tafflyn eine Nachricht, bekommt es zuerst eine Schlagzeile von hier und liest sie dir vor.

![Zeitung auf der Seite Zuhause](bilder/webinterface/zeitung.png)

**So trägst du eure Zeitung ein:**

1. Auf der Seite **Zeitung** auf **Zeitung eintragen** tippen.
2. Die Webseite eingeben, zum Beispiel `www.zeitung.de`, und **Eintragen**. Die Basis sucht dort selbst den RSS-Feed.
3. Nach höchstens einer Minute steht **gelesen** daneben. Steht dort, dass die Seite keinen Feed hat, trage die Adresse des Feeds ein. Sie heißt auf der Webseite meist „RSS“. Nicht jede Zeitung hat einen.

<img src="bilder/webinterface/zeitung-quellen.png" width="400" alt="Quellen der Zeitung in den Einstellungen der Basis">

- **Bis zu drei Quellen** gehen, auch das Rathaus oder ein Verein. Ab Werk ist keine eingetragen, Warnungen und Wetter kommen trotzdem.
- **Den Artikel** liest du bei der Zeitung: Die Überschrift führt dorthin. Die Basis zeigt nur Überschrift, Name und Uhrzeit, weil die Texte den Verlagen gehören.
- **Für Kinder** fehlen Schlagzeilen über Unfälle, Gewalt und Ähnliches. Das macht eine Wortliste, sie erwischt nicht alles.
- **Ausschalten:** unter **System → Zeitung**. Wieder einschalten: **System → Hinzufügen**.

> **Die Zeitung ersetzt keine Warn-App.** Sie fragt nur alle 15 Minuten nach. Für den Ernstfall gehört NINA oder Katwarn aufs Handy.

Die Bilder zeigen erfundene Meldungen. Auf echten Geräten ist die Zeitung noch nicht erprobt.

### Radio, Fernsehen und Überraschungen

![Radio, Musiksendung, Wetterbericht, Neues von Freunden, Tierfilm und Kochsendung](bilder/firmware/medien.png)

Ab dem Kindesalter schaltet dein Tafflyn in seiner Stube selbst das **Radio** oder den **Fernseher** ein.

- **Radio:** Es laufen eigene Melodien der Tafflyns und die Lieder seiner Freunde. Kann deine Basis Radio, hört es manchmal auch [echte Sender](#radio-aus-dem-internet). Jedes hat seinen eigenen Geschmack, tanzt mit und findet irgendwann ein **Lieblingslied**. Es steht auf der Seite **Hobbys**.
- **Fernsehen:** Es gibt Musiksendung, Wetterbericht, Neues von Freunden, Tierfilm und Kochsendung. Der Wetterbericht zeigt das echte Wetter, wenn deine Basis im WLAN ist und nachschlagen darf. Aus Tierfilmen lernt es, und was es in der Kochsendung sieht, kocht es nach.
- **Nachts** bleibt beides stumm.
- **Überraschungen:** Etwa ein- bis dreimal am Tag passiert etwas Unerwartetes: Ein Wollknäuel rollt davon, im Zuhause ist plötzlich eine neue Tür, es erfindet den „Mondlöffel“ oder das Haarefärben geht schief. Schaden kann dabei nichts entstehen, und die Haarfarbe ist am nächsten Tag wieder die alte. Nachlesen kannst du alles im **Tagebuch**.

Vorschlagen kannst du Radio und Fernsehen im Webinterface der Basis unter **Fernsteuern**. Auf echten Geräten ist das noch nicht erprobt.

### Charakter, eigener Wille und Freundschaften

Dein Tafflyn hat seinen eigenen Kopf. Von Geburt an mag es manches und anderes nicht, zum Beispiel Regen, Socken oder Waschen. Aus Erlebnissen und von Freunden lernt es dazu.

- **Es sagt auch mal Nein.** Ab dem Kindesalter schüttelt es den Kopf, wenn es etwas nicht mag, je nach Dickkopf öfter oder seltener. Bitte es noch einmal: Spätestens beim dritten Mal macht es mit. Ist es hungrig, schmutzig oder krank, lässt es sich immer versorgen.
- **Es wünscht sich etwas.** Ein paarmal am Tag sagt es, was es jetzt gern hätte, etwa einen Keks oder Streicheln. Erfüllst du den Wunsch innerhalb von 45 Minuten, freut es sich besonders.
- **Es hat Lieblingsfreunde.** Treffen sich zwei Tafflyns, reden sie über ihre Meinungen, machen sich Komplimente, necken und trösten sich.
- **Es streitet und verträgt sich.** Sind sie sehr verschiedener Meinung, gibt es manchmal Streit. Dann schmollen beide und spielen nicht zusammen. Meist entschuldigt sich eines von selbst, sonst ist der Streit nach spätestens knapp zwei Stunden vergessen.

**Nachsehen:** Tafflyns-App und Webinterface zeigen alles unter **Pflege, Charakter**. Dort erfüllst du einen Wunsch mit einem Klick, siehst, was es mag und was nicht, und schlichtest einen Streit.

![Was Bola mag und was nicht, Beispieldaten](bilder/webinterface/tafflyn-vorlieben.png)

Beide Geräte brauchen dafür diese Version. Über echten Funk ist das noch nicht erprobt.

### Sport und Körperbau

![Joggen, Seilspringen, Hanteln, Dehnen, Trampolin und geschafft](bilder/firmware/sport.png)

Ab dem Kindesalter treibt dein Tafflyn in seiner Turnhalle Sport: Joggen, Seilspringen, Hanteln, Dehnen oder Trampolin. Was ihm liegt, ist bei jedem anders.

![Zwei Tafflyns: ohne Sport, mit viel Ausdauer, mit viel Kraft, mit beidem](bilder/firmware/statur.png)

- **Man sieht es ihm an.** Joggen, Seilspringen und Trampolin machen es mit den Wochen schlanker, Hanteln geben breite Schultern und starke Ärmchen. Ohne Sport geht das langsam wieder zurück. Auch Freunde und die Basis sehen seine neue Statur.
- **Du schlägst vor.** Ab Tafflyns 1.12.0 steht **Sport** am Gerät unter **Menü**, **Spielen** und in der App auf der Seite **Spielen**. Wähl eine Sportart oder **Egal**, dann sucht es sich selbst etwas aus. In der App findest du die Sportarten auch auf der Seite **Charakter**, Abschnitt **Sport und Alltag**, zusammen mit Ausdauer und Kraft. An der Basis tippst du auf das runde Display, dann **Menü**, **Spielen**, **Sport** (ab TafflynOS 0.5.31). Lob und Tadel zeigen ihm, was dir gefällt. Ist es müde, hungrig oder noch aus der Puste, macht es erst Pause.
- **Alle Figuren sind gut so.** Ob rund, schlank oder kräftig: Dein Tafflyn ist damit glücklich, und keine Statur bringt Vor- oder Nachteile.

![Sport im Menü des runden Geräts](bilder/firmware/sport-menue.png)

![Sport an der Fernbedienung der Basis](bilder/tafflynos/sport.png)

![Sport und Selbstständigkeit in der Tafflyns-App](bilder/app/charakter-sport.png)

### Mit dem Alter selbstständig

Ein junges Tafflyn braucht dich oft. Je älter es wird, desto mehr macht es allein: Schon als Kind macht es zum Schlafen selbst das Licht aus (ab Tafflyns 1.12.0), als Erwachsener kocht es richtige Mahlzeiten, nimmt seine Medizin und wäscht sich gründlich. War das Gerät ein paar Tage aus, hat ein älteres Tafflyn für sich gesorgt, ein junges hat dann Hunger. Was es schon kann, steht unter **Charakter**, **Sport und Alltag**.

Es bleibt trotzdem bei dir. Kuscheln und spielen will es wie immer, und wenn du es fütterst, obwohl es das selbst könnte, freut es sich besonders.

Auf echten Geräten ist beides noch nicht erprobt.

### Berufe

![Redaktion, Post, Feuerwehr, Polizei, Wetterdienst und Hausmeisterei](bilder/firmware/berufe.png)

Ab dem Teenageralter kann dein Tafflyn arbeiten. Du suchst ihm auf der Seite **Charakter**, Abschnitt **Beruf**, etwas aus. Sagst du nichts, fragt es selbst und fängt nach einem Tag dort an, wo es ihm am besten gefällt. Passt ihm dein Vorschlag nicht, sagt es das. Bittest du es noch einmal, versucht es ihn.

| Beruf | Das macht es im Dienst |
|---|---|
| Redaktion | schreibt ein **Hausblatt**: Besuch, Erlebnisse, Wetter und eine Nachricht aus dem Internet, wenn die Basis eine gebracht hat |
| Post | sagt dir, welche Briefe unterwegs, angekommen oder für dich da sind |
| Feuerwehr | übt mit dem Schlauch und erinnert dich einmal im Monat an die Prüftaste deiner Rauchmelder |
| Polizei | geht Streife und führt das Wachbuch: was die Wache in den letzten 24 Stunden gehört oder gespürt hat und ob eine Basis zu hören ist |
| Wetterdienst | liest den Bericht der Basis für morgen vor, zum Beispiel „Nimm lieber einen Schirm mit!“ |
| Hausmeisterei | meldet einen leeren Akku, eine fehlende Basis, ein wartendes Update und offene Erinnerungen |

![Uniformen, in der mittleren Reihe Lehrlinge mit Mütze](bilder/firmware/uniformen.png)

- **Ein Dienst am Tag,** etwa eine Minute lang. Es geht von selbst hin oder wenn du auf **Zum Dienst schicken** drückst. Berührst du es dabei, bist du wichtiger und es fängt später neu an.
- **Lehrling, Geselle, Meister:** Lehrlinge tragen die Mütze zu ihren eigenen Sachen. Nach 7 Diensten bekommt es die ganze Uniform, nach 30 ist es Meister.
- **Wechseln geht jederzeit,** das Gelernte bleibt. **Kein Beruf** gibt ihm frei, dann fragt es auch nicht mehr.
- **Es erfindet nichts.** Weiß es etwas nicht, steht das auch so im Dienstbuch.

![Beruf, Hausblatt und Dienstbuch in der Tafflyns-App](bilder/app/charakter-beruf.png)

> **Polizei und Feuerwehr ersetzen weder Alarmanlage noch Rauchmelder.** Dein Tafflyn hört und spürt nur dort etwas, wo es gerade liegt, und nur wenn die Wache an ist (**Karte**, **Fahren & Wache**). Rauch, Feuer und Gas kann es nicht erkennen.

### Briefe an Freunde

![Brief schreiben in der Tafflyns-App](bilder/app/charakter-briefe.png)

Unter **Charakter**, **Briefe** gibst du deinem Tafflyn einen Brief an ein befreundetes Tafflyn mit. Das kann jedes, auch ohne Beruf. Beim nächsten Treffen bringt es ihn hin, und das andere liest ihn vor, sobald jemand da ist. Du siehst, ob er noch wartet, zugestellt oder gelesen ist. Nach zwei Wochen ohne Treffen gibt es auf.

- Ein Brief hat höchstens 160 Zeichen, Umlaute zählen doppelt. Vier dürfen gleichzeitig warten.
- Der Brief geht unverschlüsselt durch die Luft. Bitte schreib nichts Geheimes hinein. Namen, die dein Tafflyn von Menschen kennt, funkt es nicht.
- Beide Tafflyns brauchen diese Version.

Berufe und Briefe sind am PC geprüft, auf echten Geräten noch nicht.

### Fremde Funkgeräte entdecken

![Erst ein Rätsel, dann halb erforscht, dann ein Freund](bilder/firmware/forschen.png)

Funkt in der Nähe ein fremdes Gerät mit ESP-NOW, zum Beispiel ein selbst gebauter Temperaturfühler, wird dein Tafflyn neugierig. Es setzt sich mit der Lupe davor und rät, was das sein könnte. Weiß es genug, denkt es sich aus, wie das Gerät aussieht, gibt ihm einen Namen und eine Aufgabe in seinem Leben: vielleicht wird es sein Haustier, sein Orakel oder sein Teekessel. Danach besucht es das Gerät immer wieder.

![Acht ausgedachte Geräte mit ihren Trickfilmen](bilder/firmware/geraete.gif)

Auch wie sich das Gerät bewegt, erfindet dein Tafflyn. Lobst du es beim Forschen, merkt es sich, welche Bewegungen dir gefallen. Tadelst du es, denkt es sich einen neuen Trickfilm aus.

- **Es hört nur zu.** Dein Tafflyn schickt fremden Geräten nie etwas. Es merkt sich weder ihre Adresse noch, was sie funken.
- **Es findet nicht alles.** Hören kann es nur ESP-NOW-Geräte, die auf seinem Funkkanal an alle senden. WLAN- und Bluetooth-Geräte gehören nicht dazu.
- **Es darf sich irren.** Was das Gerät wirklich ist, kann es nur vermuten.

**Nachsehen:** Tafflyns-App und Webinterface zeigen alle entdeckten Geräte mit ihren Trickfilmen unter **Welt, Entdeckungen**. Dort kannst du ihnen einen Namen geben, sie vergessen lassen oder dein Tafflyn zum Forschen schicken.

![Entdeckungen im Webinterface, Beispieldaten](bilder/webinterface/tafflyn-entdeckungen.png)

Mit echten fremden Geräten ist das noch nicht erprobt. In der Tafflyns-App gibt es vier erfundene Geräte zum Entdecken.

### Spiel gegen dein Tafflyn

![Glimmerstapel gegen Momo](bilder/app/spielen-karten.png)

Auf der Seite **Spielen** trittst du selbst gegen dein Tafflyn an. Es gibt sie in der Tafflyns-App am PC und auf dem Handy und im Webinterface der Basis.

| Spiel | ab Köpfchen | so geht es |
|---|---|---|
| **Schnick-Schnack-Schnuck** | 6 % | Schere, Stein oder Papier. Wer drei Runden gewinnt, hat die Partie. |
| **TicTacToe** | 12 % | Drei in einer Reihe. |
| **Vier in Reihe** | 20 % | Tippe auf eine Spalte, dein Stein fällt nach unten. Vier in einer Reihe gewinnen, auch schräg. |
| **Glimmerstapel** | 30 % | Lege eine Karte mit gleichem Element oder gleichem Wert, sonst zieh eine. Wer zuerst keine mehr hat, gewinnt. |

Was es einmal kann, verlernt es nicht. Bis 20 % reicht gute Pflege. Für den Glimmerstapel muss es mehr kennen: Wörter, Stimmen, Orte oder Künste.

**Karten im Glimmerstapel:** Vier Elemente (Blatt, Welle, Funke, Traum) mit den Zahlen 1 bis 8. Beim **Wirbel** ist man noch einmal dran, bei **Regen** zieht der andere zwei Karten. Die **Sternschnuppe** passt immer, und du wünschst dir ein Element.

- Am Anfang macht dein Tafflyn Fehler. Mit jeder Partie wird es besser, und womit du es geschlagen hast, **merkt es sich**. Bei Schnick-Schnack-Schnuck lernt es deine Gewohnheiten, also wechsle ab.
- Ausgeruht und gut gelaunt spielt es besser als müde. Schläft es, wird nicht gespielt.
- Es schummelt nicht: Deine Karten und dein Zeichen sieht es erst, wenn du sie zeigst.
- Über die Basis läuft die Partie im Browser, erst das Ergebnis geht per Funk zu ihm. Hört es gerade nicht zu, wird es nachgereicht, sobald du die Seite wieder offen hast (bis zu sieben Tage lang).

### Mitfühlen

<img src="bilder/firmware/troesten.png" width="260" align="right">

- Dein Tafflyn hört an deiner Stimme (Tonhöhe, Lautstärke, Tempo, Melodie) und an dem, was du tust, ob du froh, traurig oder ärgerlich bist. Es vergleicht dabei mit **deiner** normalen Stimme, deshalb braucht es ein paar Tage, um dich kennenzulernen.
- Bist du traurig, kommt es **kuscheln** und schmiegt sich an (Bild). Bist du froh, wackelt es vor Freude und will spielen. Bist du ärgerlich, macht es sich klein und ist leise.
- Was dich tröstet, merkt es sich und macht es beim nächsten Mal öfter.
- Neue Stimmen sind erst „Mensch 2“, „Mensch 3“ … Bei Fremden ist es erst vorsichtig, bei bekannten Menschen, die länger weg waren, freut es sich riesig.

In einem Testlauf am PC lag das Tafflyn ab der zweiten Woche an 78 % der Tage richtig. Ganz ehrlich: Das ist das Bauchgefühl eines kleinen Wesens, kein Messgerät.

<br clear="right">

### Künste beibringen

<img src="bilder/firmware/erziehen.png" width="200" align="right"> <img src="bilder/firmware/kuenste_eigene.png" width="400" align="right">

1. Menü → **Erziehen** → **Künste**. Wische nach links für die Künste seiner Klasse.
2. Tippe auf ein **Zauberwort** (z. B. **Kugel**) oder sag es laut, wenn du das Wort vorher unter **Lernen** beigebracht hast.
3. Dein Tafflyn probiert etwas. Darunter steht, was es gemacht hat (z. B. „Runi macht sich kugelrund“).
4. Richtig? Tippe **Keks** oder tippe **das Tafflyn selbst** an (= loben). Falsch? Tippe **Nein** oder tu einfach nichts.
5. Der Balken unter jedem Zauberwort zeigt, wie sicher die Kunst sitzt. Wie viele Zauberwörter in seinen Kopf passen, hängt vom Alter ab: Baby 2, Kind 6, Teen 12, Erwachsen 24.

Tipp: Kurz und oft üben. Eine Kunst braucht etwa 30 bis 50 Wiederholungen. Wenn es ihm gut geht, übt dein Tafflyn auch allein weiter.

<br clear="right">

![Alle 24 Künste](bilder/firmware/kuenste.png)

Acht Künste lernt jedes Tafflyn: Kugel, Pfütze, Kreisel, Winken, Hüpfer, Kullern, Summen und Zwinkern. Dazu kommen die beiden seiner Klasse. Und noch zwei Wege führen zu neuen Künsten:

- **Von Freunden abschauen:** Kann ein befreundetes Tafflyn eine Kunst sicher, schaut deins sie beim Treffen ab, auch Künste fremder Klassen.
- **Selbst erfinden:** Sitzen drei Künste, macht dein Tafflyn (ab Teen) daraus eine neue und gibt ihr einen eigenen Namen. Lob macht sie beliebter, was niemandem gefällt, vergisst es wieder.

**Früher „Tricks“:** Hat dein Tafflyn schon „Sitz“, „Platz“ oder „Pfote“ gelernt, kann es jetzt genauso sicher Kugel, Pfütze oder Winken. Die alten Wörter versteht es weiterhin.

### Sprechen und Sätze

- Sprich mit deinem Tafflyn in kurzen Sätzen aus Wörtern, die es kennt, z. B. „Ball spielen“ oder „Futter essen“. Was du kurz hintereinander sagst, ist für das Tafflyn ein Satz.
- Daraus lernt es die **Reihenfolge** der Wörter. Am Anfang sagt es nur ein Wort („Ball?“), später kleine Sätze („Ball spielen?“, „Futter essen bitte?“). Die Sprechblase auf dem Startbildschirm zeigt, was es sich gerade wünscht.
- Beim Treffen mit anderen Tafflyns tauschen sie ihre Lieblingssätze. So lernt dein Tafflyn auch Sätze, die du ihm nie gesagt hast, aber nur solche, die ein Mensch dem anderen Tafflyn wirklich beigebracht hat.
- Wörter mit großem Anfangsbuchstaben (Ball, Futter) sind für das Tafflyn Dinge, Wörter auf -en (spielen, essen) Tätigkeiten. Achte beim Beibringen unter **Lernen** also auf die Schreibweise.

### Wie viel Köpfchen hat mein Tafflyn?

<img src="bilder/firmware/koepfchen.png" width="260" align="right">

Menü → **Gedächtnis** → **Köpfchen**. Vom **Träumerchen** geht es über Neugiernase, Tüftler, Schlaukopf und Grübelmeister bis zum **Weltendenker**. Die Balken zeigen Künste, Wörter, Menschen, Orte, Erwartungen, Mitgefühl, Satzbau, **Ahnung** und **Wissen**.

- **Ahnung:** Dein Tafflyn sagt voraus, was ihm in diesem Moment guttun wird, und entscheidet danach, was es als Nächstes macht. Das lernt es aus seinem eigenen Alltag. Im Schlaf träumt es die wichtigen Erlebnisse noch einmal und lernt weiter.
- **Wissen:** kommt aus der Zeitung und von [Hobbys](#hobbys-schätze-und-wissen). Es kommt oben drauf, ohne Hobbys wird kein Tafflyn dümmer.
- **Vorhaben:** Jeden Tag nimmt es sich etwas vor, zum Beispiel eine Kunst zeigen oder einen Freund treffen. Unten auf dem Bildschirm steht, was heute dran ist. Hilf ihm dabei, dann freut es sich besonders.

In einem Testlauf am PC war das Tafflyn nach einem Monat Grübelmeister (65 %). Am meisten bringt es, ihm neue Wörter beizubringen und neue Orte zu zeigen.

<br clear="right">

**Genauer nachsehen:** Die Seite **Köpfchen** in der Tafflyns-App und im [Webinterface der Basis](#ein-tafflyn-aus-der-ferne-steuern-pflegen-und-warten) zeigt, was es gelernt hat.

![Köpfchen im Webinterface](bilder/webinterface/tafflyn-koepfchen.png)

- **Was gehört zusammen?** Links steht, was es hört oder trifft, rechts, was es danach erwartet. Je dicker der Faden, desto sicherer ist es. Tippe links etwas an.
- **Stimmen:** wen es kennt, wie hoch und wie lebhaft die Stimmen sind und ob es zwei davon verwechseln könnte.
- **Laute und Namen:** welche Laute es schon kann und wie es eure Namen gerade ausspricht.
- **Lieder:** sein eigenes und die seiner Freunde, zum Anhören.
- **Tagesablauf und Wörter:** wann es womit rechnet und welche Wörter oft aufeinander folgen.

- **Geräusche und Melodien:** was es wiedererkennt, wie oft und zu welcher Tageszeit. Hier gibst du ihnen Namen oder lässt sie vergessen ([Geräusche und Melodien](#geräusche-und-melodien)).

![Köpfchen im Zeitraffer: 30 Tage am PC](bilder/firmware/geist_verlauf.png)

## 17. Probelauf mit fertigen Boards

| <img src="bilder/geraete/t-embed.png" width="72" alt=""><br>T-Embed | <img src="bilder/geraete/t-deck.png" width="72" alt=""><br>T-Deck | <img src="bilder/geraete/rundes-geraet.png" width="72" alt=""><br>Rundes Gerät | <img src="bilder/geraete/ohne-display.png" width="72" alt=""><br>Ohne Display |
|:-:|:-:|:-:|:-:|
| <img src="bilder/geraete/basis.png" width="72" alt=""><br>Einfache Basis | <img src="bilder/geraete/display-basis.png" width="72" alt=""><br>Display-Basis | <img src="bilder/geraete/speicherbasis.png" width="72" alt=""><br>Speicherbasis | |
| <img src="bilder/geraete/poststelle.png" width="72" alt=""><br>Poststelle | <img src="bilder/geraete/postkasten.png" width="72" alt=""><br>Postkasten | | |

Du brauchst kein Waveshare-Board und kein Gehäuse, um anzufangen. Diese Boards gehen auch. Was mit * steht, bekommt [keine neue Firmware mehr](#15-geräte-ohne-neue-firmware). Schritt für Schritt in der [Bauanleitung](bauanleitung.md):

| Aufgabe | Board | Bedienung | Stand |
|---|---|---|---|
| Mainmodul (das Wesen) | LilyGO T-Embed CC1101 | Drehrad, OK, Zurück | läuft auf echter Hardware |
| Mainmodul | Waveshare ESP32-S3-Touch-AMOLED-1.75 (rundes Gerät) | Touch | gebaut, noch nicht eingeschaltet |
| Mainmodul | [LilyGO T-Deck oder T-Deck Plus](#bedienung-am-t-deck) | Tastatur, Rollkugel, Touch | läuft auf echter Hardware (T-Deck Plus) |
| Mainmodul [ohne Display](#tafflyn-ohne-display) * | ESP32-S3-Entwicklerboard N16R8 oder N8R8 mit WS2812 | über Basis und Webinterface; am Board BOOT-Taste, Status-LED | gebaut, am Gerät noch ungeprüft |
| Mainmodul mit Mikrofon und Lautsprecher * | ESP32-S3-Entwicklerboard N16R8 oder N8R8, INMP441, MAX98357A | mit der Stimme, sonst wie oben | Versuch, am Gerät noch ungeprüft |
| Basis | ESP32-S3-Entwicklerboard N16R8 mit WS2812, auf Wunsch mit [Display, Ton und Mikrofon](#display-ton-und-sprache-an-der-basis) | BOOT-Taste, Status-LED | Board läuft auf echter Hardware, Display, Ton und Mikrofon ungeprüft |
| [Display-Basis](#display-basis) * | Waveshare ESP32-S3-Touch-LCD-3.5 | Touch, zwei Tasten | gebaut, noch nicht eingeschaltet |
| Poststelle (Modul) * | Heltec Vision Master E290, WiFi LoRa 32 V3, V4, Vision Master T190 | Tasten USER und BOOT | als Modul noch nicht am Gerät geprüft |
| [Postkasten, Postamt (Modul)](#postkasten-und-postamt) * | M5Stack AtomS3 Lite | eine Taste | gebaut, noch nicht eingeschaltet |
| [Speicherbasis (Modul)](#speicherbasis) * | Waveshare ESP32-S3-ETH mit microSD | Status-LED | gebaut, noch nicht eingeschaltet |

### Das runde Gerät im Gehäuse

So sieht das runde Gerät in seinem gedruckten Gehäuse aus. Die Bilder sind gezeichnet, gedruckt wurde das Gehäuse noch nicht.

![Die runde Kapsel von vorne, von der Seite und von hinten](bilder/gehaeuse/kapsel.jpg)

Links ist die USB-C-Buchse zum Laden, oben rechts die goldene PWR-Taste, hinten das Gitter für den Lautsprecher. Eigene Lichter hat das Gerät nicht, abends leuchtet nur das Display (im Bild etwas verstärkt):

![Drei Kapseln am Abend mit Vollmond, Traum und Polarlicht auf dem Display](bilder/gehaeuse/abends.jpg)

Neben der Hauptbasis und der Mini-Basis, deren Gehäuse noch Entwürfe sind:

![Hauptbasis, Mini-Basis und zwei Kapseln im gleichen Maßstab](bilder/gehaeuse/familie.jpg)

### Firmware aufspielen

Per USB macht das der **[Tafflyns Flasher](flasher.md)**, ein eigenes Programm für Windows, macOS und Linux. Bis 1.39.0 war er ein Teil der Tafflyns-App. [Hier lädst du ihn herunter](flasher.md#1-installieren).

1. Board per USB-C anstecken und unter **Boards** deine **Hardware** wählen. Die Liste kommt immer live von GitHub.
2. Den **Port** wählen. **Board erkennen** liest Chip, Speicher und die laufende Version aus und ändert nichts.
3. Beim ersten Mal **Komplett neu** wählen und die Sicherung angeschaltet lassen. Später reicht **Aktualisieren, Spielstand behalten**: Tafflyns, WLAN und Kopplungen bleiben.
4. **Flashen** drücken. Danach startet das Board von selbst.

![Der Tafflyns Flasher mit einem erkannten Board](bilder/flasher/board.png)

Nach dem Flashen der Basis kannst du dort gleich Name, Funkkanal, WLAN und das Passwort fürs Webinterface einrichten. Alles Weitere mit Bildern steht in der [Anleitung zum Flasher](flasher.md).

### Bedienung am T-Embed

| Eingabe | Wirkung |
|---|---|
| Drehrad drehen | zu Hause: streicheln; beim Ei: wärmen; bei den Bildknöpfen: die Reihe drehen; in Listen: Auswahl bewegen oder Wert ändern |
| OK (Drehrad drücken) | zu Hause: Menü öffnen; sonst öffnen und bestätigen |
| OK lang | zu Hause: Zustand zeigen; sonst direkt zurück nach Hause |
| Zurück | eine Ebene zurück; zu Hause: Bildschirm aus |
| Zurück lang | [Power-Menü](#ausschalten-und-neu-starten): Ausschalten, Neustart |

Ist der Bildschirm aus, weckt die erste Eingabe ihn nur auf.

Die Bildknöpfe im Menü laufen ab Version 1.13.0 endlos im Kreis: Nach dem letzten Symbol kommt wieder das erste. Das gewählte steht immer in der Mitte. Listen haben weiterhin Anfang und Ende.

Seit Version 1.24.0 ist die Drehrichtung überall umgekehrt, im Menü, in Listen und bei Werten. Läuft das Rad für dich falsch herum, schalte unter **Einstellungen → Gerät** den Punkt **Rad andersherum** ein.

Der Ring leuchtet gedämpft, wenn es etwas zu sagen gibt: rötlich = krank, orange = Hunger, lila = Artgenosse in der Nähe.

Er zeigt auch den Akku. Jede der acht LEDs steht für ein Achtel, die letzte leuchtet anteilig, mindestens eine ist immer an:

| Anzeige am Ring | Bedeutung |
|---|---|
| füllt sich in Grün, hält kurz, beginnt von vorn | lädt, gefüllt bis zum Ladestand |
| ganzer Ring grün | voll und noch am Strom |
| so viele LEDs wie Ladestand, solange im Menü **Ein/Aus** („Akku 82 %“) oder unter **Einstellungen → Gerät → Über das Gerät** die Zeile **Akku** gewählt ist | grün ab 30 %, orange ab 15 %, darunter rot |

Hat dein Tafflyn beim Laden Hunger oder ist es krank, blinkt das in den Pausen zwischen den Runden. Schläft es, leuchtet die Ladeanzeige nur ein Drittel so hell. Wie hell der Ring insgesamt ist, stellst du mit **LED-Licht** ein, 0 % schaltet ihn aus.

#### LED-Animationen

![Der Ring füllt sich beim Update in Magenta, Arten und Farben zur Auswahl](bilder/led-animationen/uebersicht.png)

Ab Version 1.36.0 zeigen Geräte mit mehreren bunten LEDs vier Vorgänge an, jeden mit seiner eigenen Animation:

| Vorgang | Am Anfang eingestellt | Wann |
|---|---|---|
| **Laden** (nur T-Embed) | Füllen, Grün | das Kabel steckt |
| **Update** | Füllen, Magenta | das Gerät lädt neue Firmware für sich selbst |
| **Abgleich** | Lauflicht, Türkis | eine Sicherung geht vom Tafflyn zur Basis |
| **Umzug** | Funkeln, Gelb | ein Tafflyn zieht um oder wird zurückgeholt |

Es leuchten immer so viele LEDs, wie schon geschafft ist. Du wählst je Vorgang:

- **Art:** Füllen, Atmen, Lauflicht, Funkeln oder Aus.
- **Farbe:** Magenta, Grün, Blau, Türkis, Gelb, Orange, Rot, Weiß, Lila oder Regenbogen.

Eingestellt wird es hier, überall mit bewegter Vorschau:

| Gerät | Ort |
|---|---|
| T-Embed | **Einstellungen → Anzeige → LED-Animationen**, der echte Ring macht mit |
| TafflynOS Mini mit LED-Streifen | **System → Anzeige und Licht**, der Streifen spielt jede Änderung acht Sekunden lang vor |
| Funkbrücke mit Ring oder Streifen (TafflynOS ab 0.5.78) | **System → Funkbrücke**, ganz unten |

![Einstellungen in TafflynOS Mini](bilder/led-animationen/mini.png)

Schläft dein Tafflyn, leuchtet der Ring nur ein Drittel so hell, und der Abgleich bleibt dunkel. Geräte mit nur einer LED haben diese Einstellung nicht.

> Am PC geprüft, auf echten Geräten noch nicht.

Beim ersten Mal suchst du mit dem Drehrad ein Ei aus und bestätigst mit OK. Das Gerät hat keine Uhr mit Batterie: Stelle die Uhrzeit unter **Einstellungen**, oder überlass das der Basis.

Nach dem Schlüpfen fragt dein Tafflyn, ob du Papa oder Mama bist, und schlägt Namen vor. Du sagst Ja, lässt dir einen anderen einfallen, behältst einzelne Silben oder schreibst selbst mit dem Drehrad. Mit Zurück verschiebst du das, dann steht **Namen finden** oben im Menü.

![Alle Bildschirme am T-Embed](bilder/kompakt/uebersicht_170.png)

#### Was du auf dem Bildschirm siehst

Das gilt für T-Embed und T-Deck:

- **Zuhause** steht dein Tafflyn in einer Landschaft. Himmel, Sonne und Mond folgen der Uhr, Wiese, Bäume und Schnee der Jahreszeit. Ohne gestellte Uhr ist es Sommer.
- **Menü, Füttern, Pflegen, Spielen, Erziehen und Gedächtnis** haben große Bildknöpfe. Oben steht groß, was gerade gewählt ist, und darunter, wie es deinem Tafflyn damit geht, zum Beispiel „Ich bin satt“.
- **Ein roter Punkt** an einem Knopf heißt: Dort wartet etwas, zum Beispiel ein Wunsch, Medizin oder ein Update.
- **Jeder Bereich hat seine Farbe,** zum Beispiel Orange fürs Füttern und Grün fürs Pflegen.
- **Pst, es schläft:** Das steht beim Füttern, Spielen, Erziehen und Pflegen, solange dein Tafflyn schläft. Was dann nicht geht, ist grau.

### Bedienung am T-Deck

Gilt für T-Deck und T-Deck Plus, beide bekommen dieselbe Firmware.

| Eingabe | Wirkung |
|---|---|
| Rollkugel rollen | zu Hause: streicheln; beim Ei: wärmen; in Listen: Auswahl bewegen oder Wert ändern; im Tastenfeld: in alle vier Richtungen |
| Eingabetaste oder Leertaste | zu Hause: Menü öffnen; sonst öffnen und bestätigen |
| Rücktaste | eine Ebene zurück; beim Schreiben: Buchstaben löschen; zu Hause: Bildschirm aus |
| Druck auf die Rollkugel | wie die Eingabetaste, lang wie „OK lang“ am T-Embed |
| Touch | wischen und tippen, siehe [unten](#der-touch-am-t-deck) |
| Alt und B | Licht der Tastatur an und aus |
| Finger auf einer Liste ziehen | Liste rollt mit |

Zu Hause und im Menü springen Buchstaben direkt zu einer Seite: **M** Menü, **F** Füttern, **S** Spielen, **P** Pflegen, **E** Erziehen, **W** Wörter, **G** Gedächtnis, **K** Karte, **O** Einstellungen (Optionen), **T** Tafflyn wechseln, **Q** Ein/Aus.

Die Bildknöpfe im Menü laufen ab Version 1.24.0 endlos im Kreis, wie am T-Embed. Du kannst die Reihe mit der Rollkugel oder dem Finger weiterschieben, nach dem letzten Symbol kommt wieder das erste.

Namen tippst du einfach. Umlaute gehen mit **Sym**: Sym und A ist Ä, Sym und O ist Ö, Sym und U ist Ü, Sym und S ist ß. Mit der Eingabetaste bist du fertig.

![Namen tippen am T-Deck](bilder/t-deck/name.png)

#### Mehrere Tafflyns auf einem T-Deck

Auf einem T-Deck können bis zu vier Tafflyns wohnen, zum Beispiel um verschiedene Klassen auszuprobieren. Wach ist immer nur eins. Drück **T** oder öffne **Menü › Tafflyn wechseln** und wähle, wer dran ist. Das T-Deck speichert, startet neu und zeigt das andere. Ein freier Platz beginnt mit einer neuen Ei-Auswahl. Von dort kommst du mit **T** oder über **Tafflyn wechseln** hinter den Eiern zurück.

![Tafflyn wechseln am T-Deck](bilder/t-deck/tafflyns.png)

- Jedes Tafflyn hat seinen eigenen Spielstand, sein Tagebuch, seine Freunde und seine Einstellungen. Ein neues übernimmt beim ersten Mal die Einstellungen des vorigen.
- Für die anderen ist es, als wäre das Gerät aus: Die Zeit läuft weiter, sie werden also auch hungrig.
- Zwei Tafflyns auf demselben T-Deck begegnen sich nicht, weil nur eins wach ist. Zum Treffen brauchst du ein zweites Gerät.
- An der Basis machst du jedes Tafflyn einmal selbst bekannt.
- **Neues Ei** in den Einstellungen betrifft nur das wache Tafflyn. **Werkseinstellungen** am Gerät löschen alle vier, über die Basis nur das wache.

Mehrere T-Decks bekommen alle dieselbe Datei. Jedes würfelt eigene Eier und eine eigene Kennung, und sie erkennen sich per Funk.

**Sehen die Farben aus wie auf einem Negativ?** Manche Displays sind anders gebaut. Schalte unter **Einstellungen → Anzeige** den Punkt **Farben umkehren** ein.

> Laut Hersteller ist der Druck auf die Rollkugel nicht verlässlich, solange das Mikrofon läuft. Nimm dann die Eingabetaste.

Das T-Deck zeigt den Akku nach seiner Spannung an, der Wert ist geschätzt. Das Ladezeichen erscheint nur am Computer, nicht an einem Netzteil. Post über LoRa, GPS und Speicherkarte nutzt dein Tafflyn noch nicht.

Zum Aufspielen schaltest du das T-Deck ein. Findet der Computer es nicht, halte die Rollkugel gedrückt, drücke kurz **RST** und lass die Kugel los. Eine andere Firmware darauf, zum Beispiel Meshtastic, wird dabei ersetzt.

#### Der Touch am T-Deck

Das Wesen kannst du streicheln und antippen. Ein Tipp auf die rechte Seite oder Wischen nach links öffnet das Menü, Doppeltippen den Zustand. Bei den Bildknöpfen öffnet ein Tipp die Seite, Wischen nach links oder rechts blättert weiter, und ein Tipp auf dein Tafflyn führt zurück. In Listen öffnet ein Tipp den Eintrag. Listen und Knopfreihe folgen deinem Finger. Bei Werten macht die linke Hälfte der Zeile weniger, die rechte mehr. Zurück geht es mit einem Wisch nach rechts oder einem Tipp auf die Überschrift.

![Bildschirme am T-Deck](bilder/kompakt/uebersicht_240.png)

### Tafflyn ohne Display

Ein einfaches ESP32-S3-Entwicklerboard genügt für ein vollwertiges Tafflyn, zum Beispiel als zweites oder drittes zum Ausprobieren. Es lebt, denkt, träumt, funkt und trifft Freunde wie jedes andere. Bedient wird es nur im [Webinterface](#18-webinterface-der-basis). Du brauchst also ein zweites Board als Basis, und beide brauchen diese Version.

1. Wähle beim [Aufspielen](#firmware-aufspielen) **Mainmodul** und **ESP32-S3-Entwicklerboard ohne Display**, beim ersten Mal **Komplett neu**.
2. Stecke das Board in der Nähe der Basis an. Nach spätestens einer Minute erscheint im Webinterface auf der Seite **Basis** eine Anfrage von „Ohne Display“. Hast du das Board gerade selbst eingeschaltet, sag Ja.
3. Öffne es und suche dir unter **Zustand** ein Ei aus. Danach pflegst du es dort wie jedes andere.

![Eine Anfrage ohne Display](bilder/webinterface/ohne-display-anfrage.png)

![Ein Ei im Webinterface aussuchen](bilder/webinterface/ohne-display-ei.png)

Liegen auf der Basis Sicherungen, fragt es nach dem Bekanntmachen, ob du eine davon zurückholen möchtest. Solche Fragen stehen im Webinterface über der Seite, mit denselben Knöpfen wie auf einem Display.

![Ein gesichertes Tafflyn zurückholen](bilder/webinterface/ohne-display-frage.png)

| LED | Bedeutung |
|---|---|
| blau, an- und abschwellend | sucht eine Basis oder klopft gerade an |
| zweimal kurz weiß, alle zwei Sekunden | im Webinterface wartet eine Frage auf dich: Anfrage, Ei oder Sicherung |
| kurz blau, alle fünf Sekunden | keine Basis in der Nähe. Es lebt trotzdem weiter |
| kurz rot, alle fünf Sekunden | an der Basis abgelehnt |
| schnell weiß, zehn Sekunden lang | **Melde dich**: Hier bin ich! |
| rötlich, orange, lila | krank, hungrig, Artgenosse in der Nähe |

**BOOT kurz drücken** meldet es neu an der Basis an. Das brauchst du nach einer Ablehnung, für eine andere Basis oder wenn die Basis es vergessen hat.

Gut zu wissen:

- Es funkt dauernd, damit es schnell antwortet. Lass es deshalb am USB-Netzteil.
- Mit Mikrofon und Lautsprecher am Board hört und spricht es auch.
- Ohne Mikrofon lernt es keine Wörter und Stimmen durch Zuhören. Künste, Sätze, Namen und Spiele gehen über das Webinterface.
- Umziehen aufs Handy geht nicht, denn dafür müsste es einen Code anzeigen. Aufheben und an ein anderes Gerät weitergeben geht über die [Sicherungen](#sicherungen-und-zurückholen).
- Es findet nur Basen ohne Gruppen-Passwort, weil du ihm keines eintippen kannst.
- Dein Ja an der Basis ist die einzige Kontrolle. Sag nur Ja, wenn du das Board gerade selbst eingeschaltet hast.
- Leuchtet die LED nie, sitzt sie bei deinem Board vermutlich an einem anderen Anschluss (üblich sind GPIO 48 und 38). Alles andere geht trotzdem.

> Am PC und im Emulator geprüft, auf echter Hardware und mit echtem Funk noch nicht.

### Die LED der Basis

Es leuchtet immer das Wichtigste. Jedes Zeichen hat einen eigenen Rhythmus, du musst die Farbe also nicht erkennen. BOOT kurz drücken heißt „gesehen“, BOOT eine Sekunde halten und loslassen schaltet die LED aus und wieder an, fünf Sekunden halten öffnet das Einrichtungs-WLAN.

![Lichtmuster der Basis](bilder/basis/statuslicht.png)

## 18. Webinterface der Basis

Dieses Kapitel gilt für die Basis mit ESP32. Für den Raspberry Pi gibt es [Kapitel 22](#22-tafflynos-die-basis-auf-dem-raspberry-pi).

Die Basis bringt ihre eigene Oberfläche mit: **TafflynOS Mini**. Du öffnest sie im Browser am PC, Tablet oder Handy, ohne etwas zu installieren. Sie sieht aus wie [TafflynOS](#22-tafflynos-die-basis-auf-dem-raspberry-pi) und wird genauso bedient, nur mit weniger Funktionen, weil auf den ESP32 weniger passt.

![Startseite der Basis](bilder/webinterface/start.png)

Ab 1.24.0 sind Farben, Zeichen, Knöpfe und das Menü am Handy dieselben wie in TafflynOS.

- **Die Bühne** zeigt alle deine Tafflyns unter dem Himmel, der gerade draußen ist, dazu Uhrzeit, Wetter und wann die Sonne auf- und untergeht.
- **Darunter hat jedes Tafflyn seine Karte:** groß sein Display mit dem, was es gerade tut, dazu sein letzter Gedanke oder was ihm fehlt, sein Akku und wie nah es ist. Der grüne Punkt heißt: Es ist in Reichweite. Tipp auf das Display, dann öffnet sich die [Fernbedienung](#fernbedienung-am-runden-display). Das geht, sobald [Basis und Tafflyn sich kennen](#tafflyn-und-basis-bekannt-machen).
- **Auch die Tafflyns aus der App stehen hier** (ab 1.27.0), vom PC und vom Handy, mit dem Vermerk **in der App**. Mehr dazu unter [Tafflyns aus der App](#tafflyns-aus-der-app).
- **Himmel, Zeitung und Flugzeuge** haben ihre eigenen Seiten im Menü. Bis 1.25.0 standen sie in Kürze auch hier. Amtliche Warnungen findest du unter **Zeitung**.
- **Die schmale Leiste am unteren Rand** gibt es auf jeder Seite. Links stehen vier Werte der Basis in kleinen Displays: Prozessor, Temperatur, freier Speicher und Funkpakete. Ihre Kurven laufen live mit und zeigen die letzte Minute, rund drei Sekunden versetzt. Steht dort **–**, antwortet die Basis gerade nicht. Antippen öffnet den Systemmonitor. Boards mit dem klassischen ESP32 haben keinen Temperaturfühler, sie zeigen dort den WLAN-Empfang. Rechts stehen Version und Update-Stand. Am Handy siehst du unten nur die vier Werte, der Rest steht am Ende der Seite.

**Benachrichtigungen in der Kopfzeile (ab 1.38.0):** Neben dem Schriftzug erscheinen kleine Zeichen, wenn eine Warnung, eine Anfrage, neue Post oder ein Update da ist. Sonst ist dort nichts. Sie funktionieren [wie in TafflynOS](#benachrichtigungen-in-der-kopfzeile).

![Kopfzeile von TafflynOS Mini mit offenem Hinweis auf ein Update](bilder/webinterface/mini-benachrichtigungen.png)

Die Aufteilung gibt es ab Version 1.17.0. **Ab 1.25.1 ordnen sich die Kästen selbst:** Sie richten sich danach, wie groß dein Fenster ist und wie viele Tafflyns da sind. Ein oder zwei Tafflyns bekommen große Displays, bei vielen rücken sie enger zusammen. Reicht der Platz nicht, scrollst du nach unten. Auch auf anderen Seiten wie **Post** verteilen sich die Kästen auf die ganze Breite.

<img src="bilder/webinterface/start-handy.png" width="260" alt="Startseite am Handy"> <img src="bilder/webinterface/start-hell.png" width="560" alt="Startseite in hellen Farben">

**Du siehst jedem Tafflyn bei dem zu, was es gerade tut**, mit denselben Animationen wie auf den Geräten: Es schläft, tanzt, singt, schmollt, grübelt, kocht, badet oder erforscht ein fremdes Gerät. Draußen passt die Landschaft zu Tageszeit, Jahreszeit, Feiertag und dem Wetter deiner Basis. Spielen zwei zusammen Ball, Verstecken oder Fangen oder gehen sie ins Schwimmbad, siehst du beide in einem Bild.

![Bola und Momo spielen zusammen Ball](bilder/webinterface/zusammen.png)

Schläft ein Tafflyn, das mit der Basis bekannt ist, siehst du seinen **Traum als Trickfilm** und danach, was es damit verknüpft.

<img src="bilder/webinterface/traum.png" width="170" alt="Traum: Momo und Oma tanzen auf dem Mond"> <img src="bilder/webinterface/traum-netz.png" width="170" alt="Verknüpfungen zum Traum">

Beim links ausgewählten Tafflyn kommen auch **kurze Reaktionen** live an: Es mampft, schüttelt den Kopf, hüpft oder zeigt eine Kunst, meist ein bis zwei Sekunden nach dem Gerät. Dafür brauchen Basis und Tafflyn beide diese Version, und das Tafflyn muss mit der Basis bekannt sein. Hast du im Browser oder Betriebssystem „weniger Bewegung“ eingestellt, stehen die Bilder still.

> Die Bilder stammen aus dem Emulator mit erfundenen Tafflyns und einem nachgebauten Modul. Diese Oberfläche ist neu und lief noch auf keiner echten Basis.

### Tafflyns aus der App

Ab 1.27.0 sieht TafflynOS Mini die Tafflyns aus der Tafflyns-App wie die auf deinen Geräten. App und Mini müssen im selben Heimnetz sein, anmelden musst du dich nicht. Beide brauchen mindestens 1.27.0.

![Startseite mit Tafflyns aus der App](bilder/webinterface/app-tafflyns.png)

**Einmal bekannt machen,** damit du sie von hier aus fernwarten kannst:

1. In der App das Menü auf dem Display des Tafflyns öffnen, die Basis (Häuschen) wählen und dort **Bekannt machen**.
2. App und Basis zeigen dieselbe Zahl mit vier Ziffern. Vergleiche sie und bestätige auf beiden Seiten.

Danach geht fast alles wie bei einem Gerät: füttern, spielen und pflegen an der [Fernbedienung](#fernbedienung-am-runden-display), Einstellungen, Tagebuch, Lernkurve, Sicherungen. Unter **Fernwartung** steht als Gerät **Tafflyns-App**.

![Fernwartung mit Geräten und App](bilder/webinterface/app-fernwartung.png)

- **Nicht möglich** sind Update, Neustart, Ausschalten und Werkseinstellungen. Darum kümmert sich die App selbst.
- **Die App muss laufen.** Am PC reicht sie im Hintergrund, am Handy hilft der Schalter **Immer zu Besuch**.
- **Unterwegs zueinander:** Über die Mini treffen die Tafflyns aus der App auch die auf deinen Geräten.
- Hast du außerdem TafflynOS auf einem Raspberry Pi, erscheinen sie auf beiden.

> Am PC und im Emulator geprüft, mit echten Geräten noch nicht.

### Einrichten mit dem Handy

Eine neue Basis öffnet nach dem Einschalten ihr eigenes WLAN **Tafflyns-Basis**.

1. Mit dem Handy diesen Code scannen oder das WLAN **Tafflyns-Basis** von Hand wählen, Passwort **`einrichten`**.
2. Die Einrichtungsseite öffnet sich von selbst. Falls nicht: im Browser <http://192.168.4.1> öffnen und mobile Daten kurz ausschalten.
3. Dein WLAN wählen, sein Passwort eingeben und ein Passwort für das Webinterface ausdenken. Die Basis kann nur 2,4 GHz.
4. **Verbinden** drücken. Danach das Handy wieder mit deinem normalen WLAN verbinden und <http://tafflyns.local> öffnen. Findet dein Gerät diesen Namen nicht, nimm die Zahlen-Adresse, die die Seite anzeigt.

<img src="bilder/webinterface/einrichten-qr.png" width="200" alt="QR-Code für das WLAN Tafflyns-Basis"> <img src="bilder/webinterface/einrichten-handy.png" width="260" alt="Einrichtungsseite"> <img src="bilder/webinterface/einrichten-fertig.png" width="260" alt="Fertig eingerichtet">

**Schon eine Basis im WLAN?** Dann überspring das alles: [Nimm die neue an der ersten auf](#mehrere-basen-und-die-skizze-deiner-wohnung), sie bekommt das WLAN von dort.

Das Einrichtungs-WLAN schließt sich nach der Einrichtung, sonst nach 15 Minuten. Es öffnet sich wieder:

- wenn du die Basis ohne eingerichtetes WLAN neu einschaltest,
- wenn dein Router 5 Minuten lang nicht erreichbar ist (höchstens einmal in der Stunde),
- wenn du **BOOT 5 Sekunden hältst**, zum Beispiel für einen neuen Router.

**Schutz:** Das Passwort des Einrichtungs-WLANs kennt jeder, der dieses Handbuch liest. Darum verschlüsselt die Seite deine Passwörter zusätzlich. Ist die Basis schon eingerichtet, verlangt sie das Passwort des Webinterface. Nur wer die Taste an der Basis hält, kann es ersetzen.

### Neuer Router oder neues WLAN-Passwort

Gib die neuen Daten nur an **einer** Basis ein: im Einrichtungs-WLAN (oben) oder über USB in der Tafflyns-App. Verknüpfte Basen und Module bekommen sie von dort, verschlüsselt. Das kann ein paar Minuten dauern, die Geräte müssen dafür in Funkreichweite sein.

Aussperren kannst du dich dabei nicht. Jedes Gerät probiert die neuen Daten zuerst und behält die alten. Klappt es nach etwa einer halben Minute nicht, etwa wegen eines Tippfehlers, nimmt es wieder das bisherige WLAN. Du darfst das neue Passwort auch schon eingeben, bevor du es am Router änderst: Fällt das alte WLAN dann aus, nehmen die Geräte das neue.

Ein Modul, das beim Wechsel ausgeschaltet war, fragt später selbst nach. Findet es sein altes WLAN noch, die Basis darin aber nicht mehr, koppelst du es neu.

> Am PC und im Emulator geprüft, mit echten Geräten noch nicht.

### Einrichten am PC

Geht genauso über USB: In der Tafflyns-App unter **Einstellungen → HomeStation** auf **Verbinden** klicken und die Karte **WLAN und Webinterface** ausfüllen.

![Einrichten in der Tafflyns-App](bilder/webinterface/einrichten.png)

Danach reicht der Basis ein USB-Netzteil. Sie bleibt dauerhaft im WLAN, ist nur im Heimnetz erreichbar und holt sich [Uhrzeit, Standort und Wetter](#uhrzeit-standort-und-wetter) und [Updates für die Tafflyns](#firmware-für-die-tafflyns) aus dem Internet, wenn du das nicht ausschaltest. Richte im Router keine Portfreigabe für sie ein: Die Verbindung im Heimnetz ist nicht verschlüsselt.

Hast du zwei Basen im selben WLAN, heißt die zweite von selbst `tafflyns-2.local`.

**Eigener Name:** Unter **System → WLAN und Funk** änderst du mit **Name im Heimnetz ändern** die Adresse, zum Beispiel in `tafflyns-kueche.local`. Erlaubt sind Buchstaben, Ziffern und Bindestriche, höchstens 31 Zeichen. Aus „Tafflyns Küche“ macht die Seite von selbst `tafflyns-kueche`. Ist der Name schon vergeben, hängt die Basis eine Zahl an und zeigt dir die Adresse, die wirklich gilt. Er bleibt nach Neustart und Update. Die Tafflyns-App und die Android-App finden die Basis weiter, wenn sie Version 0.12 oder neuer haben. Verbundene Module erfahren den Namen sofort, andere fragen nach etwa fünf Minuten nach.

### Neu starten, ausschalten, Werkseinstellungen

<img src="bilder/webinterface/werkseinstellungen-handy.png" width="220" align="right">

Unter **System → Allgemein**:

| Knopf | Was passiert |
|---|---|
| **Neu starten** | Die Basis sichert alles und ist nach etwa zehn Sekunden wieder da |
| **Ausschalten** | Sie sichert alles und schläft. Aus der Ferne wecken geht nicht: Drück **BOOT** oder zieh kurz den Strom ab |
| **Werkseinstellungen** | Löscht WLAN, Passwörter, Namen, Einstellungen, bekannte Tafflyns, Module, verknüpfte Basen und Räume. Danach richtest du sie [mit dem Handy](#einrichten-mit-dem-handy) neu ein. Die Sicherungen der Tafflyns bleiben, solange du den Schalter dafür anlässt |

Während die Basis ein Update überträgt, geht keins davon. Bei Modulen findest du **Neu starten** auf der Seite des Moduls.

> Am PC und im Emulator geprüft, auf echter Hardware noch nicht.

### Die Seiten

Das Menü steht oben, auf dem Handy unten. Hat ein Bereich mehrere Seiten, stehen sie links, auf dem Handy als Reiter. **System** ist eine einzige Liste mit Suche, in der unter jedem Punkt steht, was gerade gilt. Auf dem Handy siehst du erst die Liste, dann die Seite, und der Pfeil führt zurück. Was deine Basis nicht kann, steht auch nicht im Menü.

| Bereich | Was du dort machst |
|---|---|
| **Basis** | die Startseite mit allen Tafflyns, die die Basis hört |
| **Tafflyns Welt** | deinen Tafflyns in ihrer Stadt zusehen, siehe [unten](#tafflyns-welt-auf-der-basis) |
| **Tafflyns** | ein einzelnes Tafflyn versorgen, verstehen und steuern: Pflege, [Lernen](#die-lernkurve), [Tagebuch](#das-tagebuch-lesen), Freizeit, Freunde, Lebensraum |
| **Himmel** | Wetter, Sonne, Mond, Planeten und Flugzeuge, siehe [unten](#himmel-sonne-mond-und-flugzeuge) |
| **Zeitung** | [Warnungen und Schlagzeilen](#die-zeitung) aus deiner Gegend |
| **Post** | [Briefe an Freunde](#briefe-in-die-ferne) in anderen Wohnungen, dazu das Archiv |
| **Radio** | [echte Radiosender](#radio-aus-dem-internet) suchen und auf den Tafflyns abspielen |
| **System** | für das gewählte Tafflyn **Einstellungen**, **Update und Wartung** und **Protokoll**, für die Basis [ihre Einstellungen, Dienste und Geräte](#einstellungen-der-mini-basis), **Systemmonitor** mit Kurven, [**Fernwartung**](#ein-tafflyn-aus-der-ferne-steuern-pflegen-und-warten), **Aussehen und Anmeldung** (hell oder dunkel, Passwort, abmelden) |

![Systemmonitor mit Kurven](bilder/webinterface/monitor.png)

**Cache aufräumen** steht unten im Systemmonitor. Die Basis vergisst dann Schlagzeilen, Funde aus Wikipedia, Flugzeuge, Treffer der Sendersuche und Reste alter Versionen, und zeigt, wie viel Speicher das gebracht hat. Was sie braucht, holt sie gleich neu. Tafflyns, Sicherungen, Briefe, Warnungen und Einstellungen bleiben.

### Einstellungen der Mini-Basis

Ab Tafflyns 1.31.0 hat jedes Thema seine eigene Seite, und **System** zeigt nur, was deine Basis hat und was eingeschaltet ist.

![Einstellungen der Mini-Basis](bilder/webinterface/mini-einstellungen.png)

| Gruppe | Was dort steht |
|---|---|
| **Basis** (lila) | Allgemein, WLAN und Funk, Anzeige und Licht, Ton, Sprache, Internet und Standort, Ansichten |
| **Dienste** (blau) | Zeitung, Radio, Nachschlagen, Flugzeuge, TafflynMesh |
| **Geräte** (grün) | deine Tafflyns, TafflynOS und Uhren, jedes verbundene Modul, Matrix-Uhr, Badges |
| **Technik** | Updates, Systemmonitor, Fernwartung, Aussehen und Anmeldung |

**Etwas fehlt in der Liste?** Dann ist es aus oder gerade nicht verbunden. Tipp ganz oben auf **Hinzufügen**:

- **Geräte:** ein neues Modul suchen, ein Badge verbinden, und wie du Tafflyns und TafflynOS bekannt machst.
- **Dienste:** alles, was ausgeschaltet ist, mit einem Schalter. Eingeschaltet erscheint es sofort in der Liste.
- **Gerade nicht da:** gekoppelte Module ohne Verbindung. Melden sie sich wieder, stehen sie von selbst in der Liste.

![Hinzufügen](bilder/webinterface/mini-hinzufuegen.png)

**Post** und **Zeitung** stehen oben im Menü nur, wenn du sie eingerichtet hast.

<img src="bilder/webinterface/mini-einstellungen-handy.png" width="260" alt="Die Einstellungen am Handy">

> Am PC und im Emulator geprüft, auf echter Hardware noch nicht.

### Seiten anordnen auf der Mini-Basis

Unter **System**, **Ansichten** bestimmst du, was auf Startseite, Himmel, Zeitung und Post steht, in welcher Reihenfolge, und wie das Menü neben deinem Tafflyn sortiert ist. Zieh die Zeilen am Griff, mit dem Schalter blendest du etwas aus. Es funktioniert wie in [TafflynOS auf dem Raspberry Pi](#seiten-anordnen-ansichten). Das geht ab Tafflyns 1.27.0.

![Ansichten auf TafflynOS Mini, Reiter Himmel](bilder/webinterface/ansichten.png)

Amtliche Warnungen erscheinen immer, auch wenn die Schlagzeilen aus sind.

### Himmel, Sonne, Mond und Flugzeuge

![Seite Himmel](bilder/webinterface/himmel-seite.png)

- **Sonne:** Auf- und Untergang, höchster Stand, Tageslänge. **Mond:** Phase, beleuchteter Teil, nächster Voll- und Neumond. **Planeten:** welche heute Abend zu sehen sind und wo. Das rechnet dein Browser selbst, die Basis braucht dafür nur ihren Standort.
- **Flugzeuge** im Umkreis von 50 km, mit Rufzeichen, Typ, Höhe, Tempo und Richtung. Ab Werk ist das aus, denn der Dienst **adsb.fi** erfährt dabei den Standort der Basis auf etwa einen Kilometer genau. Schalte es auf der Seite **Himmel** ein. Geholt wird nur, solange jemand hinsieht.
- Nicht jedes Flugzeug ist dabei: Der Dienst lebt von Freiwilligen mit Empfängern.

### Display, Ton und Sprache an der Basis

Eine Basis mit dem **ESP32-S3 N16R8** kann mehr als funken: Schließ ein kleines Display, einen Lautsprecher, einen LED-Streifen und ein Mikrofon an, ganz wie du magst. Jedes Teil darf fehlen, die Firmware ist dieselbe. Teile und Anschlüsse stehen in der [Bauanleitung](bauanleitung.md#mini-basis-mit-display-und-sprache).

![Was das Display der Mini-Basis zeigt](bilder/webinterface/mini-display.png)

| Teil | Was es tut |
|---|---|
| **Display** | zeigt Himmel, Uhrzeit und wer da ist, dazu Meldungen, Kopplungszahl und den Weg ins WLAN |
| **Lautsprecher** | spielt Klänge, auf Wunsch einen Stundengong, und spricht die Antworten von TafflynOS |
| **LED-Streifen** | leuchtet wie die [LED der Basis](#die-led-der-basis). Weiß heißt: hört zu. Türkis heißt: TafflynOS arbeitet. Updates, Abgleich und Umzug zeigt er als [LED-Animation](#led-animationen) |
| **Mikrofon** | hört auf den Namen, den du beibringst, und nimmt danach einen Satz auf |

**Sprachbefehle einrichten:** Verstehen kann sie nur [TafflynOS](#22-tafflynos-die-basis-auf-dem-raspberry-pi) auf dem Raspberry Pi. Die Mini-Basis reicht deine Worte dorthin weiter.

1. In TafflynOS auf der Seite **Sprache** ein Gehör und eine Stimme einrichten.
2. An der Mini-Basis **System → Sprache** öffnen und auf **Mit TafflynOS verbinden** tippen. Die Funkbrücke muss in Reichweite sein.
3. Beide zeigen eine Zahl mit vier Ziffern. Ist es dieselbe, bestätige sie in TafflynOS und an der Mini-Basis, dort im Browser oder kurz mit **BOOT**.
4. Auf **Namen beibringen** tippen und dreimal den Namen sagen, jeweils mit kurzer Pause.
5. „Nemo, mach das Licht an“, mit oder ohne Pause hinter dem Namen.

![Einstellungen für die Sprache](bilder/webinterface/mini-sprache.png)

- **Ohne den Namen verlässt kein Ton das Gerät.** Hast du noch keinen beigebracht, hört es gar nicht zu.
- **Lautstärke und Stundengong** stehen unter **Ton**, die Helligkeit unter **Anzeige und Licht**. Steht das Bild auf dem Kopf, hilft dort **Ausrichtung**.
- Meldet die Karte **Kein Mikrofon gefunden**, prüfe die Kabel und starte die Basis neu.

> Am PC geprüft, auf echter Hardware noch nicht. Teste zuerst nur ein Teil nach dem anderen.

### Heltec T190: Basis mit Farbdisplay und LoRa

Auf dem **Heltec Vision Master T190** (Ausführung für 868 MHz) läuft TafflynOS Mini mit eigenem Farbdisplay und eigenem LoRa-Funk. Alles, was die anderen Mini-Basen können, kann es auch, nur ohne Lautsprecher und Mikrofon. Dafür liegt [Tafflyns Welt](#tafflyns-welt-auf-der-basis) fest darauf und braucht kein Internet.

![Die Seiten des Displays quer und hochkant](bilder/webinterface/mini-t190-display.png)

> **Schraube zuerst die LoRa-Antenne an, dann kommt der Strom.** Ohne Antenne kann der Funkchip kaputtgehen.

1. In der [Einrichtungsseite](#firmware-aufspielen) **TafflynOS Mini** und dann **Heltec Vision Master T190 mit LoRa 868** wählen.
2. Das Display zeigt, wie du es ins WLAN bringst. Danach geht alles wie bei jeder [Mini-Basis](#einrichten-mit-dem-handy).
3. Unter **System → Anzeige und Licht** stellst du die Ausrichtung ein: quer oder hochkant, je in zwei Richtungen. Das Bild ordnet sich neu.

Die Taste **USER** blättert: Start, Tafflyns, Wetter, Funkland und Systemwerte. Nach 45 Sekunden kommt wieder die Startseite. Kopplungszahl, WLAN-Hilfe und die Warnung vor leerem Akku erscheinen von selbst.

![Koppeln, Einrichten und Akku fast leer](bilder/webinterface/mini-t190-situationen.png)

**Der Repeater:** Das T190 ist zugleich ein Repeater im [MeshCore](https://meshcore.co.uk)-Netz. Es gibt fremde Pakete weiter und verlängert so die Reichweite für alle in der Nähe. Name, Sendeleistung und ob es weitergibt, stehen unter **System → LoRa und Repeater**. Ab Werk gelten die in Europa üblichen Werte (869,618 MHz, SF8, 14 dBm), und es sendet höchstens ein Zehntel der Zeit.

**Die Seite Funkland** steht nur bei Basen mit diesem Funk im Menü:

![Seite Funkland](bilder/webinterface/mini-funkland.png)

- **Umkreis:** innen die Stationen, die dein T190 selbst hört, weiter außen alle, die andere weitergeben.
- **Gerade unterwegs:** die letzten Pakete, gehört oder gesendet.
- **Stationen:** Tipp auf eine Zeile für Kennung, Empfang und **Ping**. Ein Ping misst, wie schnell sie antwortet.
- **Nachbarn suchen** ruft alle in Hörweite. Antworten können Repeater, Räume und Sensoren mit aktueller MeshCore-Firmware.

**Verbindung zu TafflynOS:** Trag unter **System → Hinzufügen → TafflynMesh** denselben MQTT-Server und dasselbe Geheimwort ein wie im Funkland von TafflynOS. Dann reichen beide Netze ihre Pakete weiter, und Briefe deiner Tafflyns kommen auch ohne Internet über den Funk an.

Das Gehäuse der Poststelle passt, mit `front_t190.stl`: [Bauanleitung](bauanleitung.md#8-mit-heltec-v3-v4-oder-t190).

> Am PC geprüft, auf einem echten T190 noch nicht.

### Tafflyns Welt auf der Basis

![Tafflyns Welt im Webinterface](bilder/webinterface/welt.jpg)

Dieselbe Stadt wie in TafflynOS, mit deinen Tafflyns, dem Wetter und der Zeitung deiner Basis. Ziehen dreht, zwei Finger oder Mausrad zoomen, antippen öffnet. Der Kompass unten links zeigt die Himmelsrichtung. Junge Tafflyns wachsen in ihrer Kapsel auf, erwachsene haben eine Wohnung und einen Beruf.

- **Auf dem Heltec T190 liegt sie fest auf dem Gerät** und läuft auch ohne Internet.
- **Bei allen anderen Mini-Basen kommt sie aus dem Internet:** Ab 1.24.0 holt dein Browser die Welt von GitHub, rund 540 KB, und merkt sie sich. GitHub erfährt dabei deine Internetadresse. Die Daten deiner Tafflyns bleiben im Heimnetz. Der Browser prüft die Datei vor dem Start: Passt sie nicht genau zu deiner Firmware, öffnet er sie nicht.
- **„Tafflyns Welt ließ sich nicht laden“:** Prüf zuerst, ob dein Gerät Internet hat. In den Versionen 1.27.0 bis 1.30.0 lag es an einer fehlenden Datei bei GitHub, die inzwischen da ist. Dein Browser hat sich den Fehlschlag gemerkt: Drück Strg+Umschalt+Entf, lösch für **Gesamte Zeit** die **Bilder und Dateien im Cache** und lade die Seite neu. Ab 1.31.0 ist das nicht mehr nötig.
- **Landschaft wie zu Hause:** Dein Browser fragt einmal, ob er Berge, Gewässer und Wälder deiner Gegend holen darf. Er merkt sie sich nur auf diesem Gerät.
- Kino, Satelliten und der Umzug in die Welt gibt es nur mit TafflynOS auf dem Raspberry Pi.

Zeitraffer, Eier legen und das Gerät zum Schütteln am Bildschirm gibt es nur in der Tafflyns-App: Hier siehst du die Tafflyns auf deinen Geräten.

Ein graues Tafflyn heißt: Die Basis kennt erst seine Gestalt, noch nicht seine Farben. Tafflyns ab Firmware 1.0.0 (und die Testfassungen ab 0.1.0) stellen sich der Basis kurz nach der Ankunft von selbst vor. Bleibt es grau, aktualisiere das Tafflyn.

### Radio aus dem Internet

Für die Basis mit ESP32. Mit einem Raspberry Pi geht es anders: [Radio mit TafflynOS](#radio-mit-tafflynos).

Deine Basis holt echte Radiosender aus dem Internet und schickt sie live per Funk zu deinen Tafflyns. Die Tafflyns selbst brauchen dafür kein WLAN.

![Seite Radio mit laufendem Sender, Zuhörern und gemerkten Sendern](bilder/webinterface/radio.png)

| Deine Basis | Radio | Wer hören kann |
|---|---|---|
| 3,5-Zoll-Basis | ja | alle Tafflyns mit Lautsprecher |
| Einfache Basis | nein | – |

1. Öffne im Webinterface **System → Radio** und tippe auf **Sender in der Nähe**. Oder such nach dem Namen.
2. Tippe auf einen Sender. Mit **Merken** kommt er in deine Liste, bis zu acht passen hinein. Der Papierkorb entfernt ihn wieder.
3. Öffne oben in der Leiste **Radio**. Dort wählst du zwischen deinen gemerkten Sendern und schaltest unter **Wer hört zu?** das Radio bei einem Tafflyn ein.

![Einstellungen für Radio: gemerkte Sender und die Suche](bilder/webinterface/mini-radio-einstellungen.png)

**Am Tafflyn:** Im Menü unter **Basis** gibt es **Radio hören** und **Nächster Sender**. Der schaltet durch deine gemerkten Sender. Ist noch keiner ausgesucht, nimmt die Basis den beliebtesten in der Nähe.

![Menü am Tafflyn mit Radio](bilder/firmware/radio-menue.png)

**Von selbst:** Merkt dein Tafflyn, dass deine Basis Radio kann, schaltet es ab und zu selbst einen Sender ein, tanzt dazu und macht wieder aus.

**Gut zu wissen:**

- Mehrere Tafflyns hören immer denselben Sender.
- Solange das Radio läuft, hört dein Tafflyn dir nicht zu. Bei weniger als 15 % Akku geht es aus.
- Es gehen nur Sender, die MP3 senden. Andere zeigt die Suche nicht an.
- Für „In der Nähe“ erfährt das Verzeichnis radio-browser.info, wo deine Basis steht, auf rund 10 km genau. Suchst du nach dem Namen, erfährt es den Ort nicht.
- Basis und Tafflyn brauchen beide diese Version.

> Am PC und im Emulator geprüft, auf echter Hardware noch nicht. Die Sender auf dem Bild sind erfunden.

### Uhrzeit, Standort und Wetter

Sobald die Basis im WLAN ist, holt sie sich die genaue Uhrzeit, findet ungefähr heraus, wo sie steht, und zeigt auf den Seiten **Himmel** und **Zeitung** das Wetter dort: jetzt, heute und morgen, mit Hinweis, wenn es bald regnet. Einrichten musst du nichts.

![Wetter auf der Seite Zuhause](bilder/webinterface/wetter.png)

Unter **System → Internet und Standort**:

- **Standort eintragen**, wenn der geschätzte nicht stimmt. Er kommt aus der Internetadresse und liegt manchmal in der nächsten größeren Stadt. Koordinaten bekommst du auf den meisten Landkarten im Internet mit einem Rechtsklick. Mit **Automatisch ermitteln** geht es zurück zur Schätzung.
- **Jetzt aktualisieren** holt sofort neues Wetter, höchstens einmal je Minute. Von selbst passiert das alle 30 Minuten.
- **Aus dem Internet holen** schaltet alles aus, auch das Suchen nach Updates und das [Nachschlagen für die Tafflyns](#frisch-nachgeschlagen). Die Uhrzeit kommt dann wieder von PC, Handy oder einem Tafflyn.

<img src="bilder/webinterface/wetter-einstellungen.png" width="307" alt="Uhrzeit, Standort und Wetter in den Einstellungen der Basis">

**Wer erfährt was?** Die Dienste für Uhrzeit, Standort (freeipapi) und Wetter (Bright Sky) sehen die Internetadresse deines Anschlusses, wie jede Webseite, die du öffnest. Der Wetterdienst bekommt dazu den Standort, auf etwa einen Kilometer gerundet. Wikipedia und Wikibooks sehen, welche Seite gefragt ist und dass eine Tafflyns-Basis fragt. Macht deine Basis eine [Zeitung](#die-zeitung), erfährt der Warndienst des Bundes euren Landkreis, und die eingetragene Zeitung sieht die Internetadresse. Namen, Daten deiner Tafflyns oder Passwörter verlassen dein Haus nicht.

**Gut zu wissen:** Die Daten stammen vom Deutschen Wetterdienst. Am genauesten sind sie in Deutschland, anderswo gibt es sie für viele größere Orte. Die Uhr läuft immer nach mitteleuropäischer Zeit.

> Die Bilder stammen aus dem Emulator mit erfundenem Wetter. Auf echten Geräten ist diese Funktion noch nicht geprüft.

### Wetter, Sonne und Mond auf den Tafflyns

Deine Basis sagt den Tafflyns über Funk, wie es draußen ist. Sie brauchen dafür kein Internet und sagen es sich gegenseitig weiter, auch einem Tafflyn, das die Basis gerade nicht hört.

![Sonne, Sonnenuntergang, Regen, Schnee, Gewitter, Vollmond, Sichel und Polarlicht auf dem runden Display](bilder/firmware/himmel.png)

![Dieselben acht Himmel auf dem T-Deck](bilder/firmware/himmel_t_deck.png)

- **Das Startbild zeigt den Himmel draußen:** Sonnenstand, Mondphase, Wolken, Regen, Schnee, Nebel und Gewitter, dazu die Temperatur. Ohne Basis folgt es wie bisher nur der Uhrzeit.
- **Sie bemerken es von selbst:** Sonnenaufgang und Sonnenuntergang bei dir, Vollmond, Regen, Schnee, Gewitter und Polarlicht. Kommt bald Regen, sagen sie dir das. Jedes davon höchstens einmal am Tag.
- **Wetterdienst, Hausblatt und Wetterbericht im Fernsehen** nehmen dasselbe Wetter.
- **Was du brauchst:** Basis und Tafflyn mit dieser Version. Die Basis ist im WLAN und kennt ihren Standort. Mit dem Raspberry Pi: das Modul **Wetter** mit deinem Ort und eine Funkbrücke auf dem neuesten Stand. Polarlicht gibt es mit dem Modul **Himmel**.
- **Bewegt, ruhig oder aus:** Wiese und Himmel stehen ab Tafflyns 1.33.0 auch auf dem runden Gerät hinter deinem Tafflyn. Am Gerät stellst du das unter **Einstellungen → Anzeige → Hintergrund** um. **Ruhig** zeigt dasselbe Bild ohne Bewegung, **aus** ist schwarz (am T-Deck und T-Embed ein schlichter Hintergrund). Beim Laden bleibt der Bildschirm dunkel.
- **Aus der Ferne:** In TafflynOS (ab 0.5.75) unter **Tafflyns → Hintergrund**, in TafflynOS Mini unter **Fernsteuern → Einstellen → Hintergrund**. Beides geht auch im Basis-Modus der App.
- **Ist die Basis fort,** gilt das Wetter noch drei Stunden. Sonne und Mond rechnet das Tafflyn selbst weiter, bis es neu startet.
- **Euer Standort:** Über Funk geht er nur auf rund 100 km genau.

![Reiter Hintergrund in TafflynOS](bilder/tafflynos/hintergrund.png)

![Hintergrund am runden Gerät, am T-Deck und am T-Embed einstellen](bilder/firmware/hintergrund-einstellen.png)

**Himmel vom Handy:** In der Handy-App findest du unter **Einstellungen → Himmel und Hintergrund**, was sie den Geräten mitgibt. Schalte dafür unter **Ort und Internet** das Internet ein und such deinen Ort. Das [Badge](#rundes-badge) bekommt Ort (nur auf rund 100 km genau) und Wetter jedes Mal, wenn du es verbindest, und zeigt sie ab Badge-Firmware 4.0. Das Wetter gilt drei Stunden. Ohne Ort zeigt es Tag, Nacht und Mondphase nach seiner Uhr.

<img src="bilder/handy/hintergrund.png" width="240" alt="Himmel und Hintergrund in der Handy-App">

> Nur am PC geprüft, auf echten Geräten noch nicht.

Quelle: Deutscher Wetterdienst.

> Am PC geprüft, auf echten Geräten noch nicht.

### Mitlesen: was es tut, denkt und träumt

Auf der Seite **Basis** steht bei jedem Tafflyn, was es gerade macht, und als Sprechblase sein letzter Gedanke, Traum oder Satz. Dasselbe steht auf den Seiten eines Tafflyns links unter seinem Bild. Mit **Öffnen** kommst du auf die Seite **Zustand**, dort zeigt **Mitlesen** die letzten Momente der Reihe nach.

![Mitlesen im Webinterface](bilder/webinterface/mitlesen.png)

- **Das Alter steht immer dabei.** Ein Tafflyn spart Strom und meldet sich nur etwa einmal in der Minute. „vor 40 Sekunden“ heißt: So lange ist es her.
- **Live wird es, solange du die Seite eines Tafflyns offen hast.** Dann bleibt sein Funk an und Neues kommt nach ein bis zwei Sekunden. Das kostet Akku, nach zwei Minuten ohne Bedienung wird es wieder ruhiger.
- **Gedanken und Träume** kommen verschlüsselt und nur von Tafflyns, die mit der Basis [bekannt](#tafflyns-mit-der-basis-bekannt-machen) sind. Bei allen anderen siehst du, was sie tun und wie die Stimmung ist.
- Die Basis merkt sich je Tafflyn die letzten zehn Momente, bis sie neu startet.

Basis und Tafflyn brauchen dafür beide eine Version nach 0.9.0. Denselben Blick gibt es in der [Tafflyns-App](#der-basis-modus) und auf dem [Handy](#zu-hause-nachsehen).

> Am PC mit gestörtem Funk und im Emulator geprüft, zwischen echten Geräten noch nicht.

### Die Lernkurve

Unter **Lernen**, Reiter **Lernkurve**, siehst du, wie dein Tafflyn klüger wird. Die Werte kommen aus dem [Tagebuch](#das-tagebuch-lesen), darum geht es auch, wenn es schläft oder unterwegs ist. Jede Nacht kommt ein Punkt dazu.

![Lernkurve in der Tafflyns-App](bilder/app/lernkurve-hell.png)

- **Vier Kacheln:** Köpfchen, Wörter, Verknüpfungen und Trefferquote, jeweils mit der Veränderung in den letzten sieben Tagen. Tippe eine an, dann zeigt das große Bild sie im Verlauf.
- **Großes Bild:** 7 Tage, 30 Tage oder alles, höchstens 90 Tage. Fahr mit Maus oder Finger darüber, um einen Tag abzulesen. Gestrichelt steht, wann es sich entwickelt hat.
- **Trefferquote:** Jeden Tag vermutet dein Tafflyn, wann es Futter gibt oder gespielt wird. Sie zeigt, wie oft es richtig lag, und reicht nur so weit zurück, wie Blätter auf der Basis liegen.
- **Darunter:** die Woche in Zahlen mit dem besten Lerntag, was es neu verknüpft hat, und seine Meilensteine.

Verknüpfungen können auch weniger werden: Im Schlaf vergisst es, was nicht mehr stimmt.

### Das Tagebuch lesen

Jedes Tafflyn führt Protokoll wie in einem Experiment: ein Blatt je Tag. Legt es sich schlafen, holt die Basis das Blatt. Danach kannst du es unter **Tagebuch** lesen, auch wenn das Tafflyn schläft oder unterwegs ist.

![Tagebuch im Webinterface](bilder/webinterface/tafflyn-tagebuch.png)

| Karte | Was sie zeigt |
|---|---|
| **Gedanken und ihr Ursprung** | was es gedacht hat und warum: ein Bedürfnis, eine Erinnerung, eine Erfahrung. „Einfall“ heißt, es gab keinen Anlass |
| **Schlaf und Träume** | was es geträumt hat, aus welchen Erinnerungen, wie viel es wiederholt und vergessen hat |
| **Gedankenverknüpfungen** | welche Begriffe heute stärker zusammengehören. Gepunktet ist neu |
| **Im Schlaf gelernt** | dieselben Verbindungen mit Vorher und Nachher |
| **Vermutungen geprüft** | womit es gerechnet hat, wie sicher es war und ob es so kam |
| **Erlebnisse**, **Messreihe** | was passiert ist und wie es ihm jede Stunde ging |

- **Blättern:** mit den Pfeilen oder der Auswahl oben. Wie es über die Tage klüger wird, zeigt die [Lernkurve](#die-lernkurve).
- **Blätter holen und speichern** klappt die Knöpfe dafür auf. **Neueste Blätter holen** fragt das Tafflyn sofort. **Alle Tage im Tafflyn** zeigt auch ältere Tage und den laufenden: Das Tafflyn bewahrt ein Jahr auf, die Basis je nach Platz einen bis 30 Tage. Ältere kommen per Funk, das dauert etwas.
- **Tag als Bericht** speichert das Blatt als Text, **Alle Tage als Daten** alle Tage, die auf der Basis liegen oder die du schon geöffnet hast, als JSON-Datei für eigene Auswertungen.
- **Am Handy** gibt es Tagebuch und Lernkurve auch, in der Tafflyns-App unter **Lernen**. Solange die App zu ist, schreibt dein Tafflyn dort nichts auf.
- Beim Umzug in ein anderes Gerät oder aufs Handy reisen nur der laufende Tag und die Köpfchen-Kurve mit. Speichere vorher, was du behalten möchtest.

In der Tafflyns-App gibt es dieselbe Seite für die Tafflyns, die am PC wohnen. Basis und Tafflyn brauchen dafür beide diese Version.

> Am PC mit gestörtem Funk und im Emulator geprüft, zwischen echten Geräten noch nicht.

### Ein Tafflyn aus der Ferne steuern, pflegen und warten

Unter **System → Fernwartung**, stehen alle bekannten Tafflyns untereinander: Akku, Empfang, wann die Basis sie zuletzt gehört hat und ob eine neue Firmware bereitliegt. Von dort startest du **Update** (auch für alle zusammen), rufst eins mit **Melde dich** oder gehst zu **Steuern** und **Wartung**.

![Fernwartung aller Tafflyns](bilder/webinterface/fernwartung.png)

#### Fernbedienung am runden Display

Tipp auf der Seite **Basis** auf das Display eines Tafflyns. Es öffnet sich groß, daneben oder am Handy darunter stehen seine Werte: Gesundheit, Hunger, Energie, Laune, Akku, Empfang und was es gerade denkt.

![Fernbedienung am runden Display](bilder/webinterface/fernbedienung.png)

Rund um das Display läuft der **Statusring** wie am Gerät: oben die Uhr, dann im Uhrzeigersinn Akku, Hygiene, Hunger, Laune und Energie. Ein Ei zeigt rechts den Akku und links den Weg bis zum Schlupf. **Ein grauer Bogen** heißt: Diesen Wert kennt die Basis noch nicht oder er ist über eine halbe Stunde alt. Solange die Startseite offen ist, fragt sie jedes Tafflyn etwa alle fünf Minuten.

Du bedienst es wie das Gerät in der Hand:

| Geste | Was passiert |
|---|---|
| **tippen** | streicheln |
| **lange drücken** oder vom Rand wischen | Menü öffnen: füttern, spielen, erziehen, pflegen, lernen und mehr |
| **nach rechts wischen** | zurück |

**Das Menü ist das des Geräts:** Ein Tafflyn auf einem Gerät oder in der App zeigt das Menü des runden Geräts, ein Tafflyn auf dem Badge das Menü des Badges, mit denselben Zeichen am selben Platz. T-Deck und T-Embed haben ein eckiges Display, hier bekommen auch sie das runde Menü. Das gilt ab Tafflyns 1.36.0 (TafflynOS Mini) und TafflynOS 0.5.77.

![Menü des runden Geräts in der Fernbedienung](bilder/webinterface/fernbedienung-menue.png)

- **Matte Punkte** gehen gerade nicht oder nur am Gerät selbst, zum Beispiel ein Spiel, das du mit dem Finger spielst. Tipp darauf, dann steht da, warum.
- **Basis** in der Mitte öffnet, was nur aus der Ferne geht: Ball spielen, singen, einen Witz erzählen, Freizeit und **Finden**.

Jeder Auftrag geht per Funk an das echte Gerät. Schläft es gerade oder ist es weg, sagt dir die Seite das.

#### Die Seiten eines Tafflyns

Für ein einzelnes Tafflyn wähle es oben aus oder tipp es auf der Seite **Basis** an. Es muss mit der Basis bekannt, eingeschaltet und in Funkreichweite sein. Das geht nur in deinem Heimnetz, von unterwegs nicht.

Um Strom zu sparen, hört ein Tafflyn nur ab und zu hin. **Die erste Antwort kann deshalb gut eine Minute dauern**, danach geht es schnell. Schau nur so lange zu, wie du es brauchst: Das Funken kostet Akku. Nach zwei Minuten ohne Bedienung fragt die Seite seltener nach. Wie alt die Angaben sind, steht oben neben der Uhr, **Auffrischen** fragt sofort nach.

| Seite | Was du dort machst |
|---|---|
| **Zustand** | sehen, wie es ihm geht, füttern, spielen, waschen, Licht aus, Namen geben |
| **Fernsteuern** | füttern, waschen und loben, singen, einen Witz erzählen, Zeitung lesen, spazieren, kochen, duschen, baden, Radio hören oder fernsehen lassen, einen Freund zum Spielen oder ins Schwimmbad einladen, etwas ausrichten lassen, dich erinnern lassen, Ton und Helligkeit ändern, das Tafflyn wiederfinden |
| **Charakter** | Wünsche erfüllen, Vorlieben ansehen, Streit schlichten ([Kapitel 16](#charakter-eigener-wille-und-freundschaften)) |
| **Köpfchen** | nachsehen, was es gelernt hat: Verknüpfungen, Stimmen, Laute, Namen, Lieder, Wörter ([Kapitel 16](#wie-viel-köpfchen-hat-mein-tafflyn)) |
| **Üben** | Künste rufen und gleich belohnen, Sätze sagen, Wörter ansehen. Neue Wörter lernt es nur am Gerät, denn dazu muss es dich hören |
| **Spielen** | Partien gegen dein Tafflyn ([Kapitel 16](#spiel-gegen-dein-tafflyn)). Gespielt wird im Browser, das kostet keinen Funk |
| **Stil** | Haare, Kleidung, Schmuck und Make-up vorschlagen ([Kapitel 16](#stylen-haare-kleidung-und-make-up)) |
| **Hobbys** | Hobbys und Schatztouren vorschlagen, Werke und Schätze ansehen ([Kapitel 16](#hobbys-schätze-und-wissen)) |
| **Menschen** | Personen vorstellen, umbenennen oder vergessen lassen. Gesprochen wird direkt mit dem Tafflyn |
| **Freunde** | Artgenossen, Sammelkarten und Funk-Statistik |
| **Entdeckungen** | fremde Funkgeräte ansehen, benennen, vergessen und weiter erforschen lassen ([Kapitel 16](#fremde-funkgeräte-entdecken)) |
| **Lebensraum** | gelernten Orten Namen geben |
| **Einstellungen** | Nachtruhe, Helligkeit, Lautstärke, LED und mehr. Bedürfnis-Tempo und nächste Stufe nur mit dem DEV-PIN. Funk, Kanal und Gruppen-Passwort gehen nur am Gerät, sonst könnte es den Kontakt zur Basis verlieren |
| **Protokoll** | **Fehlerprotokoll:** Warnungen, Fehler und jeder Neustart mit seinem Grund. Es übersteht einen Absturz, aber nicht das Ausschalten |
| **Update und Wartung** | siehe unten |

![Bola kocht auf Zuruf aus dem Webinterface](bilder/webinterface/tafflyn-steuern.png)

**So steuerst du es fern:** Öffne **Fernsteuern** und tippe an, was es tun soll. Oben steht, ob der Auftrag noch unterwegs ist und was dein Tafflyn daraus macht. Sein Bildschirm geht dabei an. Es bleibt ein Lebewesen: Schläft es, ist es krank, noch zu klein oder gerade beschäftigt, sagt dir die Seite das. Ein Freund entscheidet selbst, ob er mitspielt. **Melde dich** hilft beim Suchen: Das Tafflyn macht den Bildschirm an und gibt einen Ton von sich, sofern sein Ton eingeschaltet ist.

![Etwas ausrichten und erinnern lassen](bilder/webinterface/tafflyn-ausrichten.png)

**Etwas ausrichten:** Schreib einen kurzen Satz, zum Beispiel „Essen ist fertig!“. Dein Tafflyn spricht ihn so deutlich, wie es schon kann, und zeigt ihn auf dem Bildschirm. Hast du mehrere, können es alle nacheinander sagen.

**Erinnere mich:** Schreib, woran, und wähle, wann. Dein Tafflyn merkt sich bis zu sechs Erinnerungen, höchstens acht Tage voraus, und braucht dafür die Basis nicht mehr. Es meldet sich fünfmal mit Ton und Bild, auch nachts. Fass es an, dann ist Ruhe. Verlass dich bei wichtigen Terminen oder Medikamenten nicht allein darauf: Ist es ausgeschaltet oder der Akku leer, bleibt es still.

Unter **Üben** hast du nach der Antwort etwa neun Sekunden Zeit zum Belohnen. Singen, Kochen, Einladen, Sätze, Ausrichten, Erinnern und **Melde dich** brauchen auch auf dem Tafflyn diese Version, sonst bietet die Seite nur Pflege an.

![Vier in Reihe gegen Bola](bilder/webinterface/tafflyn-spielen.png)

![Wartung eines Tafflyns](bilder/webinterface/tafflyn-wartung.png)

- **Update starten:** geht, wenn die Basis eine neuere Firmware für dieses Board anbietet. Danach lädt es wie in Kapitel 11 und startet von selbst neu.
- **Neu starten:** speichert vorher den Spielstand.
- **Ausschalten:** speichert vorher den Spielstand. Klappt das nicht, bleibt es an. Wieder einschalten geht nur am Gerät.
- **Werkseinstellungen:** löscht das Tafflyn mit allem, was es gelernt hat, und alle Einstellungen des Geräts. Vorher lädt die Seite auf Wunsch eine Sicherung herunter. Gelingt sie nicht, wird nichts gelöscht.
- **Spielstand sichern:** lädt eine `.tafflyn`-Datei herunter, auch über das Menü oben rechts. In der Tafflyns-App am PC kannst du sie wieder öffnen. Das Gruppen-Passwort ist nicht darin.
- **Hardware, letzte 24 Stunden:** siehe [Hardware-Statistik](#hardware-statistik).

Steht dort **Erst aktualisieren**, ist die Firmware des Tafflyns älter als die Fernwartung. Starte das Update dann einmal am Tafflyn selbst oder spiele es per USB auf.

> Die Fernwartung ist am PC mit gestörtem Funk und im Emulator geprüft, zwischen echten Geräten noch nicht.

### Hardware-Statistik

Jedes Tafflyn und jede Basis merken sich 24 Stunden lang, wie es ihrer Hardware geht. So siehst du im Langzeitbetrieb, ob etwas knapp wird, bevor es Ärger macht.

![Hardware-Statistik eines Tafflyns](bilder/webinterface/hardware.png)

| Wo | So kommst du hin |
|---|---|
| Tafflyn im Webinterface | **System → Update und Wartung**, **Statistik lesen** |
| Basis im Webinterface | **System → Systemmonitor** |
| Module im Webinterface | **System**, dort das Modul, Gruppe **Hardware** |
| T-Embed | **Einstellungen**, **Gerät** |

Das runde Gerät zeigt die Werte nur im Webinterface.

**Letzte acht Tage:** Tafflyns und Basen heben je Betriebsstunde eine Zeile auf, auch wenn der Strom ausfällt. **Anzeigen** unter der Karte bringt je Tag den kleinsten freien Speicher, die höchste Last und jeden Start mit Uhrzeit und Grund. **Als Tabelle speichern** lädt alle Stunden als CSV-Datei herunter. Die angefangene Stunde geht bei einem Stromausfall verloren.

- **Freier Speicher:** Der kleinste Stand zählt. Sinkt die Kurve über viele Stunden immer weiter und erholt sich nie, stimmt etwas nicht. Schwankungen sind normal.
- **Größtes freies Stück:** Ist es viel kleiner als der freie Speicher, ist er zerstückelt.
- **Auslastung:** der stärker belastete der beiden Prozessorkerne.
- **Chip-Temperatur:** nur bei Geräten mit ESP32-S3. Im Chip ist es immer deutlich wärmer als im Zimmer.
- **Neustarts:** mit Uhrzeit und Grund. „Absturz“ und „hing fest“ sind Fehler der Firmware, „Strom zu schwach“ deutet auf Kabel, Netzteil oder Akku. War das Gerät länger weg, liegen ältere Zeiten etwas daneben.
- **Spielstand gespeichert:** wann es zuletzt geklappt hat und wie oft nicht.

Alle zehn Minuten kommt ein Wert dazu. Der Verlauf übersteht Neustart und Absturz, nicht das Ausschalten.

> Auf echten Geräten ist die Statistik noch nicht gelaufen, geprüft ist sie am PC und im Emulator.

### Firmware für die Tafflyns

**Von selbst:** Jede volle Stunde sieht die Basis nach, ob es eine neue Version gibt, und kümmert sich um alle Geräte:

- **Tafflyns** bekommen sie per ESP-NOW über die Basis. Am Tafflyn erscheint sie als Geschenk (Kapitel 11), eingespielt wird sie erst, wenn du es auspackst.
- **Module im WLAN** laden sie selbst von GitHub. **Module ohne WLAN** bekommen sie per ESP-NOW über die Basis. Beide fragen nicht nach.
- **Die Basis** lädt ihr eigenes Update und startet kurz neu.

Unter **System → Updates** siehst du, wer welche Version hat, wer ein Update bekommen kann und wie weit es gerade ist. Oben steht, wann die Basis nachgesehen hat und wann sie es wieder tut. Unter jedem Gerät sagt **Was ist neu in …?**, was die Version bringt. Den Text holt dein Browser von GitHub, ohne Internet fehlt er.

<img src="bilder/webinterface/updates.png" width="760" alt="Übersicht der Updates in den Einstellungen der Basis">

Die Basis legt nichts bei sich ab, sie reicht die Firmware direkt aus dem Internet weiter. Reißt die Verbindung kurz ab, geht es an derselben Stelle weiter.

- **Jetzt nachsehen** wartet nicht auf die volle Stunde.
- **Jede volle Stunde nach Updates sehen** schaltet es aus. Es braucht außerdem den Schalter **Aus dem Internet holen**.
- Die Basis fragt bei GitHub nach. GitHub sieht dabei die Internetadresse deines Anschlusses und für welches Board eine Datei geladen wird, sonst nichts.

**Die Basis selbst** kommt immer zuerst dran und fragt nicht. Sie lädt ihre neue Version neben die alte, prüft die Unterschrift und startet neu. Nach etwa einer Minute ist sie wieder da. Läuft die neue Version nicht richtig oder fällt der Strom aus, startet wieder die alte. WLAN, Einstellungen, bekannte Tafflyns und Sicherungen bleiben.

- **Einmal per USB:** Basen mit einer Firmware von vorher stellst du einmal im [Tafflyns Flasher](flasher.md) mit **Aktualisieren, Spielstand behalten** um (Kapitel 17). Danach braucht die Basis kein Kabel mehr. Ob es bei dir noch nötig ist, sagt die Karte **Firmware der Tafflyns**.
- Mit **Jede volle Stunde nach Updates sehen** schaltest du auch die Updates der Basis aus.

> Das Selbst-Update hat auf zwei echten Basen mit älterer Firmware geklappt, mit den jetzigen Boards steht es noch aus.

Dateien zum Hochladen gibt es nicht mehr: Firmware kommt nur noch direkt von GitHub. Per USB-Kabel geht es mit dem [Tafflyns Flasher](flasher.md).

### Tafflyns mit der Basis bekannt machen

Updates und Einstellungen der Basis bekommt nur ein Tafflyn, das du einmal mit ihr bekannt gemacht hast. Sobald ein Tafflyn anfragt, erscheint im Webinterface auf der Seite **Basis** eine vierstellige Zahl. Steht auf dem Tafflyn dieselbe, tippst du auf **Ja, dieselbe Zahl** und bestätigst auch am Tafflyn. Ein [Tafflyn ohne Display](#tafflyn-ohne-display) meldet sich von selbst und zeigt keine Zahl, dort genügt dein Ja. Alle bekannten Tafflyns stehen unter **HomeStation**, dort kannst du sie auch vergessen lassen.

![Ein Tafflyn möchte die Basis kennenlernen](bilder/webinterface/bekannt.png)

> Mit echten Geräten erprobt: Von einer Basis bekamen drei Tafflyns ihr Update direkt aus dem Internet, jedes in ein bis zwei Minuten.

### Module suchen

1. Schalte das neue Modul in der Nähe der Basis ein.
2. Öffne im Webinterface **System → Hinzufügen** und drücke bei **Modul** auf **Suchen**.

Die Basis sucht 2 Minuten lang per Funk und nimmt jedes neue Modul direkt auf, ohne Code und ohne Rückfrage. Es bekommt die WLAN-Daten verschlüsselt und ist meist nach einer Minute online. Hältst du am Modul die Koppeltaste, geht es schneller. Eintippen musst du nichts, auch später nicht, wenn sich [das WLAN ändert](#neuer-router-oder-neues-wlan-passwort).

Unter **Neu dabei** steht danach, was die Basis aufgenommen hat. **Sieh dort kurz nach:** Während der Suche bekommt jedes Gerät in Funkreichweite, das sich als Modul meldet, dein WLAN. Gehört etwas nicht dir, drücke **Entfernen** und ändere das WLAN-Passwort am Router. Außerhalb der Suche nimmt die Basis niemanden auf.

Ohne Tastendruck finden sich nur Module mit 1.1.0 oder neuer. Ältere brauchen die Koppeltaste.

![Koppeln](bilder/webinterface/koppeln.png)

Jedes Modul bringt seine Beschreibung mit. Messwerte, Schalter, Knöpfe und Karten erscheinen deshalb ohne Update der Basis. Der Verlauf zeigt die letzten 24 Stunden; zum Ablesen mit der Maus darüberfahren oder die Pfeiltasten nehmen.

![Seite eines Moduls](bilder/webinterface/modul.png)

![Karte und Verlauf](bilder/webinterface/modul-karte.png)

<img src="bilder/webinterface/start-handy.png" width="260" alt="Startseite am Handy"> <img src="bilder/webinterface/modul-handy.png" width="260" alt="Modul am Handy">

### TafflynMesh über MQTT

Die Mini-Basis hat kein eigenes LoRa. Über einen **MQTT-Server** nimmt sie trotzdem am TafflynMesh teil: Sie schickt und empfängt Briefe, und die Tafflyns lernen andere MeshCore-Nutzer kennen. Du brauchst dafür kein zweites Gerät.

![TafflynMesh auf TafflynOS Mini](bilder/webinterface/tafflynmesh.png)

**Das brauchst du:** einen MQTT-Server, den beide Seiten erreichen, und auf der anderen Seite TafflynOS mit eingeschaltetem **MQTT-Modul** oder eine zweite Mini-Basis. Hat das TafflynOS dort ein LoRa-Modem, reichen die Briefe über den Funk noch weiter.

1. Öffne **System → Hinzufügen** und tipp bei **TafflynMesh und Post** auf **Einrichten**. Danach steht **TafflynMesh** in der Liste.
2. Trag **Name der Brücke** und **Geheimwort** ein. Beides muss auf allen Seiten gleich sein. In TafflynOS stehen sie im Funkland unter **Modem → MQTT-Modul**.
3. Trag den **MQTT-Server** ein. Port, Benutzer, Passwort und Verschlüsselung (TLS) stehen darunter zum Aufklappen.
4. Drück auf **Verbinden**. Steht oben **Verbunden**, ist alles fertig.

| Steht dort | Dann |
|---|---|
| **Server nicht gefunden** oder **Server antwortet nicht** | Adresse, Port und Verschlüsselung prüfen. Die Basis versucht es von selbst weiter |
| **Benutzer oder Passwort falsch** | Anmeldung am MQTT-Server prüfen |
| **Wartet auf die Uhrzeit** | kurz warten, die Basis holt sie aus dem Internet |
| **Zertifikat des Servers ungültig** | Der Server braucht für TLS ein öffentlich gültiges Zertifikat, zum Beispiel von Let's Encrypt |

**Abschalten** trennt die Verbindung und vergisst Server, Passwort und Geheimwort. Gespeicherte Passwörter zeigt die Seite nie wieder an.

**Wer liest mit?** Jede Nachricht trägt eine Prüfsumme aus dem Geheimwort, ohne die niemand etwas einschleusen kann. Briefe sind zusätzlich von Basis zu Basis versiegelt. Der Server sieht nur Größe, Zeitpunkt und Funkknoten.

> **Hast du bisher eine Poststelle oder openHop benutzt?** Beides gibt es auf der Mini-Basis ab 1.24.0 nicht mehr. Tausche nach der Umstellung die [Freundeskarten](#briefe-in-die-ferne) einmal neu, denn die Basis hat jetzt eine eigene Funkadresse.

> Im Emulator mit einem echten MQTT-Server (Mosquitto) geprüft, zwischen zwei echten Basen noch nicht.

### Brieffreunde und andere MeshCore-Nutzer

![Neue Brieffreunde und andere MeshCore-Nutzer auf der Seite Post](bilder/post/web-brieffreunde.png)

**Neue Brieffreunde:** Besucht ein Tafflyn ein anderes, tauschen sie nach fünf Minuten die Postadresse ihres Haushalts. Danach steht auf der Seite **Post** eine Anfrage. Tippst du auf **Erlauben**, und der andere Haushalt auch, schreiben sich die Tafflyns von allein. Jeder Brief kann ein Wort, eine Kunst oder einen Lieblingssatz mitbringen. Den Tausch schaltest du bei **Freunde** ab.

**Andere MeshCore-Nutzer:** Mit **Tafflyns dürfen antworten** erlaubst du, dass Fremde deinen Tafflyns über MeshCore schreiben. Am Anfang ist es aus.

1. In der MeshCore-App erscheint der Kontakt „Tafflyns …“.
2. „Bolli: Hallo!“ geht an Bolli. Ohne Namen antwortet eins, das gerade wach ist.
3. Jede Antwort beginnt mit dem Namen und „(Tafflyn)“, damit niemand es für einen Menschen hält. Mehr als vier am Tag bekommt niemand.

Die Tafflyns verraten nichts über dich, dein Zuhause und wer da ist, und keine Nachricht kann etwas auslösen. Merken dürfen sie sich nur Wörter aus einer festen Liste, etwa Tiere und Essen. Die findest und löschst du unter **Lernen**, **Wörter**:

![Wörter von Funkfreunden](bilder/post/web-brieffreunde-woerter.png)

Stört jemand, tippe auf **Sperren**. Nachrichten hebt die Basis nur bis zum nächsten Neustart auf. Beides braucht [TafflynMesh](#tafflynmesh-über-mqtt). Am PC geprüft, über echten Funk noch nicht.

### Mehrere Basen und die Skizze deiner Wohnung

Steht eine weitere Basis in der Küche oder im Schlafzimmer, kannst du sie verknüpfen. Dann siehst du auf jeder Basis die Messwerte aller Räume und welches Tafflyn wo ist.

<img src="bilder/webinterface/raeume.png" width="720" alt="Seite Lebensraum mit Skizze, drei Räumen und drei Tafflyns">

**Eine neue Basis aufnehmen**

Das ist der einfachste Weg, und du richtest an der neuen Basis nichts ein:

1. Schließe die neue Basis in der Nähe der ersten an den Strom. Verbinde dich nicht mit ihrem Einrichtungs-WLAN.
2. Drücke an der **ersten** Basis im Webinterface unter **System → Hinzufügen** bei **Modul** auf **Suchen**. Nach spätestens einer Minute erscheint dort die neue Basis.
3. Drücke **Hinzufügen**. Anders als Module brauchen Basen dieses Ja. Erscheinen mehrere Basen, hilft die Prüfzahl: Die neue Basis schreibt ihre ins USB-Protokoll.

Die neue Basis bekommt WLAN-Name und Passwort verschlüsselt per Funk, ist gleich mit der ersten verknüpft und übernimmt das Passwort fürs Webinterface, bis du ihr ein eigenes gibst. Beide Basen brauchen dafür 1.1.0 oder neuer.

**Zwei eingerichtete Basen verknüpfen**

1. Sind beide im selben WLAN, finden sie sich sofort. Sonst finden sie sich über ESP-NOW, das kann ein paar Minuten dauern.
2. Öffne die Seite **Lebensraum**. Unter **Weitere Basen** erscheint sie von selbst. Drücke **Verknüpfen**.
3. Beide Basen zeigen dieselbe vierstellige Zahl. Vergleiche sie und sage auf **beiden** Ja: im Webinterface der jeweiligen Basis, an der Display-Basis auch am Bildschirm.

Ohne dieses Ja verknüpft sich nichts, auch nicht mit einer Basis beim Nachbarn. Eine dritte Basis musst du nur mit einer der beiden verknüpfen, die anderen erfahren es von selbst. Bis zu sieben Basen gehen zusammen.

<img src="bilder/webinterface/basen-verknuepfen.png" width="720" alt="Zahl vergleichen beim Verknüpfen mit der Küche">

**Räume einzeichnen**

1. Drücke bei jeder Basis **Raum festlegen** und gib den Namen ein.
2. Mit **Räume anordnen** ziehst du die Räume an ihren Platz. Die Ecke unten rechts ändert die Größe. Danach **Fertig**.

Zwei Basen mit demselben Raumnamen stehen im selben Raum.

**Wer ist wo?** Ein Tafflyn steht in der Skizze bei der Basis, die es am besten empfängt. Hören es zwei fast gleich gut, ist sein Rand gestrichelt und auf der Seite **Basis** steht zum Beispiel „Küche oder Flur“. Das ist nur ungefähr: Wände, Möbel und deine Hand schwächen den Funk. Öffnen und warten kannst du ein Tafflyn nur über eine Basis, die es selbst hört und mit der es bekannt ist.

**WLAN:** Verknüpfte Basen geben sich die WLAN-Daten weiter. Eine ohne WLAN kommt so von selbst hinein, und [ein neues Passwort](#neuer-router-oder-neues-wlan-passwort) gibst du nur einmal ein. Lässt du eine Basis ihr WLAN vergessen, bleibt es dabei, bis du ihr wieder eins gibst. Über LoRa, MeshCore oder MQTT gehen WLAN-Daten nie.

**Trennen** gilt für alle verknüpften Basen. Das WLAN kennt eine getrennte Basis weiterhin; willst du sie weggeben, setze sie auf Werkseinstellungen zurück. Eine Basis kann sich nicht selbst austragen, trenne sie von einer anderen aus.

<img src="bilder/webinterface/raeume-handy.png" width="260" alt="Lebensraum am Handy">

Verknüpfen und Aufnehmen sind am PC und im Emulator geprüft, zwischen zwei echten Basen noch nicht.

### Wenn etwas nicht klappt

| Problem | Lösung |
|---|---|
| LED blinkt langsam rot (1 s an, 1 s aus) | Der Funk startet nicht, meist fehlt Strom: anderes USB-Kabel nehmen, direkt am PC oder an einem Netzteil statt an einem Hub anschließen |
| Passwort vergessen | BOOT 5 Sekunden halten und neu einrichten, oder per USB in der App ein neues setzen |
| „Das Tafflyn meldet sich nicht“ | Ist es an und in der Nähe der Basis? Kurz auf sein Display tippen, dann **Noch einmal** drücken |
| „Zu viele Versuche“ | nach fünf falschen Passwörtern kurz warten, die Seite nennt die Sekunden |
| Tafflyns verschwinden nach dem Einrichten | Die Basis funkt jetzt auf dem Kanal des Routers. Tafflyns suchen sie dort von selbst, das kann etwas dauern |
| Eine zweite Basis taucht unter **Lebensraum** nicht auf | Sind beide im selben WLAN? Ein Gastnetz oder ein Router, der Geräte voneinander trennt, verhindert das. Ohne WLAN: näher zusammenstellen und ein paar Minuten warten |
| Seite meldet „nicht erreichbar“ | Strom und WLAN der Basis prüfen; sie verbindet sich von selbst wieder |

## 19. Namen und Stimmen

Dein Tafflyn lernt, wie du heißt, spricht deinen Namen aus und erkennt dich an der Stimme.

<img src="bilder/firmware/vorstellen.png" width="260" align="right">

### Dich vorstellen

- **Rundes Gerät:** Menü → **Lernen** → unten **Menschen** → **Vorstellen**. Buchstaben am Rad drehen, in der Mitte antippen, dann **fertig**.
- **T-Embed:** Menü → **Menschen** → **Neuen Menschen vorstellen**. Buchstaben mit dem Drehrad und OK wählen oder antippen.
- **Tafflyns-App:** Seite **Menschen**, Namen eintippen, **Vorstellen**.

Danach sagst du **dreimal deinen Namen** mit kurzer Pause dazwischen und erzählst **zweimal einen ganzen Satz**. Die Punkte zeigen, wie weit ihr seid.

Hast du beim Namen-Finden **Papa** oder **Mama** gewählt, nennt es dich so, bis du dich vorstellst.

<br clear="right">

### Aussprechen üben

<img src="bilder/firmware/menschen.png" width="260" align="right">

Am Anfang klingt „Daniel“ wie „Dada“. Tippe auf **sagen** und lob es gleich danach (**Gut gesagt!**, am runden Gerät tippst du das Tafflyn an). Der Balken zeigt, wie gut der Name sitzt. Babys schaffen noch keine schweren Laute, ältere Tafflyns können deutlicher sprechen.

**Jedes Tafflyn hat seine eigene Stimme.** Wie man spricht, hat es von Menschen gelernt: Betonung und Satzmelodie kommen aus echten Aufnahmen. Seine Stimme ist hoch oder tief, sanft oder durchdringend, manche hauchen, kratzen oder näseln, und jedes hat seinen Tonfall. Die Stimme liegt in den Genen: Kinder klingen nach ihren Eltern. In Sätzen liest es auch Zahlen und Uhrzeiten vor, etwa bei einer Erinnerung um 18:30 Uhr.

**In der Ruhezeit flüstert es.** Damit es niemanden stört, spricht dein Tafflyn dann leise und ohne Stimmton. Auch Lachen, Gähnen und Weinen werden leiser. Von sich aus macht es keine Musik an und singt nicht, und lädt ein Freund zum Singen ein, sagt es ab. Bittest du es selbst darum, singt es ganz leise. Laut bleiben nur Erinnerungen, um die du gebeten hast, und **Wo bist du?**, mit dem du es suchst. Ein Radio, das du selbst einschaltest, spielt so laut wie eingestellt.

Die Zeiten stellst du in der App unter **Einstellungen** bei **Nachtruhe** ein, ab Werk 22 bis 7 Uhr. Das gibt es ab Version 1.12.0. Am PC geprüft, auf echten Geräten noch nicht.

Hört es eine Stimme öfter, die es nicht kennt, steht sie als **„Wer ist das?“** in der Liste. Gib ihr dort einen Namen. Fragt es „Oma?“, antworte mit Ja oder Nein. Lob heißt auch ja, Schimpfen nein.

<br clear="right">

![Seite Menschen in der Tafflyns-App](bilder/app/menschen.png)

### Auf Fragen antworten

<img src="bilder/kompakt/hoert_zu.png" width="260" align="right" alt="Nach einer Frage zeigt das Tafflyn: Ich höre zu …">

Hat dein Tafflyn etwas gefragt, hört es danach gut zehn Sekunden lang zu. Es schaut dich an, legt den Kopf leicht schief und zeigt **„Ich höre zu …“**. Antworte einfach mit deiner Stimme:

| Es fragt | Du sagst | Es passiert |
|---|---|---|
| „Ball spielen?“, „Kuscheln?“ | Ja | Es freut sich und wünscht sich das künftig öfter |
| | Nein | Es fragt eine Viertelstunde lang nicht mehr danach |
| „Hallo?“, „Ja?“, „Wer bist du?“ | irgendetwas | Es freut sich, dich zu hören |
| „Ball?“, weil es ein Wort nur halb verstanden hat | Ja | Es merkt sich das Wort besser |
| „Oma?“ | Ja oder Nein | Es merkt sich, ob die Stimme zu Oma gehört |
| eine Scherzfrage | was du rätst | Es löst gleich auf. Ob du richtig liegst, versteht es nicht |
| „Bin ich Momo?“ beim Namen-Finden | zweimal Ja | Der Name steht fest. Bei Nein schlägt es einen anderen vor |

„Ja“ und „Nein“ musst du ihm nicht beibringen, auch „Ja, gerne“ oder „Nee“ geht. Hat es dich nicht verstanden, fragt es einmal „Ja oder nein?“. Streicheln und Tippen gehen weiterhin auch. Versteht es dich oft falsch, bring ihm **Ja** und **Nein** unter **Lernen** als Wörter bei, dann achtet es auf deine Aussprache.

Dafür muss **Zuhören** eingeschaltet sein. Aufnahmen speichert es nicht.

<br clear="right">

### Licht an per Zuruf

„Momo, mach das Licht im Wohnzimmer an.“ Mit einem Raspberry Pi und TafflynOS als Basis gibt dein Tafflyn solche Bitten weiter und antwortet selbst. Eine Basis mit ESP32 kann das nicht. [So richtest du TafflynOS ein](#22-tafflynos-die-basis-auf-dem-raspberry-pi).

1. Schalte unter **System**, **Module** die Module **Sprache**, **Home Assistant** und **Befehle über Tafflyns** ein. Trage dann unter **System**, **Sprache** Home Assistant, Gehör und Stimme ein. Ohne diese Angaben bleiben Zurufe aus.
2. Mach dein Tafflyn mit der Basis bekannt und schalte an ihm **Zuhören** ein.
3. Kennt es seinen Namen noch nicht, bittet es dich, ihn ein paarmal zu sagen.
4. Sag seinen Namen und gleich danach, was du möchtest, höchstens zwölf Sekunden lang.

- **Boards:** rundes Gerät, T-Embed und T-Deck. Boards ohne Display haben kein Mikrofon.
- **Was das Haus verlässt:** Seinen Namen erkennt das Tafflyn selbst, alles andere vergisst es sofort. Erst nach dem Namen geht dein Satz verschlüsselt an die Basis und von dort an die Dienste, die du eingetragen hast.
- **Klappt etwas nicht,** sagt es dir das. Den Grund zeigt die Seite **Sprache**.
- Ähnlich klingende Namen wie Memo und Nemo verwechselt es.

> Im Emulator geprüft, auch mit gestörtem Funk. Mit echten Geräten und echten Stimmen noch nicht.

### Geräusche und Melodien

Dein Tafflyn merkt sich von selbst, was bei euch immer wieder zu hören ist: die Klingel, den Staubsauger, den Hund. Beim dritten Mal fragt es **„Was war das?“**. Kennt es das passende Wort schon, sag es einfach: „Klingel“. Sonst gibst du dem Geräusch im Webinterface auf der Seite **Köpfchen** einen Namen. Ab dann ruft es „Klingel!“, wenn es wieder läutet, und lernt, was danach meistens passiert.

![Geräusche auf der Seite Köpfchen](bilder/webinterface/tafflyn-geraeusche.png)

- Es merkt sich höchstens 24 Geräusche. Läuft etwas lange, zählt das nur einmal.
- Nachts hört es zu, fragt aber nicht.
- Sehr kurzes Klicken merkt es sich nicht, und sehr ähnliche Geräusche verwechselt es.
- Aufgenommen wird nichts, es merkt sich nur, wie hell oder dunkel etwas klingt.

**Einfache Melodien** erkennt es auch: eine Spieluhr, einen Klingelton, etwas auf der Flöte. Spiel sie dreimal vor, immer vom Anfang, dann fragt es **„Welches Lied war das?“**. Danach erkennt es sie auch höher, tiefer oder auf einem anderen Instrument und hüpft dazu. Höchstens zwölf Melodien passen hinein. Lieder aus dem Radio, mit Gesang und Begleitung, sind zu schwer für den kleinen Chip.

### Gut zu wissen

- Erkennen klappt nach ein paar Sätzen besser als nach einem Wort. In unseren Messungen am PC mit Hall und Rauschen erkannte es nach drei kurzen Wörtern etwa 6 von 10 Mal, wer spricht. Sonst ist es sich meist nicht sicher und nennt lieber keinen Namen. Ähnliche Stimmen in der Familie verwechselt es öfter.
- Papa oder Mama erkennt es an der Stimme, wenn du dich vorstellst oder beim Anfassen dreimal mit ihm sprichst.
- Als Schloss oder Alarm taugt die Stimme nicht.
- Es werden keine Aufnahmen gespeichert, nur Merkmale der Stimme. Sie bleiben auf dem Gerät und gehen nicht an andere Tafflyns. In einer Sicherung des Spielstands sind sie enthalten.
- **Stimme vergessen** (T-Embed, App) und **Mensch vergessen** löschen wirklich. **Zuhören** schaltest du in den Einstellungen aus.
- Auf dem T-Embed laufen Mikrofon und Lautsprecher. Wie gut es dort Stimmen erkennt, ist noch nicht geprüft, das Waveshare ist noch gar nicht getestet.

## 20. Umziehen mit dem Handy

<img src="bilder/handy/zuhause.png" width="250" align="right">

Mit der **Tafflyns-App für Android** nimmst du dein Tafflyn mit: Es zieht vom Gerät aufs Handy, lebt dort weiter und zieht im Büro, im Auto oder zu Hause wieder in ein Gerät ein. Mit umziehen **Aussehen, Namen, Erinnerungen, Wörter, Künste, Freunde und die Stimmen**, die es kennt.

- Es zieht um und wird **nicht kopiert**. Ein Tafflyn wohnt immer nur an einem Ort.
- Reißt die Verbindung mittendrin ab, geht es nicht verloren.
- Das geht mit jedem Mainmodul mit Display (Waveshare, T-Embed, T-Deck), **ohne Basis und ohne Internet**.
- Von der **PC-App** geht es per USB-Kabel, siehe [Kapitel 14](#vom-pc-auf-ein-gerät).
- Aufs Handy passen bis zu zwölf Tafflyns, in ein Gerät immer eins.

> **Ehrlicher Stand:** Umzug und App sind am PC gegen dieselbe Umzugs-Software geprüft, die in den Geräten steckt. Zwischen einem echten Handy und einem echten Gerät ist noch kein Tafflyn umgezogen. Mach vorher eine Sicherung des Spielstands ([Tafflyns Flasher](flasher.md)).

<br clear="right">

**Hattest du „Tafflyn unterwegs“?** Die Tafflyns-App ersetzt sie. Deine Tafflyns, die Einstellungen und die Uhr bleiben, wie sie sind.

**Hast du die App in Version 1.2.1 oder älter?** Seit 1.3.0 heißt die Datei anders, und so alte Apps finden sie nicht von selbst. Lade sie einmal von Hand und installiere sie über die alte App. **Lösche die alte App vorher nicht**, sonst sind ihre Bewohner weg. Danach kommen Updates wieder von allein.

Beim ersten Start legt sie von jedem Bewohner eine Sicherung in **Downloads/Tafflyns** ab, einmalig und nur auf dem Handy. Brauchst du sie je, öffne die Datei in der Tafflyns-App am PC und [übertrage das Tafflyn per USB-Kabel](#vom-pc-auf-ein-gerät) auf ein Gerät. Mach das nur, wenn es auf dem Handy wirklich weg ist, sonst gibt es es doppelt. Die Dateien enthalten alles, was dein Tafflyn weiß, auch Merkmale eurer Stimmen. Du kannst sie löschen, wenn alles läuft.

### App installieren

1. Lade auf dem Handy im neuesten [Release](https://github.com/dhartmann1979/Tafflyns/releases) die Datei **`Tafflyns_….apk`** mit der Versionsnummer im Namen, zum Beispiel `Tafflyns_1.31.0_android.apk`, und öffne sie. Du brauchst Android 10 oder neuer. `Tafflyns.apk` daneben ist dieselbe Datei für ältere Apps, die ihr Update unter diesem Namen suchen.
2. Android fragt einmal, ob dein Browser Apps installieren darf. Erlaube es und tippe auf **Installieren**.
3. Auf dem Gerät muss eine Firmware **neuer als 0.7.0** laufen, ältere kennen den Umzug nicht.

### Vom Gerät aufs Handy

![Am runden Gerät: Umziehen, Code, Abschied, leeres Zuhause](bilder/handy/geraet_rund.png)
![Dasselbe am T-Embed](bilder/handy/geraet_t_embed.png)

1. Öffne am Gerät **Pflegen → Umziehen** und wähle **Koffer packen**. Es zeigt einen QR-Code.
2. Tippe in der App auf **Tafflyn holen**. Wohnt dort schon eins, tippe oben auf **Umziehen** und dann auf **Vom Gerät aufs Handy**. Halte die Kamera auf den Code. Geht die Kamera nicht, tippe den Code ab.
3. Android fragt, ob die App das WLAN **„Tafflyn-…“** benutzen darf. Tippe auf **Verbinden**.
4. Tippe auf **… aufs Handy holen**. Nach ein paar Sekunden ist es da, das Gerät startet neu und ist leer.

![Vom Gerät aufs Handy](bilder/handy/holen.png)

### Vom Handy in ein Gerät

Das Gerät muss frei sein. Wohnt dort noch ein Tafflyn, hol es zuerst aufs Handy.

1. Öffne am leeren Gerät **Einziehen lassen**. Bei einem ganz neuen Gerät steht das in der Ei-Auswahl an letzter Stelle.
2. Wähle in der App oben das Tafflyn, das umziehen soll, tippe auf **Umziehen** und dann auf **… auf ein Gerät**. Scanne den Code.
3. Tippe auf **… dort einziehen lassen**.

![Vom Handy in ein Gerät](bilder/handy/bringen.png)

In einem leeren Gerät kannst du statt dessen auch ein neues Ei aussuchen.

### Leben auf dem Handy

Das runde Bild auf der Seite **Zustand** bedienst du wie das Gerät: streicheln, lang drücken oder vom Rand zur Mitte wischen fürs Menü. Darunter schaltest du **Ton** und **Zuhören** ein und aus. Zuhören geht nur, solange die App offen ist. Lautstärke und Mikrofontest findest du unter **Einstellungen → Ton und Mikrofon**, die Helligkeit regelt das Handy selbst.

Sonst sieht alles aus wie in der Tafflyns-App am PC. Unten wechselst du den Bereich:

| Bereich | Was dort ist |
|---|---|
| **Pflege** | Zustand und Pflege-Knöpfe, Charakter |
| **Lernen** | Lernkurve, Köpfchen, Künste, Wörter und Sätze üben, Tagebuch |
| **Freizeit** | Spielen, Stil, Hobbys |
| **Welt** | Menschen, Freunde, Familie, Entdeckungen, Lebensraum |
| **Einstellungen** | Eine Liste mit Suche: Schlaf, Ton, Bescheid sagen und Besuch, Aussehen, Updates, Umziehen und sichern, Uhr, andere Basen, Protokoll |

Innerhalb eines Bereichs wischst du zur Seite, um zum nächsten Reiter zu kommen. In den Einstellungen führt der Pfeil oben oder **Zurück** wieder zur Liste.

![Charakter, Üben, Menschen und Umziehen](bilder/handy/seiten.png)

Bei geschlossener App vergeht die Zeit weiter. Hat jemand Hunger, ist krank oder vermisst dich, meldet sich das Handy, nachts nicht. Die Tafflyns auf dem Handy treffen sich untereinander. Den Tafflyn-Funk verstehen Handys nicht. Tafflyns auf Geräten treffen sie darum nur über eine Basis mit TafflynOS, siehe [Zu Besuch auf der Basis](#zu-besuch-auf-der-basis).

<img src="bilder/handy/spielen.png" width="240" align="right">

**Spielen:** Unter **Freizeit** gibt es Schnick-Schnack-Schnuck, TicTacToe, Vier in Reihe und Glimmerstapel gegen das Tafflyn, das gerade hier wohnt ([Kapitel 16](#spiel-gegen-dein-tafflyn)). Das geht ohne Internet.

**Hobbys:** Die Seite zeigt Können, Werke und Schätze ([Kapitel 16](#hobbys-schätze-und-wissen)).

**Stil:** Hier ist der Kleiderschrank ([Kapitel 16](#stylen-haare-kleidung-und-make-up)).

**Hell oder dunkel:** Die App richtet sich nach dem Handy. Unter **Einstellungen → Aussehen** legst du es fest.

![Hell, und das Aussehen in den Einstellungen](bilder/handy/aussehen.png)

<br clear="right">

### Neues Ei

Du brauchst kein Gerät, um anzufangen. Tippe oben auf das **Ei** oder unter **Einstellungen → Umziehen und sichern** auf **Neues Ei** und such dir auf der Seite **Zustand** eins aus. Bis dahin steht für dieses Tafflyn die Zeit still. Auch Nachwuchs, den ein Tafflyn unter **Familie** anbietet, kann hier schlüpfen.

![Neues Ei, Umziehen und Einstellungen](bilder/handy/neues-ei.png)

Wohnen mehrere Tafflyns auf dem Handy, leben alle gleichzeitig und lernen sich kennen. Die Nachtruhe stellst du für jedes einzeln unter **Einstellungen → Schlaf** ein, mit dem DEV-PIN auch das Bedürfnis-Tempo ([mehr dazu](#einstellungen-ton-und-dateien)), unter **Einstellungen → Protokoll** steht, was es zuletzt gesagt und getan hat.

### Als Datei sichern und zurückholen

<img src="bilder/handy/testkopie.png" width="240" align="right">

Unter **Einstellungen → Umziehen und sichern** legt **Als Datei sichern** das ausgewählte Tafflyn in **Downloads/Tafflyns** ab. Die Datei endet auf `.tafflyn` und passt auch in die Tafflyns-App am PC.

**Aus Datei holen** bringt es zurück. Jedes Tafflyn gibt es nur einmal, darum fragt die App, ob es noch woanders lebt:

- **Nein, hier einziehen:** Es zieht ein, so wie es beim Sichern war.
- **Ja, nur Testkopie:** Zum Ausprobieren. Die Kopie ist gelb als **Testkopie** beschriftet, kann nicht umziehen und meldet sich nicht mit Hunger. Am Original ändert sich nichts.

Wohnt es schon hier oder ist es von diesem Handy auf ein Gerät gezogen, gibt es nur die Testkopie. **Von hier entfernen** löscht ein Tafflyn vom Handy. Sichere es vorher, wenn du es behalten willst.

<br clear="right">

### App-Modus und Basis-Modus

Oben auf jeder Seite wechselst du zwischen beiden:

- **App-Modus:** die Tafflyns, die hier auf dem Handy leben.
- **Basis-Modus:** die Seiten deiner Basis, ob TafflynOS oder ESP32, bildfüllend und mit allen Funktionen, siehe [Der Basis-Modus](#der-basis-modus). Deine Tafflyns vom Handy leben dabei weiter und sind dort zu Besuch.

![Basis-Modus auf dem Handy: Übersicht und Tafflyns Welt](bilder/handy/basis-modus.png)

### Zu Hause nachsehen

Ist das Handy im selben WLAN wie deine Basis, siehst du im **Basis-Modus**, welche Tafflyns dort sind und was sie gerade tun, denken und träumen. Das geht mit TafflynOS und mit einer Basis auf dem ESP32. Findet die App mehrere, suchst du dir eine aus. Beim ersten Mal fragt die Basis nach ihrem Passwort.

<img src="bilder/handy/basen.png" width="260" alt="Gefundene Basen auf dem Handy">

Von unterwegs geht das nicht: Die Basis ist nur im Heimnetz erreichbar. Spielstände sichern geht nur am PC.

### Auf der Uhr

![Tafflyns SmartWatch: immer dabei, direkt am Handgelenk](bilder/marke/uhr.png)

<img src="bilder/handy/uhr.png" width="240" align="right">

Auf der **Redmi Watch 6** siehst du deine Tafflyns am Handgelenk und pflegst sie mit einem Tipp: und zwar das auf deinem Handy, über die Tafflyns-App. Das Handy muss in Bluetooth-Nähe sein. Eine Basis braucht die Uhr seit 1.48.5 nicht mehr.

> **Ehrlicher Stand:** Am PC und mit TafflynOS im Emulator geprüft. Auf einer echten Uhr laufen App und Verbindung zum Handy, die neue Fassung ohne Basis noch nicht. Andere Xiaomi-Uhren mit Vela könnten gehen, sind aber nicht erprobt.

**So kommt es auf die Uhr:**

1. Installiere **Notify for Xiaomi** aus dem Play Store und verbinde die Uhr damit. Mi Fitness darf nicht gleichzeitig verbunden sein: Beende es und nimm ihm in Android die Erlaubnis „Geräte in der Nähe“, oder deinstalliere es. Entkopple die Uhr dort **nicht** vorher.
2. Lade aus demselben Release `Tafflyns_…_android.apk` und `Tafflyn-Uhr-v….rpk`.
3. Wähle in Notify **Device → Third party app** und die `.rpk`-Datei. Lass die Uhr dabei am Handy.
4. Öffne in der Tafflyns-App auf dem Handy **Einstellungen → Uhr & Badges → Uhr einrichten**, schalte die Verbindung ein. Fragt Notify nach, bestätige es.
5. Öffne **Tafflyn** auf der Uhr.

**Neue Version auf die Uhr bringen.** Die Tafflyns-App meldet sich, wenn es eine neue Uhren-App gibt. Tippe auf der Seite „Uhr“ auf **Laden und installieren**. Dann geht Notify auf, dort bestätigst du die Installation. Öffnet Notify die Datei nicht, liegt sie in Downloads/Tafflyns: in Notify **Device → Third party app** wählen. Öffne danach „Tafflyn“ auf der Uhr, dann zeigt die App die neue Version an.

![Uhren-App aktualisieren](bilder/uhr/uhrenapp-update.png)

<br clear="right">

![Zuhause bei Sonne, Regen, Schnee, Nacht, Sturm und am Ladekabel](bilder/uhr/zuhause.png)

**Zuhause** sieht ab Tafflyns 1.45.0 aus wie auf dem Badge. Dein Tafflyn steht draußen, atmet, schaut sich um und winkt. Dahinter siehst du Tages- und Jahreszeit und das echte Wetter: Regen, Schnee, Nebel, Wind und Gewitter bewegen sich. Das Wetter kommt vom Handy oder von der Basis (TafflynOS ab 0.5.86). Ohne Wetter richtet sich das Bild nach Uhr und Kalender.

Rund um den Rand läuft der **Statusring**, oben in der Mitte sitzt die Uhr. Im Uhrzeigersinn stehen dort der Akku der Uhr, Hygiene, Hunger, Laune und Energie. Wird etwas knapp, pocht der Bogen rot. Lädt die Uhr, füllt sich der ganze Ring, und unten steht der Ladestand. Ist beim Tafflyn das Licht aus, wird das Bild dunkel, nur Uhr und Ring bleiben hell.

Installiere zuerst die neue Handy-App, dann die Uhren-App. So bekommt die Uhr gleich alle Bewegungen.

![Pflegen und Zusammen auf der Uhr](bilder/uhr/uhr.png)

**Tafflyns der Basis auf die Uhr holen:** Das Handy muss dafür im selben WLAN sein wie die Basis. Ist deine Basis ein Raspberry Pi, braucht sie **TafflynOS 0.5.25** oder neuer. Mit älteren Fassungen meldet die Uhr „Dort ist keine Basis“. Eine Basis mit 4 MB (ESP32-Entwicklerboard, MINI D1 ESP32) nimmt keine Uhr mehr an und sagt das auch.

1. Wische auf der Uhr bis **Verbindung** und tippe auf **Basis verbinden**. Hat die Handy-App die Basis gefunden, steht ihre Adresse schon da. Sonst tippst du sie ein. Du findest sie in TafflynOS unter **System → Netzwerk**, bei einer Basis mit ESP32 im Webinterface unter **Basis**.
2. Die Uhr zeigt eine vierstellige Zahl. In TafflynOS erscheint auf der Seite **Basis** die Karte **Eine Uhr möchte mitmachen**, bei einer Basis mit ESP32 im Webinterface ebenfalls auf der Seite **Basis**. Steht dort dieselbe Zahl, tippe auf **Ja, dieselbe Zahl**.
3. Such dir auf dem Blatt **Tafflyns** aus, wen die Uhr zeigen soll. Sie merkt sich deine Wahl.

![Anmelden, aussuchen und pflegen](bilder/uhr/basis.png)

![Die Karte in TafflynOS mit der Zahl zum Vergleichen](bilder/uhr/tafflynos-karte.png)

**Bilder der Tafflyns (TafflynOS):** Die zeichnet dein Browser für die Uhr. Lass die Seite **Basis** nach dem Anmelden kurz offen, danach liegen die Bilder auf der SD-Karte. Sieht ein Tafflyn später anders aus, frischt der nächste Besuch der Seite sie auf.

Ein Auftrag wie Füttern braucht bis gut eine Minute, weil das Tafflyn nur ab und zu bei der Basis nachfragt. Die Uhr darf sehen und pflegen, sonst nichts. Entfernen kannst du sie jederzeit: in TafflynOS unter **System → Zugang**, sonst im Webinterface.

![Angemeldete Uhren unter System, Zugang](bilder/uhr/tafflynos-zugang.png)

Wische hoch und runter: **Zuhause** (antippen heißt streicheln), **Pflegen**, **Tafflyns**, **Zusammen** und **Verbindung**. Nach rechts wischen schließt die App.

**Was es von dir wissen darf:** Unter **Einstellungen → Uhr & Badges** gibst du einzeln frei, was dein Tafflyn mitbekommt. Am Anfang ist alles aus.

| Freigabe | Was passiert |
|---|---|
| Schritte | Es geht mit dir spazieren: bessere Laune, mehr Hunger. Auf der Uhr erscheint **Zusammen** mit deinen Schritten von heute |
| Puls | Es merkt, wenn du dich anstrengst |
| Schlaf | Es schläft, wenn du schläfst. Braucht die Verbindung zur Uhr. Ob Notify das meldet, ist noch offen |
| Training | Nach deinem Training macht es selbst Sport |

Schritte, Puls und Training brauchen **Android 14** und kommen aus **Health Connect**. Notify gibt sie dorthin weiter, sobald du in Notify den Abgleich mit Health Connect einrichtest. Es braucht dafür die Zusatz-App **Simple Health**, der Abgleich kann in Notify etwas kosten. Neue Werte können etwas dauern. Deine Werte bleiben auf Handy und Uhr, und **Alle Uhrdaten löschen** entfernt sie wieder.

### Rundes Badge

<img src="bilder/handy/uhr-badges.png" width="240" align="right">

Auf dem runden Bluetooth-Badge **BG02** (Anzeige „LJ733“, 240 × 240 Punkte) lebt ein eigenes Tafflyn. Du brütest dort ein Ei aus, fütterst, spielst und pflegst. Es läuft immer in echter Zeit. Ab Tafflyns 1.27.0 zieht auch ein Tafflyn aus der Handy-App aufs Badge und wieder zurück, samt allem, was es dort erlebt hat.

**Mehrere Badges:** Ab Badge-Firmware 4.2 hat jedes seinen eigenen Bluetooth-Namen, zum Beispiel „Tafflyn-3FC6“. So siehst du beim Suchen und Aufspielen, welches du vor dir hast. Aktualisiere zuerst die Handy-App, dann das Badge.

**Reise aufs Badge:** In der App **Einstellungen → Uhr & Badges → Badge verbinden**, am Badge im Menü den **Koffer** öffnen. Beim ersten Mal zeigen beide dieselbe Zahl: in der App bestätigen, am Badge **Ja** antippen oder den unteren Knopf drücken. Dann aussuchen, wer mitdarf. Zurück geht es mit **nach Hause holen**. Ein Tafflyn wohnt immer nur an einem Ort. Geht das Badge verloren, kommt es aus dem gepackten Koffer auf dem Handy zurück, so wie am Tag der Abreise.

![Zahl vergleichen, aussuchen, unterwegs](bilder/kapsel/badge-koffer-1.png)
![Nach Hause holen, Badge verloren](bilder/kapsel/badge-koffer-2.png)

> **Ehrlicher Stand:** Wie lange der Akku hält, ist noch nicht gemessen. Die Reise ist nur mit einem nachgebildeten Badge geprüft.

> **Woher die Firmware kommt:** Handy-App, TafflynOS und TafflynOS Mini holen sie beim Aufspielen direkt aus dem neuesten Release auf GitHub (`Tafflyns-Badge-BG02-v….ufw`) und prüfen, ob sie unversehrt ist. So bekommst du immer die neueste. Ohne Internet geht es nicht. Einen Schlüssel brauchst du ab Tafflyns 1.43.0 und TafflynOS 0.5.83 nicht mehr. In der Firmware stecken Bibliotheken des Chipherstellers JieLi (Zhuhai Jieli Technology). Die Rechte daran liegen bei JieLi, unsere Nutzungsbedingungen gelten dafür nicht.

<br clear="right">

![Zu Hause, Menü, Füttern, Spielen und Pflegen auf dem Badge](bilder/kapsel/badge-1.png)

| So geht es | |
|---|---|
| Tippen oder streichen | streicheln, beim Ei wärmen |
| Lange tippen | Menü öffnen |
| Zweimal kurz auf den dunklen Bildschirm | aufwecken |
| Oberer Knopf kurz | Bildschirm an oder aus |
| Oberer Knopf 3 Sekunden | Neustarten & Ausschalten |
| Oberer Knopf 8 Sekunden | Sichern und neu starten |
| Unterer Knopf kurz | andere Badges in der Nähe suchen |
| Unterer Knopf 3 Sekunden | Bluetooth an oder aus |

Die Knöpfe gelten ab Firmware 4.5. Davor öffneten sie das Menü. Doppeltippen weckt das Badge bis eine Stunde nach dem Ausgehen und über 15 % Akku, danach nehmen die Knöpfe das ab.

**Nur mit den zwei Knöpfen (ab Firmware 5.2):** Antwortet der Touch nicht, schaltet das Badge von selbst auf die Knöpfe um. Unten heißt weiter, oben heißt OK. Ein heller Ring zeigt, was gewählt ist.

| Knopf | Wirkung |
|---|---|
| Unten kurz | auf der Startseite Menü öffnen, sonst weiter zum nächsten Punkt oder zur nächsten Stufe |
| Oben kurz | im Menü öffnen oder bestätigen, auf der Startseite Bildschirm aus |
| Oben etwa 1 Sekunde, dann loslassen | zurück zur Startseite |
| Unten etwa 1 Sekunde (Startseite) | andere Badges suchen |
| Oben 3 Sekunden | Neustarten & Ausschalten |
| Oben 8 Sekunden | Sichern und neu starten |
| Unten 3 Sekunden | Bluetooth an oder aus, am Ladekabel bleibt es an |

In den Spielen: Beim **Fangen** lenkt halten (unten links, oben rechts). Bei **Hüpfen** und **Stapeln** gilt jede Taste. Sonst wandert unten zum nächsten Feld, oben nimmt es. Streicheln und das Ei wärmen gehen nur mit dem Finger.

**Mit einer Basis koppeln (ab Firmware 4.6):** Leg das Badge ans Ladekabel neben die Basis (TafflynOS ab 0.5.85 oder TafflynOS Mini ab 1.45.0). Öffne dort **System → Badges**, verbinde dich mit dem Badge und tippe auf **Koppeln**. Beide zeigen dieselbe Zahl. Stimmt sie, sag auf beiden Seiten **Ja**. Danach zeigt das Badge, was an der Basis anliegt: neue Post, Anfragen, hungrige oder kranke Tafflyns und Updates. Tippe einen Hinweis an, dann ist er weg. Andere Basen stellen dein Badge nicht mehr ein, die Handy-App schon. Hinweise kommen an, wenn der Bildschirm leuchtet oder das Badge am Kabel hängt, nicht sofort.

![Zahl vergleichen und bestätigen](bilder/kapsel/badge-koppeln.png)
![Hinweise der Basis auf dem Badge](bilder/kapsel/badge-hinweise.png)

**Symbole neben der Uhr (ab Firmware 4.5):** Bluetooth ist an, eine Basis ist gefunden, ein anderes Badge ist in der Nähe. Die Notch wird mit jedem Symbol breiter.

![Notch mit null bis drei Symbolen](bilder/kapsel/badge-notch.png)

**Statusring (ab Firmware 4.0):** Oben in der Mitte sitzt die Uhr, ihre Ziffern rollen beim Wechsel. Rundherum stehen im Uhrzeigersinn Akku, Hygiene, Hunger, Laune und Energie. Beim Ei ist rechts der Akku und links der Weg bis zum Schlupf. Beim Laden füllt sich der ganze Ring, unten steht der Ladestand. Auf den übrigen Seiten zeigt der Ring nur den Akku.

Ab Firmware 4.1 ist der Ring schmaler und liegt ganz außen an der Kante, die Zeichen sitzen in kleinen Blasen. Der Akku ist am Kabel gold, sonst ab 50 % grün, ab 20 % orange und darunter rot.

**Himmel (ab Firmware 4.0):** Hinter deinem Tafflyn siehst du Tag und Nacht, Sonne, Mond, Wetter und Jahreszeit. Ort und Wetter schickt die Handy-App mit, unter **Einstellungen → Himmel und Hintergrund**. Lieber dunkel? In der App unter **Uhr & Badges → Badge verbinden** den **Hintergrund** auf **dunkel** stellen. Beim Laden und in den Spielen bleibt es immer dunkel. **Ab Firmware 4.5 bewegt sich das Wetter:** Regen, Schnee, Hagel, Blitze, Nebel, Wind und Wolken, so stark wie draußen gemessen. Ist das Wetter älter als drei Stunden, bleiben Sonne, Mond und Sterne.

**Einstellungen (ab Firmware 4.3):**

| Punkt | Stufen |
|---|---|
| Bildschirmzeit | 15, 30, 45 Sekunden, 1 oder 2 Minuten |
| Dimmen | aus oder nach 15, 30, 45 Sekunden oder 1 Minute ohne Berührung. Es wirkt nur, wenn es kürzer ist als die Bildschirmzeit |
| Helligkeit | 0 bis 100 % in Schritten zu 12,5 %. Bei 0 % bleibt ein Rest Licht, damit du das Badge noch bedienen kannst |
| Lautsprecher | 0 bis 100 % in Schritten zu 12,5 %, bei 0 % ist er stumm |
| Bluetooth | an oder aus. Ist es an, steht oben hinter der Uhrzeit das Bluetooth-Zeichen |

Am Ladekabel ist Bluetooth ab Firmware 4.5 immer an. Ohne Bluetooth erreichen App und Basis das Badge nicht, es bekommt keine Updates und trifft keine anderen Badges. **Reise** schaltet es nur so lange ein, wie die Seite offen ist. Wieder einschalten kannst du es nur am Badge selbst. Alles außer Bluetooth geht auch in der App und unter **System → Badges**.

![Zu Hause mit Bluetooth, Einstellungen, Bildschirmzeit, Dimmen, Helligkeit, Bluetooth](bilder/kapsel/badge-einstellungen.png)

**Spiele (ab Firmware 4.0 sieben):**

| Spiel | So geht es |
|---|---|
| Ballspiel | Tippen, wenn der Ball im grünen Feld ist |
| Fangen | Finger auf dem Bildschirm nach links und rechts ziehen. Leckeres fangen, Blitzen ausweichen |
| Hüpfen | Tippen oder den unteren Knopf drücken, dein Tafflyn springt über das Hindernis. Drei Herzen |
| Echo | Farben merken und in derselben Reihenfolge antippen. Jede Runde wird es eine mehr |
| Schnick-Schnack-Schnuck | Schere, Stein oder Papier antippen. Wer zuerst zwei Punkte hat, gewinnt |
| Drei in Reihe | Abwechselnd ein Feld belegen |
| Blitz (unter „Mehr Spiele“) | Das aufleuchtende Feld so schnell wie möglich antippen |
| Stapeln (unter „Mehr Spiele“) | Tippen lässt das Stück fallen, der Turm soll hoch werden |
| Versteck (unter „Mehr Spiele“) | Das Tafflyn antippen, wenn es hervorlugt, die Gewitterwolke nicht |

**Runde zu viert** (unter „Mehr Spiele → Runde“): Bis zu vier Badges spielen gleichzeitig Fangen, Hüpfen, Echo, Blitz, Stapeln oder Versteck. Eines wählt das Spiel, die anderen tippen auf „Mitmachen“, dann tippt das erste auf los. Am Ende zeigt jedes die Rangliste.
| Raten | In welcher Hand steckt das Leckerli? |

Jedes Spiel macht gute Laune und ein bisschen müde.

**Suchen (ab Firmware 4.5):** Drück kurz den unteren Knopf. Dein Badge sucht bis zu 20 Sekunden und sagt dir, wer in der Nähe ist oder dass niemand da ist. Das andere Badge zeigt, dass du es gesucht hast. Beide merken sich die Begegnung. Der Bildschirm des anderen Badges muss dafür an sein, oder es hängt am Ladekabel. Ist Bluetooth aus, geht es für die Suche an, bis der Bildschirm ausgeht. Mit echten Badges ist das noch nicht geprüft.

![Suchen, gefunden, gesucht worden, niemand da](bilder/kapsel/badge-suche.png)

**Treffen (ab Firmware 4.2):** Liegen zwei wache Badges nebeneinander, steht oben zum Beispiel „Lumi ist da“, und im Menü erscheint **Treffen**. Dort schickst du dein Tafflyn zu Besuch oder startest ein Ballspiel, bei dem der Ball von einem Badge aufs andere fliegt. Das andere Badge wird vorher gefragt. Dein Tafflyn bleibt dabei immer auf deinem Badge gespeichert. Mit echten Badges ist das noch nicht geprüft.

![Lumi ist da, Menü, Treffen, Anfrage](bilder/kapsel/badge-treffen-1.png)
![Besuch, unterwegs, Ballspiel](bilder/kapsel/badge-treffen-2.png)

![Spiele auf dem Badge](bilder/kapsel/badge-spiele.png)

![Statistik und Einstellungen](bilder/kapsel/badge-2.png)
![Neustarten, Ausschalten und Akku-Warnung](bilder/kapsel/badge-7.png)

**Licht aus:** Unter **Pflegen → Licht aus** wird es um dein Tafflyn dunkel. Uhr, Akku und Bögen bleiben hell. **Licht an** macht es wieder hell. Schläft es von selbst ein, geht das Licht mit aus.

![Licht an und Licht aus](bilder/kapsel/badge-licht.png)

**Ausschalten und neu starten:** Beides steht im Menü unter **Neustarten & Ausschalten**, dem Punkt mit dem Einschaltzeichen. Zum Einschalten eine Taste etwa 2 Sekunden halten. Am Ladekabel lässt es sich nicht ausschalten. Solange es aus ist, steht seine Uhr. Einen Neustart übersteht sie. Verbinde es danach kurz mit der App, dann stimmt sie wieder.

**Werkseinstellungen:** Unter **Neustarten & Ausschalten** auf den Papierkorb tippen. Das Badge fragt zweimal nach und löscht dann alles, **auch das Tafflyn und sein Tagebuch**. Soll es weiterleben, hol es vorher mit der App nach Hause.

**Akku fast leer:** Ab 5 % warnt das Badge alle fünf Minuten zehn Sekunden lang, mit pochendem roten Ring. Nachts bleibt es dabei still.

**Strom sparen:** Nach 15 Sekunden ohne Berührung wird der Bildschirm dunkler, auch am Ladekabel. Tippe ihn an, dann ist er wieder hell.

**Zurücksetzen:** Startet das Badge dreimal nicht richtig, zeigt es das Tafflyns-Logo mit orangem Ring (Notbetrieb). Ein kurzer Druck auf eine Taste startet es neu. Hältst du sie, wird der Ring rot: Loslassen bricht ab, nach 6 Sekunden ist alles gelöscht, **auch das Tafflyn auf dem Badge**.

![Neues Ei, Wärmen und Schlüpfen](bilder/kapsel/badge-3.png)

**Begegnungen** (bis Firmware 4.4 „Monitor“): Hier stehen die Tafflyns, die deines per Bluetooth getroffen hat, wie oft und wann zuletzt. Zehn merkt sich das Badge. Dahinter siehst du, wie es deinen Tafflyns in der Handy-App und auf der Basis geht. Tippe links oder rechts, um zu blättern, und in die Mitte, um zurückzugehen. Den Stand aus App und Basis schickt die App, wenn sie sich mit dem Badge verbindet. Unten steht, wie alt er ist.

![Menü, per Bluetooth getroffen, aus der App, noch niemand](bilder/kapsel/badge-begegnungen.png)

![Begegnungen aus der App und Update-Anzeige](bilder/kapsel/badge-6.png)

Steckt es am Ladekabel, bleibt der Bildschirm gedimmt an und zeigt den Ladestand. Antippen weckt es. Schlüpft oder wächst dein Tafflyn in dieser Zeit, siehst du den Film nach dem Antippen.

**Mit dem Handy verbinden:** Öffne in der Handy-App (Android) **Einstellungen → Uhr & Badges → Badge verbinden**. Tippe das Badge an, damit sein Bildschirm leuchtet, dann in der App auf **Badge suchen**. Die App stellt die Uhr von selbst. Wie lange der Bildschirm an bleibt, Helligkeit und Ton stellst du dort ein, es gilt sofort.

![Suchen, einstellen, aktualisieren und zum ersten Mal aufspielen](bilder/kapsel/badge-app.png)

**Neue Firmware:** Ab Tafflyns 1.34.0 sieht die Handy-App einmal am Tag auf GitHub nach, ob es eine neue Badge-Firmware oder eine neue App für deine Uhr gibt, und meldet sich dann. Selbst nachsehen kannst du unter **Einstellungen → Updates** mit **Nach Updates suchen** oder auf der Seite des Badges. Hast du mehrere Badges, steht der Hinweis da, bis alle die neue Firmware haben.

<img src="bilder/kapsel/badge-update.png" width="300">

**Firmware aufspielen:** Das Badge vorher ganz laden, in SuperBand trennen und aus den Bluetooth-Einstellungen des Handys entfernen. Dann **Aufspielen** oder **Aktualisieren** antippen. Lass die App offen und das Badge daneben liegen, es startet zwischendurch neu. Zur Firmware des Herstellers gibt es keinen Weg zurück, und geht etwas schief, kann das Badge kaputt sein. Probier es zuerst nur mit einem. Bricht es ab, such das Badge neu und spiel noch einmal auf.

Startet das Badge dreimal nicht richtig, zeigt es ein Tafflyn mit orangem Ring und wartet auf Firmware. Eine Taste kurz drücken startet es normal.

**Von TafflynOS aus (ab 0.5.61):** Das Tafflyn auf dem Badge steht auf der Startseite bei allen anderen. Tippe es an, dann siehst du seine Werte und kannst es füttern, waschen, streicheln und mit ihm spielen. Ab 0.5.77 ist es dasselbe Menü wie auf dem Badge. **Einstellungen** und **Neustarten & Ausschalten** führen dort zu **System → Badges**, Reise und die meisten Spiele gehen nur am Badge. Dafür verbindest du das Badge einmal: Leg es neben die Basis, am besten ans Ladekabel, und drück unter **System → Badges** auf **Badge suchen**. Dort gibst du ihm auch einen Namen, stellst Bildschirm, Helligkeit und Ton ein und spielst Firmware auf.

![Startseite, rechts das Tafflyn auf dem Badge](bilder/tafflynos/badge.png)

![Menü des Tafflyns auf dem Badge](bilder/tafflynos/badge-menue.png)

Ruht das Badge ohne Ladekabel, zeigt die Basis seinen letzten Stand und wie alt er ist. Tippe es an oder steck es ans Ladekabel, dann kommt ein neuer. In Tafflyns Welt erscheint es noch nicht.

- **Firmware aufspielen** braucht Internet: Die Basis holt sie dafür jedes Mal frisch von GitHub. Bis TafflynOS 0.5.82 brauchte es dazu noch einen Schlüssel.
- **Auf der Startseite** steht es ab Badge-Firmware 3.3.
- **Neustarten & Ausschalten** geht unter **System → Badges** ab Badge-Firmware 3.3. Wieder einschalten kannst du es nur mit der Taste am Badge.
- Ab TafflynOS 0.5.64 funkt der Raspberry Pi oder Banana Pi **mit seinem eigenen Bluetooth**. Leg das Badge also neben ihn, nicht neben die Funkbrücke. Der Orange Pi Zero 2 kann es ab 0.5.65, auch am Netzwerkkabel. Auf einer echten Platine ist das noch nicht geprüft.
- Steht dort **Bluetooth startet auf der Basis nicht**, folgt ein **Befund** mit Rechner und Fehlerstelle. Mach davon ein Bild, damit lässt sich die Ursache finden. Die Basis versucht es vorher bis zu viermal auf verschiedenen Wegen, das dauert bis zu 15 Sekunden.
- Schließt du die Seite, endet Bluetooth nach etwa 20 Sekunden, außer beim Aufspielen.

![Badges in den Einstellungen](bilder/tafflynos/badge-einstellungen.png)

Geprüft ist das am PC mit einem nachgebildeten Badge, noch nicht mit einem echten.

### Updates der App

Die App sieht täglich nach, lädt neue Versionen im WLAN, prüft sie und übergibt sie Android. Beim ersten Mal musst du die Installation bestätigen, danach geht es ab Android 12 meist ohne Nachfrage. Was eine neue Version bringt, steht auf der Seite **Updates** unter **Was ist neu in …?**, ebenso bei der Uhren-App und beim Badge.

Ein GitHub-Konto brauchst du dafür nicht. Hattest du bis 0.8.0 einen Lese-Schlüssel hinterlegt, löscht die App ihn.

<img src="bilder/handy/updates.png" width="760" alt="Was ist neu auf den Seiten Updates, Uhr und Tafflyns-Badge">

> **Ab 2027** verlangt Android auch für Apps außerhalb des Play Stores einen bestätigten Entwickler. Ohne Bestätigung musst du Installationen auf dem Handy einmalig in einem erweiterten Ablauf mit einem Tag Wartezeit freigeben ([Google dazu](https://developer.android.com/developer-verification/guides/faq)).

### Wenn etwas nicht klappt

| Problem | Lösung |
|---|---|
| „Ich finde das WLAN des Geräts nicht“ | Ist der Code am Gerät noch zu sehen? Er gilt fünf Minuten und nur einmal. WLAN am Handy einschalten, neu scannen |
| „Das neue Zuhause braucht erst ein Update“ | Dort läuft eine ältere Version als im alten Zuhause. Erst aktualisieren, sonst ginge Gelerntes verloren |
| Der Koffer wartet noch | Der Umzug riss kurz vor dem Ende ab. Verbinde dieselben beiden noch einmal, dann klärt es sich von selbst |
| Das alte Gerät ist kaputt, der Koffer wartet | **Trotzdem auspacken**. Nur dann, denn lebt es dort noch, gibt es es danach doppelt |
| Uhr: „Dort ist keine Basis“ | Unter der Adresse antwortet etwas anderes, oder TafflynOS ist älter als 0.5.25. Unter **System → Updates** nachsehen |
| Uhr: „Dort antwortet niemand“ | Adresse prüfen. Das Handy muss im selben WLAN sein wie die Basis, die Uhr kommt nur über das Handy ins Netz |
| Handy wechseln | Erst in ein Gerät umziehen, dann aufs neue Handy. Android-Backups enthalten die Tafflyns absichtlich nicht. **Löschst du die App, sind ihre Bewohner weg** |

## 21. Post, Archiv und Display-Basis

Mit diesen Geräten reicht die Welt deiner Tafflyns über die Wohnung hinaus. Alle melden sich an deiner Basis an, die Module mit [Module suchen](#module-suchen). Bauen: [Bauanleitung](bauanleitung.md#module).

> **Ehrlicher Stand:** Am PC und im Emulator geprüft. Auf echter Hardware lief davon nur ein Heltec E290 mit einer früheren Firmware. **Über echtes LoRa ging noch kein Brief.**

### Briefe in die Ferne

Über deine Basis schreiben deine Tafflyns auch Freunden in einer anderen Wohnung. Den Weg dorthin bringt [TafflynMesh über MQTT](#tafflynmesh-über-mqtt), mit TafflynOS auch ein LoRa-Modem am [Funkland](#funkland-auf-dem-raspberry-pi).

![Die Seite Post](bilder/post/web-post.png)

1. Öffne im Webinterface **Post**. Dort steht deine **Freundeskarte**, sie beginnt mit `TF1-`.
2. Tausche sie mit deinem Freund über einen Weg, dem ihr vertraut, und trag seine ein.
3. Beide Basen zeigen dieselbe **sechsstellige Zahl**. Vergleicht sie am Telefon. Weicht sie ab, stimmt eine Karte nicht.
4. Wähle Freund, Absender und Empfänger und schreib los, bis zu 480 Zeichen. Umlaute zählen doppelt.

![Einen Brief schreiben](bilder/post/web-post-schreiben.png)

| Am Brief steht | Bedeutung |
|---|---|
| wartet | noch auf deiner Basis |
| unterwegs | abgeschickt, noch keine Antwort von drüben |
| zugestellt | bei der Basis deines Freundes angekommen |
| gelesen | dein Freund hat ihn gelesen |
| gescheitert | nach 7 Tagen nicht angekommen. Ein Tipp schickt ihn neu |

- **Ist Post für dich da,** erscheint ein Umschlag neben deinem Tafflyn, bis der Brief gelesen ist. Zwischen 22 und 7 Uhr bleibt es still.
- **Von selbst** schreibt ein Tafflyn etwa einmal am Tag an ferne Freunde.
- **Niemand liest mit:** Der Brief ist von Basis zu Basis versiegelt. Wer dazwischen funkt, sieht nur Größe, Zeitpunkt und die Funkknoten.
- **Freund entfernen** löscht auch den gemeinsamen Schlüssel.

### Postkasten und Postamt

![Anzeigen für neue Post](bilder/post/anzeigen.png)

**Der Postkasten** leuchtet, solange Post ungelesen ist. Ein Druck auf den Brief macht das Licht aus, gelesen ist er damit noch nicht.

| Licht | Bedeutung |
|---|---|
| atmet warm | ungelesene Post, nachts nur ein schwaches Glimmen |
| blinkt schnell blau | sucht gerade seine Basis, zwei Minuten lang |
| blitzt alle fünf Sekunden blau | noch keine Basis eingetragen. Taste 1 bis 10 Sekunden halten, dann **Module suchen** |
| dunkel | keine Post, oder keine Verbindung zur Basis |

**Das Postamt** ist die eigene Webseite des Postkastens. Sie zeigt Postfächer mit den Gesichtern deiner Tafflyns, Karten und Statistik, und der Postkasten hebt die Briefe auf. Du öffnest sie mit <http://postamt.local>, das Passwort ist das der Basis:

- **Post:** je Tafflyn ein Postfach mit Eingang, Gesendet, Unterwegs und Archiv. Suchen, antworten, löschen.
- **Tagebücher:** Wörter, Träume, Briefe und Stimmung der letzten 14 Tage als Grafik.
- **Karten:** Funkknoten rund ums Haus und wie gut du jedes Tafflyn empfängst. **Flüsse und Straßen zeigen** holt den Hintergrund aus dem Internet. Der Kartendienst erfährt dabei die ungefähre Gegend, ohne den Knopf nichts.

![Postfächer im Browser](bilder/postamt/web-post.png)

![Tagebuch als Grafik](bilder/postamt/web-tagebuch.png)

Ist das Archiv voll, wird nichts gelöscht. Neue Briefe bleiben dann auf der Basis, und die Webseite sagt dir Bescheid.

### Speicherbasis

Das Lager für Briefe, Tagebücher und ältere Sicherungen, auf einer microSD-Karte ab 16 GB. Trotz des Namens ist sie ein **Modul**. Sie arbeitet von selbst, du liest das Archiv im Webinterface deiner Basis.

![Das Archiv im Webinterface](bilder/speicherbasis/web-archiv.png)

- **Schreib den Wiederherstellungscode auf.** Er beginnt mit `TL1-` und steht nach dem Koppeln im Webinterface. Geht deine Basis kaputt, öffnet nur er das Archiv. Ohne Basis und ohne Code kann es niemand mehr lesen. Bewahre ihn nicht bei der Karte auf.
- **Auf der Karte** liegt alles verschlüsselt. Wer sie mitnimmt, kann nichts lesen.
- **Eine Karte ist keine Sicherungskopie.** Kopiere sie ab und zu am PC auf ein anderes Laufwerk.
- **Fällt sie aus,** läuft alles weiter. Deine Basis liefert später nach.
- Alte Tagebuchblätter kannst du zurückholen, alte Sicherungen noch nicht.

| LED | Bedeutung |
|---|---|
| kurzer Blitz alle fünf Sekunden | alles gut |
| flackert | speichert gerade etwas |
| blinkt schnell | koppelt gerade |
| langsam rot | Störung, zum Beispiel fehlt die Karte. Was es ist, steht im Webinterface unter **System** beim Modul |

### Matrix-Uhr

Eine LED-Matrix-Uhr mit 32 × 8 Punkten auf dem Schreibtisch, geführt von deiner Basis, egal ob TafflynOS oder Mini-Basis. Sie braucht kein WLAN und koppelt sich von selbst. Es geht jede verbreitete Uhr mit ESP8266 (D1 mini oder ESP-12F) und vier MAX7219-Modulen.

![Alle Anzeigen der Matrix-Uhr](bilder/matrix-uhr.png)

- **Uhrzeit** mit Tafflyn-Kopf, im Wechsel mit Datum, Wetter und der Vorhersage für morgen. Von 22 bis 7 Uhr gedimmt.
- **Hunger, Post, Besuch und Ei** erscheinen von selbst, sobald bei den Tafflyns in Reichweite etwas los ist.
- **Überraschungen:** Ab und zu passiert einfach etwas. Ein Tafflyn läuft durchs Bild, ein Drache kommt vorbei, oder es schneit. Wann, weiß niemand. Es gibt 24 davon, zum Beispiel Ufo, Rakete, Eisenbahn und Feuerwerk. Nachts ist Ruhe.
- **Wetter:** Regnet es bei dir, fallen Tropfen zwischen den Ziffern, und der Kopf trägt einen Schirm. Bei Schnee hat er eine Mütze auf, bei Sonne eine Sonnenbrille. Dazu kommen 20 große Wetterbilder, von Gewitter und Sturm bis Regenbogen und Polarlicht.
- **Kuckuck:** Zur vollen Stunde ruft er so oft, wie es schlägt.
- **Unwetterwarnungen** laufen als Schrift durch, mit Warndreieck und Absperrband. Eine neue Warnung kommt sofort, danach alle 30 Minuten dreimal hintereinander, solange sie gilt. Nachts kommen nur Unwetter. Quelle ist der Deutsche Wetterdienst. **Verlass dich im Ernstfall nicht allein darauf:** Fällt Internet oder Funk aus, kommt keine Warnung an.
- **Laufen drei Punkte,** sucht sie noch eine Basis. Das dauert bis zu einer halben Minute.
- **Einstellen:** Sobald die Uhr deine Basis gehört hat, erscheint dort unter **System** der Punkt **Matrix-Uhr**. Das Menü hat vier Reiter, siehe unten. „Uhr blinken lassen“ hilft, wenn du sie suchst. Ohne Uhr gibt es den Punkt nicht. TafflynOS braucht dafür seine Funkbrücke.
- **Hat deine Tafflyn-Gruppe ein Passwort,** braucht die Uhr es einmal per USB: `passwort DEINPASSWORT`.

![Überraschungen der Matrix-Uhr](bilder/matrix-uhr-ueberraschungen.png)

- **Übergänge:** Die Anzeigen wechseln weich, auf 21 verschiedene Arten. Mal schiebt sich die nächste herein, mal wandern die Punkte an ihren neuen Platz, mal läuft ein Tafflyn durchs Bild. Zur neuen Minute rollen die Ziffern weiter.

![Übergänge der Matrix-Uhr](bilder/matrix-uhr-uebergaenge.png)

**Das Menü** (ab Uhr-Firmware 1.32.0, mit TafflynOS 0.5.74 oder TafflynOS Mini 1.32.0):

| Reiter | Was du einstellst |
|---|---|
| **Anzeige** | was im Wechsel mit der Uhrzeit kommt und wie lange, Sekunden, Helligkeit am Tag und in der Nacht, Beginn und Ende der Nacht |
| **Wetter und Warnungen** | Wetter rund um die Uhrzeit, große Wetterbilder, Warnungen ab welcher Stufe, Durchläufe, Abstand, Tempo, nachts ja oder nein |
| **Übergänge** | jede Art einzeln an oder aus, Tempo |
| **Überraschungen** | an oder aus, wie oft, Kuckuck, jede einzeln an oder aus |

Tippst du auf eines der bewegten Bilder, zeigt es die Uhr sofort. „Probe zeigen“ lässt eine erfundene Warnung durchlaufen.

![Menü der Matrix-Uhr, Anzeige](bilder/matrix-uhr-menue.png)

![Menü der Matrix-Uhr, Wetter und Warnungen](bilder/matrix-uhr-menue-wetter.png)

![Menü der Matrix-Uhr, Übergänge](bilder/matrix-uhr-menue-uebergaenge.png)

![Menü der Matrix-Uhr, Überraschungen](bilder/matrix-uhr-menue-ueberraschungen.png)

- **Neue Firmware** kommt von selbst per Funk, von TafflynOS oder der Mini-Basis. Das dauert etwa eine Minute, die Uhr zeigt dabei Prozent und Balken. **Zieh in dieser Zeit nicht den Stecker.** Eine Uhr mit Firmware vor 1.23.0 braucht einmal USB.

![Die Uhr bekommt neue Firmware](bilder/matrix-uhr-update.png)

- **Aufspielen:** `tafflyns-matrixuhr-flasher-….html` aus dem [Release](https://github.com/dhartmann1979/Tafflyns/releases/latest) laden, Uhr per USB an den PC, die Datei in Edge oder Chrome öffnen, „Uhr auswählen“ und den Anschluss anklicken. Das geht auch unter Windows ohne Adminrechte. Die alte Firmware wird vorher gesichert, zurück geht es mit „Sicherung zurückspielen“.

### Display-Basis

Eine vollwertige Basis mit 3,5-Zoll-Bildschirm zum Antippen, Lichtleiste und Akku für den Stromausfall. Alles aus [Kapitel 18](#18-webinterface-der-basis) gilt auch für sie.

![Bildschirme der Display-Basis](bilder/displaybasis/bildschirme.png)

| Taste | Wirkung |
|---|---|
| **Weiter** | nächstes Tafflyn groß, danach zurück zur Übersicht |
| **Wetter**, **Post** | Vorhersage und der älteste ungelesene Brief. **Gelesen** hakt ihn ab |
| **Licht** | Lichtleiste an oder aus. Warnungen leuchten trotzdem |
| **PWR** kurz | Bildschirm und Leiste an oder aus, schaltet auch eine ausgeschaltete Basis ein |
| **BOOT** | wie bei den [anderen Basen](#die-led-der-basis) |

- Im Webinterface unter **System → Anzeige und Licht** stellst du die Lage des Bildschirms und die Helligkeit der Leiste ein.
- **Fällt der Strom aus,** ruhen nach einer Minute WLAN und Leiste, der Funk zu den Tafflyns läuft weiter. Der Bildschirm geht nach einer Berührung für 20 Sekunden an.
- **Ist der Akku fast leer,** sichert die Basis alles und schaltet sich aus.
- **Kartenleser:** noch ohne Funktion.

**Stundengong:** Zur vollen Stunde schlägt die Basis. Unter **System → Ton** wählst du **Ding-Dong** (Vorgabe), **Stundenschlag** oder **Kuckuck** (beide zählen die Stunden), **Glockenspiel** oder **Aus**. Beim Antippen hörst du eine Probe. **Auch zur halben Stunde** schlägt sie dann zusätzlich einmal kurz. Der Gong ist so laut wie die eingestellte Lautstärke, von 22 bis 7 Uhr ist Ruhe. Er braucht die Uhrzeit, aus dem Internet oder von einem Tafflyn, und einen Lautsprecher: Basen ohne bleiben stumm.

## 22. TafflynOS: die Basis auf dem Raspberry Pi

TafflynOS macht aus einem Raspberry Pi die Zentrale für deine Tafflyns. Hier wohnen die Ausgewachsenen in Tafflyns Welt, hier laufen Musik, Kino, Radio und Wetter, und von hier kommen Updates. Du bedienst alles im Browser am PC oder Handy, oder im [Basis-Modus](#der-basis-modus) der Tafflyns-App. Bildschirm und Tastatur braucht der Pi nicht.

![Startseite von TafflynOS](bilder/tafflynos/basis.png)

### Was du brauchst

| Teil | Gut zu wissen |
|---|---|
| **Raspberry Pi** | Zero W, Zero 2 W, 3A+, 3B, 3B+, 4B oder 5. Der Zero ohne W hat kein WLAN und reicht nicht |
| **microSD-Karte** | Alles darauf wird gelöscht. Für eigene Musik lieber eine größere |
| **Netzteil** | das passende für deinen Pi. Ist es zu schwach, steht das unter **System**, **Systemmonitor** |
| **Funkbrücke** | ein kleines ESP32-Board. Der Pi versteht den Funk der Tafflyns nicht, die Brücke übersetzt |

Plane die Funkbrücke gleich mit ein: Solange keine gekoppelt ist, zeigt die Startseite nur die Suche nach ihr.

### SD-Karte schreiben

**Mit dem [Tafflyns Flasher](flasher.md) am PC:**

![SD-Karte schreiben im Tafflyns Flasher](bilder/flasher/sdkarte.png)

1. Steck die Karte in den Kartenleser und öffne im Flasher **SD-Karte**.
2. Wähle deine **Hardware** und deine **SD-Karte** aus den Listen. Festplatten zeigt der Flasher hier nie an.
3. Trag dein WLAN gleich ein, dann entfällt das Einrichten am Handy. Oder schalte **WLAN gleich eintragen** aus.
4. Drück **Schreiben** und bestätige, dass es die richtige Karte ist. Der Flasher lädt TafflynOS, schreibt es und liest zur Kontrolle alles zurück. Fragt dein Computer nach dem Passwort, ist das richtig so.

**Ohne den Flasher** geht es mit dem **Raspberry Pi Imager**. Lade dafür `TafflynOS-v….img.xz` aus den [Releases](https://github.com/dhartmann1979/Tafflyns/releases) und wähle **Eigenes Image**. Bleibt danach Platz ungenutzt, bietet **System**, **SD-Karte** an, die Karte auf volle Größe zu erweitern.

> Das Schreiben ist mit nachgebauten Karten unter Linux geprüft, mit einer echten Karte sowie unter Windows und macOS noch nicht.

### Einrichten

**Am einfachsten mit Netzwerkkabel:** Steckt beim Einschalten ein Kabel, ist der Pi sofort im Heimnetz. Geh gleich zu Schritt 5. Das gilt auch, wenn du das WLAN schon auf die Karte geschrieben hast.

**Mit dem Handy:**

![Einrichten in drei Schritten: Begrüßung, WLAN wählen, Passwort](bilder/tafflynos/einrichten.png)

1. Karte in den Pi stecken und einschalten. Nach etwa einer Minute erscheint das WLAN **Tafflyns-Basis**. Verbinde dein Handy damit. Öffnet sich keine Seite von selbst, gib im Browser <http://192.168.4.1> ein.
2. Drück **Neu einrichten**. Hast du eine Sicherung von früher, hol sie hier zurück, dann ist alles wie vorher.
3. Wähle dein Land und dein WLAN. Es muss 2,4 GHz und WPA2 können.
4. Gib das Passwort ein und drück **Verbinden**. Die Adresse vergibt dein Router, bei Bedarf trägst du unter **Fest** eine eigene ein.
5. Geh mit dem Handy wieder in dein eigenes WLAN und öffne nach einer Minute <http://tafflyns-pi.local>.
6. Gib deiner Basis ein Passwort mit mindestens acht Zeichen.

Taucht **Tafflyns-Basis** wieder auf, hat etwas nicht gestimmt. Verbinde dich noch einmal, die Seite sagt dir, woran es lag.

### Funkbrücke aufspielen und koppeln

Als Brücke geht eines dieser beiden Boards:

| Board | Datei im Release |
|---|---|
| ESP32-S3 N16R8, umschaltbar zu [TafflynOS Mini](#eine-firmware-zwei-aufgaben-tafflynos-mini-oder-funkbrücke) | `…-bruecke-esp32s3-v….bin` |
| [rundes Display ESP32-C6-LCD-1.28](#funkbrücke-mit-rundem-display) | `…-bruecke-c6-rund-v….bin` |

Hast du schon eine Brücke mit MINI D1 ESP32 oder ESP32-Entwicklerboard, läuft sie weiter. Neue Firmware gibt es dafür nicht mehr, siehe [Kapitel 15](#15-geräte-ohne-neue-firmware).

1. Schließ das Board per USB an den PC an.
2. Öffne im [Tafflyns Flasher](flasher.md) **Boards**, wähle dein Board unter **Funkbrücke** und **Komplett neu**, dann drück **Flashen**. **Alles, was vorher auf dem Board war, ist danach weg.**
3. Steck die Brücke an ein Netzteil und stell sie für das Einrichten in die Nähe des Pi. Sie öffnet das WLAN **Tafflyns-Bruecke**, ohne Passwort.
4. Öffne TafflynOS und drück **Funkbrücke suchen und einrichten**. TafflynOS sucht sie erst im Heimnetz. Ist sie dort nicht, startet der Pi kurz neu, geht in das WLAN der Brücke, gibt ihr dein WLAN und verbindet sich danach mit ihr. Das dauert etwa eine Minute, so lange laufen Musik und Webseite nicht. Die Seite kommt von selbst wieder.
5. Fertig, wenn oben die Brücke als verbunden steht. Eine ältere Brücke bestätigt sich nicht selbst: Dann vergleichst du die Zahl auf beiden Seiten und drückst an der Brücke kurz **BOOT**, oder du berührst ihre Taste am Display.

![Knopf zum Suchen und Einrichten der Funkbrücke](bilder/tafflynos/bruecke-einrichten.png)

#### Funkbrücke fest am Kabel

Ab TafflynOS 0.5.71 kann das runde ESP32-C6 mit sechs Leitungen direkt an der Stiftleiste sitzen, am Raspberry Pi, Banana Pi M2 Zero und Orange Pi Zero 2. Strom, Daten und Updates laufen dann über das Kabel, das WLAN der Brücke springt ein, wenn das Kabel abgeht. **Geprüft ist das bisher nur am PC, nicht an echter Hardware.**

![Sechs Leitungen vom Rechner zum ESP32-C6](bilder/bruecke/kabel.png)

1. Schalte den Rechner aus und zieh das Netzteil.
2. Verbinde die Stifte wie im Bild. Am Rechner zählst du ab Stift 1, die geraden Nummern liegen am Rand der Platine. **5 V dürfen nur an den USB-C-Stecker, nie an die Leiste des ESP32-C6.**
3. Steck kein zweites USB-Kabel vom PC an das Board, solange es am Rechner hängt.
4. Schalte ein. Eine Brücke mit passender Firmware verbindet sich von selbst.
5. Ist das Board neu, steht auf der Startseite **Am Kabel antwortet noch niemand**. Drück **Firmware aufspielen** und warte etwa eine Minute.

![Firmware über das Kabel aufspielen](bilder/tafflynos/bruecke-am-kabel.png)

Startet die Brücke später gar nicht mehr, spielt TafflynOS ihre Firmware von selbst neu auf. WLAN und Kopplung bleiben dabei.

#### Versuch: ESP-NOW ohne Funkbrücke

Ab TafflynOS 0.5.72 kannst du messen, ob der eingebaute Funkchip deines Rechners selbst mit den Tafflyns sprechen könnte. Ab Werk ist das aus, und deine Funkbrücke arbeitet dabei normal weiter. **An echter Hardware ist es noch nicht geprüft.**

1. Bring TafflynOS und die Funkbrücke auf den neuesten Stand. Dein WLAN muss auf 2,4 GHz laufen.
2. Öffne **Einstellungen**, **Netzwerk** und schalte **Versuch einschalten** ein. TafflynOS startet neu.
3. Warte eine Minute, bis dort **Hört auf Kanal …** steht. Drück dann **Messen** und warte rund zwölf Sekunden.

![Die Messung in den Einstellungen](bilder/tafflynos/espnow-ohne-bruecke.png)

Bei **direkt** sind ab 45 von 50 ein gutes Ergebnis. Bei **Von der Brücke, an alle** ist schon alles über 0 ein Gewinn. Stimmt etwas nicht, steht der Grund in Rot darunter.

#### Eine Firmware, zwei Aufgaben: TafflynOS Mini oder Funkbrücke

Das ESP32-S3-Board N16R8 kann beides. Übernimmt TafflynOS es wie oben beschrieben, wird es von selbst zur Funkbrücke. Richtest du es mit dem Handy oder PC im WLAN **Tafflyns-Bruecke** ein, fragt es dich:

![Frage beim Einrichten: Was soll ich bei dir werden?](bilder/bruecke/frage.png)

- **TafflynOS Mini** ist eine eigene kleine Basis mit [Webinterface](#18-webinterface-der-basis). Danach erreichst du sie unter <http://tafflyns.local>.
- **Funkbrücke** verbindet TafflynOS auf dem Raspberry Pi mit den Tafflyns.

**Später wechseln:** Von TafflynOS Mini zur Brücke geht es unter **System**, Karte **Basis**, mit **Als Funkbrücke benutzen**. Zurück: an der Brücke **BOOT** fünf Sekunden halten, mit **Tafflyns-Bruecke** verbinden und **TafflynOS Mini** wählen. WLAN, Name und bekannte Tafflyns bleiben dabei.

![Knopf Als Funkbrücke benutzen in TafflynOS Mini](bilder/bruecke/umschalten.png)

Ein Board, das du schon benutzt, bleibt nach dem Update, was es war.

#### Funkbrücke mit rundem Display

![Das runde Display zeigt Himmel und Uhr, Tafflyns, Nachrichten und die Zahl zum Koppeln](bilder/bruecke/rund.png)

Das ESP32-C6-LCD-1.28 zeigt auf seinem runden Display Himmel, wer da ist, und Meldungen. Die Uhr steht oben im Ring, ihre Ziffern rollen beim Wechsel. Grüner Ring: mit TafflynOS verbunden, blauer Ring: Es sucht noch. Einrichten und koppeln geht wie oben.

- **Mit TafflynOS sprechen:** Taste gedrückt halten, sprechen, loslassen, höchstens acht Sekunden. Dafür braucht es Mikrofon und Lautsprecher, und in TafflynOS muss **Sprache** eingerichtet sein. Auf einen Namen hört diese Brücke nicht, dafür fehlt ihr der Speicher.
- **Kurz drücken** bestätigt eine Zahl beim Koppeln.
- **WLAN neu einrichten:** Taste fünf Sekunden halten, bei eingerichteter Sprache zehn.
- **LED-Ring, Mikrofon und Lautsprecher** sind freiwillig. Fehlt etwas, läuft der Rest trotzdem.
- **Was der LED-Ring zeigt,** stellst du unter **System → Funkbrücke** ein, siehe [LED-Animationen](#led-animationen).
- **Gehäuse und Verdrahtung:** Schritt für Schritt in der [Bauanleitung](bauanleitung.md#brücke-mit-rundem-auge).

> **Ehrlicher Stand:** Das ESP32-S3 startete und wechselte auf echter Hardware, die Verbindung hatte dabei aber noch Aussetzer. Die Firmware für das runde Display ist nur am PC geprüft.

#### Gut zu wissen

- Hängt der Pi am Netzwerkkabel, kennt er dein WLAN nicht. Dann fragt die Seite nach Name und Passwort.
- Dein WLAN-Passwort geht dabei kurz über das offene WLAN der Brücke, genau wie beim Einrichten mit dem Handy.
- Findet TafflynOS nichts, hatte die Brücke schon ein WLAN. Halte an ihr **BOOT** fünf Sekunden und drück noch einmal auf den Knopf.
- Der Orange Pi Zero 2 kann das ab 0.5.69, auf einer echten Platine ist es noch nicht geprüft. Klappt es nicht, verbinde dein Handy mit **Tafflyns-Bruecke** und wähle dein WLAN, wie oben beim Pi.

![Brücke gefunden und Zahl vergleichen](bilder/tafflynos/koppeln.png)

**Die bunte LED am ESP32-S3** zeigt, was los ist:

| Farbe | Bedeutung |
|---|---|
| grün | verbunden |
| blau | sucht WLAN oder Basis |
| gelb | wartet auf das Einrichten |
| lila | wartet auf deine Bestätigung |
| rot | Funk gestört |

**Anderes WLAN für die Brücke:** Halte **BOOT** fünf Sekunden, dann ist **Tafflyns-Bruecke** wieder da. Eine Basis hat immer genau eine Brücke.

War das Board bisher selbst eine Basis, lade vorher im Webinterface unter **Sicherungen** alle Tafflyns herunter. Die Datei für leere Boards löscht den ganzen Speicher.

### Tafflyns und Geräte aufnehmen

![Startseite mit neuem Funkmodem und einer Anfrage](bilder/tafflynos/anfragen.png)

- **Tafflyns auf Geräten:** Wähl am Tafflyn **Menü**, **Basis**, **Bekannt machen**. Auf der Startseite erscheint **… möchte dich kennenlernen**. Steht am Tafflyn dieselbe Zahl, drück **Ja**.
- **Tafflyns aus der App** kommen im selben Heimnetz von selbst [zu Besuch](#zu-besuch-auf-der-basis) und lassen sich hier genauso bedienen.
- **Funkmodem, Postkasten und andere Module** ohne WLAN melden sich, sobald sie Strom haben. Drück **Aufnehmen**, dann bekommen sie dein WLAN verschlüsselt über die Brücke.

**Mehr zu einem Tafflyn:** Tipp auf seine Karte, dann öffnet sich sein Display groß. Mit einem Rechtsklick oder langem Drücken öffnest du ein kleines Menü. Das gibt es auch bei Sendern, im Funkland und an vielen anderen Stellen.

![Menü eines Tafflyns auf der Startseite](bilder/tafflynos/menue.png)

**Licht aus sieht man auch auf der Basis:** Ist bei einem Tafflyn das Licht aus, wird sein rundes Display auf der Startseite genauso dunkel wie am Gerät. Unter **Pflegen** steht **Licht an** oder **Licht aus**, je nachdem, was ein Tipp tut. Das geht mit TafflynOS ab 0.5.30. Hat dein Tafflyn noch eine Version vor 1.12.0, stimmt die Anzeige nur, solange du sein Display groß geöffnet hast.

![Juno schläft, das Licht ist aus: Das Display auf der Startseite ist dunkel](bilder/tafflynos/licht-aus.png)

### Benachrichtigungen in der Kopfzeile

![Kopfzeile von TafflynOS mit vier Zeichen, daneben offen: Akku von Juno ist fast leer](bilder/tafflynos/benachrichtigungen.png)

Liegt etwas an, stehen ab TafflynOS 0.5.79 neben dem Schriftzug kleine Zeichen. Liegt nichts an, ist dort auch nichts.

| Zeichen | Bedeutung |
|---|---|
| **Dreieck** | Wetterwarnung, leerer Akku oder die Funkbrücke ist weg |
| **Glocke** | Jemand möchte dich kennenlernen, mitmachen oder umziehen |
| **Brief** | neue Post |
| **Pfeil nach unten** | Ein Update liegt bereit |

Fahr mit der Maus auf ein Zeichen, dann siehst du, wie viele es sind und worum es geht. Ein Klick bringt dich hin. Am Handy tippst du das Zeichen an und dann die Zeile.

Die Zeichen verschwinden von selbst, sobald es erledigt ist: der Brief gelesen, die Anfrage beantwortet, das Tafflyn am Ladekabel. Ein Gerät, das gerade nicht in Reichweite ist, meldet kein Update.

### Alle Einstellungen in einer Liste

Unter **System** steht alles in einer Liste: **Basis**, **Technik** sowie **Zugang und Zeit**. Unter jedem Punkt liest du, was gerade gilt, etwa das WLAN oder die Version. Tipp oben ein Wort ein, zum Beispiel „Passwort“, und die Liste zeigt nur noch, was passt. Am Handy siehst du erst die Liste, dann die Seite, und der Pfeil führt zurück. Die Liste gibt es ab TafflynOS 0.5.38.

### Module ein- und ausschalten

Auf einer neuen Karte ist jedes Modul aus. Du entscheidest unter **System**, **Module**, was deine Basis kann. Ein Tipp auf ein Modul zeigt, was es tut, was du dafür brauchst und **was dabei dein Haus verlässt**.

![Auswahl der Module](bilder/tafflynos/module.png)

| Modul | Was es bringt | Mehr dazu |
|---|---|---|
| **Wetter** | jetzt, heute und die nächsten Tage, auch auf der Startseite | [auf den Tafflyns](#wetter-sonne-und-mond-auf-den-tafflyns) |
| **Nachschlagen** | Rezepte, Musik, Hobbys und Wissen für deine Tafflyns | [Nachgeschlagen](#die-seite-tafflyns-auf-dem-raspberry-pi) |
| **Zeitung**, **Himmel** | Schlagzeilen, Polarlicht und Satelliten in Tafflyns Welt | [Tafflyns Welt](#tafflyns-welt-auf-dem-raspberry-pi) |
| **Flugzeuge** | wer gerade über dein Haus fliegt | [Flugzeuge](#flugzeuge-mit-tafflynos) |
| **Musik**, **Kino** | eigene Seiten im Menü | [Musikanlage](#musikanlage-auf-dem-raspberry-pi), [Kino](#kino-auf-dem-raspberry-pi) |
| **Radio** | Sender auf Lautsprechern und Tafflyns | [Radio](#radio-mit-tafflynos) |
| **Sprache**, **Kluge Antworten**, **Google Home**, **Home Assistant**, **Ansagen**, **Mikrofon**, **Befehle über Tafflyns** | fragen, schalten, antworten | [Sprache](#sprache-und-smart-home) |
| **TafflynMesh**, **Observer**, **APRS**, **Lücken überbrücken** | Funknetz mit LoRa-Modem | [Funkland](#funkland-auf-dem-raspberry-pi) |

Manche Module brauchen ein anderes, etwa **Ansagen** das Modul **Sprache**. Dann steht dort **Wartet auf Sprache**. Schaltest du ein Modul aus, bleiben seine Einstellungen erhalten.

**Eigene Reihenfolge:** Was du einschaltest, steht oben unter **Deine Module**, alles Übrige darunter unter **Weitere Module**. Das geht ab TafflynOS 0.5.51.

1. Drück rechts oben auf **Anordnen**.
2. Zieh jedes Modul an seinen Platz, am Handy am Griff rechts in der Karte. Mit der Tastatur wählst du den Griff und nimmst die Pfeiltasten.
3. Drück auf **Fertig**. **Zurücksetzen** stellt die Reihenfolge wieder her, mit der TafflynOS kommt.

![Module anordnen: Radio wandert nach vorn](bilder/tafflynos/module-anordnen.png)

Schneller geht es mit einem Rechtsklick oder langem Drücken auf ein Modul, dort steht zum Beispiel **An den Anfang**. Die Reihenfolge liegt auf der Basis und gilt für alle deine Geräte.

**Himmel, Zeitung und Radio** haben oben auf der Seite **Module** eigene Reiter: unter **Himmel** stehen Wetter, Feste und Märkte sowie Flugzeuge, unter **Zeitung** Schlagzeilen und Quellen. In welcher Reihenfolge, bestimmst du unter [Ansichten](#seiten-anordnen-ansichten). **Anordnen** führt dorthin.

### Seiten anordnen: Ansichten

Unter **System**, **Ansichten** legst du fest, was auf den Seiten steht und in welcher Reihenfolge. Das geht ab TafflynOS 0.5.63 und auf [TafflynOS Mini](#seiten-anordnen-auf-der-mini-basis) ab Tafflyns 1.27.0.

![Ansichten: Ein Tafflyn wandert an die erste Stelle, links die Vorschau](bilder/tafflynos/ansichten.png)

1. Wähl oben die Seite: **Dashboard**, **Tafflyns**, **Himmel**, **Zeitung** oder **Post**.
2. Zieh eine Zeile am Griff links an ihren Platz. Mit der Tastatur wählst du den Griff und nimmst die Pfeiltasten.
3. Mit dem Schalter rechts blendest du etwas aus. Ein Teil bleibt immer sichtbar.
4. **Vorschau** zeigt gleich, wie die Seite aussieht. **Seite öffnen** bringt dich hin, gespeichert ist schon.

| Reiter | Was du ordnest |
|---|---|
| **Dashboard** | Uhr und Himmel, deine Tafflyns. Dazu, was auf der Wiese zu sehen ist: Wetter, Tafflyns, Sprechblase. Und die Reihenfolge der Tafflyns |
| **Tafflyns** | die Reiter Tagebuch, Lernkurve, Üben, Spielen, Nachgeschlagen, Stammbaum. Der erste öffnet sich von selbst |
| **Himmel** | Wetter, Feste und Märkte, Flugzeuge |
| **Zeitung** | Schlagzeilen und Quellen |
| **Post** | die Reiter Briefe und Zuhören. Der erste öffnet sich von selbst |

Anfragen und Warnungen stehen immer ganz oben und lassen sich nicht ausblenden. **Zurücksetzen** stellt die Seite wieder her, wie sie geliefert wird. Die Anordnung liegt auf der Basis und gilt für alle deine Geräte, aber nur für diese Basis.

### Alles gleich halten: App, Geräte und TafflynOS Mini

TafflynOS ist die Sammelstelle. Ab TafflynOS 0.5.49 und Tafflyns 1.19.0 liegt dort der letzte Stand jedes Tafflyns, gleich ob es auf einem Gerät oder in der App lebt. Den Überblick findest du unter **System**, **Abgleich**.

![Seite Abgleich mit Tafflyns und einer Mini-Basis, hier mit erfundenen Namen](bilder/tafflynos/abgleich.png)

**Ein Tafflyn lebt immer nur an einem Ort.** Der Stand auf der Basis ist eine Sicherung und wacht nie von selbst auf. Besuche und Umzüge gehen wie bisher. Zurückholen kannst du ihn dort noch nicht, das kommt mit einem späteren Update.

| Was | Wann |
| --- | --- |
| Tafflyns auf Geräten sichern sich | alle sechs Stunden, am Ladekabel jede Stunde |
| Tafflyns in der App sichern sich | jede halbe Stunde, solange die App läuft und an der Basis angemeldet ist |
| TafflynOS Mini gibt ihre Sicherungen weiter | jede Viertelstunde |
| Standort und Zeitungen | gleichen sich dabei mit ab, die letzte Änderung gilt überall |
| Radiosender, Zeitung, Nachschlagen, Flugzeuge und automatische Updates | eine Änderung in TafflynOS geht sofort an die Mini, eine auf der Mini kommt mit der nächsten Viertelstunde |

Den Standort übernimmt die App nur, wenn dort Ort und Internet eingeschaltet sind.

**TafflynOS Mini verbinden:**

1. Bring die Mini-Basis auf Tafflyns 1.19.0 oder neuer.
2. Öffne in TafflynOS **System**, **Abgleich** und drück auf **Mini-Basis suchen**. Findet sich keine, trägst du ihre Adresse selbst ein.
3. Drück bei der gefundenen Mini auf **Verbinden**. Es erscheint eine vierstellige Zahl.
4. Öffne die Seite der Mini-Basis im Browser. Steht dort dieselbe Zahl, drück auf **Ja, dieselbe Zahl**. Dafür hast du zwei Minuten.

![Die Anfrage auf TafflynOS Mini, hier mit erfundenen Werten](bilder/tafflynos/abgleich-mini.png)

Bis zu vier Mini-Basen gehen. Hatten beide Seiten schon Zeitungen, kommen sie beim ersten Mal zusammen, höchstens drei. Trennen kannst du auf beiden Seiten mit **Entfernen**. Was schon gesichert ist, bleibt.

**Einstellungen gelten auf beiden Basen** (ab TafflynOS 0.5.60 und Tafflyns 1.27.0). Du stellst sie einmal ein, egal wo:

- Radiosender. Die Mini merkt sich die ersten acht.
- Zeitung, Nachschlagen und Flugzeuge, jeweils an oder aus
- Von selbst aktualisieren, an oder aus

Beim ersten Mal führt TafflynOS und schaltet auf der Mini nur ein, nie aus. Danach gilt immer die letzte Änderung. Name, WLAN, Passwörter, Display und Ton bleiben auf jeder Basis eigen.

**Auch über das Funkland:** Steht die Mini in einem anderen Heimnetz, reicht es, dass beide Basen am selben MQTT-Server hängen.

1. Richte auf der Mini [TafflynMesh über MQTT](#tafflynmesh-über-mqtt) ein, mit derselben Brücke und demselben Geheimwort wie in TafflynOS unter **Lücken überbrücken**.
2. Öffne in TafflynOS **System**, **Abgleich**. Die Mini steht dort nach kurzer Zeit von selbst.
3. Drück auf **Verbinden** und bestätige auf der Mini die vierstellige Zahl wie oben. War sie im Heimnetz schon verbunden, brauchst du das nicht noch einmal.

![TafflynOS hat eine Mini-Basis im Funkland gefunden, hier mit erfundenen Namen](bilder/tafflynos/abgleich-funkland.png)

Der Server und Freunde an derselben Brücke können die Einstellungen weder lesen noch ändern. Standort und Sicherungen gleichen sich nur im Heimnetz ab. Geprüft im Emulator, auf echten Geräten noch nicht.

**Ein zweites TafflynOS verbinden** (ab TafflynOS 0.5.50), zum Beispiel im Ferienhaus. Ab Werk ist das aus.

1. Öffne auf der ersten Basis **System**, **Abgleich** und drück unter **Andere Basen** auf **Code erzeugen**.
2. Öffne dieselbe Seite auf der zweiten Basis, gib den Code ein und drück auf **Verbinden**.
3. Stehen beide im selben Heimnetz, war das alles. Sie finden sich nach kurzer Zeit von selbst.
4. Steht eine woanders, wähle auf **beiden** unter **Auf Entfernung** denselben MQTT-Server: den aus dem Funkland oder einen eigenen. Dann **Speichern**.

![Zwei verbundene Basen, hier mit erfundenen Namen](bilder/tafflynos/andere-basen.png)

Danach liegen die Stände aller Tafflyns auf beiden Basen, und die Zeitungen sind gleich. Wohnen bleibt jedes Tafflyn, wo es ist. Der MQTT-Server sieht nur Verschlüsseltes. Den Standort schicken sich die Basen nur im Heimnetz, nie über den Server.

Der Code ist der Schlüssel zu deinen Tafflyns, gib ihn nur auf deinen eigenen Basen ein. Bis zu neun Basen können denselben Code haben. Mit **Abgleich beenden** steigt eine Basis aus, was schon gesichert ist, bleibt dort liegen.

**Funkland und Freunde auf der Mini** (ab TafflynOS 0.5.74 und Tafflyns 1.32.0): Ist die Mini verbunden, erscheint dort von selbst das Menü **Funkland**. Es zeigt das Funkland deiner Hauptbasis, auch wenn die Mini kein eigenes LoRa hat.

![Funkland der Hauptbasis auf TafflynOS Mini, hier mit erfundenen Stationen](bilder/tafflynos/abgleich-funkland.png)

- **Karte:** alle Stationen, die ihren Ort nennen, und wie gut sie sich hören. Ziehen verschiebt, **+** und **−** ändern die Größe, ein Tipp auf eine Station zeigt ihre Angaben. Straßen und Orte kommen erst mit **Landkarte laden**. Dein Browser holt sie dann von OpenFreeMap, der Dienst sieht dabei deine Internetadresse und den Kartenausschnitt. **Umkreis** zeigt dasselbe ohne Orte.
- **Stationen:** die Liste mit Entfernung, Empfang und dem letzten Lebenszeichen, dazu Filter und Suche.
- **Freunde:** die Freunde der Hauptbasis. Mit **Schreiben** schickst du ihnen einen Brief, auf Wunsch im Namen eines Tafflyns. Er geht über die Hauptbasis hinaus, deine Freunde müssen nichts einrichten. Neue Freunde fügst du in TafflynOS hinzu.

Hat die Mini selbst LoRa, wählst du oben zwischen der Hauptbasis und **Dieses Gerät**. Ist die Hauptbasis ein paar Minuten nicht zu erreichen, verschwindet das Menü und kommt mit ihr zurück. Steht die Mini in einem anderen Heimnetz, fehlt auf der Karte der Ort der Hauptbasis: Er geht nie über den MQTT-Server.

### In der Galaxie leuchten

Auf der [Galaxiekarte](https://www.tafkardarso.de/galaxie) ist jedes Zuhause von Tafflyns ein Stern, wenn sein Besitzer das möchte. Ab Werk ist das aus, und dann schickt TafflynOS auch nichts dorthin.

1. Öffne „System“ und dort „Galaxie“, und schalte „Meinen Stern zeigen“ ein.
2. Wähle deine Gegend: ein Bundesland, Österreich oder die Schweiz. TafflynOS rät sie nicht.
3. Lies, was alle sehen und was bei dir bleibt, setz das Häkchen und tippe auf „Stern anzünden“.

![Dein Stern unter System, Galaxie](bilder/tafflynos/galaxie.png)

Name und Wahrzeichen deines Sterns lost der Server aus. Auf der Karte erscheint er spätestens am nächsten Tag, als einzelner Stern erst, wenn in deiner Gegend mindestens fünf leuchten. Deine Basis meldet sich etwa einmal am Tag. Tut sie das 30 Tage lang nicht, erlischt der Stern.

![Die Galaxiekarte auf der Website, hier mit erfundenen Sternen](bilder/tafflynos/galaxiekarte.png)

Mit „Stern löschen“ verschwindet er sofort. Ist der Server gerade nicht erreichbar, versucht TafflynOS es weiter, bis der Stern weg ist.

### Flugzeuge mit TafflynOS

![Radar und Liste der Flugzeuge, darunter der Schlüssel für ADSBExchange](bilder/tafflynos/flugzeuge.png)

1. Schalte unter **System**, **Module** das Modul **Flugzeuge** ein. Das Modul **Wetter** geht dabei mit an, dort trägst du deinen Ort ein.
2. Öffne **Flugzeuge**: Du siehst alle im Umkreis von 50 km mit Rufzeichen, Typ, Höhe, Tempo und Richtung. Auf der Startseite ziehen bis zu drei davon über den Himmel, Süden liegt in der Mitte.

**Woher kommen die Daten?** Ohne weiteres Zutun kostenlos von [adsb.fi](https://adsb.fi). Mit eigenem Schlüssel kommen sie von [ADSBExchange](https://www.adsbexchange.com):

1. Buche dort die [Community API](https://www.adsbexchange.com/api-lite/). Sie läuft über RapidAPI und kostet 10 Dollar im Monat für 10.000 Abrufe (Stand Dezember 2026), nur für private Zwecke.
2. Kopiere bei RapidAPI den Wert **X-RapidAPI-Key**, füge ihn unter **Flugzeuge**, **ADSBExchange** ein und tippe auf **Speichern**.

Weitere Abrufe kosten bei RapidAPI extra. Darum nimmt TafflynOS höchstens 320 am Tag und fragt nur, solange die Startseite oder die Flugzeuge offen sind. Danach, und wenn ADSBExchange nicht antwortet, springt adsb.fi ein. Nutzt du den Schlüssel noch anderswo, zählt TafflynOS das nicht mit.

**Wer erfährt was?** Der Dienst bekommt deinen Ort auf etwa einen Kilometer genau. Ab Werk ist das Modul aus.

> Am PC geprüft, mit echtem Schlüssel und auf dem Raspberry Pi noch nicht. Das Bild zeigt erfundene Flüge.

### Radio mit TafflynOS

<img src="bilder/tafflynos/radio.png" width="380" align="right" alt="Radio mit laufendem Sender und den Tafflyns, die zuhören">

1. Schalte das Modul **Radio** ein und öffne **System**, **Module**, **Radio**.
2. Wähl einen Lautsprecher aus. Er muss an und im selben WLAN sein.
3. Such unter **Sender hinzufügen** nach einem Namen oder sieh nach, was in Deutschland viel gehört wird. Bis zu zwölf Sender passen in die Liste.
4. Tipp auf einen Sender, schon spielt er. Tippst du schnell mehrere an, spielt der letzte.

**Auf den Tafflyns:** Schalte **Tafflyns dürfen einschalten** an und wähl den Sender. Am Tafflyn machst du das Radio im Menü unter **Basis** an. Es braucht einen Lautsprecher, und der Sender muss MP3 senden.

> Sender und Titel auf dem Bild sind erfunden. Im Emulator geprüft, auf echten Tafflyns noch nicht.

<br clear="right">

### Sprache und Smart Home

Unter **System**, **Sprache** tippst du eine Frage oder einen Befehl ein, oder du sprichst über ein Mikrofon oder dein Tafflyn. **Solange du nichts einrichtest, verlässt kein Wort dein Haus.**

![Seite Sprache mit einem Befehl und seiner Antwort](bilder/tafflynos/sprache.png)

| Du möchtest … | Das richtest du ein |
|---|---|
| Licht und Geräte schalten | **Home Assistant**: Adresse und langlebiger Zugangstoken, zu finden dort im Profil unter **Sicherheit**. Oder **Google Home** |
| Fragen stellen | **Alles mit einem Schlüssel**: ein kostenloser Schlüssel von Google Gemini, ab 18 Jahren und mit Tagesgrenze. Google darf kostenlose Anfragen auswerten |
| andere Dienste oder den eigenen Rechner nutzen | **Gehör**, **Sprachmodell** und **Stimme** einzeln. Für jedes kannst du einen Ersatz wählen, falls die Tagesgrenze erreicht ist |
| die Antwort hören | Modul **Ansagen** und einen **Lautsprecher** |
| der Basis zurufen | ein Mikrofon am Pi: über USB ab Pi 4, oder ein INMP441 an GPIO 18, 19 und 20. Danach **Namen beibringen** |
| deinem Tafflyn zurufen | [Licht an per Zuruf](#licht-an-per-zuruf) |

Einen Befehl bekommt immer zuerst Home Assistant. Erst wenn es nichts damit anfangen kann, sind die anderen Dienste dran.

### Updates, Sicherung und Zugang

![Seite Updates mit allen Geräten](bilder/tafflynos/updates.png)

**Updates** kommen von selbst. Der Pi sieht zu jeder vollen Stunde nach und prüft die Unterschrift. Die neue Fassung läuft erst zur Probe, klappt sie nicht, kommt die alte zurück. Auch Funkbrücke und Funkmodem holen sich ihre Firmware. Weitere Funkmodems im Heimnetz bekommen sie ebenfalls, wenn sie gerade frei sind und kein Token verlangen. Der LoRa-Funk ist dabei etwa eine Minute weg. Ein Tafflyn fragt dich vorher, oder du drückst hier **Update**. Das Laden und Funken übernimmt dann die Funkbrücke, der Pi zeigt nur den Fortschritt. Bleibt die Brücke am Strom, geht es auch weiter, wenn der Pi neu startet. Wer selbst entscheiden will, schaltet **Von selbst aktualisieren** aus.

**Deine Geräte:** Unter **System**, **Updates** steht jedes Gerät, das seine Firmware von der Basis bekommt: die Basis selbst, Funkbrücke, TafflynOS Mini, Tafflyns, Funkmodems, Matrix-Uhr und Badge. Es ist gleich, ob es sie über Internet, WLAN, ESP-NOW oder Bluetooth holt, der Weg steht dabei. Du siehst die laufende Fassung, was bereitliegt, und Messwerte wie Akku, Auslastung, Temperatur, freien Arbeitsspeicher und Empfang. Bekommt ein Gerät gerade Firmware, rückt es nach oben und zeigt einen Ladebalken. Auf Geräten, die du anstoßen kannst, steht **Jetzt aktualisieren**.

![Liste aller Geräte mit Fassung, Messwerten und Ladebalken](bilder/tafflynos/updates-liste.png)

**Was ist neu?** Unter jedem Gerät steht, was seine Fassung bringt. Wartet ein Update oder läuft es gerade, ist die Box offen, sonst öffnest du sie mit einem Tipp. Oben steht, was dieses Gerät betrifft, unter **Alle … Punkte** der ganze Rest. Hast du Versionen übersprungen, sind deren Änderungen dabei.

- Nicht jedes Gerät misst alles. Was es nicht kennt, fehlt in seiner Zeile.
- Die Werte der Tafflyns holt die Basis nur, solange die Seite offen ist, eins nach dem anderen. Bis alle da sind, dauert es ein paar Minuten.
- Messwerte von TafflynOS Mini und Matrix-Uhr brauchen dort Tafflyns 1.29.0 oder neuer, der Ladebalken der Funkbrücke braucht dort TafflynOS 0.5.65.

**Firmware-Archiv:** Darunter siehst du, welche Firmware auf der SD-Karte liegt, für jede Geräteart die **aktuelle Fassung und die Vorversion**. Die Basis holt sie von selbst und prüft jede Datei, auf einer neuen Karte auch die Vorversion. Für die Geräte sieht sie alle sechs Stunden nach und bei **Jetzt nachsehen**. Die Vorversion lädt sie nur nach, wenn **Von selbst aktualisieren** an ist und auf der Karte reichlich Platz bleibt, rund 350 MB. Auf einer kleineren Karte bleibt es bei dem, was TafflynOS selbst braucht.

![Firmware für alle Geräte auf der SD-Karte](bilder/tafflynos/updates-archiv.png)

**Aufräumen:** Auf der SD-Karte bleiben immer nur die laufende Fassung und die Vorversion. Ältere Firmware verschwindet nach jedem Update von selbst. Liegt noch etwas Altes da, räumst du es unter **System**, **SD-Karte** mit **Jetzt aufräumen** weg. Tafflyns, Sicherungen und Musik bleiben davon unberührt.

![Seite SD-Karte mit alter Firmware zum Aufräumen](bilder/tafflynos/firmware-aufraeumen.png)

**Zurück zur Vorversion:** Macht ein Update Ärger, tippst du unter **System**, **Updates** ganz unten auf **Zurück zu …**. Der Pi startet neu und probiert die Vorversion aus, das dauert etwa fünf Minuten. Klappt sie nicht, kommt die neuere von selbst zurück. **Von selbst aktualisieren** ist danach aus, sonst käme das Update gleich wieder. Schalte es ein, sobald du wieder die neueste Fassung möchtest. Das gilt für TafflynOS selbst, Funkbrücke, Funkmodem und Tafflyns behalten ihre Fassung. Startet der Pi gar nicht mehr, hilft dieser Knopf nicht.

![Seite Datenbank mit Pflege und Sicherungen](bilder/tafflynos/datenbank.png)

**Sicherung:** Jede Nacht legt die Basis unter **System**, **Datenbank** eine an, die letzten sieben bleiben. Sie liegen auf derselben SD-Karte. **Lade darum ab und zu eine als Datei herunter,** falls die Karte kaputtgeht. Darin stehen auch WLAN und Schlüssel, deshalb bekommt sie ein eigenes Passwort. Ohne dieses Passwort lässt sie sich nie mehr öffnen.

**Zugang:** Unter **System**, **Zugang** siehst du, welche Geräte sich angemeldet haben, und meldest sie ab. Dort änderst du auch das Passwort.

**Ausschalten:** Drück unter **System**, **Neustarten & Ausschalten** auf **Ausschalten** und warte zehn Sekunden, bevor du den Stecker ziehst.

### Der Systemmonitor

![Systemmonitor mit Prozessor, Temperatur, Speicher und Netzwerk](bilder/tafflynos/monitor.png)

Er zeigt Prozessor, Temperatur, Arbeitsspeicher und Netzwerk von einer Minute bis zu einem Jahr, und wer gerade rechnet. Unter **System**, **Hardware** stehen alle angeschlossenen Geräte, dort begrenzt du auch den Prozessortakt. Er folgt von selbst der Arbeit: langsam in Ruhe, schnell bei Bedarf, und er sinkt, wenn es zu warm wird oder das Netzteil zu schwach ist. Am Pi 5 regelt TafflynOS ab 0.5.69 auch einen Lüfter am eigenen Anschluss nach der Temperatur (am Gerät noch nicht geprüft).

### Wenn TafflynOS nicht will

| Problem | Lösung |
|---|---|
| <http://tafflyns-pi.local> öffnet sich nicht | Eine Minute warten. Ist dein Gerät im selben WLAN? Sonst die Adresse aus der Geräteliste deines Routers nehmen |
| **Tafflyns-Basis** erscheint wieder | Die Basis kam nicht ins WLAN, sieh auf der Seite nach dem Grund. Ohne dein Zutun versucht sie es nach vier Minuten noch einmal |
| WLAN steht grau in der Liste | Offene Netze, reines WPA3 und Firmennetze gehen nicht. Stell am Router WPA2 oder WPA2 + WPA3 ein |
| Passwort vergessen | Leg am PC eine leere Datei `passwort-vergessen.txt` auf die SD-Karte und starte den Pi neu. Danach vergibst du ein neues |
| Die LED am Pi blinkt immer wieder dreimal kurz | Der Funk startet nicht. An Modellen mit Buchse hilft ein Netzwerkkabel |
| Keine Brücke gefunden | Hat sie Strom und ist sie im selben WLAN? Leuchtet die LED gelb, richte sie erst ein |
| **Ohne Funkbrücke höre ich die Tafflyns nicht** | Brücke kurz vom Strom trennen. Nimm ein Netzteil statt eines schwachen USB-Hubs |
| Ein Tafflyn taucht nicht auf | Näher an die Brücke holen und bis zu zwei Minuten warten. Bekannt machen nicht vergessen |
| Am Pi 5 ist das WLAN wacklig | Bildschirm vom HDMI abziehen oder ein Netzwerkkabel nehmen |
| Musik, Kino oder Funkland fehlen im Menü | Das Modul dazu ist aus |
| Etwas klemmt | Unter **System**, **Neustarten & Ausschalten** speicherst du das Protokoll als Datei. Passwörter stehen nie darin |

> **Ehrlicher Stand:** TafflynOS läuft auf einem Raspberry Pi 4 mit Funkbrücke. Die anderen Modelle und vieles in diesem Kapitel sind im Emulator geprüft, am echten Gerät noch nicht. Tafflyns, Werte und Namen auf den Bildern sind erfunden.

### Tafflyns Welt auf dem Raspberry Pi

Ab TafflynOS 0.5.19 ist in **Tafflyns Welt** alles räumlich: Tafflyns, Drachen, Dinos und Tiere, ihre Kleidung, Möbel, Häuser und Wälder. Die Bilder zeigen erfundene Bewohner und Zeitungen im Harz.

![Tafflyns Welt am Tag](bilder/welt/karte.jpg)

![Tafflyns Welt am Abend](bilder/welt/abend.jpg)

**Aussehen:** Deine Tafflyns tragen in der Welt, was sie auf ihrem Gerät oder in der App anhaben. Wer gerade arbeitet, trägt die Uniform seines Berufs.

![Tafflyns mit Kleidung, Frisuren und Uniformen](bilder/welt/wesen.jpg)

**Gemalt oder Original:** Ab TafflynOS 0.5.52 sieht die Welt aus wie gemalt: Pinselstriche auf Fell, Stein und Dächern, dicke Grashalme, Wege aus Erde und Steinplatten, einzelne rosa Bäume. Möchtest du das frühere Aussehen, tippst du unter **System**, **Tafflyns Welt** auf **Tafflyns Original**. Das gilt für alle Geräte, eine offene Welt wechselt nach wenigen Sekunden von selbst.

![Links Tafflyns Original, rechts gemalt](bilder/welt/aussehen.jpg)

![Die Wahl unter System, Tafflyns Welt](bilder/welt/aussehen-basis.jpg)

Soll nur ein Handy oder Computer anders aussehen, wählst du es dort in der Welt oben rechts unter **Aussehen**: **Wie die Basis**, **Gemalt** oder **Original**. Wird es auf einem Gerät zu langsam, nimmt die Welt von selbst weniger Einzelheiten.

**Licht und Wiese:** Ab TafflynOS 0.5.39 hat die Welt wärmeres Sonnenlicht, klarere Schatten, blühende Wiesen und dichteres Laub.

**Der See spiegelt:** Ab TafflynOS 0.5.45 siehst du im Wasser, was gerade am Ufer los ist: Himmel, Häuser, Laternen, Bäume, deine Tafflyns und an Silvester das Feuerwerk. Tipp dafür auf das Schild **See**. Auf einem langsamen Gerät folgt das Spiegelbild der Bewegung etwas später, damit die Welt flüssig bleibt.

![Der See am Tag](bilder/welt/see-spiegel-tag.jpg)

![Feuerwerk und Lichter im See](bilder/welt/see-spiegel-silvester.jpg)

**Umsehen:** Ziehen dreht, zwei Finger oder das Mausrad zoomen. Tipp auf ein Schild, um hinzugehen, dort auf einen Raum oder ein Tafflyn. Mit dem [Gamepad](#mit-dem-gamepad-steuern) geht es auch. Während du zuschaust, bleibt der Blick, wo er ist.

**Kompass:** Ab TafflynOS 0.5.55 siehst du unten links, wohin du schaust: Oben am Kompass steht deine Blickrichtung, die rote Spitze zeigt nach Norden. Tipp ihn an, dann dreht sich der Blick nach Norden. Mit der Landschaft deiner Gegend stimmen die Himmelsrichtungen mit der echten Welt überein, auch oben auf dem Sternenhügel. Wie durchsichtig er ist, stellst du über den Regler-Knopf oben rechts ein, ganz unten unter **Kompass, Transparenz**. Bei 100 % ist er aus. Jedes Gerät merkt sich seine eigene Einstellung.

![Der Kompass unten links, am PC und am Handy](bilder/welt/kompass.jpg)

![Der Regler für die Transparenz](bilder/welt/kompass-transparenz.jpg)

**Vollbild:** Ab TafflynOS 0.5.49 füllt der Knopf mit den vier Ecken oben rechts den ganzen Bildschirm, am PC auch die Taste F. Noch einmal drücken oder Escape beendet es. Auf dem iPhone fehlt der Knopf, weil Safari das dort nicht kann.

![Tafflyns Welt mit dem Knopf für Vollbild oben rechts](bilder/welt/vollbild.jpg)

**Die Schilder** stehen ab TafflynOS 0.5.42 richtig in der Welt: Ist ein Haus, ein Baum oder der Ballon davor, verdeckt er das Schild. Dreh die Welt ein Stück, dann siehst du es wieder.

![Schilder verschwinden hinter dem Hochhaus](bilder/welt/schilder.jpg)

**Wohnen:** Junge Tafflyns haben jedes eine eigene Kapsel. Erwachsene wohnen im Hochhaus, danach in Eigenheimen. Wer [ausgezogen](#ausziehen-in-tafflyns-welt) ist, wohnt fest dort. Mit jedem Bewohner wächst die Welt, und jede Woche entsteht etwas Neues aus der Erfinderwerkstatt. In Wohnungen mit Vorhängen wohnt noch niemand.

![Eine Wohnung am Abend](bilder/welt/wohnen.jpg)

**Woran sie denken:** Ab TafflynOS 0.5.26 zeigt eine Gedankenblase, woran sich ein Tafflyn erinnert.

1. Fahr mit der Maus über ein Tafflyn. Am Handy tippst du es an und gehst mit.
2. Nach einem Augenblick erscheint die Blase mit Bild, Satz und Tag. Hat es mehr zu erzählen, wechselt sie alle paar Sekunden. Die Punkte zeigen, wie viele es sind.

![Gedankenblase eines Tafflyns auf dem Dorfplatz](bilder/welt/gedaechtnisblase.jpg)

Deine Tafflyns erinnern sich an das, was sie wirklich erlebt haben: Freunde, Spiele, Streicheln, neue Wörter. Dafür brauchen sie die Firmware oder App **nach** Version 1.9.0. Vorher denken sie an ihre Familie oder an das, was sie gerade in der Welt getan haben. Neues erzählen Geräte alle sechs Stunden. Namen von Menschen verraten sie der Basis nicht.

**Das Gym:** Tipp auf das Schild **Gym** (ab TafflynOS 0.5.31). Hier treiben die Tafflyns Sport: Laufband, Hanteln, Springseil, Matten und Trampolin. Bruno ist Trainer und zeigt neue Übungen.

![Das Gym am Tag](bilder/welt/gym.jpg)

![Training im Gym](bilder/welt/gym-innen.jpg)

**Die Jahreszeiten:** Ab TafflynOS 0.5.32 lebt die Welt mit dem Jahr. Tipp auf das Schild neben dem Hochhaus: Es heißt je nach Jahreszeit **Blumenwiese**, **Sommerwiese**, **Laubwiese** oder **Winterwiese**, bei Schnee **Schneewiese**. Im Sommer gibt es dazu den **Grillplatz** am See, das **Freibad** steht das ganze Jahr da und ist im Sommer offen.

| Jahreszeit | Was du dort siehst |
|---|---|
| **Frühling** | Die Bäume blühen, die Tafflyns gehen zu zweit spazieren |
| **Sommer** | Grillen und Dösen am See, im Freibad Sprungturm, Liegen und Eiskiosk |
| **Herbst** | Bunte Bäume und Laubhaufen, in die sie hineinspringen |
| **Winter** | Spaziergänge, bei Schnee Schneemänner, ein Iglu und Schneeballschlachten, an manchen Wochenenden eine Eisbahn, abends Buch und Kakao vor dem Kamin |

![Blumenwiese im Frühling](bilder/welt/fruehling-wiese.jpg)

![Freibad im Sommer](bilder/welt/sommer-freibad.jpg)

![Laubhaufen im Herbst](bilder/welt/herbst-laub.jpg)

![Schneeballschlacht bei echtem Schnee](bilder/welt/winter-schneeballschlacht.jpg)

![Mobile Eisbahn am Abend](bilder/welt/winter-eisbahn-abend.jpg)

- **Andere Jahreszeit ansehen:** Öffne die **Vorschau** mit dem Knopf für Zeit und Wetter und wähl dort eine Jahreszeit aus. **Echt** bringt dich zurück.
- **Schnee:** Er liegt nur, wenn es bei dir wirklich schneit, dann ist die ganze Welt weiß. Dafür brauchst du das Modul Wetter. Nach dem letzten Schneefall bleibt er bei Kälte noch bis zu sechs Stunden liegen.
- **Schneekanone:** An manchen Wochenenden im Winter macht sie die Wiese neben dem Hochhaus weiß, auch ohne echten Schnee.
- **Eisbahn:** An manchen Wochenenden im Winter steht auf dem Freibad eine mobile Eisbahn. Die Tafflyns laufen dort bis 20:30 Uhr Schlittschuh, Wanda passt auf, Elli schenkt Kakao aus. In der **Vorschau** kannst du beides jederzeit unter **Feste** ansehen.
- **Kamin:** Er verbraucht Holz. Ist es fast alle, geht der Bewohner zum Holzplatz, hackt neues und trägt es heim.
- **Berufe:** Ole kümmert sich um den Wald, Wanda passt im Freibad auf, Elli verkauft Eis und kocht im Winter Kakao im Café. Auch deine Tafflyns können dort Arbeit finden.

![Winterabend vor dem Kamin](bilder/welt/winter-kamin.jpg)

**Feste:** Ab TafflynOS 0.5.34 feiern die Tafflyns mit. Alles beginnt am richtigen Tag von selbst, du musst nichts einschalten. Während der Feste steht in der Welt ein eigenes Schild, tipp darauf und du bist dabei.

- **Baum aufstellen:** Am Tag vor dem 1. Advent ziehen die Tafflyns den Weihnachtsbaum mit Seilen hoch.
- **Advent und Weihnachten:** Hochhaus, Häuser und Tannen leuchten vom Tag vor dem 1. Advent bis zum 6. Januar. Auf dem Dorfplatz schmücken die Tafflyns den Baum, jeden Tag hängen mehr Kugeln und Sterne daran. Ab Heiligabend singen sie Weihnachtslieder und beschenken sich.
- **Silvester:** Ab 17 Uhr trifft man sich am See, mit Partyhüten, Wunderkerzen, Punsch, Raketen und Böllern. Tafflyn TV auf dem Dorfplatz zählt bis Mitternacht herunter, dann beginnt das große Feuerwerk.
- **Karneval:** An Weiberfastnacht, Karnevalssonntag, Rosenmontag und Veilchendienstag zieht von 11 bis 17 Uhr der Karnevalszug um das Hochhaus, mit drei Wagen, Musik und Kamelle.
- **Ostern:** Bis Karsamstag bemalen sie Eier, am Samstagabend brennt das Osterfeuer. Am Sonntag und Montag verstecken und suchen sie die Eier.
- **Wochenmarkt und Stadtfest:** Ab TafflynOS 0.5.35. Ist in deiner Gegend Markt, bauen auch die Tafflyns ihre Stände auf. Bei Stadtfest, Kirmes oder Schützenfest drehen sich Riesenrad und Karussell. Dafür brauchst du nur einen Ort beim Wetter.
- **Schon vorher ansehen:** Öffne die **Vorschau** und wähl in der Reihe **Feste**, was du sehen möchtest. **Echt** bringt dich zurück.
- **Kein Feuerwerk zu sehen?** Bei starkem Regen fällt es aus, ebenso, wenn dein Gerät auf weniger Bewegung eingestellt ist.

![Feuerwerk über der Stadt](bilder/welt/silvester.jpg)

![Silvester am See](bilder/welt/silvester-ufer.jpg)

![Der Weihnachtsbaum auf dem Dorfplatz](bilder/welt/weihnacht-baum.jpg)

![Der Baum wird geschmückt](bilder/welt/weihnacht-schmuecken.jpg)

![Der Karnevalszug](bilder/welt/karneval-wagen.jpg)

![Ostereier suchen](bilder/welt/ostern.jpg)

![Das Osterfeuer](bilder/welt/osterfeuer.jpg)

![Der Wochenmarkt](bilder/welt/wochenmarkt.jpg)

![Das Stadtfest am Abend](bilder/welt/stadtfest-abends.jpg)

**Welche Feste sind in deiner Nähe?** Das steht unter **Module**, **Wetter und Zeitung**. Die Basis lädt einmal in der Woche eine Liste für ganz Deutschland und sucht selbst heraus, was nah ist. Dein Ort verlässt sie dabei nicht. Die Märkte kommen von [OpenStreetMap](https://www.openstreetmap.org/copyright), die Feste aus den Kalendern der Gemeinden. Nicht jeder Ort ist dabei, und Termine können sich ändern. Schau vor einem Besuch lieber noch einmal nach.

![Feste, Märkte und gefundene Zeitungen](bilder/welt/umgebung.jpg)

**Einander ausweichen:** Ab TafflynOS 0.5.34 läuft niemand mehr durch andere, durch Möbel, Bäume oder Wände. Die Tafflyns gehen außen herum, lassen sich an der Tür vor und halten sich auf den Fluren rechts. Ist das Café oder der Dorfplatz voll, gehen sie woanders hin. Kommt wirklich niemand mehr vorbei, schlüpft einer nach ein paar Sekunden kurz hindurch, damit keiner stecken bleibt.

![Im Café bleibt ein Durchgang frei](bilder/welt/cafe.jpg)

**Das Museum:** Tipp auf das Schild **Museum**. Hier bleibt, was einmal war.

![Das Museum am Tag](bilder/welt/museum.jpg)

| Raum | Was du dort siehst |
|---|---|
| **Ahnenhalle** | Bilder der Tafflyns, die nicht mehr da sind, und der Vorfahren, von denen erzählt wird |
| **Schatzkammer** | Eierschale, Koffer und Posttasche, dazu frühere Berufe |
| **Zeitreise** | Skelett eines Langhalses und eine Zeittafel: Einzüge, Nachwuchs, neue Berufe, neue Arten und Bauwerke |

![Ahnenhalle mit gerahmten Bildern](bilder/welt/museum-ahnenhalle.jpg)

Mit **Rundgang** kannst du alles in Ruhe lesen. Edda arbeitet hier als Museumswärterin, auch deine Tafflyns kommen zu Besuch oder finden hier Arbeit.

![Der Rundgang durch das Museum](bilder/welt/museum-rundgang.jpg)

> Einzüge, Nachwuchs und Berufswechsel schreibt die Basis ab dem Update mit. Was vorher war, kennt sie nur, soweit der Stammbaum es weiß. Leere Rahmen bleiben frei, bis es etwas zu zeigen gibt.

**Deine Heimat am Horizont:** Mit einem Ort im Modul **Wetter** fragt die Welt einmal, ob sie aussehen soll wie bei dir zu Hause.

1. Drück **Landschaft holen**. Dein Browser lädt Berge, Wälder, Gewässer und Orte deiner Gegend. OpenFreeMap und Amazon sehen dabei, welche Gegend du abrufst.
2. Danach liegt sie auf deiner Basis und gilt für alle Geräte. Änderst du den Ort, wirst du neu gefragt.

![Am Himmel mit Mond, Jupiter und Mars](bilder/welt/himmel.jpg)

**Am Himmel:** Tipp nachts auf **Sternenhügel**. Mond, Planeten und Sternbilder stehen dort wie bei dir draußen. Die Pfeile führen von einem zum nächsten.

![Module Zeitung und Himmel](bilder/welt/module.jpg)

**Zwei neue Module** findest du unter **System**, **Module**. Ab Werk sind sie aus.

| Modul | Was es bringt |
|---|---|
| **Himmel** | Polarlicht bei Sonnenstürmen, Raumstation und helle Satelliten zur richtigen Zeit. Braucht deinen Ort im Modul **Wetter**. NOAA und CelesTrak erfahren davon nichts |
| **Zeitung** | Schlagzeilen aus deiner Region. Trag bis zu drei Zeitungen, Rathäuser oder Vereine ein, oft genügt die Startseite. Sie brauchen einen RSS-Feed. Ab TafflynOS 0.5.35 trägt die Basis die nächste Zeitung und deine Gemeinde selbst ein, wenn beim Wetter ein Ort steht. Was du entfernst, kommt nicht wieder |

![Der Tafflyn-Bote](bilder/welt/bote.jpg)

**Zeitung lesen:** Geh zu **Zeitung und Fernsehen** und drück **Zeitung lesen**. Ein Tipp auf eine Überschrift öffnet den Artikel bei der Zeitung. Meldungen, die nichts für Kinder sind, lässt die Basis weg, so gut sie das an der Überschrift erkennt. Auf dem Dorfplatz laufen Nachrichten und Wetter auf Tafflyn TV.

> Im Browser und im Emulator geprüft, am echten Pi und auf echten Handys noch nicht. Ruckelt es bei dir, sag bitte Bescheid.

### Ausziehen in Tafflyns Welt

Mit 35 Tagen ist ein Tafflyn ausgewachsen. Dann fragt es, ob es in Tafflyns Welt ziehen darf. Sagst du Ja, wohnt es danach auf deinem Raspberry Pi, und auf dem Gerät oder in der App ist Platz für ein neues Ei.

![Am Gerät: ausgewachsen, die Frage, der Umzug und die Ankunft](bilder/umzug-welt/geraet.png)

**Das brauchst du:**

- TafflynOS ab 0.5.15 auf dem Raspberry Pi
- Tafflyns ab 1.17.2 auf dem Gerät, in der App genügt 1.8.0
- für Geräte eine verbundene Funkbrücke mit der neuesten Firmware, und das Gerät muss der Basis [bekannt](#tafflyns-mit-der-basis-bekannt-machen) sein
- für die App: PC oder Handy im selben Heimnetz

**So zieht es um:**

1. Dein Tafflyn fragt **Darf ich ausziehen?** Das macht es nur, wenn eine Basis in der Nähe ist.
2. Tipp auf **Ja, zieh los!** Mit **Bleib noch** fragt es nach einer Woche wieder.
3. Lass Gerät oder App an, bis **Gut angekommen!** erscheint. Bis dahin kannst du abbrechen.
4. Such ein neues Ei aus. In der App leben deine anderen Tafflyns einfach weiter.

![Karte auf der Startseite der Basis](bilder/umzug-welt/basis.png)

Bei Geräten geht es auch von der Startseite der Basis aus: Drück dort **Einziehen lassen**.

**Es geht keines verloren.** Die Basis speichert zuerst alles, was dein Tafflyn weiß. Erst danach gibt das Gerät seinen Platz frei. Bricht der Funk ab oder fällt der Strom aus, macht die Basis von allein weiter. Findet sie nicht heraus, ob es schon ausgezogen ist, fragt sie dich auf der Startseite.

In Tafflyns Welt siehst du ihm zu, Neues lernt es dort noch nicht. Willst du es weiter bei dir haben, wähl **Bleib noch** oder [hol es später zurück](#zurückholen-aus-tafflyns-welt).

**Es wohnt in Tafflyns Welt und ist trotzdem noch auf dem Gerät?** Das war ein Fehler der Geräte bis Tafflyns 1.17.1. So löst es sich auf, ohne dass etwas Gelerntes verloren geht:

1. Spiel TafflynOS ab 0.5.40 auf. Die Startseite sagt dir dann, welches Tafflyn betroffen ist.
2. Tipp auf **Zum Update** und spiel auf dem Gerät Tafflyns 1.17.2 oder neuer auf.
3. Lass das Gerät eingeschaltet. Nach wenigen Minuten holt die Basis es von selbst nach, mit allem, was es seitdem erlebt hat. Danach ist auf dem Gerät Platz für ein neues Ei.

![In der App: der Weg bis zur letzten Stufe](bilder/umzug-welt/app.png)

> Der Umzug aus der App ist mit TafflynOS im Emulator geprüft, auch mit Funklöchern und Stromausfall. Der Umzug vom Gerät ist nur am PC nachgestellt. Auf echten Geräten noch nicht erprobt: Sichere dein Tafflyn vorher, siehe [Sicherungen und Zurückholen](#sicherungen-und-zurückholen).

### Zurückholen aus Tafflyns Welt

Ein Bewohner von Tafflyns Welt kann wieder zu dir ziehen, zum Beispiel für den Urlaub oder wenn es auf eine andere Basis umziehen soll. Es bringt alle Erinnerungen mit.

![Bewohner in Tafflyns Welt mit dem Knopf Zurückholen](bilder/umzug-welt/rueckweg-welt.jpg)

**Das brauchst du:**

- TafflynOS ab 0.5.19 auf dem Raspberry Pi
- Tafflyns ab 1.9.0 auf dem Gerät oder in der App
- ein leeres Gerät oder in der App einen leeren Platz, also einen, auf dem du gerade ein Ei aussuchst. Wo schon ein Tafflyn wohnt, fragt es nicht
- für Geräte eine verbundene Funkbrücke mit der neuesten Firmware

**So kommt es zurück:**

1. Öffne auf der Basis **Welt** und geh mit den Pfeilen zu deinem Tafflyn. Drück **Zurückholen**.
2. Schalte das leere Gerät ein oder öffne die App. Es fragt dort **Darf ich zurück?**
3. Tipp auf **Ja, komm her!** Kennen sich Gerät und Basis noch nicht, vergleichst du vorher eine Zahl.
4. Lass Gerät oder App an, bis **Wieder da!** erscheint.

![Am Gerät: die Frage, der Umzug und die Ankunft](bilder/umzug-welt/rueckweg-geraet.png)

Ist in der App kein Platz frei, steht oben ein Hinweis mit dem Knopf **Platz machen**.

![Karte auf der Startseite der Basis](bilder/umzug-welt/rueckweg-karte.png)

**Umentschieden?** Drück auf der Startseite der Basis **Doch hierbleiben**. Das geht, bis der Umzug begonnen hat.

**Umzug auf eine andere Basis:** Hol es zurück auf ein Gerät, nimm es mit und mach es mit der anderen Basis [bekannt](#tafflyns-mit-der-basis-bekannt-machen). In der App reicht es, im Heimnetz der anderen Basis zu sein. Einen Tag nach der Rückkehr fragt es von selbst wieder, ob es ausziehen darf. Vom Gerät geht es auch sofort: Drück auf der Startseite der neuen Basis **Einziehen lassen**.

**Es geht keines verloren.** Die Wohnung wird erst frei, wenn dein Tafflyn sicher bei dir gespeichert ist. Bricht der Umzug vorher ab, bleibt es in Tafflyns Welt. Reißt die Verbindung ganz am Ende ab, fragt dich die Basis nach zehn Minuten, ob es angekommen ist.

> Der Rückweg ist mit TafflynOS im Emulator geprüft, in die App und über eine nachgebaute Funkbrücke, auch mit Funklöchern und Stromausfall. Auf echten Geräten ist er noch nicht erprobt.

### Startseite und Funkbrücke auf dem Raspberry Pi

Oben ist die Bühne: alle deine Tafflyns unter dem Himmel, der gerade draußen ist, mit Uhrzeit, Wetter und Sonnenzeiten. Darunter hat jedes Tafflyn seine Karte. Groß siehst du sein Display mit dem, was es gerade tut, daneben oder darunter seinen Zustand, seinen Akku und wie nah es ist. Der grüne Punkt heißt: Es ist in Reichweite. Tipp auf das Display, um es groß zu öffnen und zu pflegen. Mit der rechten Maustaste oder langem Tippen kommt ein Menü. Tafflyns und Werte auf den Bildern sind erfunden.

![Startseite mit Bühne, einer Karte je Tafflyn und der schmalen Leiste am unteren Rand](bilder/tafflynos/basis.png)

**Die Leiste am unteren Rand** gibt es ab TafflynOS 0.5.38 auf allen Seiten außer in Tafflyns Welt. Links stehen Prozessor, Temperatur, Speicher und Funkpakete je Sekunde, jeweils mit einer Kurve in einem kleinen Display. Sie läuft flüssig mit und zeigt die letzte halbe Minute, rund drei Sekunden versetzt. Ein Klick öffnet den Systemmonitor. Steht bei der Funkbrücke rot **fehlt**, ist sie gerade nicht verbunden. Steht überall **–**, antwortet die Basis nicht. Rechts stehen Version und Update-Stand. Am Handy siehst du unten nur die vier Werte, der Rest steht am Ende der Seite.

<img src="bilder/tafflynos/basis-handy.png" width="260" alt="Startseite am Handy">

### Mit dem Gamepad steuern

Ab TafflynOS 0.5.39 bedienst du die Seiten von TafflynOS und Tafflyns Welt auch mit einem Gamepad.

1. Verbinde das Gamepad mit dem Gerät, auf dem der Browser läuft, per Kabel oder Bluetooth. Am Raspberry Pi steckst du nichts an.
2. Öffne TafflynOS im Browser und drück eine Taste am Gamepad. Erst dann meldet der Browser es an die Seite.
3. Ein gelber Rahmen zeigt, was ausgewählt ist. Beim ersten Mal steht unten kurz, welche Taste was tut. Die **Ansicht**-Taste holt diese Hilfe zurück.

Ohne Gamepad siehst du davon nichts. Ziehst du es ab, verschwinden Rahmen und Hilfe wieder.

![Startseite mit gelbem Rahmen um das erste Tafflyn und der Tastenhilfe unten](bilder/tafflynos/gamepad.jpg)

| Taste | Auf den Seiten | In Tafflyns Welt |
|---|---|---|
| **Steuerkreuz** | auswählen, Regler verstellen | Ort, Raum oder Tafflyn auswählen |
| **Stick links** | auswählen | Blick bewegen |
| **Stick rechts** | rollen | drehen und neigen |
| **A** | öffnen | hingehen |
| **B** | zurück | zurück |
| **LB**, **RB** | Menü blättern | voriges und nächstes Tafflyn |
| **LT**, **RT** | | Zoom |
| **X** | | Zeitung lesen, Rundgang im Museum |
| **Y** | Menü wie bei der rechten Maustaste | ebenso |
| **Menü** | zum Hauptmenü | Zeit und Wetter |

Die Namen gelten für Xbox. Bei PlayStation und Nintendo zeigt die Hilfe die Namen deines Gamepads, die Lage der Tasten ist dieselbe.

![Tafflyns Welt mit ausgewähltem Schild und Tastenhilfe](bilder/welt/gamepad.jpg)

- Texte eintippen und die Ja-Nein-Fragen des Browsers beantworten geht nur mit Tastatur, Maus oder Finger.
- Firefox kann es ab Version 125, Chrome und Edge schon länger.
- Mit einem echten Gamepad ist es noch nicht geprüft.

**Funkbrücke:** Unter **System**, **Funkbrücke** siehst du, wie es ihr geht.

![Seite der Funkbrücke mit Kurven für Funkpakete, Prozessor, Speicher, Empfang und Temperatur](bilder/tafflynos/funkbruecke.png)

- **Kurven:** Funkpakete, Prozessor, freier Speicher, WLAN-Empfang und Temperatur im Chip, von einer Minute bis zu einem Jahr.
- **Wen hört sie?** Alle Tafflyns in Reichweite mit ihrem Empfang.
- **Hardware und Zustand:** Chip, Speicher, Firmware, letzter Start, Strom, Sendeleistung, Funkkanal und Adresse.
- **Oben rechts:** Nachricht aufs Display schicken, neu starten, trennen oder zurücksetzen.

Der D1 mini hat keinen brauchbaren Temperaturfühler, dort fehlt diese Kurve. Zeigt die Seite keine Werte, braucht die Brücke noch ihr Update auf 0.5.19. Es kommt von selbst.

> Im Emulator mit einer nachgebauten Brücke geprüft, an echten Geräten noch nicht.

### Die Seite Tafflyns auf dem Raspberry Pi

Ab TafflynOS 0.5.59 gibt es im Menü den Punkt **Tafflyns**. Dort findest du Tagebuch, Lernkurve, Üben, Spielen und alles Nachgeschlagene, dazu den [Stammbaum](#stammbaum-auf-dem-raspberry-pi). Oben wählst du aus, um wen es geht. Die Tafflyns auf den Bildern sind erfunden.

![Tagebuch von Mira mit Gedanken und ihrem Ursprung](bilder/tafflyns-seite/tagebuch.png)

**Tagebuch und Lernkurve:** Legt sich ein Tafflyn schlafen, holt deine Basis das Blatt des Tages über die Funkbrücke und bewahrt es auf, bis zu 90 Tage je Tafflyn. Du kannst also auch lesen, wenn es schläft oder unterwegs ist. Was die Seiten zeigen, steht unter [Tagebuch](#8-tagebuch-gedächtnis).

1. Fehlt ein Blatt, öffne **Blätter holen und speichern** und drück auf **Fehlende Blätter holen**.
2. Lass das Tafflyn eingeschaltet und in der Nähe. Es hört nur etwa einmal in der Minute zu, viele Blätter dauern darum eine Weile.

![Üben: Wörter und Künste](bilder/tafflyns-seite/ueben.png)

**Üben und Spielen:** Hier geht dasselbe wie in der App, nur über Funk: Kunststücke rufen, Wörter lernen und Partien spielen. Die erste Antwort kann gut eine Minute dauern, danach geht es schnell. Dein Tafflyn muss dafür wach sein.

![Vier in Reihe gegen Mira](bilder/tafflyns-seite/partie.png)

**Nachgeschlagen:** Etwa alle zwei Stunden sucht deine Basis etwas heraus, worauf ein Tafflyn neugierig ist: Rezepte aus dem Kochbuch von Wikibooks, Musik, Hobbys, Nachrichten und Wissen aus Wikipedia. Es liest dir den Text beim Zeitunglesen vor. Auf der Seite stehen die letzten zwölf Funde mit Link zur Quelle.

![Nachgeschlagene Texte mit Quelle](bilder/tafflyns-seite/nachgeschlagen.png)

1. Ab Werk ist das aus. Öffne **Tafflyns**, **Nachgeschlagen** und drück auf **Einschalten**. Oder schalte unter **System**, **Module** das Modul **Nachschlagen** ein.
2. Mit **Etwas für … suchen** geht es sofort, wenn das Tafflyn wach und in der Nähe ist.

Sind auch **Zeitung** und **Wetter** an, kommen Nachrichten aus deinen Zeitungen und der Wetterbericht für deinen Ort dazu. Wikipedia und Wikibooks sehen die Internetadresse deines Anschlusses und dass eine Tafflyns-Basis fragt. Eine Wortliste hält Schlimmes fern, den Sinn eines Textes versteht sie nicht.

<img src="bilder/tafflyns-seite/handy-tagebuch.png" width="260" alt="Tagebuch am Handy"> <img src="bilder/tafflyns-seite/handy-spielen.png" width="260" alt="Partie am Handy">

> **Das brauchst du:** eine Funkbrücke mit der Firmware aus TafflynOS 0.5.59, sie aktualisiert sich von selbst. Bis dahin steht beim Tagebuch **Die Funkbrücke braucht zuerst ihr Update.** Tafflyns, die in der App wohnen, haben Tagebuch, Üben und Spielen dort auf ihrer Seite.
>
> Im Emulator mit einer nachgebauten Funkbrücke geprüft, an echten Geräten noch nicht.

### Stammbaum auf dem Raspberry Pi

Den Stammbaum öffnest du ab TafflynOS 0.5.59 über **Tafflyns**, **Stammbaum**. Ab TafflynOS 0.5.12 zeigt die Seite **Stammbaum**, woher deine Tafflyns kommen. Die Familie auf den Bildern ist erfunden.

![Familie von Nuri mit Großeltern, Eltern, Geschwistern und Kindern](bilder/stammbaum/familie.png)

**Familie:** Wähle oben ein Tafflyn. Du siehst Großeltern, Eltern, Geschwister und Kinder, auch Eier. Tipp auf ein anderes Tafflyn, um dessen Familie zu sehen. Rechts, am Handy darunter, steht, welche Art es von wem geerbt hat. Wer ausgezogen ist, bleibt im Stammbaum. Von der Übersicht kommst du über das Menü eines Tafflyns mit **Stammbaum ansehen** hierher.

![Glossar mit entdeckten und unentdeckten Arten](bilder/stammbaum/glossar.png)

**Glossar:** Hier stehen alle Arten. Was deine Basis noch nie gesehen hat, bleibt ein Schatten mit einem kleinen Hinweis. Sobald ein Tafflyn mit dieser Art bei dir lebt oder zu Besuch ist, wird sie sichtbar. Ein Ei verrät noch nichts.

**Was wäre, wenn …** Tipp zwei entdeckte Arten an und schau, was aus ihnen werden könnte. **Neu mischen** zeigt fünf andere. Es sind Beispiele, dein nächstes Ei fällt anders aus.

<img src="bilder/stammbaum/handy.png" width="260" alt="Stammbaum am Handy">

> **Eltern und Großeltern** erzählen die Tafflyns selbst. Das können sie ab Version 1.6.0. Mit einer älteren zeigt die Seite dein Tafflyn allein und das Glossar. Geräte melden sich über die Funkbrücke, die Tafflyns der App bei jedem Besuch.
>
> Am PC und im Emulator geprüft, am echten Pi noch nicht.

### Post und Zuhören auf dem Raspberry Pi

Ab TafflynOS 0.5.26 gibt es die Seite **Post**: Du schreibst den Eltern anderer Tafflyns und hörst zu, was deine Tafflyns einander erzählen. In der App findest du sie im [Basis-Modus](#der-basis-modus). Familien, Briefe und Tafflyns auf den Bildern sind erfunden.

![Briefe mit einer befreundeten Familie](bilder/post/tafflynos-briefe.png)

**Das brauchst du für Briefe:** ein LoRa-Modem und das Modul **TafflynMesh**, siehe [Funkland](#funkland-auf-dem-raspberry-pi). Die anderen Eltern brauchen auch eine Basis mit LoRa, und zwischen euch muss MeshCore-Empfang sein. Eine Mini-Basis geht ebenso, wenn beide über denselben MQTT-Server [verbunden](#tafflynmesh-über-mqtt) sind.

**Eltern hinzufügen**

1. Tipp auf **Eltern hinzufügen** und schick den anderen Eltern deine Freundeskarte, zum Beispiel per Messenger. Sie beginnt mit `TF1-`.
2. Trag ihre Karte und einen Namen ein. Drüben machen sie dasselbe mit deiner.
3. Beide sehen eine **sechsstellige Zahl**. Lest sie euch am Telefon vor. Ist sie verschieden, stimmt eine Karte nicht.

![Eltern hinzufügen mit Freundeskarte](bilder/post/tafflynos-eltern.png)

**Schreiben:** Wähle unten **An die Eltern** oder ein Tafflyn von dort. Unter dem Brief steht, ob er wartet, unterwegs ist oder zugestellt wurde. Briefe sind von Basis zu Basis versiegelt, unterwegs kann sie niemand lesen.

![Zuhören: Zwei Tafflyns unterhalten sich](bilder/post/tafflynos-zuhoeren.png)

**Zuhören:** Treffen sich zwei Tafflyns, siehst du sie auf der Bühne und liest mit. Darunter steht, was sie zuletzt gesagt haben. Das gilt für Tafflyns auf Geräten in Reichweite der Funkbrücke und für die aus der App. Gespeichert wird nichts, und den Inhalt ihrer Briefe behalten sie für sich.

<img src="bilder/post/tafflynos-handy.png" width="260" alt="Die Post am Handy">

**Direkt am Tafflyn** geht beides auch, ab Version 1.10.0:

![Zuhören, Brief, Antwort und Unterwegs](bilder/post/tafflyn-rund.png)

- **Zuhören:** Liegt das Startbild offen und zwei unterhalten sich, erscheinen beide mit Sprechblasen. Ein Tipp schließt das Bild, dann bleibt es zehn Minuten weg.
- **Antworten:** Hat dein Tafflyn einen Brief vorgelesen, tipp auf **Antworten** und wähle einen von vier Sätzen. Mehr schreibst du in der App oder auf der Basis.

Auf T-Deck und T-Embed sieht es so aus:

![Dieselben Bildschirme auf einem eckigen Display](bilder/post/tafflyn-eckig.png)

> Zwei TafflynOS haben sich im Emulator über nachgebaute Funkmodems Briefe geschrieben. Auf echten Geräten und über echtes LoRa ist beides noch nicht erprobt.

### Musikanlage auf dem Raspberry Pi

Die Seite **Musik** ist eine Hi-Fi-Anlage. Seit TafflynOS 0.5.18 passt sie ganz auf einen Bildschirm, am PC und am Handy. Musik, Namen und Cover auf den Bildern sind erfunden.

![Musikanlage aus Tuner, Player und Verstärker im Holzgehäuse, daneben die Sammlung](bilder/musik/anlage.png)

| Gerät | Was es macht |
|---|---|
| **Tuner** | Dreh am großen Knopf oder tipp einen Sender auf der Skala an. Oben stehen Sender und Titel. |
| **Player** | spielt deine Lieder von der SD-Karte und von der NAS und zeigt, was über Spotify, YouTube Music und Sonos-Favoriten läuft |
| **Verstärker** | Lautstärke, Bass, Höhen, Loudness und die Wahl der Räume. Bass, Höhen und Loudness gehen nur bei Sonos. |

Daneben suchst du aus, was laufen soll: **Sammlung**, **Radio** oder **Streaming**. Passt nicht alles auf eine Seite, blätterst du mit den Pfeilen, dem Mausrad, den Pfeiltasten oder durch Wischen. Die Musik kommt aus deinen Lautsprechern im Heimnetz.

![Die Anlage im dunklen Design mit beleuchteter Skala, daneben die Radiosender](bilder/musik/abends.png)

**Am Handy** wechselst du oben zwischen **Anlage**, **Sammlung**, **Radio** und **Streaming**.

<img src="bilder/musik/handy.png" width="260" alt="Musikanlage am Handy"> <img src="bilder/musik/handy-sammlung.png" width="260" alt="Sammlung am Handy">

> - In einem niedrigen Fenster zeigt der Verstärker nur einen Zeiger.
> - Auf sehr kleinen Handys stehen Bass, Höhen und Loudness unter **Räume …** bei **Einstellen**.
> - Kassettendeck und Equalizer gibt es seit 0.5.18 nicht mehr.

**Schnell durch die Sender schalten:** Seit TafflynOS 0.5.40 holt die Basis nur den Sender, bei dem du stehen bleibst. Alle dazwischen überspringt sie. Das gilt für die Lautsprecher und für das Radio auf den Tafflyns.

**Diese Lautsprecher gehen**

| Lautsprecher | Eigene Musik | Radio | Ansagen | Was du dafür brauchst |
|---|---|---|---|---|
| **Sonos** | ja | ja | ja | nichts weiter |
| **Google Nest, Google Home** und andere mit Google Cast | ja | ja | ja | nichts weiter |
| **Geräte mit DLNA**, zum Beispiel Denon, Yamaha, WiiM, Samsung | ja | ja | ja | nichts weiter |
| **HomePod** und andere, die Home Assistant kennt | ja | ja | ja | Home Assistant |
| **Amazon Echo** | nein | ja | ja, mit Alexas Stimme | Home Assistant mit „Alexa Devices“ oder „Alexa Media Player“ |

![Fenster Räume mit Lautsprechern von Sonos, Google, Denon, WiiM, Yamaha, Apple und Bose](bilder/musik/lautsprecher.png)

1. Die Basis sucht von selbst. Unten am Verstärker steht für jeden Lautsprecher eine Taste, unter **Räume …** findest du alle mit ihrer Lautstärke.
2. Fehlt einer, drück auf **Neu suchen**. Hilft das nicht, trag unter **Adresse eingeben** seine IP-Adresse ein. Bei DLNA muss in der App des Herstellers manchmal erst die Wiedergabe aus dem Heimnetz erlaubt werden.
3. Für HomePod, Echo und andere verbinde unter **System → Sprache** dein Home Assistant. Was dort eingerichtet ist, erscheint kurz danach.

**Ansagen und Radio:** Den Lautsprecher für die Antworten wählst du unter **System → Sprache → Lautsprecher**. Denselben nimmt auch das Modul Radio.

![Auswahl des Lautsprechers für Ansagen](bilder/musik/lautsprecher-ansagen.png)

> - Lief vor einer Ansage Musik von der Basis, geht sie danach an derselben Stelle weiter. Hat jemand die Musik aus einer anderen App gestartet, gelingt das nicht auf jedem Gerät.
> - Zusammen und im Takt spielen nur mehrere Sonos. Verschiedene Marken lassen sich nicht koppeln.
> - Manche Geräte spielen kein FLAC. Am sichersten geht MP3.
> - Bei einem Echo geht der Text der Ansage an Amazon. Er spricht in seiner eigenen Lautstärke.
> - Geprüft gegen nachgebaute Lautsprecher, am PC und im Emulator. Auf echten Geräten von Denon, Yamaha, WiiM, Samsung, Apple und Amazon noch nicht.

**Musik von der NAS**

![Fenster, in dem du den Ordner auf der NAS einträgst](bilder/musik/nas.png)

1. Drück in der **Sammlung** auf **NAS verbinden**.
2. Trag den Ordner ein, zum Beispiel `//192.168.178.20/musik`, dazu Benutzer und Passwort. Für einen offenen Ordner bleibt beides leer.
3. Die Basis liest Titel, Alben und Cover ein. Bei vielen Liedern dauert das beim ersten Mal, du kannst dabei schon hören.

Die Lieder bleiben auf der NAS, die Basis liest dort nur und ändert nichts. Jede Nacht sieht sie nach Neuem. Am besten kann die NAS SMB 2 oder 3. Ältere, die nur SMB 1 kennen, gehen ab TafflynOS 0.5.44 auch, siehe [Ältere NAS mit SMB 1](#ältere-nas-mit-smb-1). Verlangt die NAS Verschlüsselung, geht es nicht.

**Mehrere Lieder oder Alben löschen** (ab TafflynOS 0.5.49)

![Drei Alben sind mit einem Haken markiert, darüber stehen Alle auswählen, Löschen und Fertig](bilder/musik/auswahl.png)

1. Drück in der **Sammlung** auf **Auswählen**. Das geht auch in einem offenen Album und bei Suchtreffern.
2. Tipp an, was weg soll, oder drück auf **Alle auswählen**. Am PC markiert ein Klick mit gedrückter Umschalttaste alles dazwischen.
3. Drück auf **Löschen** und bestätige. **Fertig** oder Escape beendet das Auswählen, ohne etwas zu löschen.

> - Lieder auf der SD-Karte sind danach wirklich weg.
> - Lieder von der NAS verschwinden nur aus der Sammlung. Die Dateien bleiben auf der NAS, und auch das nächtliche Einlesen bringt sie nicht wieder. Im Fenster **NAS** holst du sie mit **Zurückholen** alle wieder.

> **Tipp:** Leg auf der NAS einen eigenen Benutzer an, der nur die Musik lesen darf. Das Passwort steht auf der SD-Karte der Basis und in ihrer nächtlichen Sicherung.

**Streaming**

![Spotify, Favoriten und YouTube Music](bilder/musik/streaming.png)

- **Favoriten aus der Sonos-App:** Der einfachste Weg. Speichere eine Playlist von Spotify oder YouTube Music in der Sonos-App als Favorit, dann steht sie hier und spielt direkt auf Sonos.
- **Spotify:** Die Basis steuert Spotify fern. Du brauchst Spotify Premium und eine eigene Client ID aus dem Spotify-Dashboard. Das Fenster **Spotify verbinden** führt dich durch die Schritte. Am Ende landet dein Browser auf einer Seite, die nicht lädt. Das ist richtig so: Kopiere ihre Adresse und füge sie ein.
- **YouTube Music:** Füg einen geteilten Link ein. Er spielt im Browser auf deinem Handy oder PC, nicht auf den Lautsprechern.

> Die Zeiger am Verstärker folgen Lautstärke und Takt. Den echten Pegel verraten die Lautsprecher nicht.
>
> Am PC und im Emulator geprüft, mit einer echten SMB-Freigabe (Samba) und nachgebautem Sonos und Spotify. Am echten Pi, mit einer gekauften NAS und mit echtem Spotify noch nicht.

#### Ältere NAS mit SMB 1

Ab TafflynOS 0.5.44 liest die Basis auch von alten NAS, die nur SMB 1 können. Einstellen musst du nichts: Sie versucht immer zuerst SMB 2 und 3 und nimmt SMB 1 nur, wenn die NAS nichts Neueres anbietet. Im Fenster **NAS** steht dann „Verbunden über SMB 1“.

- **SMB 1 ist unsicher.** Kann deine NAS auch SMB 2 oder 3, schalte es dort ein und SMB 1 aus. Nimm sonst einen eigenen Benutzer, der nur Musik und Filme lesen darf, und ein Passwort, das du nirgends sonst benutzt.
- **Anmeldung abgelehnt, obwohl das Passwort stimmt?** Sehr alte Geräte wie die Apple Time Capsule kennen nur die alte CIFS-Anmeldung (NTLMv1). Ab TafflynOS 0.5.47 erscheint nach der Ablehnung im Fenster **NAS** das Häkchen **Alte CIFS-Anmeldung erlauben**. Setze es und tippe noch einmal auf **Verbinden**. Wer im Heimnetz mitliest, kann das Passwort dann leicht herausfinden: Nimm dafür keins, das du auch anderswo benutzt. Das Häkchen gilt nur für diese NAS.
- **Apple Time Capsule:** Ordner `//<IP der Time Capsule>/Data` oder statt `Data` der Name der Festplatte. Schützt ein einziges Passwort die Festplatte, ist der Benutzer beliebig, sonst nimm Namen und Passwort des Benutzerkontos.
- In Klammern hinter der Ablehnung steht ein Code. Er hilft bei der Fehlersuche, gib ihn mit an.
- Will die NAS das Passwort ganz unverschlüsselt, macht TafflynOS nicht mit.
- Geprüft gegen einen Samba-Server, der nur SMB 1 spricht, auch mit der alten CIFS-Anmeldung, noch nicht mit einer echten alten NAS.

### Kino auf dem Raspberry Pi

Ab TafflynOS 0.5.16 gibt es die Seite **Kino**: Filme, Serien und eigene Videos von deiner NAS mit Plakat, dazu Neues von deinen Lieblingskanälen auf YouTube. Filme und Plakate auf den Bildern sind erfunden.

![Kinosaal mit Vorhang, Leinwand und Tafflyns auf den Sitzen, darunter das Programm mit Plakaten](bilder/kino/kino.png)

**Einrichten**

![Modul Kino in der Modulverwaltung](bilder/kino/modul.png)

1. Schalte unter **System → Module** das **Kino** ein. Ab Werk ist es aus. Danach steht **Kino** oben im Menü.
2. Drück auf der Seite **Kino** auf **NAS verbinden**.
3. Trag den Ordner ein, zum Beispiel `//192.168.178.20/filme`, dazu Benutzer und Passwort. Für einen offenen Ordner bleibt beides leer. Hörst du schon Musik von derselben NAS, ist das meiste ausgefüllt, und das Passwort darf leer bleiben.
4. Die Basis liest Titel und Plakate ein. Du kannst dabei schon schauen.

![Fenster, in dem du den Filmordner einträgst](bilder/kino/nas.png)

Die Filme bleiben auf der NAS, die Basis liest dort nur und ändert nichts. Jede Nacht sieht sie nach Neuem. Am besten kann die NAS SMB 2 oder 3. Ältere, die nur SMB 1 kennen, gehen ab TafflynOS 0.5.44 auch, siehe [Ältere NAS mit SMB 1](#ältere-nas-mit-smb-1). Verlangt die NAS Verschlüsselung, geht es nicht.

**So findet das Kino Plakate und Titel**

| Was du hast | Wie es heißen soll |
|---|---|
| Film | `Zwölf Laternen (2021)/film.mp4` oder `Zwölf Laternen (2021).mp4` |
| Plakat zum Film | `poster.jpg` oder `folder.jpg` im Ordner des Films, oder `Zwölf Laternen (2021)-poster.jpg` daneben |
| Serie | `Die Dachbodenbande/Staffel 1/S01E01 Der Schlüssel.mkv` |
| Beschreibung | eine `.nfo`-Datei, wie Kodi, Jellyfin oder Emby sie anlegen |

Gibt es kein Plakat, malt das Kino selbst eins. Als Film zählt, was mindestens 45 Minuten läuft oder eine passende `.nfo` hat. Kürzeres steht unter **Eigene Videos**, sortiert nach Ordnern. Ordner von DVD und Blu-ray (`VIDEO_TS`, `BDMV`) liest es nicht.

**Schauen**

![Angaben zum Film mit den Knöpfen Film ab und In VLC öffnen](bilder/kino/dialog.png)

Tippe auf ein Plakat und dann auf **Film ab**. Der Vorhang geht auf, das Licht im Saal folgt dem Film, und deine Tafflyns sitzen im Publikum. Der Film läuft im Browser auf deinem Handy, Tablet oder PC. Hörst du mittendrin auf, geht es beim nächsten Mal dort weiter, auch auf einem anderen Gerät.

![Ein Film läuft im Kinosaal, unten rechts die Knöpfe Vollbild und Vorstellung beenden](bilder/kino/vollbild.png)

**Vollbild:** Ab TafflynOS 0.5.49 füllt der Film mit **Vollbild** den ganzen Bildschirm, am PC auch mit der Taste F. Escape oder am Handy „Zurück“ beendet es.

> **Kein Bild oder kein Ton?** Der Raspberry Pi rechnet Filme nicht um. Sicher laufen MP4-Dateien mit H.264 und AAC. HEVC, AC-3 oder DTS kann nicht jeder Browser. Drück dann auf **In VLC öffnen**, dafür muss VLC auf dem Gerät installiert sein.

**Mehrere Filme löschen** (ab TafflynOS 0.5.49)

![Drei Filme sind mit einem Haken markiert](bilder/kino/auswahl.png)

Drück auf **Auswählen**, markiere Filme, Serien oder eigene Videos oder nimm **Alle auswählen**, dann auf **Löschen**. In einer offenen Serie geht es auch für einzelne Folgen.

> Gelöscht wird nur der Eintrag im Kino. Die Dateien bleiben auf der NAS, und auch das nächtliche Einlesen bringt sie nicht wieder. Im Fenster **NAS** holst du sie mit **Zurückholen** alle wieder.

![Fenster NAS mit dem Knopf Zurückholen](bilder/kino/nas-weg.png)

**YouTube-Highlights**

![YouTube-Highlights von zwei Kanälen](bilder/kino/youtube.png)

1. Öffne bei YouTube einen Kanal, eine Playlist oder ein Video, tippe auf **Teilen** und kopiere den Link.
2. Füg ihn im Reiter **YouTube-Highlights** ein.

Das Kino zeigt die meistgesehenen der letzten 15 Videos und sieht alle sechs Stunden nach. Ein Konto brauchst du nicht. Klappt es bei YouTube einmal nicht, bleibt die letzte Liste stehen. Dabei sieht YouTube die Internetadresse deines Anschlusses.

**In Tafflyns Welt**

![Kino in Tafflyns Welt, auf der Leinwand läuft der Film](bilder/kino/welt.png)

Läuft bei dir ein Film, läuft er ohne Ton auch im Kino in Tafflyns Welt. Deine Plakate hängen dort im Foyer.

<img src="bilder/kino/handy.png" width="260" alt="Kino am Handy">

> **Gut zu wissen:** Wer in deinem Heimnetz die Adresse eines Films kennt, kann ihn ohne Anmeldung abspielen, sonst könnten VLC und Tafflyns Welt ihn nicht zeigen. Die Adressen sind zufällig, die Liste der Filme gibt es nur mit Passwort. Das NAS-Passwort steht auf der SD-Karte der Basis und in ihrer nächtlichen Sicherung.
>
> Am PC und im Emulator geprüft, mit einer echten SMB-Freigabe (Samba) und nachgebautem YouTube. Am echten Pi, mit einer gekauften NAS und mit dem echten YouTube noch nicht.

### Funkland auf dem Raspberry Pi

Mit TafflynOS und einem LoRa-Modem zeigt die Seite **Funkland**, welche MeshCore-Stationen deine Basis hört. Die Bilder zeigen erfundene Stationen im Harz.

![Karte mit Stationen, Strecken und Reichweite](bilder/funkland/karte.png)

**Karte:** Wähle **Ansicht**, dann **Karte**.

1. Drück **Meinen Ort setzen** und tipp auf die Karte, wo deine Station steht. Das bleibt auf deiner Basis.
2. Erlaube die Landkarte, wenn du sie sehen willst. Dein Browser lädt sie dann von OpenFreeMap, der Dienst sieht dabei den Kartenausschnitt und deine Internetadresse. Ohne Landkarte stehen die Stationen trotzdem am richtigen Ort.
3. Tipp auf eine Station oder Strecke für Einzelheiten. **Alle Strecken** ordnet nach Entfernung.

Grün ist gut, orange brauchbar, rot knapp. Gestrichelte Strecken wurden bisher nur in eine Richtung gehört. Der Kreis zeigt deine weiteste direkte Verbindung, keine garantierte Reichweite. Auf der Karte stehen nur Stationen, die ihren Ort selbst nennen.

![Wege mit Engstellen](bilder/funkland/wege.png)

**Wege** zeigt zu jeder Station die Route, ihren schwächsten Sprung und die **Engstellen**: Stationen, ohne die du andere nicht mehr erreichst. Geht ein Ping verloren, meidet die Basis diese Strecken einige Stunden lang.

![APRS mit Messwerten](bilder/funkland/aprs.png)

**APRS** ist das weltweite Positionsnetz der Funkamateure. Ab Werk ist es aus.

1. Schalte unter **System**, **Module** das Modul **APRS** ein.
2. Trag im Funkland unter **APRS** dein Rufzeichen ein, zum Beispiel `DL1ABC-10`.
3. Hast du schon einen Passcode, trag ihn dazu ein. Sonst setz das Häkchen bei **Das Rufzeichen ist mir zugeteilt** und tipp auf **Erstellen**: Die Basis rechnet ihn aus dem Rufzeichen aus. Ohne Passcode hörst du nur zu.
4. Wähl aus, was gemeldet wird. **APRS ist öffentlich:** Name, Ort und Empfang kann weltweit jeder sehen. Deine eigene Station steht dort auf etwa einen Kilometer genau. Teilnehmer meldet die Basis nur, wenn du es einschaltest.
5. Tipp auf **Speichern**.

![Rufzeichen eintragen und Passcode erstellen](bilder/funkland/aprs-einrichten.png)

Ein Rufzeichen kann die Basis nicht erfinden. In Deutschland teilt es dir die [Bundesnetzagentur](https://www.bundesnetzagentur.de/amateurfunk) nach der Amateurfunkprüfung zu.

Danach siehst du Stationen in deiner Umgebung mit allem, was sie melden: Akku, Temperatur, Wind, Luftfeuchte und mehr.

> Am PC und mit einem nachgebauten APRS-Server geprüft, am echten Pi und am echten Server noch nicht.

### Ein openHop-Modem übernehmen

Läuft auf deinem Heltec V3 oder V4 noch openHop Modem, bekommt es die TafflynMesh-Firmware übers WLAN. Ab TafflynOS 0.5.43 findet die Basis es selbst.

![Gefundenes openHop-Modem mit den Knöpfen Übernehmen und Verbinden](bilder/funkmodem/openhop-uebernehmen.png)

1. Öffne im Funkland **Modem**. Unter **Modems im Heimnetz** steht es mit „openHop“ und seinem Board.
2. Drück **Übernehmen** und gib das Passwort seiner Webseite ein. Hast du es nie geändert, lass das Feld leer.
3. Lass den Strom dran, bis das Modem neu gestartet ist.

WLAN, Name, Token und feste IP-Adresse bleiben. Die openHop-Webseite samt Passwort, GPS und die Einstellung für den Empfangsverstärker (V4.3) gehen verloren.

**Von Hand, ohne Kabel:** Lade `tafflynmesh-modem-heltec-v4-v….-update.bin` aus dem neuesten [TafflynOS-Release](https://github.com/dhartmann1979/Tafflyns/releases). Öffne die IP-Adresse des Modems im Browser (Benutzer `admin`, Passwort ab Werk `openhop`) und lade die Datei unter **OTA Update** hoch.

**Per USB für einen Neuanfang:** Halte beim Einstecken **BOOT** gedrückt und spiel die Datei ohne „update“ im Namen ab Adresse `0x0` auf. Das löscht auch das WLAN, danach richtest du das Modem neu ein.

> Im Emulator mit einer nachgebauten openHop-Webseite geprüft, an einem echten openHop-Modem noch nicht.

### Welche Boards als Funkmodem gehen

Die Firmware baut auf MeshCore auf. Es gehen alle Boards von MeshCore, die WLAN haben, denn darüber spricht TafflynOS mit dem Modem. Boards mit nRF52, RP2040 oder STM32 (zum Beispiel RAK4631 und T-Echo) haben keins und gehen darum nicht.

| Hersteller | Boards |
|---|---|
| **Heltec** | E290, T190, V3, V4, V2, CT62, E213, RC32, RC32 ohne Display, Wireless Tracker V2, V4 mit Erweiterung, V4 R8, V4 R8 mit Farbdisplay, V4 mit Farbdisplay, Wireless Paper, Wireless Tracker, Wireless Stick Lite V3 |
| **LilyGO** | T3-S3 (SX1262), T3-S3 (SX1276), T-Beam 1W, T-Deck als Modem, T-ETH Elite, T-LoRa C6, T-LoRa V2.1-1.6, T-Beam S3 Supreme, T-Beam (SX1262), T-Beam (SX1276) |
| **Elecrow ThinkNode** | M2, M5, M7, M9 |
| **Seeed XIAO** | ESP32-C3, ESP32-C6, ESP32-S3, ESP32-S3 mit Wio-SX1262 |
| **Andere** | Ebyte EoRa-S3, ESP32 mit Ebyte E22 (SX1262), ESP32 mit Ebyte E22 (SX1268), M5Stack Unit C6L, Mesh Adventurer (SX1262), Mesh Adventurer (SX1268), Meshimi, Meshnology W12, Nibble Screen Connect, Nibble Zero Connect, RAK3112, Station G2, Station G3, TENSTAR ESP32-C3 (SX1262), TENSTAR ESP32-C3 (SX1268), Waveshare ESP32-S3 (LR1121), WHY2025 Badge |

1. Lade aus dem neuesten [TafflynOS-Release](https://github.com/dhartmann1979/Tafflyns/releases) die Datei `tafflynmesh-modem-<dein Board>-v….bin` ohne „update“ im Namen.
2. Schraub die Antenne an, dann spiel die Datei per USB ab Adresse `0x0` auf.
3. Das Modem öffnet ein WLAN. Name, Passwort und Adresse stehen auf seinem Display.
4. Danach findet TafflynOS das Modem unter **Funkland**, **Modem** und hält seine Firmware aktuell.

> Die meisten dieser Boards sind nur gebaut und nie auf echter Hardware gelaufen. Bei Boards mit mehreren Funkchips muss der Chip im Namen zu deinem passen.

### Das Display am Funkmodem

Ab Modem-Firmware 1.3.0 sieht das Display aus wie TafflynOS. Wie viel es zeigt, richtet sich nach Größe und Ausrichtung.

![Farbdisplays quer und hochkant](bilder/funkmodem/displays-farbe.png)

- **Oben:** Logo und Zustand. Grün heißt verbunden, gold heißt, das Modem sucht noch die Basis oder will eingerichtet werden.
- **Mitte:** Name deiner Station, Nachbarn, heute weitergegebene Pakete, Sendezeit und Frequenz.
- **Akku fast leer:** Ab 3,5 V, etwa 5 %, füllt die Warnung alle fünf Minuten für zehn Sekunden das Display, auf E-Ink für eine Minute. Dafür muss das Modem seit dem Einschalten schon einmal mehr als 3,6 V gemessen haben, sonst hält es den Eingang für unbenutzt.
- **Unten:** Systemmonitor mit Paketen je Minute, belegtem Kanal, WLAN-Empfang, Temperatur, Akku und freiem Speicher. Die Kurven zeigen die letzten zehn Minuten.

![E-Ink und OLED](bilder/funkmodem/displays-eink-oled.png)

- **Farbe und OLED** laufen live, jede Sekunde neu. Nach zehn Minuten geht das Display aus, die Taste weckt es.
- **E-Ink** zeigt neue Zahlen alle zwei Minuten. Neue Post und ein neuer Zustand erscheinen nach wenigen Sekunden.
- **Kleine Displays** wechseln alle acht Sekunden zwischen Lage und Systemmonitor. Mit der Taste blätterst du selbst.
- **Taste lange drücken:** Das Modem öffnet wieder sein WLAN zum Einrichten.

![Einschalten, Einrichten, Warten und neue Post](bilder/funkmodem/displays-situationen.png)

> Am PC gezeichnet und geprüft, auf echten Displays noch nicht.

### Das Funkmodem im Browser

Das LoRa-Modem hat eine eigene Seite mit Statistik, Verläufen und technischen Daten. Du brauchst dafür Modem-Firmware 1.2.0, TafflynOS spielt sie von selbst auf. Läuft auf deinem Modem noch 0.1.0, spiel die neue einmal über USB auf. Die Bilder zeigen erfundenen Funkverkehr.

![Funkland, Modem: verbundenes Modem und alle Modems im Heimnetz](bilder/funkmodem/funkland.png)

1. Öffne im Funkland **Modem**. Unter **Modems im Heimnetz** steht jedes Modem, das die Basis gefunden hat.
2. Drück bei einem Modem **Öffnen**. Seine Seite geht in einem neuen Tab auf, bei openHop ist es die Webseite von openHop. Dein Gerät muss im selben WLAN sein.
3. Mit **Verbinden** funkt ein Modem für deine Basis. Fehlt eins in der Liste, hilft **Von Hand eintragen**.
4. Die vier Symbole neben dem Display drehen es: quer, hochkant und jeweils andersherum.

![Funkmodem: Pakete, Empfang und Kanalbelegung](bilder/funkmodem/funk.png)

**Funk** zeigt:

- **Funkpakete:** blau, was das Modem gehört hat, orange, was es gesendet hat. Den Zeitraum wählst du daneben: **10 min**, **Stunde**, **Tag** oder **Woche**.
- **Empfang:** wie stark andere ankommen. Je weiter die grüne Linie über dem Rauschen liegt, desto besser.
- **Kanal belegt:** wie viel der Zeit gerade jemand funkt. Je voller der Kanal, desto öfter stören sich Pakete.
- **Sendezeit:** wie viel du in der letzten Stunde verbraucht hast und wie viel auf deiner Frequenz in Europa erlaubt ist.

Fahr mit der Maus oder dem Finger über eine Kurve, dann siehst du die Werte von damals.

![Funkmodem: letzte Pakete und was unterwegs ist](bilder/funkmodem/pakete.png)

**Pakete** zeigt die letzten Pakete mit Art, Größe und Empfang und wovon am meisten unterwegs ist. Den Inhalt zeigt das Modem nicht.

![Funkmodem: technische Daten, WLAN, Speicher, Temperatur und Akku](bilder/funkmodem/geraet.png)

**Gerät** zeigt die technischen Daten: Hardware, Firmware, Netzwerk und Funk, dazu die Verläufe von WLAN, freiem Speicher, Temperatur und Akku. Tipp auf das Display oben rechts, dann siehst du es groß. Am Handy gibt es dafür einen Knopf neben **Neu starten**.

**Modem neu starten:** Drück unter **Gerät** auf **Neu starten** und bestätige. Rund zehn Sekunden lang geht kein Funk, danach verbindet sich das Modem von selbst wieder. Die Verläufe beginnen von vorn.

Alles andere stellst du im Funkland ein, dorthin führt **TafflynOS** oben rechts. Die Seite hat kein Passwort: Jeder in deinem Heimnetz kann sie ansehen und das Modem neu starten.

> Am PC mit nachgebautem Funk geprüft, am echten Modem noch nicht.
