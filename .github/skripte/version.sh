#!/bin/bash
# Entscheidet, ob und welcher Stand gebaut wird. Schreibt bauen, version und commit nach GITHUB_OUTPUT.
# Von Hand gestartet zählt der geholte Stand. Von selbst (VON_SELBST=ja) nur, wenn die Version neu ist: zuerst der
# Commit, der die Versionsnummer gesetzt hat. Ist der schon versucht worden, der neueste Stand, aber jeder nur einmal,
# sonst würde ein Fehler alle halbe Stunde denselben Bau starten.
set -euo pipefail
raus() { printf '%s\n' "$@" >> "$GITHUB_OUTPUT"; }
version=$(tr -d ' \r\n' < quelle/VERSION)
[[ "$version" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || { echo "::error::VERSION ist ungültig"; exit 1; }
# Ein veröffentlichtes Release wird nie überschrieben: Apps haben es vielleicht schon geladen
if gh api "repos/$GITHUB_REPOSITORY/releases?per_page=100" --jq '.[] | select(.draft | not) | .tag_name' > veroeffentlicht.txt; then :; else
  echo "::error::Die Liste der Releases ließ sich nicht lesen"; exit 1
fi
if grep -qxF "v$version" veroeffentlicht.txt; then
  if [ "${VON_SELBST:-}" = ja ]; then echo "Version $version ist schon veröffentlicht, nichts zu tun."; raus bauen=nein; exit 0; fi
  echo "::error::Version $version ist schon veröffentlicht. Erst VERSION im Quellcode erhöhen."; exit 1
fi
commit=$(git -C quelle rev-parse HEAD)
if [ "${VON_SELBST:-}" = ja ]; then
  gewaehlt=""
  for c in "$(git -C quelle log -1 --format=%H -- VERSION)" "$commit"; do
    if [ "$(gh api "repos/$GITHUB_REPOSITORY/actions/artifacts?name=versuch-$c" --jq .total_count)" = 0 ]; then gewaehlt=$c; break; fi
  done
  if [ -z "$gewaehlt" ]; then echo "Version $version wurde schon versucht. Weiter geht es mit dem nächsten Stand."; raus bauen=nein; exit 0; fi
  commit=$gewaehlt
fi
raus bauen=ja "version=$version" "commit=$commit"
echo "Baue Version $version"
