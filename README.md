<div align="center">

<a href="https://github.com/CorvusSoftware">
  <img src="https://github.com/CorvusSoftware.png" alt="Logo de CorvusSoftware" width="112" height="112">
</a>

# CorvusRetro

**Frontend universel d'émulation rétro multicœur · Android natif**

*Une application, des cœurs indépendants, une expérience unifiée.*

![Android](https://img.shields.io/badge/Android-8.1%2B%20%7C%20ARM64-3DDC84?style=plastic&logo=android&logoColor=white)
![Kotlin](https://img.shields.io/badge/Kotlin-2.2.21-7F52FF?style=plastic&logo=kotlin&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-26-F34B7D?style=plastic&logo=cplusplus&logoColor=white)
![Rust](https://img.shields.io/badge/Rust-1.88.0-DEA584?style=plastic&logo=rust&logoColor=white)

![Jetpack Compose](https://img.shields.io/badge/Jetpack%20Compose-1.9.5-4285F4?style=plastic&logo=jetpackcompose&logoColor=white)
![Vulkan](https://img.shields.io/badge/Vulkan-Rendu%20natif-AC162C?style=plastic&logo=vulkan&logoColor=white)
![Gradle](https://img.shields.io/badge/Gradle-8.13-02303A?style=plastic&logo=gradle&logoColor=white)
[![License AGPL v3 only](https://img.shields.io/badge/License-AGPL--3.0--only-663399?style=plastic&logo=gnu&logoColor=white)](LICENSE)

**[Publications](https://github.com/CorvusSoftware/CorvusRetro/releases) · [Roadmap](ROADMAP.md) · [Documentation](docs/) · [Contribuer](CONTRIBUTING.md) · [Signaler un problème](https://github.com/CorvusSoftware/CorvusRetro/issues)**

</div>

---

## À propos

**CorvusRetro** est un projet d'application native dédiée à l'émulation des consoles rétro. Il réunit des cœurs indépendants derrière une interface commune, avec Android comme première plateforme cible.

L'application est conçue comme un frontend universel. Le projet **[CorvusCore](https://github.com/CorvusSoftware/CorvusCore)** en est le premier fournisseur de cœurs, mais n'est pas une dépendance obligatoire. Les développeurs tiers doivent pouvoir intégrer leurs propres cœurs via un contrat public, documenté et versionné, sous réserve de compatibilité technique et de licence. Chaque cœur reste responsable de son modèle matériel et de son exécution. CorvusRetro prend en charge l'expérience utilisateur et les services natifs dont les cœurs ont besoin.

Le [SDK en préversion](sdk/README.md) permet de tester un cœur indépendant. Le [test Game Boy Color avec RavenCore](docs/integration.md) fonctionne sur Linux. L'APK de développement ARM64 permet d'[ouvrir un fichier CGB avec CorvusCore](docs/cgb.md). La validation sur téléphone reste en cours. Les sauvegardes ne sont pas encore persistantes.

## Expérience et principes

| Domaine | Orientation du projet |
| --- | --- |
| Interface | Expérience Android native, adaptative et cohérente sur téléphone, tablette et appareil pliable |
| Émulation | Intégration de cœurs indépendants via leur ABI C existante, selon leurs capacités |
| Commandes | Entrées tactiles, manettes et dispositions adaptées aux consoles |
| Audio et vidéo | Présentation native, surfaces adaptées aux écrans des consoles, synchronisation et faible latence |
| Personnalisation | Paramètres et apparence de l'interface, sans dépendance au modèle matériel d'un cœur |
| Succès | Succès RetroAchievements optionnels, indépendants de la provenance des cœurs |
| Sauvegardes | Sauvegardes de jeu et états instantanés distincts, avec intégrité et maîtrise des données |
| Fichiers | Ouverture des fichiers sélectionnés par l'utilisateur via le sélecteur système Android |
| Confidentialité | Fonctionnement local, sans compte obligatoire ni base de données SQL |

> Ce tableau présente les objectifs permanents du projet, et non la liste des fonctions déjà disponibles. Ce README décrit l'identité et l'architecture pérennes de CorvusRetro ; les consoles prises en charge, les appareils compatibles et les fonctionnalités livrées sont précisés dans les notes des versions publiées.

## Architecture

```text
Interface Android (Kotlin / Jetpack Compose)
                  │
                  ▼
             JNI / C++
                  │
                  ▼
            Hôte multicœur
           /       │       \
          /        ▼        \
      Vulkan      ABI C      Oboe
      Shaders       │        Audio
                    ▼
      Cœurs d'émulation indépendants

      Rust : validation et persistance
```

Le frontend ne réimplémente pas les cœurs et ne dépend pas de leurs détails internes. Les échanges utilisent des contrats explicites et versionnés. Le rendu natif est séparé de l'interface Android ; les frontières entre langages sont conçues pour limiter les appels et copies inutiles.

### Organisation du dépôt

| Dossier | Responsabilité |
| --- | --- |
| [app/](app/) | Point d'entrée et assemblage de l'application |
| [features/](features/) | Fonctionnalités et écrans classés par responsabilité |
| [android/](android/) | Design, navigation, cycle de vie, fichiers, paramètres et intégration Android |
| [native/](native/) | Hôte des cœurs, JNI, rendu, audio, cadence et transmission des commandes |
| [rust/](rust/) | Validation des données et persistance sécurisée |
| [sdk/](sdk/) | Contrat public et intégration des cœurs externes |
| [retroachievements/](retroachievements/) | Module autonome de succès RetroAchievements |
| [tests/](tests/) | Vérifications de la toolchain, contrats et intégration |
| [benchmarks/](benchmarks/) | Mesures reproductibles de performance |
| [tools/](tools/) | Outils de développement et de validation |
| [gradle/](gradle/) | Configuration de compilation Android |
| [docs/](docs/) | Documentation, décisions et preuves techniques |
| [.github/](.github/) | Intégration continue et modèles de contribution |

## Publications et installation

Les distributions officielles, lorsqu'elles sont disponibles, se trouvent dans les **[Releases GitHub](https://github.com/CorvusSoftware/CorvusRetro/releases)**. Consultez les notes de publication pour connaître les plateformes, les exigences techniques et les limitations de chaque version.

Utilisez uniquement des jeux et fichiers que vous êtes autorisé à utiliser. Exportez vos sauvegardes avant une désinstallation ou un changement de version nécessitant une migration.

## Développement

La chaîne de compilation cible Gradle Kotlin DSL, Android NDK, CMake/Ninja et Cargo. Python est réservé à l'outillage et aux vérifications.

Consulter la [fiche de compilation](docs/toolchain.md) pour les prérequis et les commandes. Le [guide de la session de contrôle](docs/session.md) décrit le lancement du paysage synthétique, les tests de pause et de reprise et les limites de cette version de développement.

Les contributions respectent les règles du projet dans [AGENTS.md](AGENTS.md) : responsabilité unique des modules, compatibilité ABI, tests de régression, sécurité et performances mesurées.

## Sécurité, confidentialité et droits

CorvusRetro ne fournit ni jeux, ni ROMs commerciales, ni BIOS ou firmware propriétaire. Il ne contient pas de bibliothèque ou de catalogue de jeux intégré et n'assure pas le téléchargement de jeux. L'utilisateur sélectionne ses propres fichiers.

Le code original de CorvusRetro est distribué sous [GNU Affero General Public License version 3 uniquement](LICENSE) (SPDX : `AGPL-3.0-only`).

RetroAchievements est le seul service de succès en ligne prévu. Son utilisation est facultative et nécessite l'accord de l'utilisateur et un compte RetroAchievements ; l'émulation locale reste indépendante du service.

CorvusRetro est indépendant des fabricants de consoles et n'est affilié à aucun d'entre eux. Les marques et contenus tiers appartiennent à leurs titulaires respectifs. Les conditions de licence et les attributions applicables aux composants doivent être respectées lors de toute intégration ou distribution.

---

<div align="center">

<sub>Développé en open source par <a href="https://github.com/CorvusSoftware">CorvusSoftware</a> · Universalité · Précision · Portabilité</sub>

</div>
