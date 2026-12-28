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
| `sudo tafflyns-website entfernen` | alles wieder löschen, Webserver und certbot bleiben |

## Was gespeichert wird

Aufrufe werden nicht protokolliert. Fehler stehen mit IP-Adresse in `/var/log/tafflyns-website/error.log` und werden nach spätestens 7 Tagen gelöscht. Genau das sagt auch die Datenschutzerklärung. Wer das ändert, muss den Text anpassen.

## Platz für den Roaming-Server

Für die geplanten Spiele ist `/roaming/v1` vorgesehen. Die Einstellung liegt als `roaming.conf.vorlage` in `/etc/tafflyns-website/nginx.d` und `apache.d` bereit und ist aus. Es läuft kein Dienst, und es ist kein weiterer Port offen.

## Rechte

Es gelten die [Nutzungsbedingungen](../LICENSE). Fremde Bestandteile: `seite/rechte.html`.
