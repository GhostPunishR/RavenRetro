# Session de contrôle Android

Les essais physiques et empreintes historiques ci-dessous ont été obtenus avant le renommage du projet. Ils ne constituent pas une validation physique du nouveau package Android.

**Phase 1 validée sur Xiaomi 2312DRAABG, Android 15 (API 35), ARM64.** Le propriétaire a confirmé le fonctionnement des reflets, de la pause et de la reprise, de la rotation, du passage en arrière-plan, du retour à l'application, de la fermeture et du relancement de la session ainsi que du changement et de la conservation du thème. Cet essai manuel concerne la version 0.1.0-dev.1 du [commit 7c7ab89](https://github.com/CorvusSoftware/CorvusRetro/commit/7c7ab89d5ac5a6efd0f3e652598a029edfda64b5f97c9d73f40ffc05e415c8e9). La [CI du même commit](https://github.com/CorvusSoftware/CorvusRetro/actions/runs/52499431276) a réussi.

La scène de phase 1 ne nécessitait aucun cœur ni jeu. Aucun crash n'a été signalé. La vérification avec TalkBack, les autres tailles d'écran, le profilage mémoire Android et l'exécution des tests instrumentés restent à documenter.

## Phase 2 - Contrôle de l’hôte en 0.2.0-dev.1

La variante Debug lie le cœur C11 du [SDK](../sdk/README.md) et le sélectionne dans le registre. Le même hôte C++ est utilisé par le pont JNI de test Linux. La variante Release conserve la scène simple sans fournisseur de test. Aucun jeu ni BIOS n'est nécessaire. RavenCore reste réservé au [test séparé](integration.md).

Chaque passage en exécution demande une seule trame au cœur. L'hôte contrôle le premier pixel, le nombre de valeurs audio et la signature en mémoire. Le numéro de trame lu par observation pilote les reflets et le compteur Compose. Le paysage est dessiné par CorvusRetro, les quatre pixels du cœur servent au contrôle interne. Le silence produit est écarté. Le compteur ne mesure pas les images par seconde.

La disparition de la cible suspend la session dès que la coroutine constate son absence. Un changement de taille sans suspension réaffiche la trame courante. Une notification de destruction appartenant à une vue remplacée est ignorée. La pause manuelle reste prioritaire.

## Essai sur téléphone

1. Installer l'APK de développement ARM64 et ouvrir CorvusRetro. Depuis **Paramètres**, choisir un thème, revenir à l'accueil et vérifier sa conservation après redémarrage. Le thème s'applique à l'interface Compose. Le diagnostic historique conserve son apparence sombre.
2. Choisir **Lancer la session**. Vérifier que le paysage apparaît et que l'état indique **Session active**. Le compteur doit afficher **Cœur de test · Trame 1**. La scène est fixe et silencieuse.
3. Choisir **Pause**, tourner le téléphone et passer à une autre application. Au retour, vérifier la présence du paysage et de l'état **En pause**. Vérifier que le compteur reste à 1. Choisir **Reprendre** et vérifier le passage à 2 ainsi que le changement des reflets du lac.
4. Repasser en arrière-plan pendant que la session est active. Vérifier que la reprise est automatique au retour et que le compteur progresse. Répéter en changeant d'orientation et de taille de fenêtre.
5. Choisir **Terminer**, relancer la scène, vérifier le retour à 1 puis revenir par le geste système. Vérifier que la session peut être rouverte et que **Diagnostic** reste accessible depuis l'accueil.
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

Les deux tests instrumentés ont été compilés. Le retour sur téléphone provient de l'essai manuel.

## Résultats de phase 1

La compilation ARM64 et les huit tests JVM de la session, de l'ABI et du diagnostic ont réussi sous Linux. Les tests de session vérifient le refus des identifiants périmés, la capacité du registre, la fermeture sur annulation, la reprise après erreur et le maintien de la pause manuelle. Les deux tests Rust et les contrôles C++ avec UBSan ont réussi. L'aperçu exporté avec le pas de ligne du test est identique à la première trame générée avec un tampon compact.

Un essai local complémentaire sous Linux a exercé 10 000 cycles du registre C++ de contrôle avec AddressSanitizer, LeakSanitizer et UBSan. Chaque cycle a créé une session, alterné exécution, pause et reprise, remis l'emplacement à zéro et vérifié le rejet de l'ancien identifiant. Aucune anomalie signalée. Cette mesure porte uniquement sur le registre en mémoire, hors JVM, surface et ressources Android.

## Résultats de phase 2

Sur Linux, les huit tests JVM passent avec -Xcheck:jni. Ils comprennent 300 reprises de la même session, la perte de cible simulée, la destruction tardive de l'ancienne vue et la fermeture sur annulation. La commande `tools/check-sdk.sh` exerce aussi 10 000 cycles du registre de développement avec ASan, LSan et UBSan.

Les deux APK de développement ARM64 sont compilés et leurs signatures vérifiées. La bibliothèque native de Release a été construite avec `./gradlew :app:externalNativeBuildRelease`. Le symbole cr_example est présent uniquement dans la bibliothèque Debug avant suppression des symboles. Les tests instrumentés ont été compilés. Leur exécution via ADB reste à vérifier.

**Essai manuel réussi sur Xiaomi 2312DRAABG, Android 15 (API 35), ARM64.** Le propriétaire a confirmé le bon fonctionnement du scénario proposé sur la version 0.2.0-dev.1 du [commit 59804d2](https://github.com/CorvusSoftware/CorvusRetro/commit/59804d244810d68bbe0dc3bcf45636f8ceb78861dfc178328198cbffa3f33dea). Le scénario couvre le démarrage à la trame 1, le maintien de la pause pendant la rotation, la reprise à la trame 2, le passage en arrière-plan, le retour à l’application, la fermeture et la relance. La [CI ARM64](https://github.com/CorvusSoftware/CorvusRetro/actions/runs/52535995640) a réussi. Le contrôle sur téléphone porte sur le cœur synthétique.
