#!/bin/bash
# Führt einen Bauschritt aus, ohne seine Ausgabe zu zeigen: Die Protokolle hier sind öffentlich, der Quellcode ist es nicht.
# Bei Fehlern erscheinen nur Fundstellen (Datei:Zeile), Fehlernummern und bekannte Netz- und Platzprobleme.
#   leise.sh "Titel" befehl argumente …
set -u
titel=$1; shift
protokoll=$(mktemp)
anfang=$SECONDS
code=0
"$@" >"$protokoll" 2>&1 </dev/null || code=$?
if [ "$code" = 0 ]; then
  echo "In Ordnung: $titel ($((SECONDS - anfang)) s)"
else
  echo "::error::$titel ist fehlgeschlagen (Code $code)"
  {
    grep -aoE '[A-Za-z0-9_./\\-]{1,120}\.(cpp|hpp|cc|c|h|inc|ts|mjs|rs|java|py|sh|txt|toml):[0-9]+(:[0-9]+)?' "$protokoll"
    grep -aoE '[A-Za-z0-9_./-]{1,120}\.ts\([0-9]+,[0-9]+\)' "$protokoll"
    grep -aoE 'error(\[E[0-9]{4}\]| TS[0-9]{4}| code E[A-Z0-9]+)' "$protokoll"
    grep -aoE 'No space left on device|Could not resolve host|Connection (refused|reset|timed out)|(429|502|503|504) [A-Z][a-z]+ ?[A-Za-z]*|toomanyrequests|Permission denied|command not found|undefined reference|Killed|failed to bundle project|failed to run linuxdeploy|failed to run light|Unable to locate package' "$protokoll"
    # Gradle erklärt seine Fehler selbst, das ist kein Quellcode. Von Kotlin und Java nur die Meldung ohne die Zeile dazu
    grep -aA7 'What went wrong' "$protokoll" | grep -avE '^--$|^$' | cut -c1-200
    grep -aoE '^(e: |ERROR: |.*\.java:[0-9]+: error: ).{1,200}' "$protokoll"
  } | sort | uniq -c | sort -rn | head -40
  echo "Ausgabe: $(wc -l <"$protokoll") Zeilen, aus Rücksicht auf den Quellcode nicht gezeigt."
fi
rm -f "$protokoll"
exit "$code"
