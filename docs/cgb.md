# Première session CGB sur Android ARM64

La version 0.3.0-dev.1 intègre [CorvusCore à la révision 634de20](https://github.com/CorvusSoftware/CorvusCore/tree/634de201b303c0905781c71b588eb2c714ccf304). Le profil CGB natif démarre après le boot. Aucun BIOS ni fichier de cartouche n'est embarqué. Cette version ne sauvegarde pas la progression. Terminer la session ou perdre le processus supprime son état.

## Essai manuel

1. Installer l'APK Debug ARM64 et placer `Controle.gbc` dans les téléchargements. Choisir **Ouvrir un fichier GBC**, puis ce document. L'annulation du sélecteur conserve l'accueil.
2. Vérifier le paysage marqué CORVUS, le déplacement du témoin et le bip de départ. Le rapport d'image doit rester de 160 pour 144 en portrait comme en paysage.
3. Maintenir une direction et **A** ensemble, puis les relâcher séparément. Deux indicateurs doivent s'allumer, puis s'éteindre indépendamment. Un nouvel appui produit un bip. Tester les huit touches au doigt puis avec la croix, le stick et les boutons de la manette.
4. Mettre en pause, tourner le téléphone et revenir d'une autre application. L'image doit rester arrêtée et le son coupé. Reprendre et vérifier qu'aucune touche ne reste enfoncée. Répéter en session active et tester un changement de périphérique audio.
5. Terminer et rouvrir le fichier. Essayer aussi un fichier tronqué et un document dont l'accès a été retiré. Vérifier la possibilité de revenir à l'accueil.

## Construction et vérifications

Suivre les [prérequis Android](toolchain.md). Le script de préparation récupère le dépôt officiel à une révision fixée ou accepte le chemin d'un checkout de confiance propre et identique. Il construit les deux archives statiques ARM64 en Release avec le NDK r28c, API 27 et le runtime C++ partagé. Le SDK C et le cœur sont sous [AGPL v3](https://github.com/CorvusSoftware/CorvusCore/blob/634de201b303c0905781c71b588eb2c714ccf304/LICENSE). Le module Android utilise [Oboe 1.11.2](https://github.com/google/oboe/tree/1.11.2) sous Apache 2.0. Les notices sont dans assets/licenses.

Sous Linux avec GCC 14 et CMake 4.2.3 dans le PATH, le contrôle suivant inclut la préparation Android et génère le programme original dans build/corvuscore/Controle.gbc. Un argument facultatif indique le dépôt local de CorvusCore.

```sh
tools/check-corvuscore.sh
./gradlew :app:assembleDebug :app:assembleDebugAndroidTest :app:testDebugUnitTest :app:lintDebug
```

Le test officiel C17 et le [test d'intégration](../tests/integration/corvuscore_test.cpp) passent sous Linux. ASan, LSan et UBSan couvrent l'hôte et l'adaptateur. Le cœur externe est construit en Release. Les assertions portent sur le rejet d'un contenu tronqué, les pixels attendus, la production de PCM stéréo non nul, les huit touches par paires, les relâchements, la pause, la reprise et la fermeture. Le programme de 32 Kio de la version historique (avant changement du titre) avait pour SHA-256 `4909c2e24b721bc7e483a358a465fd5c3381bb8e2241db5602a3be743a1e8787`. Le générateur actuel utilise le titre CORVUS. Le contrôle hôte de la révision épinglée, effectué après renommage avec GCC 14.2.0 et ASan/UBSan (détection de fuites désactivée), réussit ; le nouveau programme synthétique a pour SHA-256 `c2cd6f0c9d39ca2dfbabe10c9344852944488e057afed185606d391854f21498`. Aucun nouvel essai physique n'est revendiqué.

## Fonctionnement et limites

- Le sélecteur Android SAF ouvre un flux content sans permission globale. La lecture hors du fil principal est bornée à 8 Mio. Le cœur valide le format, la taille et la cartouche. Seuls les fichiers CGB bruts sont prévus.
- Le registre vérifie l'ABI avant la création. L'[adaptateur](../native/core-host/registry/corvuscore.cpp) charge la cartouche, transmet les huit bits d'entrée, avance jusqu'à VBlank et convertit le RGB555 en ARGB8888. STOP sans progression ou épuisement du budget termine la session avec un message. L'observation mémoire facultative est indisponible.
- La présentation Vulkan utilise une texture native et un agrandissement au plus proche. Une image peut être omise si le GPU est occupé. La cadence nominale suit les 70 224 cycles à 4 194 304 Hz. Aucune mesure de performance sur téléphone à ce stade.
- Oboe consomme le PCM16 stéréo à 48 kHz via une file de 2 048 paires avec environ 20 ms de préremplissage. La file fournit du silence si elle se vide et écarte les valeurs excédentaires si elle sature. Le flux est rouvert après déconnexion. La perte du focus audio suspend la lecture.
- La pause, le passage en arrière-plan et la perte de surface interrompent les pas de trame et réinitialisent les commandes. Une rotation conserve la session dans le ViewModel. La session interactive est unique par processus.

La validation de sortie nécessite encore l'essai sur téléphone ARM64. Les tests sur hôte ne confirment ni la présentation Vulkan sur l'appareil ni la sortie sonore physique.

## Vérifications locales de la version 0.3.0-dev.1

Les 11 tests JVM passent, dont la lecture bornée, les combinaisons de commandes et les conditions de reprise. Les deux tests Rust, les contrôles C++ et la conformité du SDK indépendant passent aussi. Les APK Debug et AndroidTest sont compilés pour ARM64 et leurs signatures vérifiées. Le certificat correspond à celui de 0.2.0-dev.1. Le contrôle zipalign à 16 Kio de l'APK principal passe. Les tests instrumentés sont compilés, sans exécution faute d'appareil ADB.

SHA-256 de l'APK Debug de cet essai local, dépendant de la signature et du build : `de26483c1486b58fc3186cd5f43e42b2d9c7b4cb84bd4bfc0288d6e7df8c155e`.
