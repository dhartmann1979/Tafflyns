#!/bin/bash
# Holt den nicht öffentlichen Quellcode mit einem reinen Leseschlüssel nach quelle/. Der Schlüssel liegt nur für
# die Dauer dieses Schritts auf der Baumaschine und kommt in keinem Protokoll vor.
#   Umgebung: SCHLUESSEL (Actions-Secret), STAND (Zweig, Tag oder Commit), MIT_VERLAUF=ja holt alle Commits dazu
set -euo pipefail
if [ -z "${SCHLUESSEL:-}" ]; then echo "::error::Das Secret QUELLCODE_SCHLUESSEL fehlt"; exit 1; fi
if ! [[ "$STAND" =~ ^[A-Za-z0-9][A-Za-z0-9._/-]{0,99}$ ]] || [[ "$STAND" == *..* ]]; then echo "::error::Ungültiger Stand"; exit 1; fi
geheim=$(mktemp -d)
trap 'rm -rf "$geheim"' EXIT
(umask 077; printf '%s\n' "$SCHLUESSEL" | tr -d '\r' >"$geheim/schluessel")
# https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/githubs-ssh-key-fingerprints
echo 'github.com ssh-ed25519 AAAAC3NzaC1lZDI1NTE5AAAAIOMqqnkVzrm0SdG6UOoqKLsabgH5C9okWi0dh2l9GKJl' >"$geheim/bekannt"
export GIT_SSH_COMMAND="ssh -i '$geheim/schluessel' -o IdentitiesOnly=yes -o UserKnownHostsFile='$geheim/bekannt' -o StrictHostKeyChecking=yes -o BatchMode=yes"
tiefe="--depth 1"; [ "${MIT_VERLAUF:-}" = ja ] && tiefe=--no-tags
rm -rf quelle
git init -q quelle
if ! git -C quelle fetch -q $tiefe git@github.com:dhartmann1979/diy-alf.git "$STAND" >/dev/null 2>&1; then
  echo "::error::Der Quellcode ließ sich nicht holen. Stimmen Leseschlüssel und Stand?"; exit 1
fi
git -C quelle -c advice.detachedHead=false checkout -q FETCH_HEAD
echo "Quellcode ist da."
