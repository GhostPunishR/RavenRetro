# Contribuer à CorvusRetro

Merci de contribuer à CorvusRetro, un frontend universel d'émulation rétro multicœur dont la première plateforme est Android. Les contributions de développeurs de cœurs externes sont les bienvenues, indépendamment de CorvusCore.

## Avant de commencer

- Lire [README.md](README.md), [AGENTS.md](AGENTS.md), [ROADMAP.md](ROADMAP.md) et le [code de conduite](CODE_OF_CONDUCT.md).
- Identifier la phase active, les modules concernés et les contraintes existantes. Ne pas anticiper une phase dont les prérequis ne sont pas validés.
- Rechercher une issue existante pour éviter les doublons. Utiliser les [formulaires GitHub](https://github.com/CorvusSoftware/CorvusRetro/issues/new/choose) pour un bug, une évolution ou une intégration de cœur.
- Pour un changement important d'architecture, d'ABI, de format persistant, de dépendance ou de licence, discuter d'abord de la proposition avec le mainteneur. Les vulnérabilités doivent être signalées selon [SECURITY.md](SECURITY.md), jamais dans une issue publique détaillée.

## Environnement de développement

Cloner le dépôt depuis un fork ou utiliser un checkout autorisé :

```bash
git clone https://github.com/CorvusSoftware/CorvusRetro.git
cd CorvusRetro
```

La documentation de la toolchain et les commandes de compilation se trouvent dans [docs/](docs/) lorsqu'elles sont établies et vérifiées. Respecter les versions verrouillées de Gradle, Kotlin, NDK, CMake/Ninja, Rust/Cargo et les autres outils nécessaires. Le squelette du dépôt seul n'est pas une application compilable.

## Workflow de contribution

1. Créer une branche de travail depuis la branche principale à jour. Donner à la branche un nom court lié à la tâche.
2. Examiner les fichiers directement concernés, les contrats publics, tests et risques de régression.
3. Implémenter le plus petit changement correct en respectant les frontières de l'architecture.
4. Ajouter ou adapter les tests pertinents, exécuter les vérifications ciblées puis les vérifications plus larges adaptées au risque.
5. Relire le diff : aucun changement sans rapport, code mort, secret, dépendance superflue ou régression connue.
6. Rédiger des commits explicites et limités à une responsabilité. Ne pas mélanger correction fonctionnelle et refactorisation sans nécessité.
7. Ouvrir une pull request en utilisant le modèle prévu. Indiquer l'objectif, les preuves réelles, les limites, les risques et les conditions de réussite.
8. Répondre aux retours de revue. La décision de fusion, de distribution et de release appartient au mainteneur.

## Conventions techniques

- Respecter les responsabilités de modules définies dans AGENTS.md ; ne pas créer de dossiers fourre-tout.
- Kotlin/Compose pour Android, C++ pour l'hôte natif, Rust pour les responsabilités de validation et de persistance justifiées, GLSL pour les shaders, Python pour l'outillage.
- Ne pas réimplémenter le matériel d'une console ni dupliquer les cœurs. Aucun appel JNI/FFI par instruction ou pixel.
- Les interfaces sont versionnées, les erreurs propagées et la propriété des ressources explicite. Aucun SQL, catalogue de jeux ou téléchargement automatique de contenu.
- Code et identifiants en anglais ; commentaires et documentation en français lorsque approprié. Les contributions et discussions peuvent être rédigées en français ou en anglais.
- N'introduire ni tiret long (U+2013/U+2014), code généré inutile, fichier vide de réservation non justifié, binaire généré, secret ou contenu de jeu propriétaire.

## Intégrer un cœur externe

CorvusRetro est indépendant de CorvusCore. Une intégration externe exige un cœur autorisé, ses sources ou artefacts versionnés, la documentation de son ABI C, ses capacités réelles et une licence compatible.

Le [SDK en préversion](sdk/README.md) décrit le contrat C v1 et l'enregistrement d'un fournisseur. Exécuter `tools/check-sdk.sh` pour tester le cœur indépendant. Le [guide d'intégration](docs/integration.md) présente aussi le test facultatif avec RavenCore.

Pour proposer un cœur, fournir son dépôt public ou sa provenance autorisée, sa version, sa licence, les exigences de compilation et les capacités vérifiées. Un adaptateur n'est nécessaire que si une incompatibilité ABI constatée le justifie. Ne pas intégrer une bibliothèque native arbitrairement téléchargée à l'exécution.

Chaque cœur doit réussir les tests de conformité, l'intégration Android ARM64, la validation des capacités et des données, ainsi que les tests de régression des cœurs existants. Un build réussi ne suffit pas à annoncer une console supportée.

## Contribuer aux succès universels

Le module [retroachievements/](retroachievements/) utilise exclusivement RetroAchievements. Les contributions doivent respecter le contrat public des cœurs : capacité facultative de lecture mémoire bornée en lecture seule, identification du système et du contenu, observation cohérente de session. Déclarer explicitement si ces capacités ne sont pas présentes ; cela ne bloque pas une intégration d'émulation.

Utiliser les sources officielles de RetroAchievements et leur bibliothèque rcheevos ; ne pas copier un autre émulateur, reproduire le protocole ni falsifier de succès. Les tests automatisés utilisent des fixtures synthétiques et des réponses isolées, jamais un compte réel. Ne pas fournir de jeton ou de fichier de jeu dans les rapports. Distinguer Casual (anciennement Softcore) et Hardcore ainsi que Connect API (via rc_client) et Web API (consultation facultative). Documenter séparément les résultats Casual et la reconnaissance Hardcore confirmée, selon [la roadmap](ROADMAP.md).

## Vérification et preuves

- Fournir les commandes effectivement exécutées et leurs résultats. Distinguer compilation croisée, tests exécutés et essais physiques.
- Pour une correction, reproduire l'échec, isoler la cause et ajouter une preuve de régression.
- Pour l'interface et les entrées, tester les interactions, la rotation, le cycle de vie, les tailles d'écran pertinentes et les contrôles simultanés.
- Pour l'ABI, tester les versions incompatibles, les tailles, les erreurs, les ressources et la durée de vie.
- Pour les données, tester corruption, échec d'écriture, compatibilité, restauration et préservation de l'original.
- Pour les performances, documenter scénario, version, matériel, mesures avant/après et résultats observables.
- Ne jamais neutraliser une vérification pour rendre une CI verte. Documenter les tests indisponibles et les blocages.

## Licences et provenance

Les contributions originales à CorvusRetro sont destinées à être distribuées sous [AGPL-3.0-only](LICENSE). En proposant une contribution, vérifier que les droits nécessaires à cette distribution sont détenus ou établis.

Ne pas inclure de code tiers, ROM, BIOS, firmware propriétaire, clé, image, son ou donnée sans les droits nécessaires. Documenter les sources autorisées et conserver les licences et mentions d'attribution applicables. Les tests utilisent des données synthétiques originales ; aucune ROM commerciale ne doit être jointe à une issue ou à une pull request.

Pour tout doute de licence, suspendre l'intégration et demander une décision au mainteneur.
