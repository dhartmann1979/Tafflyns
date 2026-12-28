# Website der Tafflyns auf dem eigenen Server

Ein Befehl holt die Seite von GitHub, fragt nach den Angaben fürs Impressum und richtet Webserver und Verschlüsselung ein.

## Vorher

1. Beim Domain-Anbieter `www.tafkardarso.de` und `tafkardarso.de` auf den Server zeigen lassen: A-Eintrag für IPv4 und, falls vorhanden, AAAA-Eintrag für IPv6.
2. In der Firewall Port 80 und 443 öffnen. Port 80 bleibt offen, darüber erneuert sich das Zertifikat.

Fehlt einer der beiden Schritte noch, richtet der Installer die Seite ohne Verschlüsselung ein und nennt die nötigen Einträge.

## Einrichten

Auf dem Server anmelden und starten:

```
curl -fsSL https://raw.githubusercontent.com/dhartmann1979/Tafflyns/main/website/installieren.sh | sudo bash
```

Der Installer

- nutzt nginx oder Apache, je nachdem, was schon läuft, und installiert nginx, wenn noch nichts da ist,
- ändert vorhandene Seiten nicht und hört auf, wenn eine andere Seite die Adresse schon benutzt,
- fragt Name, Anschrift, Kontakt, privat oder gewerblich und den Anbieter des Servers ab. Das steht danach im Impressum und in der Datenschutzerklärung und sonst nur in `/etc/tafflyns-website/angaben.conf`,
- zeigt, was er tun wird, und fragt noch einmal, bevor er etwas einrichtet,
- holt das Zertifikat von Let's Encrypt. certbot erneuert es von selbst, auch bei den kürzeren Laufzeiten ab 2027.

Gedacht für Debian und Ubuntu. Läuft ein Panel wie Plesk, ein anderer Webserver oder ein Webserver im Container, legt `… | sudo bash -s -- --nur-dateien` nur die Seite ab.

## Danach

| Befehl | Wirkung |
|---|---|
| `sudo tafflyns-website aktualisieren` | neueste Fassung holen, die Angaben bleiben |
| `sudo tafflyns-website angaben` | Impressum und Datenschutz ändern |
| `sudo tafflyns-website zertifikat` | Let's Encrypt noch einmal versuchen, zum Beispiel nach einer DNS-Änderung |
| `sudo tafflyns-website zurueck` | zur vorigen Fassung wechseln |
| `sudo tafflyns-website status` | zeigen, was läuft |
| `sudo tafflyns-website galaxie an` | die Galaxiekarte einschalten, siehe unten |
| `sudo tafflyns-website entfernen` | alles wieder löschen, Webserver und certbot bleiben |

## Was gespeichert wird

Aufrufe werden nicht protokolliert. Fehler stehen mit IP-Adresse in `/var/log/tafflyns-website/error.log` und werden nach spätestens 7 Tagen gelöscht. Genau das sagt auch die Datenschutzerklärung. Wer das ändert, muss den Text anpassen.

## Galaxiekarte

Auf der Karte leuchtet für jede Basis, deren Besitzer das in TafflynOS einschaltet, ein Stern. Sie ist nach dem Einrichten aus.

| Befehl | Wirkung |
|---|---|
| `sudo tafflyns-website galaxie an` | Seite, Dienst und den Abschnitt in der Datenschutzerklärung einschalten |
| `sudo tafflyns-website galaxie stand` | zeigen, wie viele Sterne es je Gegend gibt |
| `sudo tafflyns-website galaxie sperren NAME` | einen Stern löschen und für ein Jahr aussperren |
| `sudo tafflyns-website galaxie aus` | alles abschalten und **alle Sterne löschen** |

Der Dienst ist ein kleines Programm in Python (`dienst/galaxie.py`). Er läuft unter einem eigenen Benutzer ohne Rechte am übrigen Server, hört nur auf dem Server selbst und wird allein über den Webserver erreicht. Ein weiterer Port wird nicht geöffnet. Die Sterne liegen in `/var/lib/tafflyns-galaxie`. Gespeichert wird genau das, was in der Datenschutzerklärung unter „Galaxiekarte“ steht. Wer daran etwas ändert, muss den Text anpassen.

## Sicherheit

Die Seite besteht nur aus fertigen Dateien. Ohne Galaxiekarte gibt es keine Anmeldung, keine Datenbank und kein Programm, das Eingaben von außen verarbeitet. Der Installer setzt aktuelle Verschlüsselung (TLS 1.2 und 1.3) und strenge Regeln für den Browser. Das solltest du selbst tun:

- **GitHub-Konto** mit Zwei-Faktor-Anmeldung schützen. Wer dort schreiben darf, bestimmt, was beim nächsten Aktualisieren auf den Server kommt.
- **Server** nur mit SSH-Schlüssel statt Passwort erreichbar machen und Sicherheitsupdates automatisch einspielen: `sudo apt install unattended-upgrades`.
- **DNS:** Ein CAA-Eintrag `0 issue "letsencrypt.org"` sorgt dafür, dass nur Let's Encrypt Zertifikate für deine Domain ausstellt.

## Platz für den Roaming-Server

Für die geplanten Spiele ist `/roaming/v1` vorgesehen. Die Einstellung liegt als `roaming.conf.vorlage` in `/etc/tafflyns-website/nginx.d` und `apache.d` bereit und ist aus. Es läuft kein Dienst, und es ist kein weiterer Port offen.

## Rechte

Es gelten die [Nutzungsbedingungen](../LICENSE). Fremde Bestandteile: `seite/rechte.html`.
