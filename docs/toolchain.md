# Compilation et sondes Android

La phase 0 a été validée historiquement sous l'ancien nom, sur la configuration ARM64 décrite ci-dessous. Le nouveau nom de package est `io.github.corvussoftware.corvusretro`. Le module `:app` assemble le pont Kotlin, la bibliothèque JNI `corvusretro` et la crate privée `corvusretro-validation`. La cible unique est `arm64-v8a`. Le minimum API 27 permet d'utiliser AAudio directement avec les correctifs d'Android 8.1. Il reste à tester sur matériel. Compilation et cible API 36.

L'identifiant Android a changé lors du renommage CorvusRetro : un APK portant le nouveau package s'installe séparément de l'ancien et ne récupère pas automatiquement ses réglages ou données. Les preuves et empreintes d'APK historiques restent associées aux commits d'origine, pas à un build renommé.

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

Le catalogue réserve [Compose UI](https://developer.android.com/jetpack/androidx/releases/compose-ui) 1.9.5, [Navigation 3](https://developer.android.com/jetpack/androidx/releases/navigation3) 1.0.0 et [Material 3 Adaptive](https://developer.android.com/jetpack/androidx/releases/compose-material3-adaptive) 1.2.0. Les trois dépendances ont été résolues ensemble aux versions indiquées et ont passé le contrôle des métadonnées AAR. Leur intégration dans une interface reste à tester. Depuis la phase 1, les bibliothèques d'interface sont intégrées dans le module app.

## Depuis un checkout propre

Prévoir Git, Python 3, un compilateur hôte C++20 avec UBSan, rustup, le JDK et les outils en ligne de commande Android. Définir JAVA_HOME et ANDROID_HOME. Ajouter le JDK, Cargo, sdkmanager et adb au PATH. Vérifier les licences du SDK. Un accès réseau est nécessaire au premier build.

```sh
sdkmanager 'platform-tools' 'platforms;android-36' 'build-tools;35.0.0' 'ndk;28.2.13676358' 'cmake;3.22.1'
python3 tools/check-tree.py
tools/check-host.sh
python3 -m pip install cmake==4.2.3 ninja==1.13.0
tools/prepare-corvuscore.sh
./gradlew :app:assembleDebug :app:testDebugUnitTest :app:lintDebug
```

Depuis la phase 3, CMake 4.2.3 construit le [SDK CGB externe](cgb.md) dans build/corvuscore. Gradle conserve CMake 3.22.1 pour l'application. Après nettoyage de build/corvuscore, relancer la préparation. Pour compiler uniquement la scène de contrôle sans CorvusCore ni Oboe, omettre la préparation et utiliser `./gradlew -PwithCorvusCore=false :app:assembleDebug`.

Le contrôle des sources signale des motifs courants de secrets sans afficher les valeurs. Il ne garantit pas leur absence. CMake génère et valide le shader de test pour Vulkan 1.0 pendant la compilation native. Aucun rendu n'est demandé. Le mode expérimental `-std=c++2c` et la valeur de `__cplusplus` sont contrôlés, sans garantie de prise en charge complète de C++26. Le test hôte C++20 couvre uniquement l'ABI, y compris les refus de taille, version, rappel et réponse.

La tâche `:app:testDebugUnitTest` construit aussi une bibliothèque Linux x86-64 dans `app/build/test-jni/` avec le Clang du NDK et les en-têtes JNI du JDK. Le test Kotlin `NativeBridgeTest` charge cette bibliothèque avec les contrôles JNI de la JVM activés. Il exécute le point d'entrée natif, la validation Rust et le rappel C++. Seules les fonctions Vulkan et AAudio sont remplacées dans ce test. Elles renvoient deux erreurs distinctes pour détecter une inversion de résultats. Ces remplacements sont absents de la bibliothèque Android.

Les dépendances AndroidX sont désormais déclarées directement dans le catalogue et le module app. Contrôler leur résolution avec la commande suivante.

```sh
./gradlew :app:checkDebugAarMetadata :app:dependencies --configuration debugRuntimeClasspath
```

## Sur appareil de test ARM64

### Depuis le téléphone

Ouvrir CorvusRetro sur un appareil ARM64 physique puis choisir **Diagnostic**. La version 0.0.0-dev.2 affiche directement les sondes. Attendre la fin des vérifications et toucher **Copier le rapport**. Le rapport contient la version de CorvusRetro, le fabricant, le modèle, la version Android, le niveau API, l'ABI principale et les résultats affichés. L'application copie le texte uniquement sur demande, sans envoi réseau ni collecte de numéro de série. Conserver les erreurs éventuelles. La sortie audio est silencieuse.

### Avec ADB sous Linux

Utiliser un téléphone physique de test avec le débogage USB autorisé. Si plusieurs appareils sont connectés, définir ANDROID_SERIAL pour désigner la cible. La commande installe ou met à jour l'APK de développement, arrête l'instance précédente et lance les sondes. Utiliser uniquement un APK de confiance.

```sh
adb devices
tools/check-device.sh
```

Depuis la racine du dépôt sous Linux, on peut aussi fournir le chemin de l'APK en argument. Le script affiche son SHA-256, puis filtre les messages CorvusRetroProbe par heure de démarrage et identifiant du processus. Il renvoie zéro uniquement pour trois réponses OK. En cas d'échec, vérifier l'écran et les codes affichés. Le contrôle de la propriété ro.kernel.qemu écarte les émulateurs qui se déclarent comme tels. Il faut confirmer séparément que la cible est un appareil physique.

Vérifier sur l'écran les trois résultats de cette exécution. Consigner le modèle, la version Android, la révision Git et les codes sans identifiant personnel. Zéro donne OK. Une erreur JNI indique un chargement impossible ou une réponse invalide. Les codes privés de l'ABI vont de -1 à -4 (voir native/jni/abi_probe.h). Vulkan renvoie un VkResult après tentative de création d'une instance et d'un appareil avec file graphique. AAudio renvoie un aaudio_result_t après essai de sortie PCM silencieuse avec progression du compteur de trames. Le délai de progression est d'une seconde. Ce test ne mesure ni latence ni qualité audio.

## Résultats locaux sur la base de 153f5eb

- Rustfmt et Clippy réussis, deux tests Rust et un exécutable de contrôle C++ avec UBSan réussis. Format C++ vérifié avec clang-format du NDK.
- Wrapper Gradle 8.13 avec cache local, assemblage debug et deux tests Kotlin réussis. Android Lint a relevé zéro erreur et six avertissements (versions plus récentes, ChromeOS x86-64, règles de sauvegarde et icône).
- Bibliothèque ARM64 compilée avec Clang 19, symbole JNI présent, shader compilé et validé par spirv-val. Signature de débogage contrôlée avec apksigner, alignement ZIP et segments ELF de 16 Kio vérifiés.
- SHA-256 de l'APK de cet essai uniquement, variable avec la clé de débogage locale et le build : `d4184da40ef7f3337484f2720cc6429e5d0d97a59104b3ee41e6903f9d24a6b6`.
- Aucun appareil connecté selon adb. Le premier essai physique est documenté séparément.

## GitHub Actions

Le [workflow Android ARM64 du commit 4341ffe](https://github.com/CorvusSoftware/CorvusRetro/actions/runs/52494721610) a réussi sur Ubuntu 24.04. Il a vérifié les sources, le wrapper, les tests hôtes, le format C++, l'assemblage debug, les tests Kotlin et Android Lint. Le dépôt utilise le format Git SHA-256. Conserver une version de checkout compatible avec les identifiants de commit à 64 chiffres hexadécimaux.

## Vérification locale de 0.0.0-dev.2

Les trois tests JVM, dont NativeBridgeTest, les deux tests Rust et le test hôte C++ ont réussi. Lint a signalé six avertissements et aucune erreur. L'APK de débogage a passé apksigner et zipalign avec alignement 16 Kio. La bibliothèque ARM64 embarquée a la même empreinte que celle du premier APK. Les contrôles locaux ne couvrent pas les interactions physiques.

SHA-256 de cet APK local uniquement : `6a4b05c21a6f796eba999ed109707d879a1000a11fb85efef818edfa293153f4`.

<a id="essai-arm64-sur-telephone"></a>

## Essai ARM64 sur téléphone

**PASS pour la phase 0.** Rapport transmis par le propriétaire après installation de la version de développement issue du [commit ab6ed00](https://github.com/CorvusSoftware/CorvusRetro/commit/ab6ed00c60faeed2c9205ecbb3aded3bd2f651e35aff74767628b2ae5e73e15d). La [CI correspondante](https://github.com/CorvusSoftware/CorvusRetro/actions/runs/52496585936) a réussi.

```text
RavenRetro 0.0.0-dev.2
Xiaomi 2312DRAABG
Android 15 (API 35) · arm64-v8a
JNI / C++ / Rust OK
Vulkan OK
AAudio OK
```

Cette observation confirme le trajet JNI et le rappel Rust, la création du périphérique Vulkan et la progression d'un flux silencieux sur ce téléphone. Elle ne mesure pas la latence et ne couvre ni les autres appareils ni la nouvelle surface de la phase 1.
