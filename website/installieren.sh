#!/usr/bin/env bash
# Richtet die Website der Tafflyns auf einem Server mit Debian oder Ubuntu ein.
#   curl -fsSL https://raw.githubusercontent.com/dhartmann1979/Tafflyns/main/website/installieren.sh | sudo bash
# Danach gibt es den Befehl "tafflyns-website", siehe hilfe(). Vorhandene Seiten und ihre Einstellungen bleiben unberührt.
# Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Alle Rechte vorbehalten.
set -euo pipefail
umask 022
export LC_ALL=C.UTF-8 PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin

REPO=dhartmann1979/Tafflyns
NAME=tafflyns-website
ORT=/var/www/tafflyns-website      # versionen/<Nummer>, aktuell -> versionen/<Nummer>, acme
EINST=/etc/tafflyns-website        # angaben.conf (nur root), nginx.d und apache.d für eigene Ergänzungen
LOGS=/var/log/tafflyns-website
BEFEHL=/usr/local/sbin/tafflyns-website
CERT=/etc/letsencrypt/live/tafflyns-website
TAGE=7                             # so lange bleiben Fehlereinträge, steht auch in der Datenschutzerklärung
GAL=tafflyns-galaxie               # Dienst und Benutzer der Galaxiekarte, ab Werk aus
GAL_DIENST=/usr/local/lib/tafflyns-galaxie.py
FELDER="DOMAIN NEBEN ART VORNAME_NAME STRASSE ORT_PLZ EMAIL TELEFON FIRMA UST WIRTSCHAFT REGISTER HOSTER GALAXIE"

sag() { printf '%s\n' "$*"; }
titel() { printf '\n\033[1m%s\033[0m\n' "$*"; }
ende() { printf '\nAbbruch: %s\n' "$*" >&2; exit 1; }

hilfe() {
  cat <<TEXT
tafflyns-website einrichten     alles einrichten (oder nach einem Abbruch weitermachen)
tafflyns-website aktualisieren  neueste Fassung von GitHub holen
tafflyns-website angaben        Angaben für Impressum und Datenschutz ändern
tafflyns-website zertifikat     Let's Encrypt noch einmal versuchen, zum Beispiel nach einer DNS-Änderung
tafflyns-website zurueck        zur vorigen Fassung der Seite wechseln
tafflyns-website status         zeigen, was läuft
tafflyns-website galaxie an     Galaxiekarte einschalten, ab Werk ist sie aus
tafflyns-website galaxie aus    Galaxiekarte ausschalten und alle Sterne löschen
tafflyns-website galaxie stand  zeigen, wie viele Sterne es gibt
tafflyns-website galaxie sperren NAME   einen Stern herunternehmen und nicht wieder zulassen
tafflyns-website entfernen      Website wieder vom Server nehmen
Beim Einrichten möglich: --nur-dateien   nur die Seite ablegen, den Webserver nicht anfassen
TEXT
}

# ---- Fragen. Der Installer kommt oft aus einer Pipe, darum liest er vom Terminal
terminal() { { : </dev/tty; } 2>/dev/null || ende "Kein Terminal da, ich kann nichts fragen. Melde dich mit ssh an und starte den Befehl dort."; }
frage() {   # frage VARIABLE "Text" [pflicht]
  local alt=${!1:-} neu
  while :; do
    if [ -n "$alt" ]; then printf '%s [%s]: ' "$2" "$alt" >/dev/tty; else printf '%s: ' "$2" >/dev/tty; fi
    IFS= read -r neu </dev/tty || ende "Eingabe beendet."
    neu=$(printf '%s' "$neu" | tr -d '\000-\037' | sed 's/^ *//;s/ *$//')
    [ "$neu" != - ] || { neu=; alt=; }
    neu=${neu:-$alt}
    if [ -n "$neu" ] || [ -z "${3:-}" ]; then printf -v "$1" '%s' "$neu"; return; fi
    sag "Diese Angabe ist nötig." >/dev/tty
  done
}
ja() { local a; printf '%s [j/N]: ' "$1" >/dev/tty; IFS= read -r a </dev/tty || return 1; [[ "$a" =~ ^[jJyY] ]]; }

# ---- Angaben
gut_domain() { [[ "$1" =~ ^([a-z0-9]([a-z0-9-]{0,61}[a-z0-9])?\.)+[a-z]{2,63}$ ]]; }
laden() {
  local f k w
  for f in $FELDER; do printf -v "$f" ''; done
  if [ -f "$EINST/angaben.conf" ]; then
    while IFS='=' read -r k w; do if [[ " $FELDER " == *" $k "* ]]; then printf -v "$k" '%s' "$w"; fi; done < "$EINST/angaben.conf"
  fi
}
speichern() {
  local f neu
  install -d -m 755 "$EINST" "$EINST/nginx.d" "$EINST/apache.d"
  neu=$(mktemp "$EINST/.angaben.XXXXXX")
  for f in $FELDER; do printf '%s=%s\n' "$f" "${!f}"; done > "$neu"
  chmod 600 "$neu"; mv -f "$neu" "$EINST/angaben.conf"
}
fragen_adresse() {
  titel "Adresse der Website"
  DOMAIN=${DOMAIN:-www.tafkardarso.de}
  while :; do frage DOMAIN "Adresse" pflicht; DOMAIN=${DOMAIN,,}; gut_domain "$DOMAIN" && break; sag "Bitte nur die Adresse, zum Beispiel www.tafkardarso.de"; DOMAIN=; done
  NEBEN=; [[ "$DOMAIN" != www.* ]] || NEBEN=${DOMAIN#www.}
  [ -z "$NEBEN" ] || sag "$NEBEN leitet dann auf $DOMAIN weiter."
}
fragen_person() {
  titel "Angaben für Impressum und Datenschutz"
  sag "Sie bleiben auf diesem Server und stehen danach öffentlich auf der Website."
  sag "Leer lassen, was nicht zutrifft. Ein Minuszeichen löscht einen alten Wert."
  while :; do frage ART "Betreibst du die Seite privat oder gewerblich? (p/g)" pflicht
    case "$ART" in [pP]*) ART=privat; break;; [gG]*) ART=gewerblich; break;; *) ART=;; esac; done
  if [ "$ART" = gewerblich ]; then frage FIRMA "Firma mit Rechtsform, falls vorhanden"; else FIRMA=; UST=; WIRTSCHAFT=; REGISTER=; fi
  frage VORNAME_NAME "Vor- und Nachname" pflicht
  frage STRASSE "Straße und Hausnummer (kein Postfach)" pflicht
  frage ORT_PLZ "Postleitzahl und Ort" pflicht
  while :; do frage EMAIL "E-Mail-Adresse" pflicht; [[ "$EMAIL" =~ ^[A-Za-z0-9._%+-]+@[^[:space:]@\<\>\&]+\.[^[:space:]@\<\>\&]+$ ]] && break; sag "Das sieht nicht nach einer E-Mail-Adresse aus."; EMAIL=; done
  sag "Verlangt wird neben der E-Mail ein zweiter schneller Weg. Üblich ist die Telefonnummer."
  frage TELEFON "Telefonnummer"
  if [ "$ART" = gewerblich ]; then
    frage UST "Umsatzsteuer-ID, falls vorhanden"
    frage WIRTSCHAFT "Wirtschafts-ID, falls vorhanden"
    frage REGISTER "Register und Nummer, falls eingetragen"
  fi
  frage HOSTER "Anbieter des Servers mit Sitz, zum Beispiel „Muster Hosting GmbH, Musterstadt“" pflicht
}

# ---- Seite ablegen
html() { local t=$1; t=${t//&/"&amp;"}; t=${t//</"&lt;"}; t=${t//>/"&gt;"}; t=${t//\"/"&quot;"}; printf '%s' "$t"; }
fuellen() {   # fuellen <Vorlagen> <Ziel>
  local v s anb kon ges f w
  anb=; for w in "$FIRMA" "$VORNAME_NAME" "$STRASSE" "$ORT_PLZ"; do [ -z "$w" ] || anb+="${anb:+<br>}$(html "$w")"; done
  kon="E-Mail: <a href=\"mailto:$(html "$EMAIL")\">$(html "$EMAIL")</a>"
  [ -z "$TELEFON" ] || kon+="<br>Telefon: $(html "$TELEFON")"
  ges=
  [ -z "$REGISTER" ] || ges+="<h2>Register</h2><p>$(html "$REGISTER")</p>"
  [ -z "$UST" ] || ges+="<h2>Umsatzsteuer-ID</h2><p>$(html "$UST")</p>"
  [ -z "$WIRTSCHAFT" ] || ges+="<h2>Wirtschafts-ID</h2><p>$(html "$WIRTSCHAFT")</p>"
  [ -n "$GALAXIE" ] || rm -f "$2/galaxie.html"
  for v in "$1"/*.html; do
    v=$(basename "$v" .html); [ -n "$GALAXIE" ] || [ "$v" != galaxie ] || continue
    f=$(mktemp "$2/.$v.XXXXXX")
    s=$(cat "$1/$v.html")
    if [ -z "$GALAXIE" ]; then while [[ $s == *'{{GALAXIE_AN}}'* ]]; do s=${s%%'{{GALAXIE_AN}}'*}${s#*'{{GALAXIE_AUS}}'}; done; fi
    s=${s//'{{GALAXIE_AN}}'/}; s=${s//'{{GALAXIE_AUS}}'/}
    s=${s//'{{STAND}}'/"$(date +%d.%m.%Y)"}; s=${s//'{{TAGE}}'/"$TAGE"}
    s=${s//'{{GESCHAEFT}}'/"$ges"}; s=${s//'{{ANBIETER_SERVER}}'/"$(html "$HOSTER")"}
    s=${s//'{{ANBIETER}}'/"$anb"}; s=${s//'{{KONTAKT}}'/"$kon"}
    printf '%s\n' "$s" > "$f"; chmod 644 "$f"; mv -f "$f" "$2/$v.html"
  done
}
umschalten() { ln -s "$1" "$ORT/.aktuell.neu"; mv -Tf "$ORT/.aktuell.neu" "$ORT/aktuell"; }
ablegen() {   # ablegen <Paketordner>
  local nr neu alt d
  nr=$(cat "$1/VERSION"); [[ "$nr" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || ende "Das Paket hat keine gültige Nummer."
  install -d -m 755 "$ORT" "$ORT/versionen" "$ORT/acme"
  alt=$(readlink "$ORT/aktuell" 2>/dev/null || true)
  neu=$(mktemp -d "$ORT/versionen/.neu.XXXXXX")
  cp -R "$1/seite" "$1/vorlagen" "$1/dienst" "$1/VERSION" "$neu/"
  fuellen "$neu/vorlagen" "$neu/seite"
  # Schon gepackt daneben: Der Webserver muss es nicht bei jedem Aufruf tun, und es wird kleiner. Seiten mit Angaben ändern sich, die nicht
  find "$neu/seite" -type f \( -name '*.wasm' -o -name '*.js' -o -name '*.css' -o -name '*.txt' \) -exec gzip -9nk {} +
  chown -R root:root "$neu"; chmod -R u=rwX,go=rX "$neu"
  rm -rf "/var/www/tafflyns-website/versionen/${nr:?}"
  mv "$neu" "$ORT/versionen/$nr"
  if [ "$alt" != "versionen/$nr" ]; then
    [ -z "$alt" ] || printf '%s\n' "$alt" > "$ORT/vorige"
    umschalten "versionen/$nr"
  fi
  # Nur diese und die vorige Fassung bleiben
  for d in "$ORT"/versionen/*/; do
    d=$(basename "$d")
    case "versionen/$d" in "versionen/$nr"|"$(cat "$ORT/vorige" 2>/dev/null)") ;; *) rm -rf "/var/www/tafflyns-website/versionen/${d:?}";; esac
  done
  install -m 755 "$1/installieren.sh" "$BEFEHL.neu"; mv -f "$BEFEHL.neu" "$BEFEHL"
  sag "Fassung $nr liegt in $ORT/aktuell/seite"
}

# ---- Paket von GitHub
holen() {   # legt das geprüfte Paket ab und setzt PAKET
  local nr url
  command -v curl >/dev/null && command -v tar >/dev/null || ende "curl und tar werden gebraucht: apt install curl tar"
  TMP=$(mktemp -d); trap 'rm -rf "${TMP:?}"' EXIT
  curl -fsSL --retry 3 --max-time 60 "https://api.github.com/repos/$REPO/git/matching-refs/tags/website-v" -o "$TMP/tags" || ende "GitHub ist gerade nicht erreichbar."
  nr=$(grep -oE 'refs/tags/website-v[0-9]+\.[0-9]+\.[0-9]+"' "$TMP/tags" | grep -oE '[0-9]+\.[0-9]+\.[0-9]+' | sort -V | tail -n 1) || true
  [ -n "$nr" ] || ende "Kein Paket auf GitHub gefunden."
  url=https://github.com/$REPO/releases/download/website-v$nr
  sag "Hole Fassung $nr von GitHub"
  curl -fsSL --retry 3 --max-time 300 "$url/tafflyns-website-$nr.tar.gz" -o "$TMP/tafflyns-website-$nr.tar.gz" || ende "Das Paket ließ sich nicht laden. Vielleicht wird es gerade erst veröffentlicht, versuch es in ein paar Minuten noch einmal."
  curl -fsSL --retry 3 --max-time 60 "$url/SHA256SUMS.txt" -o "$TMP/SHA256SUMS.txt" || ende "Die Prüfsumme ließ sich nicht laden."
  (cd "$TMP" && grep -F " tafflyns-website-$nr.tar.gz" SHA256SUMS.txt | sha256sum -c --quiet -) || ende "Die Prüfsumme stimmt nicht, das Paket wird nicht benutzt."
  tar -xzf "$TMP/tafflyns-website-$nr.tar.gz" -C "$TMP" --no-same-owner
  PAKET=$TMP/tafflyns-website-$nr
  [ -f "$PAKET/seite/index.html" ] && [ -f "$PAKET/installieren.sh" ] && [ "$(cat "$PAKET/VERSION")" = "$nr" ] || ende "Das Paket ist unvollständig."
}

# ---- Webserver
WS=
apt_holen() {
  command -v apt-get >/dev/null || ende "Bitte zuerst von Hand installieren: $*"
  sag "Installiere: $*"
  DEBIAN_FRONTEND=noninteractive apt-get update -qq || true
  DEBIAN_FRONTEND=noninteractive apt-get install -y -qq "$@" >/dev/null || ende "apt konnte $* nicht installieren."
}
finde_webserver() {   # setzt WS auf nginx, apache oder leer
  local wer
  [ ! -d /usr/local/psa ] && [ ! -d /usr/local/cpanel ] && [ ! -d /usr/local/ispconfig ] || ende "Hier verwaltet ein Panel (Plesk, cPanel oder ISPConfig) den Webserver, da greife ich nicht ein. Lege die Adresse samt Let's Encrypt im Panel an und starte mit: einrichten --nur-dateien"
  command -v ss >/dev/null || apt_holen iproute2
  wer=$(ss -Hltnp '( sport = :80 or sport = :443 )' | grep -oE '\(\("[^"]+"' | tr -d '("' | sort -u | tr '\n' ' ') || true
  case "$wer" in
    "") if command -v nginx >/dev/null && [ -d /etc/nginx ]; then WS=nginx; elif command -v apache2ctl >/dev/null; then WS=apache; fi;;
    "nginx ") WS=nginx;;
    "apache2 ") WS=apache;;
    *) ende "Auf Port 80 oder 443 läuft schon: ${wer}. Damit kenne ich mich nicht aus und ändere nichts. Starte mit: einrichten --nur-dateien";;
  esac
  [ "$WS" != nginx ] || [ -d /etc/nginx ] || ende "nginx läuft, aber nicht aus /etc/nginx, vermutlich in einem Container. Starte mit: einrichten --nur-dateien"
  [ "$WS" != apache ] || [ -d /etc/apache2/sites-available ] || ende "Apache läuft, aber nicht aus /etc/apache2, vermutlich in einem Container. Starte mit: einrichten --nur-dateien"
}
# Die Datei heißt zz-…, damit sie als letzte gelesen wird: Sonst würde diese Seite für alle Adressen einspringen, die sonst
# niemand bedient, und das war vorher eine andere.
ziel_datei() {
  if [ "$WS" = apache ]; then echo /etc/apache2/sites-available/zz-$NAME.conf
  elif grep -qE '^[^#]*include[[:space:]]+[^;]*sites-enabled' /etc/nginx/nginx.conf; then echo /etc/nginx/sites-enabled/zz-$NAME.conf
  else echo /etc/nginx/conf.d/zz-$NAME.conf; fi
}
belegt() {   # belegt <Adresse>: nennt die Dateien anderer aktiver Seiten, die diese Adresse schon bedienen
  if [ "$WS" = apache ]; then
    apache2ctl -t -D DUMP_VHOSTS 2>/dev/null | awk -v d="$1" -v eigen="/zz-$NAME.conf:" '
      match($0, /\([^()]*:[0-9]+\)/) { datei = substr($0, RSTART + 1, RLENGTH - 2) }
      { for (i = 1; i <= NF; i++) if (tolower($i) == d && index(datei, eigen) == 0) print "  " datei }' | sort -u
  else
    nginx -T 2>/dev/null | awk -v d="$1" -v eigen="/zz-$NAME.conf:" '
      /^# configuration file / { datei = $4; next }
      { sub(/#.*/, ""); gsub(/[;{}]/, " & ")
        for (i = 1; i <= NF; i++) {
          if ($i == "server_name") an = 1; else if ($i == ";") an = 0
          else if (an && (tolower($i) == d || $i ~ /^\*?\./ && index("." d, substr($i, index($i, "."))) > 0) && index(datei, eigen) == 0) { sub(/:$/, "", datei); print "  " datei }
        } }' | sort -u
  fi
}
pruefen_ws() { if [ "$WS" = apache ]; then apache2ctl configtest; else nginx -t; fi; }
laden_ws() {
  local dienst=nginx; [ "$WS" != apache ] || dienst=apache2
  if [ -d /run/systemd/system ]; then systemctl reload-or-restart "$dienst"
  elif [ "$WS" = apache ]; then apache2ctl graceful
  elif [ -s /run/nginx.pid ]; then nginx -s reload; else nginx; fi
}

CSP="default-src 'none'; script-src 'self' 'wasm-unsafe-eval'; style-src 'self'; img-src 'self' data: blob:; media-src 'self'; font-src 'self'; connect-src 'self'; base-uri 'none'; form-action 'none'; frame-ancestors 'none'; require-trusted-types-for 'script'"
RECHTE="camera=(), microphone=(), geolocation=(), payment=(), usb=()"
# Nur Verfahren mit Vorwärtsgeheimnis und AEAD, wie „Intermediate“ von Mozilla. TLS 1.3 bringt seine eigenen mit
CHIFFREN=ECDHE-ECDSA-AES128-GCM-SHA256:ECDHE-RSA-AES128-GCM-SHA256:ECDHE-ECDSA-AES256-GCM-SHA384:ECDHE-RSA-AES256-GCM-SHA384:ECDHE-ECDSA-CHACHA20-POLY1305:ECDHE-RSA-CHACHA20-POLY1305
nginx_tls() {   # nginx_tls <Adresse> <mit IPv6> <mit HTTP/2>
  sag "server {"; sag "    listen 443 ssl;"
  [ -z "$2" ] || sag "    listen [::]:443 ssl;"
  [ -z "$3" ] || sag "    http2 on;"
  cat <<TEXT
    server_name $1;
    ssl_certificate $CERT/fullchain.pem;
    ssl_certificate_key $CERT/privkey.pem;
    ssl_protocols TLSv1.2 TLSv1.3;
    ssl_ciphers $CHIFFREN;
    ssl_session_tickets off;
    server_tokens off;
    add_header Strict-Transport-Security "max-age=2592000" always;
    access_log off;
    error_log $LOGS/error.log error;
TEXT
}
nginx_seite() {
  local GEPACKT="    # gzip_static fehlt in diesem nginx"
  [[ "$(nginx -V 2>&1)" != *http_gzip_static_module* ]] || GEPACKT="    gzip_static on;"
  cat <<TEXT
    root $ORT/aktuell/seite;
    client_max_body_size 1k;
    log_not_found off;   # sonst könnte jeder mit erfundenen Adressen die Platte füllen
    charset utf-8;
    gzip on;
    gzip_vary on;
    gzip_comp_level 6;
$GEPACKT
    gzip_types text/css text/plain application/javascript text/javascript application/wasm;
    add_header Content-Security-Policy "$CSP" always;
    add_header X-Content-Type-Options nosniff always;
    add_header Referrer-Policy no-referrer always;
    add_header Permissions-Policy "$RECHTE" always;
    add_header Cross-Origin-Opener-Policy same-origin always;
    add_header Cross-Origin-Resource-Policy same-origin always;
    location = / { try_files /index.html =404; expires 10m; }
    location ~ /\$ { return 404; }
    location / { try_files \$uri \$uri.html =404; expires 10m; }
    location ~ \.wasm\$ { types { } default_type application/wasm; expires 10m; }
    location ~ /\. { return 404; }
TEXT
  [ -z "$GALAXIE" ] || [ -z "${1:-}" ] || cat <<TEXT
    location = /galaxie.json { alias $ORT/galaxie/galaxie.json; disable_symlinks on from=$ORT/galaxie; expires 10m; }
    location = /galaxie/v1 {
        # Nur Basen, keine Browser: Die schicken immer „Origin“ mit
        if (\$http_origin) { return 403; }
        if (\$request_method != POST) { return 405; }
        limit_req zone=tafflyns_galaxie burst=10 nodelay;
        limit_req_status 429;
        limit_req_log_level info;
        proxy_pass http://127.0.0.1:8438;
        proxy_set_header Host \$host;
        proxy_set_header X-Forwarded-For \$remote_addr;
        proxy_connect_timeout 5s;
        proxy_read_timeout 15s;
    }
TEXT
}
nginx_datei() {
  local v6= h2= namen=$DOMAIN
  [ ! -e /proc/net/if_inet6 ] || v6=1
  [ -z "$NEBEN" ] || namen+=" $NEBEN"
  # http2 nur, wo es je Seite gilt (ab nginx 1.25.1): Früher galt es für alle Seiten am selben Port
  [ "$(printf '%s\n' 1.25.1 "$(nginx -v 2>&1 | grep -oE '[0-9]+\.[0-9]+\.[0-9]+' | head -n 1)" | sort -V | head -n 1)" != 1.25.1 ] || h2=1
  sag "# Von tafflyns-website geschrieben, wird beim nächsten Aufruf überschrieben. Eigenes gehört nach $EINST/nginx.d/*.conf"
  sag "# Grenzen für den Roaming-Server, ohne dessen Einstellung ohne Wirkung"
  sag 'limit_req_zone $binary_remote_addr zone=tafflyns_roaming_neu:1m rate=6r/m;'
  sag 'limit_conn_zone $binary_remote_addr zone=tafflyns_roaming_offen:1m;'
  [ -z "$GALAXIE" ] || sag 'limit_req_zone $binary_remote_addr zone=tafflyns_galaxie:1m rate=10r/m;'
  sag "server {"; sag "    listen 80;"
  [ -z "$v6" ] || sag "    listen [::]:80;"
  cat <<TEXT
    server_name $namen;
    server_tokens off;
    access_log off;
    error_log $LOGS/error.log error;
    location ^~ /.well-known/acme-challenge/ { root $ORT/acme; default_type text/plain; }
TEXT
  if ! im_zertifikat "$DOMAIN"; then nginx_seite; sag "}"; return; fi
  sag "    location / { return 301 https://$DOMAIN\$request_uri; }"; sag "}"
  if im_zertifikat "$NEBEN"; then nginx_tls "$NEBEN" "$v6" "$h2"; sag "    return 301 https://$DOMAIN\$request_uri;"; sag "}"; fi
  nginx_tls "$DOMAIN" "$v6" "$h2"
  nginx_seite mit
  sag "    # Platz für den Roaming-Server: $EINST/nginx.d/roaming.conf.vorlage"
  sag "    include $EINST/nginx.d/*.conf;"; sag "}"
}

apache_tls() {
  cat <<TEXT
<VirtualHost *:443>
    ServerName $1
    CustomLog /dev/null common
    ErrorLog $LOGS/error.log
    SSLEngine on
    SSLProtocol -all +TLSv1.2 +TLSv1.3
    SSLCipherSuite $CHIFFREN
    SSLSessionTickets off
    TraceEnable off
    ServerSignature Off
    Header always set Strict-Transport-Security "max-age=2592000"
    SSLCertificateFile $CERT/fullchain.pem
    SSLCertificateKeyFile $CERT/privkey.pem
TEXT
}
apache_seite() {
  cat <<TEXT
    DocumentRoot $ORT/aktuell/seite
    DirectoryIndex index.html
    LogLevel error core:crit autoindex:crit
    AliasMatch ^/(impressum|datenschutz|rechte${GALAXIE:+|galaxie})\$ $ORT/aktuell/seite/\$1.html
    AddDefaultCharset utf-8
    AddType application/wasm .wasm
    AddType font/woff2 .woff2
    AddType image/webp .webp
    Header always set Content-Security-Policy "$CSP"
    Header always set X-Content-Type-Options nosniff
    Header always set Referrer-Policy no-referrer
    Header always set Permissions-Policy "$RECHTE"
    Header always set Cross-Origin-Opener-Policy same-origin
    Header always set Cross-Origin-Resource-Policy same-origin
    LimitRequestBody 1024
    Header set Cache-Control "max-age=600"
    AddOutputFilterByType DEFLATE text/html text/css text/plain text/javascript application/javascript application/wasm
TEXT
  [ -z "$GALAXIE" ] || [ -z "${1:-}" ] || cat <<TEXT
    Alias /galaxie.json $ORT/galaxie/galaxie.json
    <Directory $ORT/galaxie>
        Options None
    </Directory>
    # Nur Basen, keine Browser: Die schicken immer „Origin“ mit
    <Location "/galaxie/v1">
        Require expr "%{HTTP:Origin} == '' && %{REQUEST_METHOD} == 'POST'"
    </Location>
    ProxyPass "/galaxie/v1" "http://127.0.0.1:8438/galaxie/v1" timeout=15
TEXT
}
apache_datei() {
  cat <<TEXT
# Von tafflyns-website geschrieben, wird beim nächsten Aufruf überschrieben. Eigenes gehört nach $EINST/apache.d/*.conf
<Directory $ORT>
    Options FollowSymLinks
    AllowOverride None
    Require all granted
</Directory>
<VirtualHost *:80>
    ServerName $DOMAIN
${NEBEN:+    ServerAlias $NEBEN}
    CustomLog /dev/null common
    ErrorLog $LOGS/error.log
    TraceEnable off
    ServerSignature Off
    Alias /.well-known/acme-challenge/ $ORT/acme/.well-known/acme-challenge/
TEXT
  if ! im_zertifikat "$DOMAIN"; then apache_seite; sag "</VirtualHost>"; return; fi
  sag "    RedirectMatch 301 ^/(?!\\.well-known/acme-challenge/)(.*)\$ https://$DOMAIN/\$1"; sag "</VirtualHost>"
  if im_zertifikat "$NEBEN"; then apache_tls "$NEBEN"; sag "    Redirect 301 / https://$DOMAIN/"; sag "</VirtualHost>"; fi
  apache_tls "$DOMAIN"
  apache_seite mit
  sag "    # Platz für den Roaming-Server: $EINST/apache.d/roaming.conf.vorlage"
  sag "    IncludeOptional $EINST/apache.d/*.conf"; sag "</VirtualHost>"
}

schreiben() {   # Einstellung des Webservers schreiben. Lehnt er sie ab, kommt die alte zurück
  local z neu alt=
  z=$(ziel_datei)
  install -d -m 750 "$LOGS"; chgrp adm "$LOGS" 2>/dev/null || true
  pruefen_ws >/dev/null 2>&1 || { pruefen_ws || true; ende "Die vorhandene Einstellung von $WS hat schon ohne die neue Seite einen Fehler (siehe oben). Bitte erst den beheben."; }
  [ "$WS" != apache ] || a2enmod -q ssl headers alias deflate mime ${GALAXIE:+proxy proxy_http} >/dev/null
  neu=$(mktemp); "${WS}_datei" > "$neu"
  if [ -f "$z" ]; then alt=$(mktemp); cp "$z" "$alt"; fi
  install -m 644 "$neu" "$z"; rm -f "${neu:?}"
  [ "$WS" != apache ] || a2ensite -q zz-$NAME >/dev/null
  if ! pruefen_ws >/dev/null 2>&1; then
    pruefen_ws || true
    if [ -n "$alt" ]; then cp "$alt" "$z"; else [ "$WS" != apache ] || a2dissite -q zz-$NAME >/dev/null; rm -f "${z:?}"; fi
    ende "$WS nimmt die neue Einstellung nicht an, der alte Stand ist wiederhergestellt."
  fi
  [ -z "$alt" ] || rm -f "${alt:?}"
  laden_ws
}
beiwerk() {   # Löschfrist der Fehlereinträge und der vorbereitete Platz für den Roaming-Server
  cat > /etc/logrotate.d/$NAME <<TEXT
$LOGS/*.log {
    daily
    rotate $((TAGE - 1))
    maxage $((TAGE - 1))
    missingok
    ifempty
    copytruncate
    su root root
}
TEXT
  cat > "$EINST/nginx.d/roaming.conf.vorlage" <<'TEXT'
# Vorbereitet, aber aus: Es gibt noch keinen Roaming-Server. Wenn es ihn gibt, diese Datei in "roaming.conf" umbenennen
# und "tafflyns-website einrichten" starten. Vorher gehört ein Abschnitt dazu in die Datenschutzerklärung.
location = /roaming/v1 {
    # Nur Basen, keine Browser: Die schicken immer „Origin“ mit, fremde Webseiten kommen so nicht an den Dienst
    if ($http_origin) { return 403; }
    if ($http_upgrade !~* ^websocket$) { return 426; }
    limit_req zone=tafflyns_roaming_neu burst=5 nodelay;
    limit_conn tafflyns_roaming_offen 4;
    limit_req_status 429;
    limit_conn_status 429;
    limit_req_log_level info;
    limit_conn_log_level info;
    proxy_pass http://127.0.0.1:8437;
    proxy_http_version 1.1;
    proxy_set_header Upgrade $http_upgrade;
    proxy_set_header Connection "upgrade";
    proxy_set_header Host $host;
    proxy_read_timeout 120s;
}
TEXT
  cat > "$EINST/apache.d/roaming.conf.vorlage" <<'TEXT'
# Vorbereitet, aber aus: Es gibt noch keinen Roaming-Server. Wenn es ihn gibt, "a2enmod proxy proxy_http proxy_wstunnel",
# diese Datei in "roaming.conf" umbenennen und "tafflyns-website einrichten" starten. Vorher gehört ein Abschnitt dazu in die
# Datenschutzerklärung.
# Grenzen je Adresse muss hier der Dienst selbst setzen, Apache kann das nicht.
<Location "/roaming/v1">
    # Nur Basen, keine Browser: Die schicken immer „Origin“ mit, fremde Webseiten kommen so nicht an den Dienst
    Require expr "%{HTTP:Origin} == '' && %{HTTP:Upgrade} =~ /^websocket$/i"
</Location>
ProxyPass "/roaming/v1" "ws://127.0.0.1:8437/roaming/v1" timeout=120
TEXT
}

# ---- Let's Encrypt
im_zertifikat() { [ -n "$1" ] && [ -s "$CERT/fullchain.pem" ] && openssl x509 -in "$CERT/fullchain.pem" -noout -ext subjectAltName 2>/dev/null | grep -E "DNS:${1//./\\.}(,|\$)" >/dev/null; }
kommt_an() {   # Zeigt die Adresse wirklich auf diesen Server? Eine Probedatei muss lesbar sein, auch über IPv6
  local probe t v _ ok=1 d=$ORT/acme/.well-known/acme-challenge
  getent ahosts "$1" >/dev/null || { sag "$1: im DNS gibt es dafür noch keinen Eintrag."; return 1; }
  install -d -m 755 "$ORT/acme/.well-known" "$d"
  probe=$(mktemp "$d/probe-XXXXXXXX"); t=$RANDOM$RANDOM; printf %s "$t" > "$probe"; chmod 644 "$probe"
  for v in 4 6; do
    getent "ahostsv$v" "$1" 2>/dev/null | grep -v '^::ffff:' >/dev/null || continue
    # Mehrere Versuche: Nach dem Neuladen antwortet der Webserver noch kurz mit der alten Einstellung
    for _ in 1 2 3 4 5; do
      [ "$(curl -"$v" -fs --noproxy "$1" --max-time 10 "http://$1/.well-known/acme-challenge/$(basename "$probe")" || true)" != "$t" ] || continue 2
      sleep 1
    done
    sag "$1: über IPv$v antwortet nicht dieser Server ($(getent "ahostsv$v" "$1" | awk 'NR==1{print $1}'))."; ok=
  done
  rm -f "${probe:?}"; [ -n "$ok" ]
}
dns_hinweis() {
  cat <<TEXT

Ein Zertifikat gibt es erst, wenn die Adresse auf diesen Server zeigt. Trage bei deinem Domain-Anbieter ein:
  A     für $DOMAIN${NEBEN:+ und $NEBEN}: $(ip -4 -o addr show scope global 2>/dev/null | awk '{sub("/.*","",$4);printf "%s ",$4}')
  AAAA  dasselbe mit: $(ip -6 -o addr show scope global 2>/dev/null | awk '!/temporary/{sub("/.*","",$4);printf "%s ",$4}')(weglassen, wenn hier nichts steht)
Port 80 und 443 müssen in der Firewall offen sein. Danach: sudo tafflyns-website zertifikat
TEXT
}
zertifikat() {
  local namen haken
  titel "Verschlüsselung mit Let's Encrypt"
  if ! kommt_an "$DOMAIN"; then dns_hinweis; return 1; fi
  namen=(-d "$DOMAIN")
  if [ -n "$NEBEN" ]; then if kommt_an "$NEBEN"; then namen+=(-d "$NEBEN"); else sag "Ich mache nur mit $DOMAIN weiter. Sobald $NEBEN stimmt: sudo tafflyns-website zertifikat"; fi; fi
  command -v certbot >/dev/null || apt_holen certbot
  if ! ls /etc/letsencrypt/accounts/*/directory/* >/dev/null 2>&1; then
    ja "Stimmst du den Bedingungen von Let's Encrypt zu? (https://letsencrypt.org/repository/)" || { sag "Dann bleibt die Seite vorerst ohne Verschlüsselung."; return 1; }
  fi
  haken="systemctl reload nginx"; [ "$WS" != apache ] || haken="systemctl reload apache2"
  # Ohne --expand fragt certbot nach, wenn eine Adresse dazukommt. Die Erneuerung merkt sich Ordner und Haken
  certbot certonly --quiet --webroot -w "$ORT/acme" "${namen[@]}" --cert-name "$NAME" --non-interactive --agree-tos --register-unsafely-without-email --expand --keep-until-expiring --deploy-hook "$haken" \
    || { sag "Let's Encrypt hat abgelehnt, der Grund steht oben. Später noch einmal: sudo tafflyns-website zertifikat"; return 1; }
  schreiben
  if [ -d /run/systemd/system ] && ! systemctl list-timers --all 2>/dev/null | grep certbot >/dev/null; then
    systemctl enable --now certbot.timer 2>/dev/null || sag "Achtung: Ich finde keinen Zeitplan zum Erneuern. Bitte „certbot renew“ zweimal täglich starten lassen."
  fi
}

# ---- Galaxiekarte: ein kleiner Dienst mit eigenem Benutzer, von außen nur über den Webserver zu erreichen
galaxie_dienst() {   # galaxie_dienst <Paketordner>: Programm und Einstellung ablegen und (neu) starten
  id "$GAL" >/dev/null 2>&1 || useradd --system --user-group --no-create-home --home-dir /nonexistent --shell /usr/sbin/nologin "$GAL"
  install -d -m 755 -o "$GAL" -g "$GAL" "$ORT/galaxie"
  install -m 644 "$1/dienst/galaxie.py" "$GAL_DIENST"
  cat > /etc/systemd/system/$GAL.service <<TEXT
# Von tafflyns-website geschrieben
[Unit]
Description=Galaxiekarte der Tafflyns
After=network.target

[Service]
ExecStart=/usr/bin/python3 -I $GAL_DIENST
User=$GAL
Group=$GAL
StateDirectory=$GAL
StateDirectoryMode=0700
ReadWritePaths=$ORT/galaxie
Restart=on-failure
RestartSec=5
UMask=0027
MemoryMax=256M
TasksMax=64
ProtectSystem=strict
ProtectHome=yes
PrivateTmp=yes
PrivateDevices=yes
NoNewPrivileges=yes
CapabilityBoundingSet=
AmbientCapabilities=
ProtectKernelTunables=yes
ProtectKernelModules=yes
ProtectKernelLogs=yes
ProtectControlGroups=yes
ProtectClock=yes
ProtectHostname=yes
ProtectProc=invisible
RestrictAddressFamilies=AF_INET AF_UNIX
IPAddressDeny=any
IPAddressAllow=localhost
RestrictNamespaces=yes
RestrictRealtime=yes
RestrictSUIDSGID=yes
LockPersonality=yes
SystemCallArchitectures=native
SystemCallFilter=@system-service
SystemCallFilter=~@privileged @resources

[Install]
WantedBy=multi-user.target
TEXT
  systemctl daemon-reload
  systemctl enable --quiet "$GAL"; systemctl restart "$GAL"
}
galaxie_weg() {   # Dienst, Benutzer und alle Sterne
  systemctl disable --now --quiet "$GAL" 2>/dev/null || true
  rm -f /etc/systemd/system/tafflyns-galaxie.service /usr/local/lib/tafflyns-galaxie.py
  [ ! -d /run/systemd/system ] || systemctl daemon-reload
  rm -rf /var/lib/tafflyns-galaxie /var/www/tafflyns-website/galaxie
  if id "$GAL" >/dev/null 2>&1; then userdel "$GAL" || true; fi
}
galaxie() {
  local v=$ORT/aktuell _
  eingerichtet
  case "${1:-}" in
    an)
      terminal
      mit_webserver || ende "Den Webserver hast du selbst eingerichtet. Die Galaxiekarte geht nur, wenn ich ihn einrichten darf."
      im_zertifikat "$DOMAIN" || ende "Erst braucht die Website ein Zertifikat: sudo tafflyns-website zertifikat"
      [ -d /run/systemd/system ] || ende "Die Galaxiekarte braucht systemd."
      [ -f "$v/dienst/galaxie.py" ] || ende "Diese Fassung der Website hat noch keine Galaxiekarte: sudo tafflyns-website aktualisieren"
      sag "Basen können sich dann bei $DOMAIN melden und erscheinen auf der Karte, wenn ihre Besitzer das einschalten."
      sag "Die Datenschutzerklärung bekommt einen Abschnitt dazu, das Menü den Punkt „Galaxie“."
      ja "Galaxiekarte einschalten?" || ende "Nichts geändert."
      python3 -c 'import cryptography' 2>/dev/null || apt_holen python3 python3-cryptography
      galaxie_dienst "$v"
      for _ in 1 2 3 4 5 6 7 8 9 10; do [ ! -s "$ORT/galaxie/galaxie.json" ] || break; sleep 1; done
      [ -s "$ORT/galaxie/galaxie.json" ] || { galaxie_weg; ende "Der Dienst startet nicht, ich habe ihn wieder entfernt."; }
      GALAXIE=an; speichern; fuellen "$v/vorlagen" "$v/seite"; schreiben
      sag "Die Galaxiekarte ist an: https://$DOMAIN/galaxie";;
    aus)
      terminal; [ -n "$GALAXIE" ] || ende "Die Galaxiekarte ist nicht an."
      ja "Galaxiekarte ausschalten und alle Sterne löschen?" || ende "Nichts geändert."
      mit_webserver || true
      GALAXIE=; speichern; fuellen "$v/vorlagen" "$v/seite"; [ -z "$WS" ] || schreiben
      galaxie_weg; sag "Die Galaxiekarte ist aus, die Sterne sind gelöscht.";;
    stand|sperren) [ -n "$GALAXIE" ] || ende "Die Galaxiekarte ist nicht an."; cd /; runuser -u "$GAL" -- /usr/bin/python3 -I "$GAL_DIENST" "$@";;
    *) hilfe;;
  esac
}

# ---- Befehle
einrichten() {   # läuft aus dem Paket heraus
  local z
  laden
  sag "Fassung $(cat "$PAKET/VERSION") der Tafflyns-Website"
  if [ -z "$NUR_DATEIEN" ]; then
    finde_webserver
    if [ -n "$WS" ]; then sag "Gefunden: $WS. Vorhandene Seiten bleiben, wie sie sind."; else sag "Es läuft noch kein Webserver, ich installiere nginx."; fi
  fi
  fragen_adresse
  if [ -z "$NUR_DATEIEN" ] && [ -n "$WS" ]; then
    z=$(belegt "$DOMAIN"); [ -z "$z" ] || { sag "$z"; ende "$DOMAIN bedient hier schon eine andere Seite (Datei oben). Ich ändere nichts daran. Nimm sie dort heraus oder starte mit: einrichten --nur-dateien"; }
    if [ -n "$NEBEN" ]; then
      z=$(belegt "$NEBEN")
      if [ -n "$z" ]; then sag "$NEBEN bedient hier schon eine andere Seite:"; sag "$z"; ja "Die lasse ich in Ruhe. Nur $DOMAIN einrichten?" || ende "Nichts geändert."; NEBEN=; fi
    fi
  fi
  if [ -z "$HOSTER" ] || ja "Angaben für Impressum und Datenschutz sind schon da. Ändern?"; then fragen_person; fi

  titel "Das passiert jetzt"
  sag "- Seite nach $ORT, Angaben nach $EINST/angaben.conf (nur für root lesbar)"
  if [ -z "$NUR_DATEIEN" ]; then
    sag "- eine neue Einstellung für ${WS:-nginx}, nur für $DOMAIN${NEBEN:+ und $NEBEN}"
    sag "- Zertifikat von Let's Encrypt, das sich selbst erneuert"
  else sag "- Webserver und Zertifikat bleiben deine Sache"; fi
  ja "Weiter?" || ende "Nichts geändert."

  speichern
  if [ -n "$NUR_DATEIEN" ]; then
    ablegen "$PAKET"
    sag; sag "Fertig. Lass deinen Webserver diesen Ordner ausliefern: $ORT/aktuell/seite"
    sag "Das Protokoll aller Aufrufe muss dort aus sein und Fehlereinträge müssen nach $TAGE Tagen weg, so steht es in der Datenschutzerklärung."
    return
  fi
  [ -n "$WS" ] || { apt_holen nginx; WS=nginx; }
  command -v openssl >/dev/null || apt_holen openssl
  command -v logrotate >/dev/null || apt_holen logrotate
  ablegen "$PAKET"
  [ -z "$GALAXIE" ] || galaxie_dienst "$ORT/aktuell"
  beiwerk
  schreiben
  if zertifikat; then titel "Fertig: https://$DOMAIN"; else titel "Die Seite liegt bereit, noch ohne Verschlüsselung: http://$DOMAIN"; fi
  sag "Bitte Impressum und Datenschutz einmal ansehen. Updates: sudo tafflyns-website aktualisieren"
}
eingerichtet() { laden; [ -n "$DOMAIN" ] && [ -L "$ORT/aktuell" ] || ende "Die Website ist hier noch nicht eingerichtet: sudo tafflyns-website einrichten"; }
mit_webserver() {
  WS=
  if [ -f /etc/apache2/sites-available/zz-$NAME.conf ]; then WS=apache
  elif [ -f /etc/nginx/sites-enabled/zz-$NAME.conf ] || [ -f /etc/nginx/conf.d/zz-$NAME.conf ]; then WS=nginx; fi
  [ -n "$WS" ]
}
einspielen() {
  eingerichtet; ablegen "$PAKET"
  [ -z "$GALAXIE" ] || galaxie_dienst "$ORT/aktuell"
  if mit_webserver; then beiwerk; schreiben; fi
  sag "Die Website ist auf Fassung $(cat "$ORT/aktuell/VERSION")."
}
angaben() { eingerichtet; terminal; fragen_person; speichern; fuellen "$ORT/aktuell/vorlagen" "$ORT/aktuell/seite"; sag "Impressum und Datenschutz sind neu geschrieben."; }
zurueck() {
  local v; eingerichtet; v=$(cat "$ORT/vorige" 2>/dev/null || true)
  [ -n "$v" ] && [ -d "$ORT/$v" ] || ende "Es gibt keine vorige Fassung."
  # Sonst nähme der Dienst weiter Meldungen an, ohne dass es in der Datenschutzerklärung steht
  [ -z "$GALAXIE" ] || [ -f "$ORT/$v/vorlagen/galaxie.html" ] || ende "Die vorige Fassung kennt die Galaxiekarte noch nicht. Schalte sie zuerst aus: sudo tafflyns-website galaxie aus"
  readlink "$ORT/aktuell" > "$ORT/vorige"; umschalten "$v"; fuellen "$ORT/aktuell/vorlagen" "$ORT/aktuell/seite"
  sag "Die Website ist auf Fassung $(cat "$ORT/aktuell/VERSION")."
}
status() {
  eingerichtet; mit_webserver || true
  sag "Fassung:     $(cat "$ORT/aktuell/VERSION")"
  sag "Adresse:     $DOMAIN${NEBEN:+, $NEBEN leitet weiter}"
  sag "Webserver:   ${WS:-von Hand eingerichtet}"
  if [ -s "$CERT/fullchain.pem" ]; then sag "Zertifikat:  gültig bis $(openssl x509 -in "$CERT/fullchain.pem" -noout -enddate | cut -d= -f2)"; else sag "Zertifikat:  keins"; fi
  sag "Fehler:      $LOGS/error.log"
  if [ -z "$GALAXIE" ]; then sag "Galaxie:     aus"; else sag "Galaxie:     an, Dienst $(systemctl is-active "$GAL" || true)"; fi
}
entfernen() {
  eingerichtet; terminal; mit_webserver || true
  ja "Website, Angaben und Zertifikat für $DOMAIN von diesem Server löschen?" || ende "Nichts geändert."
  if [ "$WS" = apache ]; then a2dissite -q zz-$NAME >/dev/null; rm -f /etc/apache2/sites-available/zz-tafflyns-website.conf
  elif [ "$WS" = nginx ]; then rm -f /etc/nginx/sites-enabled/zz-tafflyns-website.conf /etc/nginx/conf.d/zz-tafflyns-website.conf; fi
  if [ -n "$WS" ]; then if pruefen_ws >/dev/null 2>&1; then laden_ws; fi; fi
  galaxie_weg
  if [ -d "$CERT" ] && command -v certbot >/dev/null; then certbot delete --cert-name $NAME --non-interactive >/dev/null 2>&1 || sag "Das Zertifikat ließ sich nicht löschen: certbot delete --cert-name $NAME"; fi
  rm -rf /var/www/tafflyns-website /etc/tafflyns-website /var/log/tafflyns-website
  rm -f /etc/logrotate.d/tafflyns-website /usr/local/sbin/tafflyns-website
  sag "Entfernt. Webserver und certbot sind noch da."
}

haupt() {
  local was=${1:-einrichten}; shift || true
  case "$was" in hilfe|-h|--help) hilfe; return;; --nur-dateien) set -- --nur-dateien; was=einrichten;; esac
  [ "$(id -u)" = 0 ] || ende "Bitte mit sudo starten."
  NUR_DATEIEN=; [ "${1:-}" != --nur-dateien ] || NUR_DATEIEN=1
  case "$was" in
    # Nur holen, den Rest macht der Installer aus dem Paket: So passen beide immer zusammen
    einrichten) terminal; holen; bash "$PAKET/installieren.sh" _einrichten "$@";;
    aktualisieren) eingerichtet; holen; bash "$PAKET/installieren.sh" _einspielen;;
    _einrichten) PAKET=$(cd "$(dirname "$0")" && pwd); terminal; einrichten;;
    _einspielen) PAKET=$(cd "$(dirname "$0")" && pwd); einspielen;;
    zertifikat) eingerichtet; terminal; mit_webserver || ende "Den Webserver hast du selbst eingerichtet, das Zertifikat gehört dort dazu."; if zertifikat; then sag "Fertig: https://$DOMAIN"; else exit 1; fi;;
    angaben|zurueck|status|entfernen) "$was";;
    galaxie) galaxie "$@";;
    *) hilfe; exit 2;;
  esac
}
haupt "$@"
