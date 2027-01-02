# ROADMAP.md - CorvusRetro

Feuille de route de développement de CorvusRetro, frontend d'émulation rétro multicœur natif, avec Android comme première plateforme. Le projet est distribué sous [AGPL-3.0-only](LICENSE).

Cette feuille de route décrit les objectifs, pas des fonctionnalités déjà implémentées. Le [README](README.md) présente l'identité stable du projet ; les décisions évolutives, les limites, les preuves et les versions publiées sont documentées séparément. Les règles de contribution se trouvent dans [AGENTS.md](AGENTS.md).

## 1. Objectif et périmètre

Construire un frontend universel, indépendant de la logique matérielle des consoles. CorvusCore est le premier fournisseur de cœurs mais ne constitue pas une dépendance obligatoire : des développeurs externes doivent pouvoir intégrer leurs propres cœurs via le contrat d'intégration public, dans le respect des licences compatibles.

- Android natif en premier, ARM64 prioritaire. Téléphones, tablettes et appareils pliables pris en compte.
- Kotlin, Jetpack Compose, Material 3 Adaptive et Navigation 3 pour l'expérience Android.
- C++26 pour l'hôte natif, la présentation GPU, l'audio et la coordination des sessions. Rust, édition 2024, pour les frontières de validation et de persistance justifiées.
- Vulkan, GLSL compilé en SPIR-V, Oboe/AAudio, Gradle Kotlin DSL, Android NDK, CMake/Ninja et Cargo. Python limité aux outils, tests et benchmarks.
- Utilisation de l'ABI C publique existante de chaque cœur, sans recopier son implémentation ou inventer un second modèle matériel. Les contrats et artefacts des cœurs sont versionnés dans leurs dépôts respectifs.
- Aucun SQL, SQLite, Room, service de base de données, compte obligatoire, catalogue ou bibliothèque de jeux intégrée. Aucun jeu, ROM commerciale, BIOS, firmware propriétaire, service de téléchargement de jeux ou acquisition automatique de contenu.
- Ouverture de fichiers sélectionnés par l'utilisateur via le Storage Access Framework (SAF). Réglages DataStore, sauvegardes et états instantanés dans des fichiers.
- Module universel de succès optionnel, indépendant de la provenance des cœurs. RetroAchievements, intégré via sa bibliothèque officielle rcheevos (rc_client), est l'unique fournisseur. L'émulation locale reste fonctionnelle sans compte, connexion ni service de succès.
- Aucune réécriture anticipée des cœurs, aucun JIT frontend, aucun backend supplémentaire sans besoin démontré, aucune nouvelle plateforme avant la validation Android.

La priorité est une première expérience de bout en bout fiable, puis l'intégration progressive des autres cœurs. La précision matérielle appartient au cœur ; CorvusRetro doit préserver ses contrats, son temps émulé et ses données.

## 2. Vue d'ensemble des phases

| Phase | Objectif | Condition déterminante | État |
| --- | --- | --- | --- |
| 0 | Toolchain et fondations | Build Android reproductible et preuve interlangage sur ARM64 | [Validée sur Xiaomi](docs/toolchain.md#essai-arm64-sur-telephone) |
| 1 | Socle Android et frontière JNI | Interface minimale et cycle de vie vérifiés avec un hôte synthétique | [Validée sur Xiaomi](docs/session.md) |
| 2 | Hôte multicœur, ABI C et SDK public | Session sûre et conformité d'un cœur externe indépendant | [Validée sur Xiaomi](docs/session.md) |
| 3 | Première session réelle (CGB en priorité) | Premier cœur intégré : fichier, vidéo, audio, commandes, pause | [Essai Android à réaliser](docs/cgb.md) |
| 4 | Persistance, sauvegardes et reprise | Sauvegarde/restauration fiable, intégrité et erreurs vérifiées | À faire |
| 5 | Expérience Android complète | Navigation, contrôles, paramètres, skins et diagnostics cohérents | À faire |
| 6 | Audio, vidéo et performance | Mesures sur appareils réels et stabilité prolongée | À faire |
| 7 | Intégration progressive des cœurs | Chaque cœur supplémentaire satisfait la matrice de compatibilité | À faire |
| 7 bis | Succès universels et RetroAchievements | Module optionnel validé sur un premier cœur compatible ; conformité Hardcore séparée | À faire |
| 8 | Robustesse, sécurité et compatibilité Android | Environnement de distribution validé, absence de défaut bloquant | À faire |
| 9 | Distribution initiale Android | APK signé, sources correspondantes, documentation et CI vérifiées | À faire |
| 10 | Évolution maîtrisée | Améliorations justifiées par les mesures et besoins réels | Conditionnelle |

Le premier essai ARM64 a validé les fondations sur un Xiaomi 2312DRAABG sous Android 15. Les autres configurations restent à caractériser.

Les phases sont séquentielles pour les dépendances structurantes. Les tests de sécurité, la documentation et les mesures utiles sont réalisés tout au long du développement, pas reportés à la fin. Les phases 4 à 8 peuvent comporter des incréments successifs une fois leurs prérequis fonctionnels établis. Ne jamais commencer une phase uniquement parce que la précédente est décrite.

## 3. Phase 0 - Toolchain et fondations

**Objectif :** disposer d'une chaîne moderne, documentée, verrouillée et réellement utilisable sans dépendre d'un cœur de production.

### Travaux

- [x] Déterminer le nom de package Android, les identifiants de modules et de crates, le minSdk, le targetSdk et la première ABI à distribuer. Valider ces décisions au début, sans annoncer une compatibilité non testée.
- [x] Choisir des versions stables compatibles de JDK, Gradle Wrapper, Android Gradle Plugin, Kotlin, Compose, Navigation 3, Material 3 Adaptive, Android SDK/NDK, CMake, Ninja, Rust/Cargo et dépendances nécessaires ; enregistrer les versions exactes, la matrice et les sources officielles.
- [x] Vérifier le niveau C++ réellement accepté par le compilateur Android et les bibliothèques standard ciblées. Adapter localement les constructions C++26 non supportées sans déclarer une compatibilité fictive.
- [x] Établir la configuration Gradle racine, le catalogue de versions, les premiers modules compilables, les paramètres CMake et le workspace Cargo minimal ; retirer les .gitkeep des dossiers effectivement implémentés.
- [x] Compiler un APK de développement ARM64 minimal, charger une bibliothèque native C++ via JNI et vérifier un appel ABI C bidirectionnel C++/Rust avec tailles, offsets, types, durée de vie et valeurs d'erreur contrôlés.
- [x] Compiler un shader GLSL minimal en SPIR-V et vérifier qu'une initialisation Vulkan est possible sur l'appareil cible. Valider un flux Oboe/AAudio minimal sur matériel sans présumer de la latence.
- [x] Mettre en place les contrôles de format, lint, compilation, tests Kotlin, C++ et Rust, CI GitHub Actions et vérification de l'absence de secrets et de tirets longs. Aucun badge fictif ni test désactivé pour obtenir un résultat vert.
- [x] Documenter les commandes exactes depuis un checkout propre, les dépendances, les checksums nécessaires, les configurations et les limites observées.

**Validation de sortie :** build CI ARM64 reproductible et installation d'un APK de développement sur un appareil ARM64 réel. Les appels Kotlin/JNI/C++/Rust, le probe Vulkan et l'audio ont produit des résultats observables. Les tests hôtes disponibles passent. Les versions, commandes, traces et restrictions sont documentées. Une compilation croisée seule ne satisfait pas ce gate.

**Dossiers :** app/, gradle/, native/jni/, rust/, tests/toolchain/, tools/, docs/, .github/workflows/.

## 4. Phase 1 - Socle Android et frontière JNI

**Objectif :** construire le squelette fonctionnel d'une application moderne sans simuler un support de consoles.

Le [guide de la session synthétique](docs/session.md) consigne les vérifications hôtes et le retour sur Xiaomi. Les contrôles d'accessibilité et les autres tailles d'écran restent ouverts.

### Travaux

- [x] Créer le point d'entrée Compose et la composition des dépendances ; mettre en place Material 3 Adaptive, thèmes clair/sombre et navigation minimale entre accueil, émulation et paramètres.
- [x] Définir les états d'écran et les actions, flux unidirectionnel, StateFlow, coroutines structurées et traitement d'erreurs explicite ; découpler l'interface des modules natifs.
- [x] Implémenter le pont Kotlin/JNI vers les opérations effectivement disponibles : création, fermeture et observation de l'état de l'hôte synthétique. Définir erreurs, threading, durée de vie des références JVM et responsabilité des ressources.
- [x] Associer la session au cycle de vie Android sans recréer un cœur à chaque recomposition ; couvrir rotation, changement de configuration, arrière-plan, retour au premier plan et destruction.
- [x] Mettre en place une première surface native indépendante de Compose (sans moteur graphique de console) et un rendu synthétique de contrôle.
- [ ] Vérifier navigation, accessibilité de base, cycle de vie et comportement des boutons sur différentes tailles d'écran.

**Validation de sortie :** accueil fonctionnel et navigation entre écrans ; un hôte synthétique est créé, suspendu, repris puis libéré sans fuite ni crash, notamment lors de rotations et de passages en arrière-plan sur Android réel. Le thread principal reste disponible.

**Dossiers :** app/, features/home/, features/emulation/, features/settings/, android/design-system/, android/navigation/, android/lifecycle/, android/bridge/, native/jni/, tests/integration/.

## 5. Phase 2 - Hôte multicœur et contrat ABI C

**Objectif :** disposer d'un hôte universel capable d'intégrer un cœur indépendant par son contrat public, avec une gestion sûre des sessions et des ressources, sans dépendance obligatoire à CorvusCore.

**PASS**. Le [bilan des tests](docs/integration.md) couvre le SDK autonome et RavenCore GBC sur Linux. L’[essai manuel sur Xiaomi](docs/session.md) confirme le cycle de vie du cœur synthétique dans l’APK 0.2.0-dev.1.

### Travaux

- [x] Examiner la documentation et les en-têtes publics versionnés de l'ABI C des cœurs à intégrer. Identifier types, version, symboles, capacités, initialisation, exécution, arrêt, entrées et sorties, propriétés mémoire et erreurs réellement exposées.
- [x] Définir une stratégie d'intégration reproductible des artefacts versionnés (sources ou bibliothèques selon le contrat), avec compatibilité ABI, traçabilité, intégrité et vérification des licences. Ne pas intégrer une bibliothèque native téléchargée arbitrairement à l'exécution.
- [x] Définir et publier le contrat d'intégration CorvusRetro : spécification versionnée, exigences de build et d'enregistrement, règles de compatibilité, types et durées de vie, gestion des erreurs et négociation des capacités. Réutiliser les contrats C canoniques existants lorsque compatibles ; éviter tout doublon de contrat matériel.
- [x] Prévoir et documenter dans le contrat public une capacité facultative de succès, indépendante de tout fournisseur : identifiant matériel du système, identification du contenu, régions de mémoire accessibles en lecture seule, tailles et sémantique d'adresses, observation cohérente à la trame et événements de session. Tester avec le cœur synthétique le contrat de lecture, les limites et l'absence de capacité. Aucun fournisseur réseau n'est implémenté par anticipation.
- [x] Fournir un SDK minimal dans sdk/, avec documentation, exemple de cœur synthétique autonome et suite de conformité dans tests/. Le SDK doit permettre à un développeur tiers de construire et intégrer un cœur sans dépendre de CorvusCore ; un éventuel adaptateur cible uniquement l'incompatibilité ABI observée.
- [x] Tester le parcours d'intégration à partir d'un cœur synthétique compilé séparément, sans CorvusCore, y compris les versions incompatibles, capacités non supportées et erreurs de chargement. L'intégration autorisée passe d'abord par le build ; ne pas accepter de bibliothèques arbitraires téléchargées à l'exécution.
- [x] Créer un registre natif des cœurs intégrés et des capacités réellement disponibles. Une extension de fichier ne suffit jamais à valider un contenu ou choisir irrévocablement un cœur.
- [x] Implémenter une machine d'états de session explicite : inactive, chargement, prête, en cours, pause, fermeture, erreur. Vérifier transitions, annulation et libération après erreur partielle.
- [x] Définir la coordination hôte/cœur, l'arrêt propre, les règles de threading et les points de synchronisation nécessaires ; préserver le temps émulé du cœur.
- [x] Définir les buffers audio/vidéo et les entrées groupées, formats, métadonnées, propriété, stride, tailles, fréquence, durée de vie et concurrence. Minimiser les copies ; pas d'appel FFI par instruction ou pixel.
- [x] Mettre en place un cœur de test synthétique strictement réservé aux tests pour contrôler appels, erreurs, capacités, tailles, incompatibilité de version et ressources. Aucune exception C++ ni panique Rust ne traverse JNI/FFI.
- [x] Tester création/fermeture répétées, double fermeture, callbacks tardifs, perte de surface, entrées invalides, échec de chargement, incompatibilité ABI et interruptions concurrentes.

**Validation de sortie :** le cycle de vie de session synthétique est complet, les erreurs sont propagées et l'ABI vérifiée ; aucun handle ou buffer ne survit indûment. Les tests JNI, ABI et natifs passent avec les sanitizers compatibles. Le contrat public, le SDK et les tests de conformité permettent de construire et intégrer un cœur synthétique indépendant, sans CorvusCore. Le test synthétique n'est pas présenté comme une validation de compatibilité avec un vrai cœur. La capacité facultative de lecture mémoire et d'observation de session est vérifiée avec le cœur synthétique ; un cœur qui ne l'expose pas reste intégrable.

**Dossiers :** native/core-host/registry/, native/core-host/session/, native/jni/, native/timing/, native/input/, sdk/, tests/native/, tests/integration/, docs/.

## 6. Phase 3 - Première session réelle

**Objectif :** réaliser une première expérience d'émulation complète. CGB est le candidat prioritaire, sous réserve de disponibilité de son ABI publique et de sa maturité réelle ; sinon choisir le premier cœur prêt suivant ces mêmes critères.

**PARTIAL**. Le [scénario CGB](docs/cgb.md) passe avec le vrai cœur sur Linux. L'essai physique reste ouvert pour les fonctions Android.

### Travaux

- [x] Valider le contrat, la version, les artefacts et la provenance du premier cœur. Si l'ABI ou une capacité indispensable n'existe pas, documenter le prérequis et ne pas inventer d'implémentation dans CorvusRetro.
- [x] Intégrer le cœur via l'hôte natif. Vérifier son enregistrement et ses capacités ; adapter uniquement une différence ABI constatée. Ne pas créer un adaptateur par console si le contrat commun suffit.
- [ ] Permettre l'ouverture d'un fichier fourni par l'utilisateur via le sélecteur système SAF. Gérer URI, descriptor ou copie temporaire justifiée, taille, format, accès retiré, annulation et erreurs sans accès global au stockage.
- [ ] Afficher le framebuffer du cœur dans une surface native Vulkan : présentation, ratio, scaling et rotation ; conserver la résolution native du cœur et son format de pixels.
- [ ] Intégrer la sortie audio native avec Oboe, gestion des buffers, format des échantillons, cadence et latence ; traiter focus audio, interruption et périphérique changé.
- [ ] Transmettre les commandes tactiles et manette au cœur avec états de pression/libération, appuis simultanés et remise à zéro lors d'une interruption.
- [ ] Implémenter démarrage, pause, reprise, arrêt et retour à l'accueil avec libération correcte des ressources. Afficher les erreurs et capacités réellement exposées.
- [ ] Tester une ROM originale synthétique sur matériel ARM64 ; tester uniquement des fichiers commerciaux détenus légalement hors du dépôt si leur utilisation est autorisée. Ne pas versionner de ROM externe.

**Validation de sortie :** un vrai cœur exécute un programme synthétique vérifié, affiche son image, produit du son, reçoit des commandes simultanées et reprend après pause. Les sorties et le déroulement correspondent aux preuves disponibles du cœur. L'application ferme proprement la session et couvre les erreurs de fichier et les transitions Android. Aucun support d'une autre console n'est présumé.

**Dossiers :** features/home/, features/emulation/, android/storage/, android/input/, native/core-host/, native/graphics/, native/audio/, native/timing/, native/input/, tests/integration/.

## 7. Phase 4 - Persistance, sauvegardes et reprise

**Objectif :** permettre la conservation et la récupération sûres des données utilisateur, sans SQL.

### Travaux

- [ ] Définir les réglages via DataStore et leur schéma versionné, valeurs par défaut, validation, migration et récupération après corruption.
- [ ] Identifier les contrats réels de sauvegarde persistante et d'état instantané du cœur. Séparer ces deux usages ; ne jamais déduire qu'un format est universel.
- [ ] Définir l'organisation des fichiers de sauvegarde, leur identité par contenu du jeu et compatibilité cœur/format. Un conteneur CorvusRetro doit être versionné, borné et validé, sans embarquer la ROM ni les pointeurs hôtes.
- [ ] Développer en Rust les fonctions de validation, d'intégrité et de persistance justifiées. Définir explicitement la frontière C, la propriété du buffer et les résultats d'erreur.
- [ ] Garantir les écritures atomiques ou une récupération vérifiée en cas de panne, sans écraser une sauvegarde saine. Gérer manque d'espace, accès refusé, interruption d'écriture et fichiers tronqués.
- [ ] Synchroniser la capture ou la restauration avec un point cohérent de la session ; refuser les états invalides avant d'affecter l'émulation. Ne pas mélanger les sauvegardes de cœurs incompatibles.
- [ ] Fournir sauvegarde, restauration, sélection d'emplacement, import/export via SAF et messages clairs sur les incompatibilités. La suppression ou l'écrasement de données par l'interface demande une confirmation appropriée.
- [ ] Tester l'aller-retour des sauvegardes, états restaurés, reprise après redémarrage, mauvaise identité, version inconnue, corruption, interruption et absence de perte de l'original.

**Validation de sortie :** sauvegarde persistante, fermeture puis reprise d'une session restaurent le comportement attendu du premier cœur ; un état instantané ne peut être importé que lorsque le contrat du cœur le permet et que sa compatibilité est prouvée. Tous les scénarios d'échec préservent les données saines. Export et import sont testés sur Android réel.

**Dossiers :** android/preferences/, android/storage/, rust/validation/, rust/persistence/, features/saves/, native/core-host/session/, tests/native/, tests/integration/.

## 8. Phase 5 - Expérience Android complète

**Objectif :** fournir une interface professionnelle et cohérente, indépendante des particularités internes de chaque console.

### Travaux

- [ ] Finaliser le design system Compose (typographie, couleurs, formes, composants communs, thèmes et état des contrôles), avec navigation hiérarchisée et retours cohérents.
- [ ] Adapter l'accueil à l'ouverture manuelle de contenu sans catalogue ni bibliothèque de jeux. Permettre la sélection du cœur seulement si le scénario et le contrat le nécessitent.
- [ ] Construire l'écran de jeu immersif : commandes tactiles configurables, menu de pause, réglages accessibles et comportement adapté aux interfaces à plusieurs écrans.
- [ ] Développer les profils de commandes par console à partir des entrées réellement déclarées par chaque cœur ; manettes, sticks analogiques et tactilité uniquement selon les fonctionnalités validées.
- [ ] Gérer dispositions personnalisables, skins locaux originaux, réglages de taille, position, opacité et orientation. Valider les fichiers de configuration et ne pas accepter de code exécutable depuis un skin.
- [ ] Centraliser les paramètres utilisateur, préférences par cœur lorsque nécessaires, réinitialisation et migration sans SQL.
- [ ] Présenter les diagnostics locaux : versions des cœurs, état des backends, capacité Vulkan, cadence, audio, erreurs et limites. Pas de données confidentielles dans les logs.
- [ ] Prévoir des chaînes de texte localisables, accessibilité, tailles de police et contraste, navigation clavier/manette pertinente, orientations paysage et portrait, zones sûres et tailles d'écran adaptatives. Ajouter les traductions sur la base de textes réellement utilisés.

**Validation de sortie :** l'accueil, l'écran d'émulation et les panneaux de paramètres, commandes, skins, sauvegardes et diagnostics ont des interactions cohérentes ; les tests multi-tailles, rotation, manette, appuis simultanés et accessibilité passent pour les scénarios supportés. Aucune fonctionnalité non livrée n'est affichée comme opérationnelle.

**Dossiers :** features/, android/design-system/, android/navigation/, android/input/, android/preferences/, tests/integration/.

## 9. Phase 6 - Rendu, audio et performances

**Objectif :** mesurer et améliorer l'expérience de jeu sans altérer la précision des cœurs.

### Travaux

- [ ] Établir les mesures de référence du premier cœur : temps de trame et percentiles, cadence réelle, latence observable, pertes audio, mémoire, charge CPU/GPU, température et consommation si mesurables. Documenter appareils, version, build, scène synthétique et conditions de mesure.
- [ ] Stabiliser la présentation Vulkan : swapchain, perte/recréation de surface, redimensionnement, files d'attente et synchronisation explicite. Interroger les capacités réellement disponibles ; valider sur plusieurs GPU lorsque du matériel est disponible.
- [ ] Choisir les conditions d'utilisation du frame pacing Android (Swappy ou mécanisme approprié) selon les mesures réelles ; respecter les cadences propres aux cœurs et écrans.
- [ ] Ajouter les post-traitements GLSL utiles (filtrage, mise à l'échelle, effets visuels), vérifier la compilation SPIR-V, la gestion des formats et les coûts GPU. Les effets ne modifient pas le modèle matériel du cœur.
- [ ] Stabiliser l'audio : politique de buffering, sous-alimentation, resynchronisation, reprise après interruption, changements de sortie et absence de blocage du callback. Mesurer la latence sans l'inventer.
- [ ] Profiler les allocations, copies, passages JNI/ABI, temps CPU/GPU et coût des fonctions natives ; optimiser seulement les chemins qui représentent un gain démontré.
- [ ] Tester des sessions prolongées, rotations répétées, thermiques, économie d'énergie, activité arrière-plan, retrait de manette et interruption audio. Gérer les appareils insuffisants sans crash.
- [ ] Définir des budgets de performance fondés sur les mesures de référence et les exigences des cœurs, avec seuils de régression documentés. Ne pas promettre un objectif universel de FPS pour toutes les consoles.

**Validation de sortie :** mesures avant/après reproductibles et résultats documentés par appareil ; fonctionnement prolongé sans crash, fuite non bornée, perte de sauvegarde ou régression de précision connue. Les seuils de cadence, audio et consommation convenus sont atteints sur la matrice cible, ou leurs limites sont explicitement documentées sans présenter l'appareil comme pleinement supporté.

**Dossiers :** native/graphics/, native/audio/, native/timing/, native/core-host/, features/diagnostics/, benchmarks/, tests/native/.

## 10. Phase 7 - Intégration progressive des cœurs

**Objectif :** passer d'une application fonctionnant avec un cœur à un véritable frontend multicœur.

Les intégrations sont conditionnées par l'état réel et les contrats publics des cœurs. CGB est prioritaire pour le premier parcours ; GB/GBC, GBA et les systèmes ultérieurs ne sont ajoutés que lorsque leurs cœurs sont disponibles et validables. Aucune date, liste de consoles supportées ni numéro de version n'est garanti par cette roadmap.

Pour chaque nouveau cœur :

- [ ] Vérifier licence, provenance, version, artefact, contrat C et compatibilité ARM64, que le cœur provienne de CorvusCore ou d'un développeur externe.
- [ ] Exécuter les tests de conformité SDK et documenter les éventuelles différences ABI ainsi que les adaptations nécessaires ; ne pas présumer que toute ABI C est compatible.
- [ ] Recenser les capacités : contenu accepté, nombre d'écrans, pixels, audio, boutons, périphériques, sauvegardes, états instantanés et éventuelles exigences de fichiers utilisateur.
- [ ] Intégrer le cœur dans le registre sans dupliquer l'hôte. Documenter les adaptations nécessaires ; mutualiser uniquement les responsabilités réellement communes.
- [ ] Vérifier l'ouverture, les erreurs de format, la session complète, les entrées, la vidéo, l'audio et la synchronisation.
- [ ] Valider les sauvegardes, la correspondance d'identité et la restauration lorsque supportées. Refuser les formats et versions incompatibles.
- [ ] Vérifier le rendu multi-écrans, ratios et commandes spécifiques lorsque le cœur les expose ; vérifier les configurations de téléphone, tablette et orientation pertinentes.
- [ ] Mesurer la cadence et la stabilité avec des scénarios synthétiques propres. Vérifier les régressions des cœurs déjà intégrés.
- [ ] Documenter les capacités vérifiées, fonctions non supportées, appareils testés, versions de l'ABI et limites, dans une fiche de compatibilité de docs/.
- [ ] Si le cœur expose la capacité facultative de succès, vérifier le mapping mémoire et l'identification du contenu sur les systèmes pris en charge par RetroAchievements ; documenter séparément l'état de compatibilité succès. Un cœur sans succès reste utilisable.

**Validation de sortie par cœur :** l'ensemble des tests exigés par ses capacités passe, la compatibilité effective est documentée et l'intégration ne dégrade pas les cœurs précédents. Les fonctions partielles sont explicitement identifiées. Une compilation ou un simple démarrage ne suffit pas à déclarer une console supportée.

**Dossiers :** native/core-host/, features/emulation/, native/graphics/, native/audio/, native/input/, tests/integration/, docs/.

## Phase 7 bis - Succès universels et RetroAchievements

**Objectif :** intégrer un module de succès universel dans retroachievements/, utilisable par tout cœur compatible, avec RetroAchievements comme seul fournisseur. L'interface, l'observation de session et le contrat de capacités servent tous les cœurs admissibles. Aucun registre ou abstraction multi-fournisseurs n'est nécessaire.

Ce chantier dépend des phases 2 à 4 et d'une première session réelle stable. Il peut avancer dès qu'un cœur compatible est disponible, sans attendre la totalité des cœurs de la phase 7. La conformité Hardcore et la disponibilité du service sont distinctes de la validation de l'émulation locale.

### Travaux

- [ ] Vérifier les règles officielles, la licence MIT et la provenance de rcheevos. Verrouiller une version compatible et préserver ses notices. Employer rc_client et ses mécanismes de hachage, exécution et événements ; ne pas recopier le code d'un autre émulateur ni réimplémenter le protocole.
- [ ] Construire le module optionnel retroachievements/ : interface Android et compte dans android/, intégration de rcheevos dans native/rcheevos/, session, lecture mémoire, mapping et politiques des modes Casual (anciennement Softcore) et Hardcore dans native/, appels Connect/Web API et transport HTTPS dans api/. Le cœur reste indépendant du service.
- [ ] Identifier le système et le contenu du jeu conformément au hachage officiel de RetroAchievements à partir des fichiers choisis par l'utilisateur. Ne transmettre ni ROM, BIOS ni sauvegarde à RetroAchievements. Gérer jeu inconnu, fichier invalide et système non pris en charge.
- [ ] Adapter la lecture mémoire en lecture seule au contrat du SDK : plages, tailles, adresses, timing de trame, durée de vie et valeurs retournées. Évaluer les succès au bon point de la session indépendamment du taux de rafraîchissement de l'interface. Tester aussi le refus d'une capacité non exposée, sans modifier la mémoire émulée.
- [ ] Implémenter les callbacks asynchrones HTTPS, l'identité client et sa version, le cycle de vie et les erreurs réseau selon rc_client. Gérer annulation, changement de session, indisponibilité, retry officiel et déconnexion sans bloquer la boucle d'émulation. Ne pas simuler de succès ni de réponses serveur.
- [ ] Réserver la Web API officielle aux consultations facultatives de profil et de progression réellement nécessaires, distinctes de Connect API et du jeton de session. Prévoir une clé personnelle protégée, limitation des requêtes, cache approprié et aucune dépendance de l'émulation ou de l'évaluation des succès à cette API. Ne pas créer de catalogue de jeux.
- [ ] Fournir une activation volontaire, connexion/déconnexion, gestion du jeton protégé via Android Keystore, confidentialité et suppression locale des identifiants lors de la déconnexion. Aucun compte obligatoire ni appel à RetroAchievements lorsque le service est désactivé.
- [ ] Présenter les listes de succès et progression, notifications de déblocage, distinction détection/confirmation, mode Casual/Hardcore et classements lorsque supportés. Ne pas créer de bibliothèque de jeux, de catalogue global ou de téléchargement de contenus.
- [ ] Valider d'abord en Casual avec scénarios synthétiques et réponses de test isolées. Les tests automatisés ne soumettent aucun résultat sur un compte réel. Réaliser les essais réels autorisés séparément avec un cœur et un contenu pris en charge.
- [ ] Implémenter ensuite la politique Hardcore selon les exigences officielles en vigueur : vérifier les capacités et paramètres du cœur, bloquer au niveau hôte les actions proscrites pendant une session Hardcore, dont chargement d'états, triche, rewind, ralentissement et avance image par image lorsque interdites. Une transition de mode doit être explicite, respecter les exigences de réinitialisation applicables et ne pas falsifier la progression. Les sauvegardes de jeu légitimes restent préservées.
- [ ] Demander la reconnaissance du client et la validation Hardcore par la procédure officielle de RetroAchievements uniquement après accord du propriétaire. Ne pas annoncer de support Hardcore reconnu avant confirmation. En l'absence d'approbation ou d'une capacité requise, limiter l'intégration aux modes réellement autorisés et validés, sans pénaliser l'émulation locale.
- [ ] Tester identification, mapping et lectures bornées, succès synthétiques, changement de cœur, pause/reprise et fermeture, modes Casual/Hardcore, sessions expirées, erreurs serveur, perte réseau, stockage et masquage des jetons. Vérifier la régression des sauvegardes et de l'émulation avec le module activé et désactivé.
- [ ] Documenter la compatibilité des succès par cœur, les informations transmises, la version de rcheevos, les restrictions de chaque mode, les limitations et preuves de reconnaissance.

**Validation de sortie :** le module de succès peut être activé et désactivé sans perturber l'émulation ; un premier cœur compatible évalue correctement des succès d'un contenu pris en charge et les soumissions autorisées sont vérifiées par le service. Les modes et systèmes non validés restent indiqués comme indisponibles. Le mode Hardcore n'est annoncé qu'après respect des règles et reconnaissance confirmée. Un retard externe ne bloque pas une release d'émulation locale si la capacité non validée reste désactivée et documentée.

**Dossiers :** retroachievements/android/, retroachievements/native/, retroachievements/api/, retroachievements/tests/, sdk/, tests/integration/, docs/.

**Références :** [Web API](https://api-docs.retroachievements.org/) et [glossaire officiel](https://docs.retroachievements.org/general/glossary), [rcheevos et rc_client](https://github.com/RetroAchievements/rcheevos/wiki/rc_client-integration), [licence MIT](https://github.com/RetroAchievements/rcheevos/blob/develop/LICENSE), [exigences de conformité Hardcore](https://docs.retroachievements.org/general/hardcore-compliance-requirements).

## 11. Phase 8 - Robustesse, sécurité et compatibilité Android

**Objectif :** durcir le projet en vue d'une distribution publique fiable.

### Travaux

- [ ] Auditer les frontières JNI/C/FFI, tailles de buffers, entiers, ownership et durée de vie, erreurs, concurrence, conversions, accès aux fichiers, parsing de données et ressources natives.
- [ ] Vérifier les contrôles de sécurité des entrées, refus des ROM/fichiers invalides et chemins non autorisés, sauvegardes corrompues, configurations anormales et cas d'épuisement mémoire ou disque.
- [ ] Exécuter les sanitizers natifs compatibles, tests de régression ciblés, tests de parsing/fuzzing sur frontières exposées lorsque justifié, analyse statique et lint.
- [ ] Vérifier API Android cibles et permissions minimales, compatibilité ARM64, bibliothèques natives et exigences de taille de pages mémoire applicables à la distribution retenue. Ne pas supposer que la compatibilité d'une ABI vaut sur tous les appareils.
- [ ] Vérifier la matrice Android définie en phase 0 sur appareils réels et émulateurs appropriés : version Android, GPU, taille d'écran, commandes externes, interruptions et reprise. Tester le chemin réel d'installation et de mise à jour.
- [ ] Auditer dépendances et licences, droits sur les ressources, intégrité des artefacts, mécanismes de build et absence de secrets. Documenter les attributions et les obligations de distribution AGPL.
- [ ] Vérifier confidentialité : aucun compte obligatoire, aucune télémétrie non approuvée, pas de contenu de fichier utilisateur, secret ou chemin confidentiel divulgué dans les diagnostics. Si RetroAchievements est activé, vérifier le stockage des jetons, les communications autorisées, la séparation Casual/Hardcore et l'absence de communication à la désactivation.
- [ ] Vérifier CI de build et tests, processus de signalement de vulnérabilité, critères de compatibilité et absence de défaut critique ou bloquant non résolu.

**Validation de sortie :** audit terminé, correctifs nécessaires validés, matrice de compatibilité tracée, tests de données et de cycle de vie verts. Aucun défaut connu bloquant sur les appareils annoncés comme supportés. Les limites et vérifications impossibles sont explicites.

## 12. Phase 9 - Distribution initiale Android

**Objectif :** publier une première version stable, seulement lorsque le parcours d'émulation complet et les garanties de données sont validés.

### Travaux

- [ ] Arrêter le périmètre de la première version réellement livrable : cœurs validés, capacités, appareils, fonctionnalités et limites, dont le support des succès et les modes RetroAchievements confirmés ou indisponibles. Confirmer le numéro de version et la stratégie de distribution.
- [ ] Documenter compilation reproductible, installation, sélection de fichiers, sauvegardes/import/export, support et procédures de diagnostic. Maintenir le README institutionnel stable.
- [ ] Finaliser identifiant Android, versionCode/versionName, signature de release et conservation de la clé hors dépôt. Distinguer APK de développement et artefact signé de production. AAB uniquement si la distribution retenue le nécessite.
- [ ] Exécuter la CI complète sur le commit candidat ; vérifier tous les tests critiques, le build et la signature de l'artefact. Tester l'APK signé sur ARM64 réel, installation propre et mise à jour, données et permissions conservées.
- [ ] Préparer notes de version, matrice des capacités, changelog, notices tierces et sources correspondantes à l'artefact distribué conformément à AGPL-3.0-only. Le projet n'inclut aucun contenu de jeu.
- [ ] Préparer sommes SHA-256, tag versionné et publication GitHub ; vérifier les références, les fichiers de téléchargement et la correspondance avec le commit.
- [ ] Obtenir l'accord explicite du propriétaire avant le tag, la publication ou tout déploiement. Après publication, contrôler les artefacts réellement disponibles et documenter les preuves.
- [ ] Prévoir le traitement des régressions : reproduire, corriger la cause, tests ciblés, CI, puis éventuelle release corrective avec accord.

**Validation de sortie :** CI verte sur le commit de release, APK signé installé et testé sur appareil réel, sources et sommes correspondantes, documents de version cohérents, tag et artefacts publics vérifiés après autorisation. Ne pas déclarer la release stable si une vérification critique reste bloquée.

## 13. Phase 10 - Évolution maîtrisée

Cette phase ne constitue pas un engagement à développer automatiquement chaque option. Tout nouveau chantier est décidé à partir d'un besoin, de preuves et des contraintes de l'ABI des cœurs.

- Intégrer les nouveaux cœurs selon le processus de phase 7, après validation indépendante de chacun.
- Améliorer les capacités avancées de jeu uniquement si elles sont prises en charge par le cœur et demandées : accélération, rewind, fonctions de liaison, périphériques ou filtres supplémentaires. Vérifier limites, intégrité des états, performances et sécurité avant annonce.
- Évaluer les ABI Android supplémentaires ou un backend de repli uniquement après une demande et des données de compatibilité concrètes.
- Envisager une autre plateforme uniquement après une version Android validée. Réutiliser l'hôte natif et l'ABI C quand cela est techniquement justifié ; ne pas engager de frontend multiplateforme par anticipation.
- Aucun nouveau service distant au-delà des intégrations explicitement approuvées, téléchargement de contenus commerciaux, bibliothèque de jeux, SQL ou compte imposé. Toute intégration réseau fait l'objet d'une décision distincte et d'un audit de confidentialité.

## 14. Matrice de validation permanente

| Domaine | Preuve minimale attendue |
| --- | --- |
| Architecture | Diff ciblé, modules classés par responsabilité, frontières respectées |
| Toolchain | Versions exactes, build propre reproductible, CI et preuves ARM64 |
| ABI/JNI | Contrat public exact, gestion des versions, tailles, buffers, erreurs et durée de vie |
| Android | Tests de navigation, cycle de vie, rotation, reprise et installations réelles |
| Cœurs | Scénarios synthétiques, capacités vérifiées individuellement, versions identifiées |
| Données | Import/export, reprise, compatibilité, corruption et écritures interrompues |
| Succès | Capacité SDK, mapping et lecture mémoire, confidentialité, tests isolés, intégration et modes réellement validés |
| Rendu/audio | Captures ou traces fonctionnelles, synchronisation et mesures sur matériel réel |
| Sécurité | Entrées invalides, sanitizers compatibles, absence de secrets et permissions minimales |
| Performances | Baseline reproductible, comparaison avant/après, limites explicites |
| Distribution | Signature, test APK réel, sources correspondantes, licence, sommes et publication autorisée |

## 15. Règle de progression

Avant tout incrément : lire AGENTS.md et la phase active, sélectionner le plus petit objectif vérifiable, consulter les contrats et décisions existants. Utiliser les compétences CorvusSoftware adaptées lorsque disponibles.

Une phase est considérée validée uniquement lorsque ses critères de sortie sont satisfaits par des preuves consignées dans docs/ (commandes, résultats CI, commits, versions, appareils, mesures, limites). Marquer les cases comme accomplies uniquement après vérification. Distinguer PASS, PARTIAL et BLOCKED : une preuve indispensable indisponible bloque la validation, même si les autres tests sont verts.

En cas d'incompatibilité, de blocage d'ABI ou de défaut bloquant : isoler le problème, documenter les preuves et corriger le minimum nécessaire avant de poursuivre. Ne pas désactiver de tests, ajouter de stubs de production, inventer des mesures ou annoncer des fonctionnalités inexistantes. Les modifications de périmètre, de licence, de formats persistants et de contrat public doivent être décidées explicitement.

**La priorité est de valider la [session CGB](docs/cgb.md) sur téléphone ARM64.**
