# Compilation et sondes Android

La phase 0 reste ouverte jusqu'à la validation des trois sondes sur un appareil ARM64 réel. Cette application de diagnostic ne lance aucun cœur. Le nom de package est `io.github.ghostpunishr.ravenretro`. Le module `:app` assemble le pont Kotlin, la bibliothèque JNI `raven` et la crate privée `raven-validation`. La cible unique est `arm64-v8a`. Le minimum API 27 permet d'utiliser AAudio directement avec les correctifs d'Android 8.1. Il reste à tester sur matériel. Compilation et cible API 36.

## Matrice Linux x86-64

| Composant | Version et origine |
| --- | --- |
| [Temurin](https://adoptium.net/temurin/releases/) | JDK 21.0.13.1+2 local, 21.0.8+9 en CI, bytecode JVM 17 |
| [Gradle](https://gradle.org/release-checksums/) | 8.13, SHA-256 de la distribution dans gradle/wrapper/gradle-wrapper.properties et du JAR dans le workflow |
| [AGP](https://developer.android.com/build/releases/agp-8-13-0-release-notes) et [Kotlin](https://kotlinlang.org/docs/releases.html) | 8.13.2 et 2.2.21, JUnit 4.13.2 |
| [SDK](https://developer.android.com/tools/sdkmanager) | Platform 36 révision 2, Build Tools 35.0.0, adb 37.0.4 local |
| [NDK](https://developer.android.com/ndk/downloads/revision_history) | r28c (28.2.13676358), Clang 19.0.1 et libc++, glslc et spirv-val du NDK |
| CMake et Ninja du SDK | 3.22.1 et 1.10.2 |
| [Rust et Cargo](https://releases.rs/docs/1.88.0/) | 1.88.0, édition 2024, cible aarch64-linux-android, verrou rust/Cargo.lock |

Le catalogue réserve [Compose UI](https://developer.android.com/jetpack/androidx/releases/compose-ui) 1.9.5, [Navigation 3](https://developer.android.com/jetpack/androidx/releases/navigation3) 1.0.0 et [Material 3 Adaptive](https://developer.android.com/jetpack/androidx/releases/compose-material3-adaptive) 1.2.0. Les trois dépendances ont été résolues ensemble aux versions indiquées et ont passé le contrôle des métadonnées AAR. Leur intégration dans une interface reste à tester. La sonde utilise une activité Android sans dépendance d'interface additionnelle.

## Depuis un checkout propre

Prévoir Git, Python 3, un compilateur hôte C++20 avec UBSan, rustup, le JDK et les outils en ligne de commande Android. Définir JAVA_HOME et ANDROID_HOME. Ajouter le JDK, Cargo, sdkmanager et adb au PATH. Vérifier les licences du SDK. Un accès réseau est nécessaire au premier build.

```sh
sdkmanager 'platform-tools' 'platforms;android-36' 'build-tools;35.0.0' 'ndk;28.2.13676358' 'cmake;3.22.1'
python3 tools/check-tree.py
tools/check-host.sh
./gradlew :app:assembleDebug :app:testDebugUnitTest :app:lintDebug
```

Le contrôle des sources signale des motifs courants de secrets sans afficher les valeurs. Il ne garantit pas leur absence. CMake génère et valide le shader de test pour Vulkan 1.0 pendant la compilation native. Aucun rendu n'est demandé. Le mode expérimental `-std=c++2c` et la valeur de `__cplusplus` sont contrôlés, sans garantie de prise en charge complète de C++26. Le test hôte C++20 couvre uniquement l'ABI, y compris les refus de taille, version, rappel et réponse.

Pour reproduire le contrôle des versions AndroidX sans modifier le contenu de l'APK de diagnostic, exécuter séparément la commande suivante. Le script d'initialisation ajoute les trois bibliothèques uniquement à cette invocation Gradle.

```sh
./gradlew -I tools/check-androidx.gradle :app:checkDebugAarMetadata :app:dependencies --configuration debugRuntimeClasspath
```

## Sur appareil de test ARM64

Utiliser un téléphone physique de test avec le débogage USB autorisé. Si plusieurs appareils sont connectés, définir ANDROID_SERIAL pour désigner la cible. La commande installe ou met à jour l'APK de développement, arrête l'instance précédente et lance les sondes. Utiliser uniquement un APK de confiance.

```sh
adb devices
tools/check-device.sh
```

Depuis la racine du dépôt sous Linux, on peut aussi fournir le chemin de l'APK en argument. Le script affiche son SHA-256, puis filtre les messages RavenProbe par heure de démarrage et identifiant du processus. Il renvoie zéro uniquement pour trois réponses OK. En cas d'échec, vérifier l'écran et les codes affichés. Le contrôle de la propriété ro.kernel.qemu écarte les émulateurs qui se déclarent comme tels. Il faut confirmer séparément que la cible est un appareil physique.

Vérifier sur l'écran les trois résultats de cette exécution. Consigner le modèle, la version Android, la révision Git et les codes sans identifiant personnel. Zéro donne OK. Une erreur JNI indique un chargement impossible ou une réponse invalide. Les codes privés de l'ABI vont de -1 à -4 (voir native/jni/abi_probe.h). Vulkan renvoie un VkResult après tentative de création d'une instance et d'un appareil avec file graphique. AAudio renvoie un aaudio_result_t après essai de sortie PCM silencieuse avec progression du compteur de trames. Le délai de progression est d'une seconde. Ce test ne mesure ni latence ni qualité audio.

## Résultats locaux sur la base de 153f5eb

- Rustfmt et Clippy réussis, deux tests Rust et un exécutable de contrôle C++ avec UBSan réussis. Format C++ vérifié avec clang-format du NDK.
- Wrapper Gradle 8.13 avec cache local, assemblage debug et deux tests Kotlin réussis. Android Lint a relevé zéro erreur et six avertissements (versions plus récentes, ChromeOS x86-64, règles de sauvegarde et icône).
- Bibliothèque ARM64 compilée avec Clang 19, symbole JNI présent, shader compilé et validé par spirv-val. Signature de débogage contrôlée avec apksigner, alignement ZIP et segments ELF de 16 Kio vérifiés.
- SHA-256 de l'APK de cet essai uniquement, variable avec la clé de débogage locale et le build : `d4184da40ef7f3337484f2720cc6429e5d0d97a59104b3ee41e6903f9d24a6b6`.
- Aucun appareil connecté selon adb. Exécution de la chaîne JNI, Vulkan et AAudio sur matériel à confirmer.

## GitHub Actions

Le [workflow Android ARM64 du commit 4341ffe](https://github.com/GhostPunishR/RavenRetro/actions/runs/52494721610) a réussi sur Ubuntu 24.04. Il a vérifié les sources, le wrapper, les tests hôtes, le format C++, l'assemblage debug, les tests Kotlin et Android Lint. Le dépôt utilise le format Git SHA-256. Conserver une version de checkout compatible avec les identifiants de commit à 64 chiffres hexadécimaux.
