# Phase 2 - État des contrats d'intégration

## Premier fournisseur examiné

L'examen porte sur [RavenHybride à la révision ee2d864](https://github.com/GhostPunishR/RavenHybride/tree/ee2d86460b5a5d8fe1f30754e6646331d4ac2e1f). Aucun fichier de ce dépôt n'a été importé.

- La [cible CMake raven_cgb](https://github.com/GhostPunishR/RavenHybride/blob/ee2d86460b5a5d8fe1f30754e6646331d4ac2e1f/cores/cgb/CMakeLists.txt) construit une bibliothèque statique et expose les en-têtes C++ de son dossier source pendant le build.
- La [feuille de route](https://github.com/GhostPunishR/RavenHybride/blob/ee2d86460b5a5d8fe1f30754e6646331d4ac2e1f/ROADMAP.md) précise que le test d'intégration appelle le cœur directement en C++. L'interface C reste à stabiliser.
- La [preuve C++/Rust](https://github.com/GhostPunishR/RavenHybride/blob/ee2d86460b5a5d8fe1f30754e6646331d4ac2e1f/docs/phase0.md) teste une rotation d'entier. Elle ne fournit aucune fonction de gestion de session CGB.

Aucun contrat C public versionné de session CGB n'a été identifié dans cette révision. Les symboles de création et de fermeture, les capacités, les entrées, les sorties, la propriété des buffers et les erreurs restent à examiner lorsque des en-têtes canoniques seront disponibles. Une extension de fichier ou la présence de la cible CMake ne suffit pas à valider un cœur.

## Parcours proposé pour le SDK

1. Construire séparément un cœur synthétique de conformité, limité aux tests et indépendant de RavenHybride. Le lier à la compilation dans une cible de test distincte de l'APK. Ne charger aucun binaire fourni par l'utilisateur.
2. Enregistrer pour chaque candidat la source, la révision immuable, la cible, la chaîne de compilation, la licence et les notices. Pour une archive, vérifier également son empreinte avant le build. Refuser toute provenance, licence ou architecture non validée.
3. Vérifier la négociation des versions, tailles de structures et capacités avant de créer une session. Tester les refus et la fermeture après initialisation partielle. Vérifier séparément le fonctionnement avec et sans accès mémoire facultatif en lecture seule.
4. Réexaminer les en-têtes versionnés du premier cœur réel avant toute adaptation. Réutiliser leurs types et symboles. Ajouter un adaptateur uniquement si une incompatibilité est démontrée.

Cette proposition ne définit aucune ABI publique. Le registre de sessions de contrôle de la phase 1 reste privé et ne déclare aucune console compatible.
