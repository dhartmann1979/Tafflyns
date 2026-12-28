#!/bin/bash
# Entscheidet, ob und welcher Stand gebaut wird. Schreibt bauen, version und commit nach GITHUB_OUTPUT.
# Von Hand gestartet wird der geholte Stand immer gebaut. Von selbst (VON_SELBST=ja) nur, wenn die Version neu ist und
# dieser Stand noch nicht versucht wurde, sonst würde ein Fehler alle halbe Stunde denselben Bau starten.
set -euo pipefail
raus() { printf '%s\n' "$@" >> "$GITHUB_OUTPUT"; }
version=$(tr -d ' \r\n' < quelle/VERSION)
[[ "$version" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || { echo "::error::VERSION ist ungültig"; exit 1; }
# Ein veröffentlichtes Release wird nie überschrieben: Apps haben es vielleicht schon geladen
if gh api "repos/$GITHUB_REPOSITORY/releases?per_page=100" --jq '.[] | select(.draft | not) | .tag_name' > veroeffentlicht.txt; then :; else
  echo "::error::Die Liste der Releases ließ sich nicht lesen"; exit 1
fi
# Ein Probebau veröffentlicht nichts und darf darum auch den Stand einer erschienenen Version prüfen
if [ "${PROBE:-}" != ja ] && grep -qxF "v$version" veroeffentlicht.txt; then
  if [ "${VON_SELBST:-}" = ja ]; then echo "Version $version ist schon veröffentlicht, nichts zu tun."; raus bauen=nein; exit 0; fi
  echo "::error::Version $version ist schon veröffentlicht. Erst VERSION im Quellcode erhöhen."; exit 1
fi
if [ "${ANGEFORDERT:-}" = ja ] && [ "$(tr -d ' \r\n' < bauen.txt)" != "$version" ]; then
  echo "::error::bauen.txt nennt eine andere Version als der freigegebene Quellcode ($version)"; exit 1
fi
commit=$(git -C quelle rev-parse HEAD)
if [ "${VON_SELBST:-}" = ja ]; then
  versuche=$(gh api "repos/$GITHUB_REPOSITORY/actions/artifacts?name=versuch-$commit" --jq .total_count)
  if [ "$versuche" != 0 ]; then echo "Version $version wurde schon versucht. Weiter geht es mit der nächsten Freigabe."; raus bauen=nein; exit 0; fi
fi
raus bauen=ja "version=$version" "commit=$commit"
echo "Baue Version $version"
