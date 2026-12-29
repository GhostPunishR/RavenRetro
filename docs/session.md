# Session de contrôle Android

**Phase 1 en cours (PARTIAL).** La version 0.1.0-dev.1 permet de tester l'interface et le cycle de vie de l'hôte sans installer de cœur ni ouvrir de jeu. Le rapport du Xiaomi sous Android 15 concerne la version précédente et valide la phase 0 uniquement.

## Essai sur téléphone

1. Installer l'APK de développement ARM64 et ouvrir RavenRetro. Depuis **Paramètres**, choisir un thème, revenir à l'accueil et vérifier sa conservation après redémarrage. Le thème s'applique à l'interface Compose. Le diagnostic historique conserve son apparence sombre.
2. Choisir **Lancer la session**. Vérifier que le paysage apparaît et que l'état indique **Session active**. La scène est fixe et silencieuse.
3. Choisir **Pause**, tourner le téléphone et passer à une autre application. Au retour, vérifier la présence du paysage et de l'état **En pause**. Choisir **Reprendre** et observer les reflets du lac.
4. Repasser en arrière-plan pendant que la session est active. Vérifier que la reprise est automatique au retour. Répéter en changeant d'orientation et de taille de fenêtre.
5. Choisir **Terminer**, relancer la scène puis revenir par le geste système. Vérifier que la session peut être rouverte et que **Diagnostic** reste accessible depuis l'accueil.
6. Avec TalkBack et une grande taille de police, vérifier les libellés, les commandes, les annonces d'état et le défilement. Consigner modèle, API, version, résultat et éventuelles anomalies sans donnée personnelle.

## Fonctionnement

- Navigation 3 utilise l'accueil comme racine, avec une seule destination supplémentaire. Material 3 Adaptive passe à deux colonnes à partir de 600 dp de largeur. Le choix du thème est conservé dans Preferences DataStore.
- Le ViewModel de l'activité sérialise les actions dans une coroutine hors du fil principal. Son StateFlow distingue la pause manuelle de la suspension automatique. La rotation préserve l'hôte. Après destruction du processus, une nouvelle session de contrôle peut démarrer, sans restauration de mémoire native.
- Le registre JNI privé alloue des identifiants opaques croissants, jamais des adresses. Une session naît suspendue. La fermeture invalide son identifiant. Le registre est limité à huit entrées pour borner les ressources. Aucun objet Java n'est conservé par le code natif.
- Le SurfaceView est indépendant de la composition de la scène. C++ emprunte la fenêtre pendant le rendu d'une image RGBA 320 × 180 puis la libère. L'image est recalculée à la création de surface et aux transitions. Les reflets évoluent à chaque reprise. Ce contrôle CPU ne mesure pas les performances Vulkan.

## Vérifications

Avec les [prérequis de compilation](toolchain.md), depuis la racine du dépôt sous Linux :

```sh
tools/check-host.sh
./gradlew :app:assembleDebug :app:testDebugUnitTest :app:lintDebug
./gradlew :app:assembleDebugAndroidTest
```

Les tests JVM exécutent les appels JNI de gestion de session sur l'hôte Linux. Ils simulent les changements de surface, les erreurs de rendu et les transitions de l'activité. Le test C++ vérifie le changement de trame, l'opacité et le respect du pas de ligne. Pour régénérer l'aperçu avec ImageMagick sur une machine little-endian après les tests hôtes :

```sh
build/host/landscape_test --rgba | convert -size 320x180 -depth 8 rgba:- -strip app/src/main/res/drawable-nodpi/horizon.png
```

Sur un appareil de test ARM64 dédié, déverrouillé et autorisé via ADB, la commande suivante installe et exécute les tests instrumentés. Elle couvre la navigation, la pause manuelle, la recréation de l'activité, le passage en arrière-plan et les commandes de thème.

```sh
./gradlew :app:connectedDebugAndroidTest
```

La validation de sortie nécessite encore les observations sur appareil physique, y compris le rendu réel, la stabilité après rotations et l'absence de fuite.

## Résultats de développement

La compilation ARM64 et les huit tests JVM de la session, de l'ABI et du diagnostic ont réussi sous Linux. Les tests de session vérifient le refus des identifiants périmés, la capacité du registre, la fermeture sur annulation, la reprise après erreur et le maintien de la pause manuelle. Les deux tests Rust et les contrôles C++ avec UBSan ont réussi. L'aperçu exporté avec le pas de ligne du test est identique à la première trame générée avec un tampon compact.
