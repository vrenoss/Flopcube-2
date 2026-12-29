# Flop Cube • Communauté

## Premier lancement sur Linux x86-64

Extrais le ZIP dans un nouveau dossier accessible en écriture. Ouvre deux terminaux dans ce dossier. Le serveur requiert Python 3.11 ou 3.12 avec venv et pip, et Internet pour installer ses dépendances au premier démarrage. Le jeu fourni requiert libcurl.so.4 et un environnement graphique. Raylib 5.5 est intégré aux deux exécutables Linux.

Dans le premier terminal, lance le serveur local.

```sh
sh serveur-local.sh
```

Dans le second, lance le jeu.

```sh
chmod +x app
./app
```

Ouvre Community, saisis un pseudo de 3 à 24 caractères (lettres ASCII, chiffres, tiret ou underscore) et un mot de passe unique de 10 à 96 caractères ASCII imprimables. Clique sur Register. Le compte est connecté automatiquement. La session en mémoire dure au maximum 24 h. Utilise Log in au prochain lancement.

Pour devenir administrateur, remplace MonPseudo par ton pseudo dans cette commande exécutée sur la machine du serveur, à la racine du jeu.

```sh
.venv/bin/python server/api.py MonPseudo admin
```

Clique sur Log out puis reconnecte-toi. La commande invalide les anciennes sessions du compte. Les autres rôles disponibles sont mod, player et banned. Aucun compte n'obtient de droits automatiquement. La gestion des rôles et les suspensions se font en ligne de commande. Pour retirer une publication d'un compte suspendu, utilise Hide.

## Publier

1. Sauvegarde le niveau dans Editor. Pour un ancien fichier, ouvre-le et sauvegarde-le au format v5. Retire tout StartPos. Le nom doit comporter 1 à 31 lettres ASCII, chiffres, tirets ou underscores.
2. Connecte-toi et ouvre Community → Publish. Clique sur Verify à côté du niveau. Pour un essai sans obstacle, utilise Jonctions et laisse avancer le cube sans cliquer.
3. Termine le niveau depuis le début. Le mode Practice est désactivé pendant ce parcours. Reviens avec Back to Publish puis clique sur Publish. Le replay reste en mémoire pendant la session. Si tu quittes le jeu, changes de compte ou commences une autre vérification, refais le parcours.
4. Le serveur rejoue les entrées à 720 Hz avec le moteur C. La preuve porte sur la jouabilité de cette version. Elle ne prouve ni l'identité de la personne aux commandes ni l'absence d'automatisation.
5. Le même nom pour le même compte crée une révision. Changer de nom crée une publication distincte. Un fichier identique à la dernière version est refusé. Le jeu vérifie les octets du fichier au moment de publier.

Limites de cette version locale : 8 000 objets, 10 minutes, 15 secondes de calcul serveur par replay. Un niveau dense peut dépasser le délai. Les musiques restent locales. Seul leur nom de fichier est inclus. Les caractères autorisés sont les lettres ASCII, chiffres, espaces, points simples, apostrophes, tirets, underscores et parenthèses.

## Consulter et modérer

Recent affiche les dernières versions publiques. Popular classe par likes. Recherche par titre, auteur ou ID. Clique sur All difficulties pour parcourir les notes. Sélectionne une ligne puis Play ou Download. Les deux enregistrent le fichier dans community/ pour Offline. Les téléchargements sont séparés de tes créations. Like et Report sont limités à une fois par compte et par niveau.

Moderation affiche les signalements en premier. Choisis une version, joue-la, règle la difficulté avec − et + puis clique sur Approve. Reject retire l'approbation de cette version tout en la laissant visible si elle est la plus récente. Hide masque toutes les versions, Restore les réaffiche. Clear reports efface les signalements. Le serveur journalise les décisions. L'onglet Approved conserve la version approuvée jusqu'à son remplacement ou son retrait.

## Partager avec d'autres joueurs

Le serveur fourni écoute uniquement sur cette machine. Pour une communauté publique, utilise un hôte permanent, un seul processus Uvicorn derrière un proxy HTTPS, une limite de corps de 500 000 octets et des quotas au proxy. Garde la base SQLite et ses fichiers WAL hors des dossiers publics. Sauvegarde la base via l'API de sauvegarde SQLite. FC_DB permet de choisir son chemin. Utilise le même chemin pour la commande admin. Exécute le vérificateur sous un compte dédié sans privilèges avec des limites de ressources et isole-le avant ouverture publique. Ne distribue jamais ta base ou ton environnement Python.

Pour choisir un serveur distant, les clients définissent FLOPCUBE_API avec son URL HTTPS sans barre finale. Par exemple sous Linux, remplace le domaine dans la commande suivante.

```sh
FLOPCUBE_API=https://jeu.example.org ./app
```

Sous PowerShell, utilise `$env:FLOPCUBE_API="https://jeu.example.org"` puis `.\app.exe`. Tous les joueurs doivent utiliser la même adresse et une version compatible du moteur. Une mise à jour de la physique doit être déployée simultanément sur le client et le vérificateur. Ce prototype ne propose pas de récupération de mot de passe, de migration automatique des règles physiques ou de protection complète contre les abus publics.

## Compilation et tests

Avec les bibliothèques de développement raylib 5.5 et libcurl, lance `make -B app verify` puis `make test`. Pour les tests de l'API après installation des dépendances Python, lance `.venv/bin/python server/test_api.py`. Ce test utilise une base temporaire.

Windows 64 bits : configuration CMake fournie, non testée ici. Avec Visual Studio, CMake et vcpkg, installe raylib et curl pour x64-windows. Utilise le fichier de configuration vcpkg dans la commande suivante depuis PowerShell.

```powershell
vcpkg install raylib:x64-windows curl:x64-windows
cmake -S . -B build -A x64 -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
```

Place app.exe et ses DLL à la racine du jeu, à côté de assets et lvl. Les joueurs qui se connectent à un serveur existant n'ont besoin ni de Python ni de verify. Pour un serveur Windows local, place aussi verify.exe à la racine et lance Python avec les mêmes dépendances et la commande `python -m uvicorn server.api:app`.

Le projet reprend FlopCube-Orbes avec le correctif des textures vertes et noires. Les niveaux de ton PC qui ne figuraient pas dans les archives restent à copier dans lvl/custom. Conserve tes sauvegardes locales.
