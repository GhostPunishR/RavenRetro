# Contrats d'intégration des cœurs

## CorvusCore CGB, ABI C v1

CorvusCore est le même dépôt que l'ancien RavenHybride. Le frontend conserve la révision épinglée 634de201b303c0905781c71b588eb2c714ccf304 ; les symboles `raven_cgb_*`, constantes `RAVEN_CGB_*`, en-têtes `ravenhybride/` et cibles d'archives restent ceux de cette révision. Leur renommage chez le fournisseur n'autorise pas une mise à niveau implicite de l'ABI ou du cœur.

L'examen initial de [ee2d864](https://github.com/CorvusSoftware/CorvusCore/tree/ee2d86460b5a5d8fe1f30754e6646331d4ac2e1f) précédait l'[ajout du SDK C](https://github.com/CorvusSoftware/CorvusCore/commit/f34fdfc8b63a307c3454a73aa4f9fe2fb63bbb2f). À la révision b5a52b1, CorvusCore expose une ABI C v1 via la cible statique `raven_cgb_sdk`. Utiliser directement [l'en-tête public](https://github.com/CorvusSoftware/CorvusCore/blob/b5a52b1c1c218d19efe143e922538d1033f73daa/sdk/include/ravenhybride/cgb.h) et suivre [les règles du SDK](https://github.com/CorvusSoftware/CorvusCore/blob/b5a52b1c1c218d19efe143e922538d1033f73daa/docs/cgb-sdk.md).

L'[intégration de phase 3](cgb.md) applique les règles suivantes.

- Contrôler `raven_cgb_abi_version()`. CorvusCore copie la ROM lors de la création du handle. CorvusRetro sépare création et chargement. Différer la création du handle CGB jusqu'au chargement et le détruire une seule fois.
- Transmettre les huit boutons groupés. Respecter le budget de `raven_cgb_run_frame` et distinguer VBlank, limite atteinte, STOP et défaut. Seule une trame achevée doit incrémenter le compteur de l'hôte.
- Convertir les 160 × 144 pixels RGB555 en ARGB8888. Le PCM16 stéréo à 48 kHz est compté en paires côté CorvusCore et en valeurs individuelles côté CorvusRetro.
- Les blocs d'état, de RAM batterie et de RTC sont opaques. L'interface examinée ne permet pas de déclarer la capacité facultative de lecture mémoire du SDK CorvusRetro.

La [CI de CorvusCore](https://github.com/CorvusSoftware/CorvusCore/actions/runs/53197042537) a réussi sous Linux avec le [test C17](https://github.com/CorvusSoftware/CorvusCore/blob/b5a52b1c1c218d19efe143e922538d1033f73daa/tests/sdk/cgb_sdk_test.c) et en compilation Android ARM64 avec `BUILD_TESTING=OFF`. Le projet demande CMake 4.2 au minimum. CorvusRetro utilise CMake 3.22.1. La révision Android retenue est 634de20. Les sources de CorvusCore restent dans leur propre dépôt.

## SDK autonome et conformité

Le [SDK en préversion](../sdk/README.md) définit l'ABI C v1 côté hôte. Sur Linux x86-64 avec GCC 14.2, CMake 3.22.1 et Ninja, `tools/check-sdk.sh` passe avec ASan, LSan et UBSan. Le test lie un fournisseur C11 compilé séparément. Il contrôle notamment les refus de version et de capacité, les lectures facultatives, les limites des tampons, les erreurs partielles, 1 000 cycles et la fermeture concurrente.

Le registre accepte uniquement des tables liées à la compilation. Pour chaque nouveau fournisseur, vérifier l'origine, la révision, l'architecture cible, la licence et les notices avant de construire. Pour une archive, vérifier son empreinte publiée avant extraction. Le processus de compilation exécute du code du fournisseur et exige un dépôt de confiance.

## Essai facultatif avec RavenCore GBC

La cible statique `RavenCore::ravenemu_c_api` de RavenCore 0.19.0 expose [bridge.h](https://github.com/GhostPunishR/RavenCore/blob/48cfb55eedbce6b526abcabc5c5d5d7e13e96ca2/sdk/include/ravenemu/bridge.h). Son API 0 fournit des fonctions séparées pour chaque bouton, le pas vidéo et la récupération audio. L'[adaptateur de test](../tests/integration/ravencore_gbc.cpp) vérifie la version de l'API puis de la bibliothèque avant enregistrement. Il regroupe ces appels par trame et conserve l'ordre des huit bits de RAVENEMU_UP à RAVENEMU_SELECT. La lecture facultative utilise la carte virtuelle GBC de RavenCore sous 0x34000. Les zones indisponibles peuvent donner une lecture courte, rejetée par l'hôte.

Depuis la racine de CorvusRetro, avec les prérequis du SDK, puis pour la compilation croisée avec ANDROID_HOME et le NDK 28.2.13676358 configurés, exécuter les commandes suivantes.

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
