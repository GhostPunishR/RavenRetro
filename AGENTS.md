# AGENTS.md - CorvusRetro

Ces règles s'appliquent à l'ensemble du dépôt et à tous les agents et contributeurs. Lire les documents d'architecture et la feuille de route lorsqu'ils existent. Ne pas présenter un objectif, une arborescence ou un prototype comme une fonctionnalité implémentée.

## 1. Identité et périmètre

- CorvusRetro est une application native d'émulation multicœur, multilangage et modulaire. Android est la première plateforme cible ; le code natif doit rester portable lorsque cela répond à un besoin réel.
- Le projet est un frontend universel et indépendant. CorvusCore est le premier fournisseur de cœurs, jamais une dépendance obligatoire. Les développeurs tiers doivent pouvoir intégrer leurs propres cœurs indépendamment de CorvusCore, sous réserve du contrat public, des capacités et des licences compatibles. Les cœurs d'émulation résident dans leurs dépôts respectifs et exposent une ABI C. CorvusRetro ne réimplémente pas leur matériel, leur interpréteur, leur JIT, leur précision ni leurs règles de timing.
- Intégrer les cœurs via leurs artefacts et leurs contrats publics versionnés. Ne pas modifier les dépôts des cœurs depuis une tâche CorvusRetro sans demande explicite.
- L'application ne contient aucune ROM commerciale, BIOS, firmware propriétaire, clé, catalogue ou bibliothèque de jeux intégrée, aucun service de téléchargement de jeux et aucune acquisition automatique de contenu. Seuls les fichiers sélectionnés par l'utilisateur sont ouverts. Les tests utilisent exclusivement des données originales synthétiques ou des ressources dont les droits sont vérifiés.
- Aucun SQL, SQLite, Room ni serveur de base de données. Utiliser DataStore pour les réglages et des fichiers pour les sauvegardes, états instantanés et autres données locales justifiées.
- Les succès constituent un module universel optionnel dans retroachievements/. RetroAchievements est l'unique fournisseur de succès, sans dépendance à RetroArch ni à CorvusCore. Aucun compte n'est nécessaire pour émuler ; la communication avec RetroAchievements exige l'activation volontaire du service.
- Le code original de CorvusRetro est distribué sous GNU Affero General Public License version 3 uniquement (SPDX : AGPL-3.0-only). Le texte intégral se trouve dans [LICENSE](LICENSE). Indiquer cet identifiant dans les métadonnées des modules lorsque pertinent.
- Vérifier la provenance, les licences et les attributions avant chaque ajout de code tiers, ressource ou cœur. Respecter les licences existantes et ne pas changer la licence du projet sans décision explicite. Avant toute distribution, vérifier la compatibilité des licences de l'application et des cœurs liés.
- Ne pas copier, traduire ou porter le code d'un autre émulateur sans droits et autorisation explicites. Une réutilisation de code original du propriétaire doit être ciblée, documentée, compatible et testée. Ne pas réimporter une architecture entière.

## 2. Langages, outils et frontières

- Kotlin et Jetpack Compose, Material 3 Adaptive et Navigation 3 pour l'interface native ; coroutines et StateFlow pour les états et actions asynchrones. Privilégier les composants Jetpack stables et les API Android natives.
- C++26 pour l'hôte natif, les sessions de cœurs, le rendu, la synchronisation, les buffers et l'audio. Vérifier le support réel de chaque fonctionnalité de langage sur les compilateurs et bibliothèques standard ciblés.
- Rust (édition 2024) pour la validation de données non fiables et la persistance lorsque sa sûreté mémoire apporte un bénéfice concret. Ne pas dupliquer une responsabilité entre Kotlin, C++ et Rust.
- Vulkan pour le rendu natif, GLSL compilé en SPIR-V pendant le build, et Oboe/AAudio pour l'audio à faible latence. Python pour les outils, l'analyse, les tests et les benchmarks, jamais pour la boucle d'émulation.
- Gradle Kotlin DSL et catalogue de versions pour Android ; CMake/Ninja pour C++ ; Cargo pour Rust. Choisir et verrouiller des versions stables compatibles après vérification de la toolchain. Ne pas annoncer de versions ou de performances non vérifiées.
- ARM64 est la première cible. Déterminer le minSdk, le targetSdk, les ABI additionnelles et les capacités Vulkan réellement requises lors de la validation de la toolchain. Prévoir des messages explicites pour les appareils non compatibles ; ajouter un backend de repli seulement si le besoin est établi.
- La communication suit Kotlin -> JNI -> hôte natif C++ -> ABI C du cœur. L'interface Kotlin délègue à l'hôte, jamais directement aux détails d'une console. L'hôte utilise les en-têtes publics canoniques des cœurs, pas une copie indépendante du contrat.
- Vérifier la version, les capacités et les conventions de propriété mémoire de chaque ABI avant l'intégration. Utiliser des types de taille explicite et des handles opaques ; préciser durée de vie, tailles, alignement, codes de retour et responsable de libération des buffers. Ne laisser aucune exception C++ ou panique Rust traverser JNI/FFI.
- Le contrat public d'intégration CorvusRetro doit être documenté, versionné et vérifiable par des tests de conformité. Fournir un SDK minimal, un exemple synthétique indépendant et la procédure de compilation/enregistrement d'un cœur externe à partir de la phase 2. Le SDK expose les exigences d'intégration, sans dupliquer les en-têtes canoniques des cœurs ni inventer une ABI matérielle concurrente. Prévoir règles de compatibilité, négociation des capacités, gestion des versions incompatibles et erreurs. La validation doit pouvoir s'exécuter sans CorvusCore.
- Intégrer les cœurs par une méthode de build maîtrisée et reproductible. L'architecture universelle ne signifie pas le chargement à l'exécution de bibliothèques arbitraires ni la compatibilité avec tout binaire. Tout mécanisme d'extension dynamique nécessiterait une décision distincte.
- Prévoir dans le SDK de phase 2 une capacité de succès facultative : identification du système et du contenu, accès mémoire borné en lecture seule aux régions exposées par le cœur, observation cohérente au pas de trame et événements de cycle de vie. Le cœur peut ne pas l'implémenter ; cela ne bloque jamais son intégration à CorvusRetro. Les identifiants et règles de mapping propres à RetroAchievements restent dans retroachievements/native/mapping/ ; le SDK des cœurs reste indépendant du service.
- Si les cœurs partagent le même contrat, utiliser un seul chemin commun. Un adaptateur propre à un cœur n'est créé que si une différence ABI constatée le justifie. Ne pas inventer des fonctions ou des capacités que le cœur n'expose pas.
- Éviter les appels JNI/FFI par instruction, échantillon ou pixel, les copies inutiles et les allocations répétées. Grouper les transferts via des buffers dont la propriété et la synchronisation sont définies.

## 3. Architecture et responsabilités

Chaque dossier et sous-dossier possède un rôle exclusif. L'arborescence initiale déclare les frontières cibles au moyen de fichiers .gitkeep ; ces fichiers sont la seule exception à l'interdiction des fichiers vides. Ils ne constituent pas des modules compilables. Supprimer un .gitkeep quand son dossier accueille de vrais fichiers. Ne pas créer de nouvelles réservations au-delà du squelette sans besoin justifié.

| Dossier | Responsabilité exclusive |
| --- | --- |
| app/ | Point d'entrée Android, assemblage des dépendances et composition des modules |
| features/home/ | Accueil et ouverture d'une session par l'utilisateur |
| features/emulation/ | Écran de jeu, commandes et état observable de la session |
| features/settings/ | Interface des paramètres |
| features/controls/ | Configuration des commandes tactiles et des manettes |
| features/skins/ | Gestion de l'apparence et des dispositions de commandes |
| features/saves/ | Interface de sauvegarde, restauration, import et export |
| features/diagnostics/ | Présentation des informations de fonctionnement et de performance |
| android/design-system/ | Thème, composants Compose réutilisables et accessibilité |
| android/navigation/ | Routes et navigation entre fonctionnalités |
| android/lifecycle/ | Cycle de vie, focus, mise en arrière-plan et reprise Android |
| android/storage/ | Storage Access Framework, accès aux URI et permissions de fichiers |
| android/preferences/ | Configuration persistante et DataStore |
| android/input/ | Acquisition des entrées Android et normalisation des événements |
| android/bridge/ | Contrat Kotlin et couche d'appel JNI |
| native/jni/ | Adaptation JNI, conversion de types, erreurs et gestion des références JVM |
| native/core-host/registry/ | Identification des cœurs disponibles, compatibilité ABI et capacités |
| native/core-host/session/ | Cycle de vie natif d'une session, création, exécution, pause et destruction |
| native/graphics/vulkan/ | Ressources, pipelines et synchronisation GPU Vulkan |
| native/graphics/presentation/ | Surfaces, composition et disposition des écrans d'émulation |
| native/graphics/shaders/ | Sources GLSL de présentation et de post-traitement |
| native/audio/ | Sortie audio, buffers et synchronisation avec Oboe |
| native/timing/ | Cadence hôte, contraintes de trame et synchronisation audio/vidéo |
| native/input/ | Transmission des états de commandes normalisés au cœur |
| rust/validation/ | Vérification des formats, tailles et entrées non fiables |
| rust/persistence/ | Écriture atomique, intégrité, validation et encapsulation des sauvegardes |
| sdk/ | Contrat public d'intégration, en-têtes propres à l'hôte et exemple synthétique minimal, à implémenter en phase 2 |
| retroachievements/android/ui/ | Interface des succès, historique de session, progression et notifications |
| retroachievements/android/account/ | État du compte facultatif, interaction de connexion et stockage sécurisé des jetons |
| retroachievements/native/session/ | Cycle de vie du module de succès et coordination avec la session d'émulation |
| retroachievements/native/memory/ | Observation bornée, en lecture seule, des capacités mémoire du cœur |
| retroachievements/native/rcheevos/ | Intégration de la bibliothèque officielle rcheevos et événements du service |
| retroachievements/native/mapping/ | Identification du contenu et correspondance des adresses attendues par RetroAchievements |
| retroachievements/native/modes/casual/ | Politique Casual (anciennement Softcore), transitions et progression propres à ce mode |
| retroachievements/native/modes/hardcore/ | Restrictions et exigences de conformité Hardcore, sans duplication de la logique commune |
| retroachievements/api/connect/ | Adaptation des appels Connect API produits par rc_client, sans réimplémenter le protocole |
| retroachievements/api/web/ | Consultation facultative des données nécessaires du profil et de la progression via la Web API officielle |
| retroachievements/api/transport/ | Transport HTTPS asynchrone partagé, annulation et traitement des erreurs réseau |
| retroachievements/tests/ | Tests locaux du module et fixtures synthétiques sans accès au service réel par défaut |
| tests/toolchain/ | Preuves de compilation, édition de liens et exécution interlangage |
| tests/integration/ | Scénarios de bout en bout et contrats entre modules |
| tests/native/ | Tests transversaux C++, Rust, ABI et JNI |
| tests/fixtures/ | Données et programmes synthétiques de test |
| benchmarks/ | Scénarios reproductibles et mesures |
| tools/ | Outils exécutables de développement et de validation |
| gradle/ | Wrapper, catalogue de versions et configuration Gradle commune |
| docs/ | Architecture, décisions, preuves, limites et sources |
| .github/workflows/ | Workflows CI et vérifications automatisées |

- Le point d'entrée compose les dépendances. Les fonctionnalités consomment les contrats des modules Android ; elles n'accèdent pas directement à JNI, au GPU, à la persistance Rust ou à des détails internes d'un autre module.
- Les modules Android contiennent leurs sources Kotlin, ressources, tests unitaires et tests instrumentés selon les conventions Gradle. Les crates Rust conservent leurs tests unitaires locaux. Les tests transversaux restent sous tests/. La configuration racine coordonne les modules sans dupliquer leurs responsabilités.
- Le natif ne dépend pas de Compose ni du cycle de vie Android, sauf dans la frontière JNI et les backends de plateforme concernés. Les codes Kotlin, C++ et Rust sont rattachés au module qui possède le travail, pas regroupés sans discernement.
- Isoler les interfaces publiques et leurs détails internes. Éviter dépendances circulaires, accès aux internes d'un autre module, dossiers fourre-tout (misc, utils, helpers, common) et abstractions sans usage démontré.
- Ne placer ni code de production dans tests/, tools/ ou benchmarks/, ni artefacts de compilation, caches, binaires générés ou secrets dans les sources. Aucune duplication d'un cœur dans ce dépôt.

## 4. Sessions, audio, vidéo et données

- Le cœur fait autorité sur le temps et l'état émulés. L'hôte ne modifie pas sa sémantique matérielle pour synchroniser l'affichage ou obtenir de meilleures performances.
- Une session possède explicitement son état et ses ressources. Définir les transitions création, chargement, exécution, pause, reprise et fermeture. Relâcher les handles, buffers, surfaces et flux audio dans un ordre sûr, y compris après échec partiel.
- Séparer la surface de jeu native de Compose. L'interface ne pilote pas la boucle d'émulation au rythme des recompositions. Gérer les pertes de surface, rotations, redimensionnements et plusieurs écrans selon les capacités réelles du cœur.
- Ne bloquer ni le thread principal Android ni le callback audio avec du traitement lourd, des accès disque ou des verrous non bornés. Définir les mécanismes de transfert des données et la responsabilité de chaque fil. Gérer pause, focus audio, interruption et changement de périphérique.
- Ne pas supposer que tous les cœurs utilisent le même nombre d'écrans, format de pixels, fréquence vidéo, fréquence audio, disposition de commandes ou capacités. Décrire ce qui est supporté plutôt que forcer un profil de console universel.
- Utiliser le sélecteur système Android (SAF). Traiter URI, noms, extensions, tailles et contenus comme non fiables. Ne pas demander d'accès global au stockage sans nécessité.
- Séparer les sauvegardes persistantes du jeu et les états instantanés. Respecter les formats du cœur ; si un conteneur frontend est nécessaire, identifier sa version, le cœur, la compatibilité et le contenu du jeu sans stocker la ROM. Valider avant restauration, ne jamais écraser une sauvegarde saine en cas d'échec. Les écritures importantes doivent être atomiques ou disposer d'une stratégie de récupération vérifiée.
- Ne pas enregistrer de chemin confidentiel, ROM, contenu de sauvegarde, clé ou donnée personnelle dans les logs. Fonctionnement local sans compte obligatoire ; réseau, télémétrie et services distants ne sont ajoutés que sur demande explicite.

### Succès universels

- Distinguer les deux modes du service : Casual (anciennement Softcore) et Hardcore. Garder les événements, la session, les lectures mémoire et le client communs ; séparer uniquement les politiques spécifiques aux modes.
- Distinguer Connect API, utilisée par rcheevos pour l'intégration émulateur, et Web API, facultative et réservée aux consultations nécessaires. Ne jamais utiliser la Web API pour soumettre des succès, ni créer de catalogue de jeux. Ses identifiants sont distincts du jeton de session Connect ; ne pas embarquer de clé partagée et protéger tout secret utilisateur avec le Keystore. Respecter les quotas, limiter les requêtes et ne faire aucun appel si le service est désactivé. Références : [Web API](https://api-docs.retroachievements.org/) et [glossaire officiel](https://docs.retroachievements.org/general/glossary).

- L'interface et l'observation de session fonctionnent avec tout cœur compatible ; l'intégration de RetroAchievements reste dans le module autonome retroachievements/ : client natif, mapping, modes Casual et Hardcore, API et transport réseau isolés. Ne pas créer de registre de fournisseurs, de plug-ins de services de succès, d'interface multi-fournisseurs ou de prise en charge d'un autre service. Pas de duplication dans features/, android/ ou native/ à la racine. Le module se connecte au contrat public de l'hôte, jamais directement aux internes d'un cœur.
- Utiliser rcheevos, bibliothèque C officielle de RetroAchievements (MIT), via rc_client, en vérifiant version, provenance, dépendances et licence avant intégration. Préserver les notices. Ne pas réimplémenter les déclencheurs, le protocole ou la logique de vérification du service. Utiliser l'empreinte attendue par RetroAchievements sans transférer le fichier de jeu lui-même.
- L'accès mémoire se fait en lecture seule, borné, avec contexte de session et synchronisation définis. Ne jamais fabriquer une donnée manquante ni écrire dans la RAM pour évaluer un succès. Si le cœur ou le contenu ne dispose pas des capacités nécessaires, afficher l'indisponibilité des succès et continuer l'émulation normalement.
- Le service est activé explicitement. Les jetons restent dans un stockage Android protégé par le Keystore, jamais en clair dans DataStore, Git, ni les logs. Les communications utilisent HTTPS, identifiant client exact, erreurs asynchrones et annulation ; ne jamais bloquer l'émulation ou exposer des données privées en cas de perte réseau. Distinguer détection locale et confirmation du serveur.
- Commencer par Casual pour valider l'intégration. Le mode Hardcore exige les restrictions en vigueur de RetroAchievements, appliquées par l'hôte sur tous les chemins (états instantanés chargés, rewind, triche, ralentissement et autres actions proscrites selon les exigences officielles). Ne jamais simuler une conformité, un déblocage, une réponse serveur ou une identité de client reconnu. La reconnaissance Hardcore doit être confirmée par le service avant annonce ; toute communication externe du mainteneur nécessite son accord.
- Prévoir des tests synthétiques du mapping, lecture hors limites, identifiant de jeu, sessions, désactivation, erreurs réseau, authentification, séparation Casual/Hardcore et préservation de sauvegardes. Aucun succès de compte réel ne doit être généré par un test automatisé. Sources de référence : [guide rc_client](https://github.com/RetroAchievements/rcheevos/wiki/rc_client-integration), [exigences Hardcore](https://docs.retroachievements.org/general/hardcore-compliance-requirements).

## 5. Simplicité, refactorisation et style

- Écrire le minimum nécessaire pour satisfaire le besoin actuel. Pas de code mort, de stubs décoratifs, de scaffolding massif, de nouvelles couches sans usage, de génération inutile ou de dépendance sans bénéfice.
- Organiser par responsabilité, jamais par numéro ou nom de phase. Ne pas préimplémenter des fonctionnalités de consoles ou des intégrations multiplateformes avant le besoin réel.
- La génération de code doit résoudre un besoin concret, être reproductible et avoir une source de vérité identifiée. Ne pas retoucher les sorties générées à la main.
- Réviser les fichiers à partir de 800 lignes de source, 1000 lignes de tests ou 80 lignes par fonction. Refactoriser avant de rallonger lorsqu'un découpage améliore la cohérence ; toute exception doit être justifiée. Éviter autant les fichiers géants que les micro-fichiers sans valeur.
- Séparer refactorisation et évolution fonctionnelle. Préserver les contrats, les formats persistants et le comportement utile ; vérifier avant et après.
- Identifiants en anglais ; documentation et commentaires explicatifs en français clair lorsque le contexte s'y prête. Commenter le pourquoi, les invariants et les contrats, pas les instructions triviales.
- Tirets longs interdits : U+2013 et U+2014. Employer le trait d'union ASCII U+002D ou reformuler, y compris dans les textes, commentaires, noms de branches et messages de commit. Ne pas altérer un fichier tiers authentique pour lui imposer ce style.
- Les noms des modules, packages et crates décrivent leur responsabilité. Ne pas inventer un identifiant Android, une version publique ou une configuration de signature sans décision appropriée.

## 6. Tests, qualité, sécurité et performances

- Chaque correction fonctionnelle doit avoir une preuve de régression adaptée. Vérifier les erreurs, limites, tailles, entrées malformées, échecs ABI, ressources indisponibles, interruptions de session et restauration.
- Tester l'ABI et la propriété des buffers avec un cœur synthétique si nécessaire, puis intégrer un véritable cœur dès que son contrat public est disponible. Ne pas considérer un mock comme une validation de compatibilité réelle.
- Valider les transitions de cycle de vie et le rendu sur Android réel, dont ARM64, la rotation, la reprise, les commandes simultanées, le focus audio et la restauration. Distinguer compilation croisée, tests exécutés et essais physiques.
- Exécuter les tests Kotlin, C++, Rust, JNI, le lint et la compilation pertinents. Ajouter des sanitizers compatibles et justifier chaque bloc Rust unsafe. Ne pas désactiver ou affaiblir des tests pour rendre la CI verte.
- Les shaders et buffers graphiques doivent être validés ; vérifier les capacités Vulkan avant de les utiliser. Préserver les exigences de précision du cœur. Ne pas activer globalement fast-math ni contourner les protections mémoire.
- Mesurer avant et après une optimisation. Documenter appareil, OS, compilateur, configuration, charge, latence, durée de trame, mémoire, pertes audio, consommation ou température lorsque pertinents. Ne jamais annoncer de gain non mesuré.
- Aucun secret dans Git, y compris les clés de signature Android. Ne jamais exposer des données privées dans les diagnostics, traces ou fixtures. Privilégier le moindre privilège et des dépendances verrouillées.

## 7. Workflow de contribution

1. Lire ces règles, les décisions existantes et les fichiers directement concernés.
2. Définir un objectif vérifiable et choisir le plus petit incrément utilisable.
3. Vérifier la toolchain, les contrats ABI, les commandes disponibles et les risques. Ne pas les inventer.
4. Mettre en œuvre le besoin et les tests utiles en respectant les frontières. Utiliser les compétences CorvusSoftware adaptées si disponibles.
5. Exécuter d'abord les vérifications ciblées, puis le build et les tests pertinents.
6. Examiner le diff : aucun changement hors périmètre, code inutile, tiret long, secret ni régression.
7. Documenter les résultats réellement obtenus, les limites et vérifications non exécutées. Ne pas déclarer une fonctionnalité terminée sans preuve suffisante.

- L'initialisation est uniquement structurelle. La première étape de développement valide la toolchain Android et les frontières Kotlin/JNI/C++/Rust ; la suivante vise une session complète avec un premier cœur (ouverture de fichier, rendu, audio, entrée, pause et sauvegarde).
- Ajouter progressivement les cœurs lorsque le contrat et le scénario d'intégration sont validés. Ne pas considérer l'ensemble des consoles comme supporté à partir d'un seul test.
- Respecter les changements existants des contributeurs. Aucun changement de licence, format persistant, ABI publique, accès, publication ou opération Git destructive sans accord explicite.
- Ne pas faire de commit, push, merge, publication ou déploiement sans accord du propriétaire. La configuration de CI, les outils de build, les scripts et les tests doivent être établis et vérifiés au moment de leur implémentation.

## 8. README gelé

- README.md à la racine est gelé. Ne jamais le modifier, le régénérer, le reformater ni le supprimer dans le cadre d'une tâche de développement, de maintenance ou de documentation.
- Préserver intégralement sa présentation, le logo CorvusSoftware, les badges, leurs versions, couleurs, liens et ordre. Aucune synchronisation automatique des badges ou du README.
- Documenter les évolutions techniques, la compatibilité, les commandes, les versions et l'avancement dans docs/, ROADMAP.md et les manifests appropriés.
- Seule une demande explicite du propriétaire visant précisément README.md autorise une modification, limitée au périmètre demandé.
- Avant chaque commit, vérifier que le diff ne contient aucune modification non autorisée du README. Préserver toute modification déjà effectuée par l'utilisateur.
