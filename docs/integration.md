# Phase 2 - État des contrats d'intégration

## Premier fournisseur examiné

L'examen porte sur [RavenHybride à la révision ee2d864](https://github.com/GhostPunishR/RavenHybride/tree/ee2d86460b5a5d8fe1f30754e6646331d4ac2e1f). Aucun fichier de ce dépôt n'a été importé.

- La [cible CMake raven_cgb](https://github.com/GhostPunishR/RavenHybride/blob/ee2d86460b5a5d8fe1f30754e6646331d4ac2e1f/cores/cgb/CMakeLists.txt) construit une bibliothèque statique et expose les en-têtes C++ de son dossier source pendant le build.
- La [feuille de route](https://github.com/GhostPunishR/RavenHybride/blob/ee2d86460b5a5d8fe1f30754e6646331d4ac2e1f/ROADMAP.md) précise que le test d'intégration appelle le cœur directement en C++. L'interface C reste à stabiliser.
- La [preuve C++/Rust](https://github.com/GhostPunishR/RavenHybride/blob/ee2d86460b5a5d8fe1f30754e6646331d4ac2e1f/docs/phase0.md) teste une rotation d'entier. Elle ne fournit aucune fonction de gestion de session CGB.

Aucun contrat C public versionné de session CGB n'a été identifié dans cette révision. Les symboles de création et de fermeture, les capacités, les entrées, les sorties, la propriété des buffers et les erreurs restent à examiner lorsque des en-têtes canoniques seront disponibles. Une extension de fichier ou la présence de la cible CMake ne suffit pas à valider un cœur.

## SDK autonome et conformité

Le [SDK en préversion](../sdk/README.md) définit l'ABI C v1 côté hôte. Sur Linux x86-64 avec GCC 14.2, CMake 3.22.1 et Ninja, `tools/check-sdk.sh` passe avec ASan, LSan et UBSan. Le test lie un fournisseur C11 compilé séparément. Il contrôle notamment les refus de version et de capacité, les lectures facultatives, les limites des tampons, les erreurs partielles, 1 000 cycles et la fermeture concurrente.

Le registre accepte uniquement des tables liées à la compilation. Pour chaque nouveau fournisseur, vérifier l'origine, la révision, l'architecture cible, la licence et les notices avant de construire. Pour une archive, vérifier son empreinte publiée avant extraction. Le processus de compilation exécute du code du fournisseur et exige un dépôt de confiance.

## Essai facultatif avec RavenCore GBC

La cible statique `RavenCore::ravenemu_c_api` de RavenCore 0.19.0 expose [bridge.h](https://github.com/GhostPunishR/RavenCore/blob/48cfb55eedbce6b526abcabc5c5d5d7e13e96ca2/sdk/include/ravenemu/bridge.h). Son API 0 fournit des fonctions séparées pour chaque bouton, le pas vidéo et la récupération audio. L'[adaptateur de test](../tests/integration/ravencore_gbc.cpp) vérifie la version de l'API puis de la bibliothèque avant enregistrement. Il regroupe ces appels par trame et conserve l'ordre des huit bits de RAVENEMU_UP à RAVENEMU_SELECT. La lecture facultative utilise la carte virtuelle GBC de RavenCore sous 0x34000. Les zones indisponibles peuvent donner une lecture courte, rejetée par l'hôte.

Depuis la racine de RavenRetro, avec les prérequis du SDK, puis pour la compilation croisée avec ANDROID_HOME et le NDK 28.2.13676358 configurés, exécuter les commandes suivantes.

```sh
git clone https://github.com/GhostPunishR/RavenCore.git ../RavenCore
git -C ../RavenCore switch --detach 48cfb55eedbce6b526abcabc5c5d5d7e13e96ca2
tools/check-ravencore.sh ../RavenCore host
build/sdk/with-gbc/gbc
tools/check-ravencore.sh ../RavenCore arm64
```

Le script refuse une autre révision ou un arbre modifié. Il construit RavenCore en Release sans libretro. Sur Linux, le test C officiel ravenemu_c_api et les tests conformance et gbc passent. Les sanitizers instrumentent le fournisseur synthétique, l'hôte et l'adaptateur. La bibliothèque RavenCore reste en Release sans instrumentation.

Le [scénario](../tests/integration/gbc_test.cpp) génère en mémoire un programme original de 32 Kio sans jeu commercial ni BIOS. Pendant 60 trames, la WRAM contient 0x5A en 0xC123 et reflète l'alternance de la touche A en 0xC124. Le pas est refusé en pause, puis une trame supplémentaire passe après reprise avant fermeture.

| Mesure sur les 60 premières trames | Résultat |
| --- | --- |
| Format vidéo et fréquence nominale annoncée | 160 x 144 à 59,7275 Hz |
| Sortie audio | 65 834 valeurs PCM16 stéréo à 32 768 Hz |

Ces contrôles ne mesurent ni la vitesse réelle ni la qualité sonore. Les deux exécutables de test sont compilés et liés pour Android arm64-v8a API 27. Leur exécution sur téléphone reste à vérifier. L’[essai manuel de l’APK Debug de phase 2](session.md) a validé le cycle JNI avec le fournisseur synthétique, notamment lors de la rotation et du passage en arrière-plan.

RavenCore est limité à cet essai local. Avant toute redistribution, examiner la [licence AGPL-3.0-only](https://github.com/GhostPunishR/RavenCore/blob/48cfb55eedbce6b526abcabc5c5d5d7e13e96ca2/LICENSE) et les [notices](https://github.com/GhostPunishR/RavenCore/blob/48cfb55eedbce6b526abcabc5c5d5d7e13e96ca2/NOTICE.md), notamment les obligations relatives aux palettes et aux glyphes.
