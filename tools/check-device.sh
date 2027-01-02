#!/usr/bin/env bash
# Installer uniquement sur un appareil de test explicitement sélectionné via ADB.
set -euo pipefail
cd "$(dirname "$0")/.."
apk=${1:-app/build/outputs/apk/debug/app-debug.apk}
package=io.github.corvussoftware.corvusretro
fail() { echo "$1" >&2; exit 1; }

[[ -f "$apk" ]] || fail "APK de développement introuvable."
[[ $(adb get-state) == device ]] || fail "Sélectionner un appareil ADB autorisé."
abi=$(adb shell getprop ro.product.cpu.abi)
api=$(adb shell getprop ro.build.version.sdk)
[[ "$abi" == arm64-v8a && "$api" =~ ^[0-9]+$ && "$api" -ge 27 ]] ||
    fail "Appareil ARM64 avec API 27 minimum requis."
[[ $(adb shell getprop ro.kernel.qemu) != 1 ]] || fail "Émulateur détecté."
printf 'Modèle %s, API %s, %s\n' "$(adb shell getprop ro.product.model)" "$api" "$abi"
sha256sum "$apk"
adb install -r "$apk"

# Filtrer par heure de l'appareil et par nouveau processus sans vider les journaux.
since=$(adb shell date +%s).000
adb shell am start -W -S -n "$package/.ProbeActivity"
pid=$(adb shell pidof -s "$package") || fail "Processus CorvusRetro absent."
[[ "$pid" =~ ^[0-9]+$ ]] || fail "PID CorvusRetro invalide."
for attempt in {1..20}; do
    result=$(adb logcat -b main -d -T "$since" --pid="$pid" -v raw CorvusRetroProbe:I '*:S' |
        sed '/^---------/d')
    if [[ -n "$result" ]]; then
        printf '%s\n' "$result"
        [[ "$result" == $'JNI / C++ / Rust OK\nVulkan OK\nAAudio OK' ]] ||
            fail "Échec ou réponse incomplète des sondes."
        exit 0
    fi
    sleep 0.5
done
fail "Aucun résultat CorvusRetroProbe pour ce lancement."
