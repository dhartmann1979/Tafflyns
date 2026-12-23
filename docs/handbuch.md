# Tafflyns · Handbuch

> Stand: **v0.9.0** · Die runden Bilder sind **echte Screenshots der Firmware**, aufgenommen im PC-Simulator (derselbe Code wie auf dem Gerät, 30 simulierte Tage). Auf echter Hardware laufen bisher der T-Embed und die Basis ([Probelauf](#17-probelauf-mit-fertigen-boards)). Ausprobieren kannst du alles schon jetzt mit der [Companion-App](#14-companion-app-ausprobieren-ohne-hardware).

![Alle Bildschirme](bilder/firmware/uebersicht.png)

## Willkommen

Dein Tafflyn ist ein kleines Wesen, das in deiner Hand lebt. Es schlüpft aus einem Ei, will gefüttert, gepflegt und bespielt werden – und es **lernt**: deine Stimme, Wörter, deinen Tagesablauf, die Räume deiner Wohnung und andere Tafflyns in der Nähe. Wie es aussieht und wer es wird, hängt davon ab, wie es aufwächst.

---

## 1. Erster Start: Das Ei

<img src="bilder/firmware/ei_wahl.png" width="220" align="right"> <img src="bilder/firmware/ei.png" width="220" align="right">

- Gerät einschalten (PWR-Taste lang drücken).
- **Ei aussuchen:** Das Gerät würfelt dir eine frische Auswahl Eier (meist 5). Jedes ist ein Einzelstück: Farbe und Muster der Schale sind die des späteren Wesens, darunter steht seine Neigung (z. B. „neugierig · nachtaktiv“). Wische durch die Eier (oder tippe links/rechts) und **drücke lang**, um eins zu wählen. Gefällt dir keins, blättere zum **Würfel** am Ende und tippe ihn an (bis zu 2× neu würfeln). Ganz selten ist ein funkelndes **Schimmerei** dabei.
- Das Ei erscheint. Der Ring zeigt, wie lange es noch bis zum Schlupf dauert.
- **Halte das Ei warm:** in der Hand halten, sanft streicheln. Sprich mit ihm – die erste Stimme, die es oft hört, prägt es („Prägung“).
- **Nach dem Schlupf sucht ihr zusammen einen Namen:** Zuerst sagst du, ob du **Papa** oder **Mama** bist (oder tippst auf „später“). Dann lallt dein Tafflyn Vorschläge. Das geht am Gerät und in der Companion-App:
  - **Ja!** heißt: So heißt es ab jetzt. **anders** bringt einen neuen Vorschlag.
  - Tippst du auf eine **Silbe**, bekommt sie ein Herz und bleibt beim nächsten Vorschlag stehen.
  - **selbst** öffnet das Buchstabenrad. Ein Name hat 2 bis 12 Zeichen, ä, ö, ü und ß zählen dabei doppelt.
  - Keine Zeit? Nach unten wischen. Später geht es unter Gedächtnis → **Über mich** mit langem Drücken weiter.

<br clear="right">

<img src="bilder/firmware/name_1.png" width="200"> <img src="bilder/firmware/name_2.png" width="200"> <img src="bilder/firmware/name_3.png" width="200">

*So sehen gewürfelte Eier in der Firmware aus (16 zufällige Eier, echte Screenshots aus dem Simulator):*

<img src="bilder/firmware/eier.png" width="100%">

## 2. Der Startbildschirm

<img src="bilder/firmware/home.png" width="260" align="right">

Die vier Bögen am Rand zeigen die Bedürfnisse:

| Bogen | Farbe | Bedeutung |
|---|---|---|
| links | orange | **Hunger** |
| oben | gelb | **Laune** |
| rechts | blau | **Energie** |
| unten | türkis | **Pflege/Hygiene** |

Unten sagt dein Tafflyn in einem Satz, wie es ihm geht, zum Beispiel „Ich habe Hunger!“. Sprechblasen zeigen, was es gerade möchte (z. B. „Ball?“). Streicheln: langsam über das Tafflyn wischen.

Ein **Häuschen neben der Uhr** heißt: Deine Basis ist in der Nähe. Ein **gelber Punkt** daran heißt: Sie hat eine neue Firmware (Kapitel 11).

<br clear="right">

### Ausschalten und neu starten

<img src="bilder/firmware/power.png" width="260" align="right">

Halte **PWR** (rundes Gerät) oder **Zurück** (T-Embed) etwa eine Sekunde. Das geht auf jeder Seite und auch bei dunklem Bildschirm. Am CYD ohne passende Taste öffnest du **Menü**, **Ein/Aus**.

| Gerät | Ausschalten | Wieder einschalten |
|---|---|---|
| Waveshare (rund) | trennt den Akku | PWR halten |
| T-Embed | Tiefschlaf | Zurück oder OK drücken |
| CYD | Tiefschlaf | Bildschirm antippen oder BOOT drücken |

Dein Tafflyn speichert vorher. Klappt das nicht, fragt es noch einmal nach. Solange ein Update lädt oder ein Umzug läuft, sind Ausschalten und Neustart gesperrt.

T-Embed und CYD brauchen im Tiefschlaf noch etwas Strom. Bleiben sie wochenlang liegen, lade sie vorher auf. Beide haben keine Uhr mit Batterie und holen sich die Zeit nach dem Einschalten von der Basis oder einem Artgenossen.

> Das Power-Menü ist am PC getestet, auf echter Hardware noch nicht.

<br clear="right">

## 3. Das Ring-Menü

<img src="bilder/firmware/menu.png" width="260" align="right">

**Lange drücken** oder vom Rand zur Mitte wischen öffnet das Menü. Nach rechts oder unten wischen = zurück. Drehen mit dem Finger am Rand, Antippen wählt.

- **Füttern** – Mahlzeit oder Leckerli (zu viel Süßes macht rund!)
- **Spielen** – Fangen, Singen oder Verstecken
- **Erziehen** – loben, „Nein!“ sagen oder **Tricks** üben
- **Pflegen** – waschen, Medizin, Licht aus
- **Lernen** – Wörter beibringen
- **Karte** – der Lebensraum
- **Freunde** – Tafflyns in der Nähe
- **Gedächtnis** – Tagebuch, Lieblings-Erinnerungen, Statistik und **Klugheit**
- **Basis** – das Feld in der Mitte, nur solange eine Basis in Reichweite ist

<br clear="right">

## 4. Wörter beibringen

<img src="bilder/firmware/lernen_aufnahme.png" width="260" align="right">

1. Menü → **Lernen** → Ding auswählen (z. B. Ball) oder „Neues Wort“.
2. Sag das Wort **3× deutlich**, wenn die Wellen erscheinen.
3. Fertig! Sag das Wort später im Alltag – erkennt es das Wort, reagiert es (z. B. freut sich auf den Ball).
4. Legt es den Kopf schief („Hä?“), war es sich unsicher. Antippen = „Ja, richtig“ → es lernt dazu.

Am Anfang plappert es nur nach. Je älter, desto mehr Wörter versteht es und benutzt sie selbst – in seiner eigenen Stimme.

<br clear="right">

## 5. Freunde und Mesh

<img src="bilder/firmware/freunde.png" width="260" align="right">

Tafflyns in Funkreichweite (ca. bis 100 m, je nach Wänden) finden sich automatisch – ganz ohne Internet.

- Das Radar zeigt, wer in der Nähe ist, und die **Bindung** in Prozent.
- Antippen → zusammen spielen, Geschenk schicken, Wörter austauschen.
- Oft getroffene Tafflyns werden **Freunde** (du bestätigst die Freundschaft).
- Sehr enge Freunde können später gemeinsam ein **Ei** bekommen.
- Taucht ein Artgenosse auf, schaut dein Tafflyn auf, schnüffelt und wedelt. Ängstliche verstecken sich erst. Geht ein guter Freund, wird er kurz vermisst.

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

**Schon erwachsen, aber 0 Tage alt?** Dann ist die Entwicklung zum Testen schneller eingestellt. Bei „144x schneller“ ist ein Tafflyn nach gut vier Stunden erwachsen, bei „normal“ nach 25 Tagen. Das Alter zählt immer echte Zeit. Die Einstellung bleibt auch bei „Neues Ei“ erhalten. Willst du sie nicht mehr, stell unter **Einstellungen**, **Entwicklung** wieder „normal“ ein. Erwachsen bleibt dein Tafflyn trotzdem.

**Jedes Wesen sieht anders aus.** Form, Farbe, Muster und Anhänge kommen aus seinen Genen und zeigen sich mit jeder Stufe deutlicher. Es gibt keine zwei gleichen.

<img src="bilder/wachstum.png" width="100%">

*16 zufällig gewürfelte Eier, als Erwachsene gezeichnet – echte Firmware-Grafik aus dem Simulator:*

<img src="bilder/firmware/vielfalt.png" width="100%">

### So sieht dein Tafflyn aus

<img src="bilder/firmware/aussehen_animation.gif" width="220" align="right">

Die Firmware zeichnet die Wesen weich und plastisch, damit sie auf dem schwarzen AMOLED leuchten:

- **Licht und Schatten:** Jedes Wesen hat einen Farbverlauf mit warmem Licht oben links und kühlem Schatten unten, einen Glanzpunkt (je gepflegter, desto stärker) und einen weichen Bauch.
- **Feine farbige Umrisse** statt dicker schwarzer Ränder. Muster bleiben im Körper und laufen sauber über den Rand.
- **Große, glänzende Augen** mit farbiger Iris oder als dunkle Knopfaugen (das entscheiden die Gene), zwei Lichtpunkte, Wimpernbogen. Babys haben die größten Augen.
- **Mimik:** Freude zeigt lachende Augen und offenen Mund mit Zunge, Traurigkeit hochgezogene Brauen und eine Träne, Müdigkeit schwere Lider. Dazu rosa Wangen.
- **Lebendig im Ruhezustand:** atmen, blinzeln, Fühler und Ohren wippen, der Schweif wedelt, Leuchtpunkte pulsieren. Beim Hüpfen und Tanzen winkt es mit den Ärmchen, der Schatten wird kleiner, wenn es abhebt.
- **Farben:** Die Gene wählen weiter frei den Farbton, aber Sättigung und Helligkeit bleiben in einem freundlichen Bereich, damit kein Wesen schmutzig oder matschig wirkt.

Es gibt 10 Muster, 12 Anhänge und viele stufenlose Gene.

<br clear="right">

*Gefühle: zufrieden, froh, traurig, müde:*

<img src="bilder/firmware/aussehen_mimik.png" width="100%">

**Passenden Aufsatz drucken:** Unter **Status** steht der **Aufsatz-Code** (5 Zeichen, z. B. `6B781`). Für jede der 12 Grundformen liegt ein Beispiel im [Ordner „aufsaetze“](../druck/gehaeuse/aufsaetze), nimm das ähnlichste. Jede Datei enthält beide Aufsätze (links und rechts) auf einer Platte. Stehend drucken, Zapfen nach unten, ohne Stützen, und oben in die zwei Buchsen stecken.

*Die 12 Grundformen:*

<img src="bilder/gehaeuse/aufsaetze_galerie.png" width="100%">

<br clear="right">

## 8. Tagebuch (Gedächtnis)

<img src="bilder/firmware/tagebuch.png" width="260" align="right">

Was es erlebt hat, mit Uhrzeit und Gefühl (Farbe). Mit ★ markierte Erinnerungen sind besonders wichtig und werden nie vergessen. Unwichtiges verblasst mit der Zeit – genau wie bei uns.

Nachts „träumt“ es: Dann ordnet es seine Erinnerungen.

<br clear="right">

## 9. Wiedersehen, Sammelkarten und Statistik

<img src="bilder/screen_wiedersehen.png" width="260" align="right" title="Entwurf – dieser Bildschirm fehlt in der Firmware noch">

Trifft dein Tafflyn einen Bekannten wieder, erzählen sich beide, **was seit dem letzten Treffen passiert ist**: neue Wörter, neue Orte, Entwicklungen, andere Freunde. Danach siehst du die Zusammenfassung. Manchmal übernimmt dein Tafflyn dabei ein Wort, ein Lied oder einen Trick.

<br clear="right">

<img src="bilder/firmware/album.png" width="200"> <img src="bilder/firmware/statistik.png" width="200"> <img src="bilder/firmware/traum.png" width="200">

- Für jede neue Kreatur gibt es eine **Sammelkarte** (mit Seltenheit ★–★★★★★). Die Karte wächst mit, wenn sich der Freund weiterentwickelt.
- Im **Album** siehst du alle Karten, fehlende sind mit „?“ markiert. Karten bekommt man nur durch echte Begegnungen.
- Die **Statistik** zeigt Begegnungen pro Tag, Freunde, getauschte Wörter und den engsten Freund.

## 10. Aufladen & Pflege des Geräts

- Laden über **USB-C** (5 V). Ladestand im Menü → Einstellungen.
- Akku ganz leer? Die Kreatur „schläft“ – nichts geht verloren (Gedächtnis auf SD-Karte und im Flash).
- SD-Karte nicht im Betrieb entfernen.

## 11. Die Basis und Updates am Tafflyn

<img src="bilder/firmware/basis.png" width="220" align="right"> <img src="bilder/firmware/menu_basis.png" width="220" align="right">

Ist eine Basis in Reichweite, erscheint sie im Menü. Das gilt für das runde Gerät, den T-Embed und das CYD.

**Bekannt machen (einmal):** Menü → Basis → **Bekannt machen**. Tafflyn und Basis zeigen dieselbe vierstellige Zahl. Ist sie gleich, sagst du auf beiden Seiten Ja: am Tafflyn und im Webinterface oder in der App (oder mit einem kurzen Druck auf BOOT an der Basis). So kann kein fremdes Gerät dazwischenfunken.

**Einstellungen der Basis:** Danach kannst du sie direkt am Tafflyn ändern, aber nur solange die Basis in Reichweite ist. Welche es gibt, sagt die Basis selbst.

<br clear="right">

<img src="bilder/firmware/basis_zahl.png" width="180"> <img src="bilder/firmware/basis_einstellungen.png" width="180"> <img src="bilder/firmware/update_da.png" width="180"> <img src="bilder/firmware/update_laedt.png" width="180">

**Neue Firmware:** Liegt auf der Basis eine neuere Version für dein Gerät bereit, meldet sich dein Tafflyn einmal von selbst.

1. Mit **Jetzt** oder **Los!** starten. Mit **Später** bleibt der gelbe Punkt stehen, das Update wartet dann im Menü.
2. Bleib ein paar Minuten bei der Basis. Der Bildschirm zeigt, wie weit es ist, abbrechen kannst du jederzeit.
3. Danach prüft dein Tafflyn die Datei, speichert und startet neu. Gedächtnis und Charakter bleiben erhalten.

Der Akku braucht mindestens 50 %, sonst häng es ans Ladekabel. Geht unterwegs etwas schief, bleibt die alte Firmware. Startet die neue nicht richtig, kehrt das Gerät zur alten zurück. Während des Ladens fährt dein Tafflyn nicht. Das CYD hat für Updates per Funk zu wenig Speicher, dort geht es nur per USB.

> Die Seite am Tafflyn ist fertig und am PC mit nachgebautem, gestörtem Funk getestet. Die Basis kann es auch. Zwischen zwei echten Geräten ist es noch nicht gelaufen.

## 12. Gehäuse öffnen

Nur mit dem gedruckten Werkzeug: Gabel in die 2 Schlitze der Standfläche drücken, Rückschale unten abziehen, oben aushängen. Details in der [Bauanleitung](bauanleitung.md).

## 13. Problemlösung

| Problem | Lösung |
|---|---|
| Reagiert nicht | Eine Sekunde PWR oder Zurück halten und **Neustart** wählen. Tut sich nichts: RESET am Board drücken oder USB ab- und wieder anstecken |
| Versteht Wörter schlecht | Leiser Raum, Wort erneut 3× beibringen, „Hä?“ mit Antippen bestätigen |
| Findet keine Freunde | Gleiches Gruppen-Passwort in den Einstellungen? Näher zusammen? Den Kanal finden sie von selbst, das kann ein paar Minuten dauern |
| Akku hält kurz | Helligkeit runter, Nachtmodus an |
| Umzug aufs Handy klappt nicht | Siehe [Kapitel 20](#20-umziehen-mit-dem-handy) |

## 14. Companion-App: ausprobieren ohne Hardware

In der Companion-App läuft die **echte Firmware** auf dem PC. Du kannst also alles testen, bevor ein Gerät gebaut ist. Download: im neuesten [Release](https://github.com/dhartmann1979/Tafflyns/releases). Es gibt sie für Linux, Windows und macOS. Ausprobiert ist bisher nur die Linux-App.

Die Wesen gehören zur Gattung der **Tafflyns**. Die App trägt immer die Farbe des Tafflyns, das du gerade ausgewählt hast.

![Companion-App: Zustand](bilder/app/zustand.png)

**So geht's:**

1. App starten. Ein neues Tafflyn beginnt mit der **Ei-Auswahl** auf dem runden Display: links oder rechts tippen zum Blättern, das Ei in der Mitte **lange drücken** (Maus gedrückt halten).
2. Bedienen wie am Gerät: Maus oder Finger auf dem Display, **PWR** am Rand (kurz = Bildschirm an/aus, lang = speichern und Power-Menü; „Ausschalten“ macht im Simulator nur den Bildschirm dunkel).
3. Unter dem Gerät: **Ladekabel** anstecken, **bewegen** (Schütteln, Hochheben, Herumtragen …) und **sprechen** (Knopf halten, oder ein Wort „Vorsprechen“ lassen).
4. Oben: Tafflyn auswählen, **Zeitraffer** bis 1 Stunde pro Sekunde, **Vorspulen** um 1 h, 1 Tag oder 1 Woche. Das Menü mit den drei Punkten speichert, lädt und entfernt Tafflyns.
5. **Ei legen** bringt weitere Tafflyns dazu. In derselben Wohnung treffen sie sich per Funk, tauschen Erlebnisse und Wörter und bekommen Sammelkarten.

| | |
|---|---|
| ![Ei-Auswahl](bilder/app/ei-auswahl.png) **Erster Start:** Ei am Display aussuchen | ![Ei legen](bilder/app/ei-legen.png) **Ei legen:** weitere Tafflyns |

### Die Seiten

Links steht die Navigation, auf dem Handy unten.

| | |
|---|---|
| ![Zustand, hell](bilder/app/zustand-hell.png) **Zustand:** wie es ihm geht, was es jetzt braucht, Pflege-Knöpfe, Bedürfnisse, Gefühl, Persönlichkeit und wohin es sich entwickelt. Voller Balken = gut versorgt. | ![Lernen](bilder/app/lernen.png) **Lernen:** Tricks rufen und innerhalb von 12 Sekunden belohnen, Wörter beibringen, Sätze sagen, Klugheit. |
| ![Lebensraum](bilder/app/karte.png) **Lebensraum:** Zimmer anklicken oder Tafflyn ziehen, um es dorthin zu tragen. Zeigt, wer wen hört und welche Orte es kennt. | ![Freunde](bilder/app/freunde.png) **Freunde:** Artgenossen, Bindung, Sammelkarten. Hören sich zwei nicht, steht der Grund dabei. |
| ![Einstellungen](bilder/app/einstellungen.png) **Einstellungen:** genau die der Firmware, wirken sofort. Geänderte Werte sind markiert und einzeln zurücksetzbar. | ![Protokoll](bilder/app/protokoll.png) **Protokoll:** alles, was passiert, mit Suche und Filter, als Textdatei speicherbar. |
| ![HomeStation](bilder/app/station.png) **HomeStation:** simuliert oder am USB-Kabel. Einstellungen lesen und senden, sichern, Firmware schicken. | ![App](bilder/app/system.png) **App:** Aussehen (hell, dunkel, wie das System), Updates, Berechtigungen. |

<img src="bilder/app/zustand-handy.png" width="240"> <img src="bilder/app/station-handy.png" width="240">

**Einstellungen:** Zeitzone, Nachtruhe, Helligkeit, Bildschirm-aus-Zeit, Ton, Funk an/aus, Gruppen-Passwort (nur Tafflyns mit gleichem Passwort verstehen sich), Funkkanal, Funkfenster und zum Testen das Entwicklungstempo (24 = ein Tag dauert eine Stunde). **einstellungen.bin** ist genau die Datei, die das Gerät beim Start liest.

**Dateien** (`.tafflyn`-Spielstände, Sicherungen, Einstellungen, Protokoll) legt die Desktop-App in deinen Ordner **Downloads** und zeigt den Pfad an. Vorhandene Dateien werden nicht überschrieben.

**Solange die App zu ist, steht die Zeit still.** Dein Tafflyn wartet genau so, wie du es verlassen hast.

**Akku:** Die Anzeige unter dem Display ist simuliert (2000 mAh): ruhend etwa 1,5 % pro Stunde, mit
eingeschaltetem Bildschirm zusätzlich etwa 8,5 % pro *echter* Stunde. Ein Tag Zeitraffer kostet also gut ein
Drittel. Mit **Ladekabel** lädt er wieder (50 % pro Stunde). Unter 5 % kommt das Kabel
von selbst dran und bei vollem Akku wieder ab.

### Den Namen finden

![Namen finden](bilder/app/name-finden.png)

Ist dein Tafflyn geschlüpft, fragt es auf der Seite **Zustand** nach seinem Namen. Tippe auf eine Silbe, dann bleibt
sie beim nächsten Vorschlag. Mit **Ja, so heißt du** steht der Name fest. Ändern kannst du ihn später ganz unten auf
derselben Seite unter **Name ändern**.

### Tafflyn und Basis bekannt machen

Damit ein Tafflyn Updates von der Basis holen und ihre Einstellungen ändern darf, machen sich beide einmal bekannt. So kann kein fremdes Gerät dazwischenfunken.

1. In der App auf der Seite **HomeStation** verbinden.
2. Am Tafflyn im Menü die Basis und dort „Bekannt machen“ wählen. Mit der simulierten HomeStation stattdessen auf **… fragt an** klicken.
3. Vergleiche die vierstellige Zahl auf beiden Seiten. Nur wenn sie gleich ist, **Ja, dieselbe Zahl** wählen.

![Anfrage mit vierstelliger Zahl](bilder/app/bekannt.png)

Neue Firmware kommt so auf dein Tafflyn: Unter **Firmware-Update** das Board deines Tafflyns wählen und **Neueste Firmware auf die Basis laden** drücken. Die Basis bietet sie danach per Funk an, das Update startest du am Tafflyn. Die Karte zeigt, wer gerade lädt.

Eine Übertragung per USB dauert gut vier Minuten, die Karte zeigt die Restzeit. Drei Dinge gehen nur per USB auf der Seite **Flashen**: Tafflyns mit Firmware bis 0.7.0 das erste Mal aktualisieren, das CYD 2.8 aktualisieren und die Basis selbst aktualisieren.

> Zwischen zwei echten Geräten ist das Bekanntmachen und Verteilen noch nicht gelaufen.

![Update über die Basis](bilder/app/bekannt-laden.png)

### Berechtigungen und Updates

Beim Start prüft die App, ob sie alles darf, was sie braucht: **Mikrofon**, **Bewegungssensor** (Handy),
**USB** zur HomeStation, **Internet** für Updates und **Speicher** für Spielstände. Fehlt etwas,
erscheint oben eine Leiste. Auf der Seite **App** steht dann, wofür es gebraucht wird, mit einem Knopf zum
Erlauben oder einer Anleitung (z. B. unter Linux `sudo usermod -aG dialout $USER` für USB-Geräte).

**Updates** sucht die App selbst in den GitHub-Releases. Unter Linux ersetzt sich das AppImage selbst, `.deb`
und `.rpm` öffnen sich in der Paketverwaltung. Jede Datei wird vorher gegen ihre Prüfsumme geprüft, Pakete ohne
Prüfsumme lehnt die App ab. Ein GitHub-Konto brauchst du dafür nicht. Hattest du bis v0.8.0 einen GitHub-Token
eingetragen, löscht die App ihn. Du kannst ihn auch [bei GitHub entfernen](https://github.com/settings/personal-access-tokens).

## 15. Fahrmodul und Wachhund (Ausbaustufe)

<img src="bilder/firmware/fahren.png" width="240" align="right"> <img src="bilder/firmware/karte_fahren.png" width="240" align="right">

Mit dem **Fahrmodul** kann dein Tafflyn durch die Wohnung fahren. Die Bilder rechts sind echte Firmware-Screenshots aus dem Simulator (mit simuliertem Fahrgestell).

- **Einsetzen:** Das Tafflyn von oben in den Sattel drücken, bis es klickt. Display schaut nach vorn.
- **Koppeln (einmal):** Fahrmodul einschalten, dann innerhalb von 2 Minuten **zweimal kurz oben auf das Tafflyn klopfen**. Beide spüren dasselbe Klopfen und tauschen einen geheimen Schlüssel. Ab jetzt hört das Fahrmodul nur auf dieses Tafflyn. Unter **Karte → „Fahren & Wache“** (unten antippen) steht dann „verbunden“ mit der Akkuspannung. Entkoppeln: 10 Sekunden lang klopfen. Diese Kopplung mit dem Tafflyn und die Anmeldung an der Basis sind unabhängig voneinander.
- **An der Basis:** Das Fahrmodul hängt im Heim-WLAN und erscheint im Webinterface. Zum Hinzufügen BOOT am Fahrmodul 1 Sekunde halten und die Prüfzahl vergleichen (ein neues Modul meldet sich nach dem Einschalten 2 Minuten lang von selbst). Dort siehst du Messwerte und die gefahrene Karte und stellst das Höchsttempo ein (100 bis 300 mm/s). **Anhalten** stoppt sofort. Losfahren lassen oder Schutz-Reflexe abschalten kann die Basis nie.
- **Wege lernen:** Neugierige Wesen gehen tagsüber von selbst auf **Erkundungsfahrt** (geradeaus, drehen, weiter). Jedes Mal, wenn dein Tafflyn dabei von einem bekannten Ort zu einem anderen kommt, merkt es sich die Strecke.
- **Hinfahren:** Menü → **Karte** → einen Ort antippen. Kennt dein Tafflyn einen Weg dorthin, fährt es los. Hat es Hunger, fährt es auch von selbst dorthin, wo es meist Futter gibt („Runi hat Hunger, fährt nach Küche“).
- **Sperrzonen:** In der Karte einen Ort **lange drücken**, er wird rot durchgestrichen und nie befahren (z. B. Treppenabsatz). Nochmal lange drücken gibt ihn frei. Kanten erkennen die Abgrund-Sensoren zusätzlich immer.
- **Wache:** Karte → „Fahren & Wache“ → großen Kreis antippen: **Wache AN**. Das Tafflyn fährt Runden, horcht und spürt Erschütterungen. Bei einem Verdacht fährt es hin und horcht genauer. Erst wenn sich der Verdacht bestätigt, bellt es („wuff wuff“) und meldet es an die HomeStation. Die letzten Ereignisse stehen darunter.
- **Fehlalarm:** Auf dem Wache-Bildschirm **lange drücken** = „war nichts“. Dann gilt dieses Geräusch an diesem Ort künftig als normal.
- **Anhalten:** Das Tafflyn herausnehmen oder das Fahrmodul hochheben, die Motoren gehen aus. Ohne Funk vom Tafflyn hält das Fahrmodul nach 0,3 s von selbst an. „Anhalten“ im Webinterface der Basis stoppt ebenfalls und beendet die geplante Fahrt.
- **Fahrmodul und Tafflyn finden sich:** Steht das Fahrmodul wegen deines Routers auf einem anderen Funkkanal, sucht dein Tafflyn es von selbst. Das kann ein paar Sekunden dauern.

**Ehrlich:** Fahrmodul- und Tafflyn-Firmware sind fertig und mit einem Fahrphysik-Simulator getestet (Abgrund, hochgehoben, Kippen, Hindernis, Blockade, Funk weg, Akku leer, fremde und wiederholte Funkbefehle). Auf echter Hardware ist nichts gelaufen. Die Wache hört bisher nur Erschütterungen, das neue Mikrofon (Kapitel 19) ist noch nicht mit ihr verbunden.

<br clear="right">

## 16. Gefühle, Tricks und Klugheit

Dein Tafflyn lernt wie ein junger Hund: Es merkt, wie es dir geht, kennt die Menschen im Haus an der Stimme, freut sich auf das, was nach bestimmten Wörtern oder Uhrzeiten kommt, lernt Tricks und bildet kleine Sätze.

### Mitfühlen

<img src="bilder/firmware/troesten.png" width="260" align="right">

- Dein Tafflyn hört an deiner Stimme (Tonhöhe, Lautstärke, Tempo, Melodie) und an dem, was du tust, ob du froh, traurig oder ärgerlich bist. Es vergleicht dabei mit **deiner** normalen Stimme, deshalb braucht es ein paar Tage, um dich kennenzulernen.
- Bist du traurig, kommt es **kuscheln** und schmiegt sich an (Bild). Bist du froh, wedelt es und will spielen. Bist du ärgerlich, macht es sich klein und ist leise.
- Was dich tröstet, merkt es sich und macht es beim nächsten Mal öfter.
- Neue Stimmen sind erst „Mensch 2“, „Mensch 3“ … Bei Fremden schnüffelt es vorsichtig, bei bekannten Menschen, die länger weg waren, freut es sich riesig.

Im Simulator lag das Tafflyn ab der zweiten Woche an 78 % der Tage richtig. Ganz ehrlich: Das ist das Bauchgefühl eines Haustiers, kein Messgerät.

<br clear="right">

### Tricks beibringen

<img src="bilder/firmware/erziehen.png" width="200" align="right"> <img src="bilder/firmware/tricks.png" width="200" align="right">

1. Menü → **Erziehen** → **Tricks**.
2. Tippe auf ein Kommando (z. B. **Sitz**) oder sag es laut, wenn du das Wort vorher unter **Lernen** beigebracht hast.
3. Das Tafflyn probiert etwas. Darunter steht, was es gemacht hat (z. B. „Runi setzt sich“).
4. Richtig? Tippe **Leckerli** oder tippe **das Tafflyn selbst** an (= loben). Falsch? Tippe **Nein**.
5. Der Balken unter jedem Kommando zeigt, wie sicher dein Tafflyn ihn schon kann. Oben steht, wie viele Tricks sicher sitzen und wie viele in seinen Kopf passen (Baby 2, Kind 6, Teen 12, Erwachsen 24).

Tipp: Kurz und oft üben, wie beim Hund. Ein Trick braucht etwa 30–50 Wiederholungen. Kann ein befreundetes Tafflyn den Trick schon, schaut deins ihn beim Treffen ab und lernt schneller.

<br clear="right">

### Sprechen und Sätze

- Sprich mit deinem Tafflyn in kurzen Sätzen aus Wörtern, die es kennt, z. B. „Ball spielen“ oder „Futter essen“. Was du kurz hintereinander sagst, ist für das Tafflyn ein Satz.
- Daraus lernt es die **Reihenfolge** der Wörter. Am Anfang sagt es nur ein Wort („Ball?“), später kleine Sätze („Ball spielen?“, „Futter essen bitte?“). Die Sprechblase auf dem Startbildschirm zeigt, was es sich gerade wünscht.
- Beim Treffen mit anderen Tafflyns tauschen sie ihre Lieblingssätze. So lernt dein Tafflyn auch Sätze, die du ihm nie gesagt hast, aber nur solche, die ein Mensch dem anderen Tafflyn wirklich beigebracht hat.
- Wörter mit großem Anfangsbuchstaben (Ball, Futter) sind für das Tafflyn Dinge, Wörter auf -en (spielen, essen) Tätigkeiten. Achte beim Beibringen unter **Lernen** also auf die Schreibweise.

### Wie schlau ist mein Tafflyn?

<img src="bilder/firmware/klugheit.png" width="260" align="right">

Menü → **Gedächtnis** → **Klugheit**. Der Ring zeigt, wie schlau dein Tafflyn im Vergleich zu einem durchschnittlichen Familienhund ist (100 %). Darunter die einzelnen Bereiche: Tricks, Wörter, Menschen, Orte, Erwartungen, Mitgefühl und Satzbau. Im Simulator war das Tafflyn nach einem Monat bei rund 58 %. Am meisten bringt es, ihm viele Wörter beizubringen (ein Hund versteht etwa 165).

<br clear="right">

![Klugheit im Zeitraffer: 30 Tage im Simulator](bilder/firmware/geist_verlauf.png)

## 17. Probelauf mit fertigen Boards

Du brauchst kein Waveshare-Board und kein Gehäuse, um anzufangen. Diese Boards gehen auch:

| Aufgabe | Board | Bedienung | Stand |
|---|---|---|---|
| Mainmodul (das Wesen) | LilyGO T-Embed CC1101 | Drehrad, OK, Zurück | läuft auf echter Hardware |
| Mainmodul | Waveshare ESP32-S3-Touch-AMOLED-1.75 (rundes Gerät) | Touch | gebaut, noch nicht eingeschaltet |
| Mainmodul | CYD 2.8 Zoll (ESP32-2432S028R) | Touch | gebaut, noch nicht eingeschaltet |
| Basis | ESP32-S3-Entwicklerboard N16R8 mit WS2812 | BOOT-Taste, Status-LED | läuft auf echter Hardware: Funk, Befehle vom PC, WLAN-Suche |
| [Büro-Basis](#büro-basis-mit-ladeschale-und-luftsensor) | ESP32-Entwicklerboard (4 MB) mit Sensor BME680 | BOOT-Taste, LED | startet auf echter Hardware, Funk und Einrichtungs-WLAN laufen; Sensor dort noch ungeprüft |

### Firmware aufspielen

In der Companion-App für Linux gibt es die Seite **Flashen**. Die Firmware für alle Boards ist in der App enthalten, du brauchst kein Internet.

1. Board per USB-C anstecken und in der App Modul und Board wählen.
2. **Board erkennen** liest Chip und Speicher aus und ändert nichts.
3. Beim ersten Mal **Komplett neu** wählen und die Sicherung angeschaltet lassen. Später reicht **Aktualisieren, Spielstand behalten**.
4. **Flashen** drücken. Danach startet das Board von selbst.

![Die Seite Flashen](bilder/flasher/start.png)

Waveshare und T-Embed melden sich am USB gleich. Welches Board es ist, musst du dort selbst wählen. Unter **Weitere Optionen** findest du Prüfen, Boot-Modus, Baudrate, Sicherung, Zurückspielen, Löschen und die serielle Ansicht:

![Weitere Optionen](bilder/flasher/optionen.png)

Nach dem Flashen der Basis kannst du dort gleich Name, Funkkanal, WLAN und das Passwort fürs Webinterface einrichten. Die Passwörter gehen nur über das USB-Kabel, die App merkt sie sich nicht.

![Basis einrichten](bilder/flasher/basis_einrichten.png)

Keine Verbindung unter Linux? Dein Benutzer muss in der Gruppe `dialout` (Debian, Ubuntu) oder `uucp` (Arch, CachyOS) sein. Die Seite **App** prüft das.

### Bedienung am T-Embed

| Eingabe | Wirkung |
|---|---|
| Drehrad drehen | zu Hause: streicheln; beim Ei: wärmen; in Listen: Auswahl bewegen oder Wert ändern |
| OK (Drehrad drücken) | zu Hause: Menü öffnen; sonst öffnen und bestätigen |
| OK lang | zu Hause: Zustand zeigen; sonst direkt zurück nach Hause |
| Zurück | eine Ebene zurück; zu Hause: Bildschirm aus |
| Zurück lang | [Power-Menü](#ausschalten-und-neu-starten): Ausschalten, Neustart |

Ist der Bildschirm aus, weckt die erste Eingabe ihn nur auf.

Der Ring leuchtet gedämpft, wenn es etwas zu sagen gibt: rötlich = krank, orange = Hunger, lila = Artgenosse in der Nähe, grün = lädt.

Beim ersten Mal suchst du mit dem Drehrad ein Ei aus und bestätigst mit OK. Das Gerät hat keine Uhr mit Batterie: Stelle die Uhrzeit unter **Einstellungen**, oder überlass das der Basis.

Nach dem Schlüpfen fragt dein Tafflyn, ob du Papa oder Mama bist, und schlägt Namen vor. Du sagst Ja, lässt dir einen anderen einfallen, behältst einzelne Silben oder schreibst selbst mit dem Drehrad. Mit Zurück verschiebst du das, dann steht **Namen finden** oben im Menü.

![Alle Bildschirme am T-Embed](bilder/kompakt/uebersicht_170.png)

### Bedienung am CYD

Das Wesen kannst du streicheln und antippen. Ein Tipp auf die rechte Seite oder Wischen nach links öffnet das Menü, Doppeltippen den Zustand. In Listen öffnet ein Tipp den Eintrag, Wischen hoch und runter blättert. Bei Werten macht die linke Hälfte der Zeile weniger, die rechte mehr. Zurück geht es mit einem Wisch nach rechts oder einem Tipp auf die Überschrift. Ausschalten und Neustart stehen ganz unten im Menü unter **Ein/Aus**.

![Bildschirme am CYD](bilder/kompakt/uebersicht_240.png)

### Die LED der Basis

Es leuchtet immer das Wichtigste. Jedes Zeichen hat einen eigenen Rhythmus, du musst die Farbe also nicht erkennen. BOOT kurz drücken heißt „gesehen“, BOOT eine Sekunde halten und loslassen schaltet die LED aus und wieder an, fünf Sekunden halten öffnet das Einrichtungs-WLAN.

![Lichtmuster der Basis](bilder/basis/statuslicht.png)

## 18. Webinterface der Basis

Die Basis bringt ihre eigene Oberfläche mit. Du öffnest sie im Browser am PC, Tablet oder Handy, ohne etwas zu installieren. Sie sieht aus wie die Companion-App und nimmt ebenso die Farbe des ausgewählten Tafflyns an.

![Zuhause im Webinterface](bilder/webinterface/zuhause.png)

> Die Bilder stammen aus dem Emulator mit erfundenen Tafflyns und einem nachgebauten Fahrmodul. Auf echter Hardware ist das Webinterface noch nicht gelaufen.

### Einrichten mit dem Handy

Eine neue Basis öffnet nach dem Einschalten ihr eigenes WLAN **Tafflyns-Basis**.

1. Mit dem Handy diesen Code scannen oder das WLAN **Tafflyns-Basis** von Hand wählen, Passwort **`einrichten`**.
2. Die Einrichtungsseite öffnet sich von selbst. Falls nicht: im Browser <http://192.168.4.1> öffnen und mobile Daten kurz ausschalten.
3. Dein WLAN wählen, sein Passwort eingeben und ein Passwort für das Webinterface ausdenken. Die Basis kann nur 2,4 GHz.
4. **Verbinden** drücken. Danach das Handy wieder mit deinem normalen WLAN verbinden und <http://tafflyns.local> öffnen. Findet dein Gerät diesen Namen nicht, nimm die Zahlen-Adresse, die die Seite anzeigt.

<img src="bilder/webinterface/einrichten-qr.png" width="200" alt="QR-Code für das WLAN Tafflyns-Basis"> <img src="bilder/webinterface/einrichten-handy.png" width="260" alt="Einrichtungsseite"> <img src="bilder/webinterface/einrichten-fertig.png" width="260" alt="Fertig eingerichtet">

Das Einrichtungs-WLAN schließt sich nach der Einrichtung, sonst nach 15 Minuten. Es öffnet sich wieder:

- wenn du die Basis ohne eingerichtetes WLAN neu einschaltest,
- wenn dein Router 5 Minuten lang nicht erreichbar ist (höchstens einmal in der Stunde),
- wenn du **BOOT 5 Sekunden hältst**, zum Beispiel für einen neuen Router.

**Schutz:** Das Passwort des Einrichtungs-WLANs kennt jeder, der dieses Handbuch liest. Darum verschlüsselt die Seite deine Passwörter zusätzlich. Ist die Basis schon eingerichtet, verlangt sie das Passwort des Webinterface. Nur wer die Taste an der Basis hält, kann es ersetzen.

### Einrichten am PC

Geht genauso über USB: In der Companion-App auf der Seite **HomeStation** die **Echte Station am USB-Kabel** verbinden und die Karte **WLAN und Webinterface** ausfüllen.

![Einrichten in der Companion-App](bilder/webinterface/einrichten.png)

Danach reicht der Basis ein USB-Netzteil. Sie bleibt dauerhaft im WLAN, ist nur im Heimnetz erreichbar und holt selbst nichts aus dem Internet. Richte im Router keine Portfreigabe für sie ein: Die Verbindung im Heimnetz ist nicht verschlüsselt.

Hast du zwei Basen im selben WLAN, heißt die zweite von selbst `tafflyns-2.local`.

### Die Seiten

| Seite | Was du dort machst |
|---|---|
| **Zuhause** | alle Tafflyns, die die Basis hört: Stimmung, Bedürfnisse, Akku, Empfang, Freunde; darunter die Module |
| **Module** | Fahrmodul und Add-ons hinzufügen, Messwerte und Karten ansehen, Einstellungen ändern |
| **Protokoll** | was die Basis gemeldet hat, seit die Seite offen ist |
| **Einstellungen** | Name und Statuslicht der Basis, Verbindung, Gruppen-Passwort, Firmware für die Tafflyns, Passwort ändern, hell oder dunkel |
| **Zustand, Gelerntes, Menschen, Freunde, Orte, Tafflyn einstellen, Wartung** | ein einzelnes Tafflyn, siehe [Fernwartung](#ein-tafflyn-aus-der-ferne-pflegen-und-warten) |

Fehlt das Bild eines Tafflyns, hat die Basis sein Aussehen noch nicht gehört. Es erscheint, sobald es sich einem anderen Tafflyn vorstellt.

### Ein Tafflyn aus der Ferne pflegen und warten

Drücke unter **Zuhause** bei einem Tafflyn auf **Öffnen** oder **Wartung**. Es muss mit der Basis bekannt, eingeschaltet und in Funkreichweite sein. Das geht nur in deinem Heimnetz, von unterwegs nicht.

![Zustand eines Tafflyns](bilder/webinterface/tafflyn-zustand.png)

Um Strom zu sparen, hört ein Tafflyn nur ab und zu hin. **Die erste Antwort kann deshalb gut eine Minute dauern**, danach geht es schnell. Schau nur so lange zu, wie du es brauchst: Das Funken kostet Akku. Nach zwei Minuten ohne Bedienung fragt die Seite seltener nach.

| Seite | Was du dort machst |
|---|---|
| **Zustand** | sehen, wie es ihm geht, füttern, spielen, waschen, Licht aus, Namen geben |
| **Gelerntes** | Klugheit, Tricks und Wörter ansehen. Üben könnt ihr am Gerät |
| **Menschen** | Personen vorstellen, umbenennen oder vergessen lassen. Gesprochen wird direkt mit dem Tafflyn |
| **Freunde** | Artgenossen, Sammelkarten und Funk-Statistik |
| **Orte** | Orten Namen geben |
| **Tafflyn einstellen** | Nachtruhe, Helligkeit, Ton, Entwicklungstempo und mehr. Funk, Kanal und Gruppen-Passwort gehen nur am Gerät, sonst könnte es den Kontakt zur Basis verlieren |
| **Wartung** | siehe unten |

![Wartung eines Tafflyns](bilder/webinterface/tafflyn-wartung.png)

- **Update starten:** geht, wenn auf der Basis eine neuere Firmware für dieses Board liegt. Danach lädt es wie in Kapitel 11 und startet von selbst neu.
- **Neu starten:** speichert vorher den Spielstand.
- **Spielstand sichern:** lädt eine `.tafflyn`-Datei herunter. Die Companion-App kann sie in den Simulator laden. Das Gruppen-Passwort ist nicht darin.
- **Fehlerprotokoll:** Warnungen, Fehler und jeder Neustart mit seinem Grund. Es übersteht einen Absturz, aber nicht das Ausschalten.
- **Tagebuch:** was es zuletzt erlebt hat.

Steht dort **Erst aktualisieren**, ist die Firmware des Tafflyns älter als die Fernwartung. Starte das Update dann einmal am Tafflyn selbst oder spiele es per USB auf.

> Die Fernwartung ist am PC mit gestörtem Funk und im Emulator geprüft, zwischen echten Geräten noch nicht.

### Firmware für die Tafflyns

1. Aus dem [Release](https://github.com/dhartmann1979/Tafflyns/releases) die Datei für dein Board holen: `tafflyns-mainmodul-<Board>-v…-update.bin`.
2. Im Webinterface unter **Einstellungen** auf **Datei wählen** drücken. Lass die Seite offen, bis alles übertragen ist.
3. Die Basis prüft die Datei, behält sie auch nach einem Neustart und bietet sie den bekannten Tafflyns in der Nähe an. Starten kannst du das Update am Tafflyn (Kapitel 11) oder im Webinterface unter **Wartung**.

Auf die Basis passt Firmware für zwei Boards, auf die Büro-Basis für eines. Kommt eine weitere dazu, ersetzt sie die ältere.

Es geht erst mit Firmware **nach 0.7.0**: Ältere Dateien sagen nicht, für welches Board sie sind, und werden abgelehnt. Spiele solche Tafflyns einmal per USB auf (Kapitel 17).

### Tafflyns mit der Basis bekannt machen

Updates und Einstellungen der Basis bekommt nur ein Tafflyn, das du einmal mit ihr bekannt gemacht hast. Sobald ein Tafflyn anfragt, erscheint im Webinterface unter **Zuhause** eine vierstellige Zahl. Steht auf dem Tafflyn dieselbe, tippst du auf **Ja, dieselbe Zahl** und bestätigst auch am Tafflyn. Alle bekannten Tafflyns stehen unter **Einstellungen**, dort kannst du sie auch vergessen lassen.

![Ein Tafflyn möchte die Basis kennenlernen](bilder/webinterface/bekannt.png)

> Das Hochladen ist im Emulator mit dem echten Firmware-Speicher der Basis geprüft. Der Weg vom Browser über die Basis bis zum Tafflyn ist auf echter Hardware noch nicht durchgespielt.

### Ein Modul hinzufügen

**Modul hinzufügen** drücken und am Modul das Koppeln auslösen. Es erscheint mit einer Prüfzahl. Zeigt das Modul selbst eine Zahl, müssen beide gleich sein. Nach **Hinzufügen** bekommt es die WLAN-Daten verschlüsselt von der Basis und meldet sich ab dann von selbst.

![Koppeln](bilder/webinterface/koppeln.png)

Jedes Modul bringt seine Beschreibung mit. Messwerte, Schalter, Knöpfe und Karten erscheinen deshalb ohne Update der Basis. Der Verlauf zeigt die letzten 24 Stunden; zum Ablesen mit der Maus darüberfahren oder die Pfeiltasten nehmen.

![Seite eines Moduls](bilder/webinterface/modul.png)

![Karte und Verlauf](bilder/webinterface/modul-karte.png)

Die Schutz-Reflexe des Fahrmoduls (Abgrund, Hindernis, Kippen) laufen im Fahrmodul selbst und lassen sich hier nicht abschalten. Die **Karte** zeigt gefahrenen Weg, Stopps und Standort und beginnt nach jedem Einschalten neu. Hast du das Fahrmodul getragen, tippe auf **Karte löschen**. Die Fahrmodul-Firmware dafür ist fertig, aber noch nicht auf echter Hardware gelaufen.

<img src="bilder/webinterface/zuhause-handy.png" width="260" alt="Zuhause am Handy"> <img src="bilder/webinterface/modul-handy.png" width="260" alt="Modul am Handy">

### Büro-Basis mit Ladeschale und Luftsensor

Die Büro-Basis ist eine zweite Basis zum Mitnehmen ins Büro. Sie läuft für sich allein und zeigt zusätzlich Temperatur, Luftfeuchte, Luftdruck und Luftqualität.

![Büro-Basis im Webinterface](bilder/buero/buero-basis.png)

> Das Bild stammt aus dem Emulator mit erfundenen Messwerten. Auf dem echten Board startet die Firmware, Funk und Einrichtungs-WLAN laufen. Sensor und Webinterface sind dort noch ungeprüft.

**Aufbauen:** Sensor BME680 an 3,3 V, GND, SDA an GPIO 21 und SCL an GPIO 22. Dann auf der Seite **Flashen** (Kapitel 17) das Modul **Büro-Basis** wählen. Beim Flashen wird überschrieben, was vorher auf dem Board war. Danach wie oben [mit dem Handy einrichten](#einrichten-mit-dem-handy), nur im WLAN des Büros. Die Adresse ist <http://tafflyns-buero.local>. In einem Firmen-WLAN mit eigenem Benutzernamen je Person kann sie sich nicht anmelden.

**Messwerte** stehen unter **Module**, **Büro**:

| Anzeige | Bedeutung |
|---|---|
| Temperatur, Luftfeuchte, Luftdruck, Taupunkt | gemessen am Sensor. Zeigt er zu viel an, weil das Board ihn wärmt, stelle **Temperatur-Korrektur** ein. Mit **Höhe über dem Meer** passt der Luftdruck zum Wetterbericht |
| Tendenz, Verglichen mit frischer Luft | wie gut die Luft gegenüber der besten der letzten Tage ist. Das ist **kein CO₂-Wert**. Der erste Tag dient dem Einmessen, lüfte dabei einmal kräftig. Nach einem Umzug: **Luft neu einmessen** |
| Lädt gerade | jedes Tafflyn in Funkreichweite, das lädt, auch wenn es nicht in der Schale liegt |

<img src="bilder/buero/buero-basis-handy.png" width="260" alt="Büro-Basis am Handy">

**LED:** gleiche Rhythmen wie in Kapitel 17, aber nur eine Farbe.

**An der Heim-Basis anmelden** ist freiwillig und geht nur, wenn beide im selben WLAN sind: Bei der Büro-Basis **An Heim-Basis anmelden** drücken, bei der Heim-Basis **Modul hinzufügen**. Steht bei beiden dieselbe Prüfzahl, bestätigen. Danach siehst du die Messwerte auch dort.

**Sensor nicht gefunden?** Unter **Anschluss** steht, was die Basis sieht. Prüfe 3,3 V, GND und ob SDA und SCL vertauscht sind. Neu starten musst du nicht, sie sucht weiter.

### Wenn etwas nicht klappt

| Problem | Lösung |
|---|---|
| LED blinkt langsam rot (1 s an, 1 s aus) | Der Funk startet nicht, meist fehlt Strom: anderes USB-Kabel nehmen, direkt am PC oder an einem Netzteil statt an einem Hub anschließen |
| Passwort vergessen | BOOT 5 Sekunden halten und neu einrichten, oder per USB in der App ein neues setzen |
| „Das Tafflyn meldet sich nicht“ | Ist es an und in der Nähe der Basis? Kurz auf sein Display tippen, dann **Noch einmal** drücken |
| „Zu viele Versuche“ | nach fünf falschen Passwörtern kurz warten, die Seite nennt die Sekunden |
| Tafflyns verschwinden nach dem Einrichten | Die Basis funkt jetzt auf dem Kanal des Routers. Tafflyns suchen sie dort von selbst, das kann etwas dauern |
| Seite meldet „nicht erreichbar“ | Strom und WLAN der Basis prüfen; sie verbindet sich von selbst wieder |

## 19. Namen und Stimmen

Dein Tafflyn lernt, wie du heißt, spricht deinen Namen aus und erkennt dich an der Stimme.

<img src="bilder/firmware/vorstellen.png" width="260" align="right">

### Dich vorstellen

- **Rundes Gerät:** Menü → **Lernen** → unten **Menschen** → **Vorstellen**. Buchstaben am Rad drehen, in der Mitte antippen, dann **fertig**.
- **T-Embed und CYD:** Menü → **Menschen** → **Neuen Menschen vorstellen**. Buchstaben mit dem Drehrad und OK wählen oder antippen.
- **Companion-App:** Seite **Menschen**, Namen eintippen, **Vorstellen**.

Danach sagst du **dreimal deinen Namen** mit kurzer Pause dazwischen und erzählst **zweimal einen ganzen Satz**. Die Punkte zeigen, wie weit ihr seid.

Hast du beim Namen-Finden **Papa** oder **Mama** gewählt, nennt es dich so, bis du dich vorstellst.

<br clear="right">

### Aussprechen üben

<img src="bilder/firmware/menschen.png" width="260" align="right">

Am Anfang klingt „Daniel“ wie „Dada“. Tippe auf **sagen** und lob es gleich danach (**Gut gesagt!**, am runden Gerät tippst du das Tafflyn an). Der Balken zeigt, wie gut der Name sitzt. Babys schaffen noch keine schweren Laute, ältere Tafflyns können deutlicher sprechen.

Hört es eine Stimme öfter, die es nicht kennt, steht sie als **„Wer ist das?“** in der Liste. Gib ihr dort einen Namen. Fragt es „Oma?“, heißt Lob ja und Schimpfen nein.

<br clear="right">

![Seite Menschen in der Companion-App](bilder/app/menschen.png)

### Gut zu wissen

- Erkennen klappt nach ein paar Sätzen besser als nach einem Wort. In unseren Messungen am PC mit Hall und Rauschen erkannte es nach drei kurzen Wörtern etwa 6 von 10 Mal, wer spricht. Sonst ist es sich meist nicht sicher und nennt lieber keinen Namen. Ähnliche Stimmen in der Familie verwechselt es öfter.
- Papa oder Mama erkennt es an der Stimme, wenn du dich vorstellst oder beim Anfassen dreimal mit ihm sprichst.
- Als Schloss oder Alarm taugt die Stimme nicht.
- Das CYD hat kein Mikrofon. Dort lernt das Tafflyn Namen und Aussprache, aber keine Stimmen.
- Es werden keine Aufnahmen gespeichert, nur Merkmale der Stimme. Sie bleiben auf dem Gerät und gehen nicht an andere Tafflyns. In einer Sicherung des Spielstands sind sie enthalten.
- **Stimme vergessen** (T-Embed, CYD, App) und **Mensch vergessen** löschen wirklich. **Zuhören** schaltest du in den Einstellungen aus.
- Auf dem T-Embed laufen Mikrofon und Lautsprecher. Wie gut es dort Stimmen erkennt, ist noch nicht geprüft, das Waveshare ist noch gar nicht getestet.

## 20. Umziehen mit dem Handy

<img src="bilder/handy/zuhause.png" width="250" align="right">

Mit der Android-App **„Tafflyn unterwegs“** nimmst du dein Tafflyn mit: Es zieht vom Gerät aufs Handy, lebt dort weiter und zieht im Büro, im Auto oder zu Hause wieder in ein Gerät ein. Mit umziehen **Aussehen, Namen, Erinnerungen, Wörter, Tricks, Freunde und die Stimmen**, die es kennt.

- Es zieht um und wird **nicht kopiert**. Ein Tafflyn wohnt immer nur an einem Ort.
- Reißt die Verbindung mittendrin ab, geht es nicht verloren.
- Das geht mit jedem Mainmodul (Waveshare, T-Embed, CYD), **ohne Basis und ohne Internet**.
- Aufs Handy passen bis zu zwölf Tafflyns, in ein Gerät immer eins.

> **Ehrlicher Stand:** Umzug und App sind am PC gegen dieselbe Umzugs-Software geprüft, die in den Geräten steckt. Zwischen einem echten Handy und einem echten Gerät ist noch kein Tafflyn umgezogen. Mach vorher eine Sicherung des Spielstands (Companion-App → Flashen).

<br clear="right">

### App installieren

1. Lade auf dem Handy im neuesten [Release](https://github.com/dhartmann1979/Tafflyns/releases) die Datei **`Tafflyn-unterwegs-v….apk`** und öffne sie. Du brauchst Android 10 oder neuer.
2. Android fragt einmal, ob dein Browser Apps installieren darf. Erlaube es und tippe auf **Installieren**.
3. Auf dem Gerät muss eine Firmware **neuer als 0.7.0** laufen, ältere kennen den Umzug nicht.

### Vom Gerät aufs Handy

![Am runden Gerät: Umziehen, Code, Abschied, leeres Zuhause](bilder/handy/geraet_rund.png)
![Dasselbe am T-Embed](bilder/handy/geraet_t_embed.png)

1. Öffne am Gerät **Pflegen → Umziehen** und wähle **Koffer packen**. Es zeigt einen QR-Code.
2. Tippe in der App auf **Tafflyn abholen** (oder **Umziehen**, wenn dort schon eins wohnt) und halte die Kamera auf den Code. Geht die Kamera nicht, tippe den Code ab.
3. Android fragt, ob die App das WLAN **„Tafflyn-…“** benutzen darf. Tippe auf **Verbinden**.
4. Tippe auf **… aufs Handy holen**. Nach ein paar Sekunden ist es da, das Gerät startet neu und ist leer.

![Vom Gerät aufs Handy](bilder/handy/holen.png)

### Vom Handy in ein Gerät

Das Gerät muss frei sein. Wohnt dort noch ein Tafflyn, hol es zuerst aufs Handy.

1. Öffne am leeren Gerät **Einziehen lassen**. Bei einem ganz neuen Gerät steht das in der Ei-Auswahl an letzter Stelle.
2. Wähle in der App oben das Tafflyn, das umziehen soll, und tippe auf **Umziehen**. Scanne den Code.
3. Tippe auf **… dort einziehen lassen**.

![Vom Handy in ein Gerät](bilder/handy/bringen.png)

In einem leeren Gerät kannst du statt dessen auch ein neues Ei aussuchen.

### Leben auf dem Handy

Das runde Bild bedienst du wie das Gerät: streicheln, lang drücken oder vom Rand zur Mitte wischen fürs Menü. Darunter schaltest du **Ton** und **Zuhören** ein und aus. Zuhören geht nur, solange die App offen ist.

Bei geschlossener App vergeht die Zeit weiter. Hat jemand Hunger, ist krank oder vermisst dich, meldet sich das Handy, nachts nicht. Andere Tafflyns treffen kann es vom Handy aus nicht, denn Handys verstehen den Tafflyn-Funk nicht.

### Updates der App

Die App sieht täglich nach, lädt neue Versionen im WLAN, prüft sie und übergibt sie Android. Beim ersten Mal musst du die Installation bestätigen, danach geht es ab Android 12 meist ohne Nachfrage.

Ein GitHub-Konto brauchst du dafür nicht. Hattest du bis 0.8.0 einen Lese-Schlüssel hinterlegt, löscht die App ihn.

<img src="bilder/handy/updates.png" width="260">

> **Ab 2027** verlangt Android auch für Apps außerhalb des Play Stores einen bestätigten Entwickler. Ohne Bestätigung musst du Installationen auf dem Handy einmalig in einem erweiterten Ablauf mit einem Tag Wartezeit freigeben ([Google dazu](https://developer.android.com/developer-verification/guides/faq)).

### Wenn etwas nicht klappt

| Problem | Lösung |
|---|---|
| „Ich finde das WLAN des Geräts nicht“ | Ist der Code am Gerät noch zu sehen? Er gilt fünf Minuten und nur einmal. WLAN am Handy einschalten, neu scannen |
| „Das neue Zuhause braucht erst ein Update“ | Dort läuft eine ältere Version als im alten Zuhause. Erst aktualisieren, sonst ginge Gelerntes verloren |
| Der Koffer wartet noch | Der Umzug riss kurz vor dem Ende ab. Verbinde dieselben beiden noch einmal, dann klärt es sich von selbst |
| Das alte Gerät ist kaputt, der Koffer wartet | **Trotzdem auspacken**. Nur dann, denn lebt es dort noch, gibt es es danach doppelt |
| Handy wechseln | Erst in ein Gerät umziehen, dann aufs neue Handy. Android-Backups enthalten die Tafflyns absichtlich nicht. **Löschst du die App, sind ihre Bewohner weg** |
