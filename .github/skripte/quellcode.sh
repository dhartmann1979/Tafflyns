#!/bin/bash
# Holt den nicht öffentlichen Quellcode mit einem reinen Leseschlüssel nach quelle/. Der Schlüssel liegt nur für
# die Dauer dieses Schritts auf der Baumaschine und kommt in keinem Protokoll vor.
#   Umgebung: SCHLUESSEL (Actions-Secret), STAND (Zweig, Tag, Commit oder „freigegeben“). „freigegeben“ ist der letzte
#   Commit auf main, der VERSION oder die Freigabe-Datei geändert hat; was danach auf main kommt, stört den Bau nicht.
set -euo pipefail
if [ -z "${SCHLUESSEL:-}" ]; then echo "::error::Das Secret QUELLCODE_SCHLUESSEL fehlt"; exit 1; fi
if ! [[ "$STAND" =~ ^[A-Za-z0-9][A-Za-z0-9._/-]{0,99}$ ]] || [[ "$STAND" == *..* ]]; then echo "::error::Ungültiger Stand"; exit 1; fi
geheim=$(mktemp -d)
trap 'rm -rf "$geheim"' EXIT
(umask 077; printf '%s\n' "$SCHLUESSEL" | tr -d '\r' >"$geheim/schluessel")
# https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/githubs-ssh-key-fingerprints
echo 'github.com ssh-ed25519 AAAAC3NzaC1lZDI1NTE5AAAAIOMqqnkVzrm0SdG6UOoqKLsabgH5C9okWi0dh2l9GKJl' >"$geheim/bekannt"
export GIT_SSH_COMMAND="ssh -i '$geheim/schluessel' -o IdentitiesOnly=yes -o UserKnownHostsFile='$geheim/bekannt' -o StrictHostKeyChecking=yes -o BatchMode=yes"
tiefe="--depth 1"; holen=$STAND
if [ "$STAND" = freigegeben ]; then tiefe=--no-tags; holen=main; fi
rm -rf quelle
git init -q quelle
# Auf den macOS-Maschinen bricht die Verbindung manchmal ab, darum bis zu drei Versuche
da=
for pause in 0 10 30; do
  sleep "$pause"
  if git -C quelle fetch -q $tiefe git@github.com:dhartmann1979/diy-alf.git "$holen" >/dev/null 2>&1; then da=1; break; fi
done
if [ -z "$da" ]; then
  echo "::error::Der Quellcode ließ sich nicht holen. Stimmen Leseschlüssel und Stand?"; exit 1
fi
ziel=FETCH_HEAD
if [ "$STAND" = freigegeben ]; then ziel=$(git -C quelle log -1 --format=%H FETCH_HEAD -- VERSION tools/oeffentlich/freigabe.txt); fi
git -C quelle -c advice.detachedHead=false checkout -q "$ziel"
echo "Quellcode ist da."
