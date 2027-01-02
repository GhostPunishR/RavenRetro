# SDK CorvusRetro - ABI C v1, préversion

Le [contrat C](include/corvusretro/core.h) sert à intégrer un fournisseur de confiance au moment de la compilation. Le [cœur d'exemple](example/example.c) se compile en C11, sans Android, RavenCore ni CorvusCore. Sa seule entrée est une séquence de trois octets, les deux lettres ASCII CR puis une graine. Il produit quatre pixels et du silence. Il est réservé aux tests.

## Renommage du SDK

Le SDK CorvusRetro en préversion utilise maintenant `corvusretro/core.h` et les identifiants `cr_*` / `CR_*`. Les dispositions mémoire, valeurs numériques, signatures de rappel et droits de propriété de l'ABI C v1 sont inchangés. Les consommateurs des anciens noms doivent mettre à jour leurs sources et reconstruire leurs bibliothèques. Le marqueur CR du cœur synthétique est une donnée de test, pas un format de jeux ou de sauvegardes.

## Essayer le SDK

Sous Linux x86-64, installer CMake 3.22.1 ou ultérieur, Ninja et les compilateurs C11 et C++20 avec ASan, LSan et UBSan. Depuis la racine du dépôt, exécuter :

```sh
tools/check-sdk.sh
```

Le script configure le fournisseur dans son propre projet CMake, installe sa bibliothèque statique et son en-tête dans build/sdk/provider, puis compile et exécute [la conformité](../tests/native/conformance.cpp) dans un deuxième projet. Pour construire uniquement le fournisseur :

```sh
cmake -S sdk/example -B build/example -G Ninja
cmake --build build/example
cmake --install build/example --prefix "$PWD/build/provider"
```

Pour un autre cœur, inclure `<corvusretro/core.h>` depuis sdk/include, exporter une fonction C au nom unique et retourner un pointeur vers une table `cr_core` statique immuable. Lier cette bibliothèque à la cible de test, ajouter l'en-tête du fournisseur et enregistrer sa table avant la première utilisation. Le [test GBC](../tests/integration/gbc_test.cpp) illustre la sélection par identifiant de deux fournisseurs liés ensemble. Le [guide d'intégration](../docs/integration.md) précise les versions et les contrôles de provenance.

## Enregistrement et compatibilité

- Même architecture, conventions d'appel et alignement naturel de la plateforme pour le cœur et l'hôte. Ne pas modifier le packing. Les deux premiers champs de la table sont des entiers non signés de 32 bits. Cette version exige exactement `CR_ABI_VERSION` et `sizeof(cr_core)`. Recompiler les deux côtés après tout changement incompatible et incrémenter la version.
- `id` identifie le fournisseur de manière unique. `system` identifie le système matériel. Chaînes UTF-8 non vides terminées par zéro, valables autant que la table. Le registre accepte au plus 16 entrées. Le remplir avant de le partager en lecture. La sélection par identifiant ne valide pas le contenu.
- `capabilities` ne contient que les bits connus. `begin` refuse les capacités requises manquantes avant la création. Toutes les fonctions sont obligatoires sauf `read`, présente exactement si `CR_CAP_OBSERVATION` est annoncé. Une table native est du code de confiance, les contrôles de cohérence ne constituent pas une isolation.

## Cycle de vie

Le pilote C++ [CoreSession](../native/core-host/session/core_session.h) conserve un seul handle opaque par session. Les méthodes sont synchrones et sérialisées par session. Des instances indépendantes peuvent travailler en parallèle. Aucune exception, panique, référence JVM, allocation à libérer par l'autre côté ni rappel différé ne traverse la table C. Ne jamais rappeler la session depuis une fonction du fournisseur.

| Opération | Règle |
| --- | --- |
| begin | Depuis inactive, valider la table puis appeler create. Un handle non nul ouvre le chargement. |
| cancel | Entre begin et load, détruire le handle et revenir à inactive. |
| load | Lire les données empruntées avant le retour, copier ce qui doit survivre, remplir cr_format et passer à ready. L'hôte conserve une copie de l'identifiant de contenu non vide. |
| start, pause | Démarrer depuis ready ou paused. Suspendre depuis running. L'hôte suspend les appels step et conserve l'instance. |
| step | En running, fournir l'état complet des commandes et avancer d'une seule trame. Le cœur maîtrise son temps émulé. |
| close | Attendre l'opération en cours, passer par closing, appeler destroy une seule fois puis revenir à inactive. Fermeture répétée autorisée. |

Une création nulle, un échec du fournisseur au chargement ou au pas de trame, un format ou résultat incohérent conduisent à error après libération des ressources acquises. Appeler close pour réarmer la session. Une commande invalide ou un tampon insuffisant détecté avant step ne fait pas avancer la machine. L'appelant rejoint ses fils avant de détruire CoreSession. Une annulation ne préempte pas du code natif déjà en cours.

## Trame et observation

Les pointeurs sont alignés, distincts, empruntés pour un seul appel. L'hôte alloue les sorties. Le format reste stable jusqu'à la fermeture. Seul un retour CR_OK autorise la consommation du résultat.

- Vidéo en mots uint32_t ARGB8888, valeur 0xAARRGGBB, ligne supérieure en premier. Pas de ligne de width mots, sans padding. Dimensions positives, produit vérifié avant écriture. fps est la fréquence nominale positive et finie.
- Son PCM16 signé stéréo entrelacé gauche/droite. audio_hz est le nombre de paires par seconde. max_samples et sample_count comptent les valeurs individuelles, toujours en nombre pair. Le fournisseur écrit au plus max_samples et renseigne sample_count. Il ne modifie ni les pointeurs ni les capacités.
- Entrées groupées sur 32 bits, un bit actif par commande pressée. Chaque fournisseur documente son ordre. Le masque button_mask rejette les bits non pris en charge. L'exemple utilise le bit 0.
- L'observation est facultative et indépendante du réseau. Sans elle, memory_size vaut zéro et read est nul. Avec elle, le fournisseur documente son espace logique d'octets [0, memory_size[ et ses éventuels trous. Les quatre octets de l'exemple sont la graine, le numéro de trame modulo 256, la commande et la signature 0xA5.
- L'appel observe réalise une copie en lecture seule sous le même verrou que step et renvoie le système, l'identifiant fourni par l'hôte, la trame achevée et l'état. La trame zéro précède le premier pas. Une lecture ne touche pas à l'horloge ni au bus émulé. Une lecture partielle est refusée et la destination effacée. Les lectures hors limites sont rejetées avant l'appel. Plusieurs lectures séparées ne forment pas une transaction.
- Les transitions réussies de chargement, démarrage, pause, reprise et fermeture constituent les événements synchrones de l'hôte. L'observateur demande ses données après le pas et avant le suivant. Aucune lecture après fermeture. Aucun compte ou fournisseur de succès requis.

Les codes de retour sont définis dans core.h. CR_INVALID concerne les arguments, CR_INCOMPATIBLE le format ou la version, CR_UNSUPPORTED une capacité, CR_BAD_STATE l'ordre des opérations, CR_LOAD_FAILED le contenu, CR_CORE_FAILED l'exécution et CR_BUFFER les limites ou un résultat incomplet.
