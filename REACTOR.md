# FlopCube 2 · Reactor

Mise à jour des sources pour le commit 07b21aa. Arrête le jeu et le serveur. Conserve une copie de ton projet et de ta base avant la mise à jour. Extrais le ZIP à la racine du dépôt existant, à côté du Makefile. Les textures et musiques restent celles de ton installation.

Sous Fedora, depuis le projet, lance `make -B app verify`, puis `make test`. Si ton environnement Python existe déjà, lance `.venv/bin/python server/test_api.py`. Le test utilise une base temporaire. Relance ensuite `sh serveur-public.sh` avec ton installation Tailscale existante. Pour un premier démarrage local, lance `sh serveur-local.sh` et dans un autre terminal `FLOPCUBE_API=http://127.0.0.1:8000 ./app`.

Le serveur ajoute automatiquement la colonne de qualité et la vue des scores. Mets à jour le client des joueurs et le serveur ensemble. Le jeu lit les niveaux v1 à v6. Les sauvegardes de l’éditeur passent en v6. Les anciens clients ne lisent pas les niveaux v6.

## Essayer

- Ouvre Reactor_Lab dans Custom. Le niveau permet de tester les portails, les couleurs, la taille et les impulsions sans obstacle mortel.
- R relance l’essai ou revient au dernier checkpoint en Practice. Modifie Respawn dans Options. R garde son rôle de rotation dans l’éditeur.
- Dans Level, choisis Robot ou utilise le dernier portail de Portals. Un clic court produit un petit saut. Maintiens pour prolonger la poussée jusqu’à 0,20 s. Relâche puis réappuie pour sauter à nouveau. La physique est une approximation propre à FlopCube.
- Dans Orbs & pads, les objets rouges propulsent plus fort et les violets moins fort que les jaunes. Les orbes demandent un appui. Les pads se déclenchent au contact. La wave ignore ces impulsions.
- Dans Triggers, pose Color. Sélectionne-le avec Maj + clic, puis utilise BG color et Done. Le fond change quand le centre du joueur franchit la ligne verticale, quelle que soit sa hauteur. StartPos reste disponible dans Triggers.
- Maj + clic ou Maj + glisser sélectionne un ou plusieurs objets. Les boutons − et + modifient leur taille par quarts de bloc de ×0,25 à ×2, en gardant fixe le coin inférieur gauche de la case de base.
- Community > Ranks affiche les deux classements. Clique sur un joueur pour ouvrir son profil. Dans le menu des trois points d’un niveau, les modérateurs règlent Quality puis valident avec Approve. Un niveau approuvé visible donne 1 point créateur, 2 si sa qualité vaut 4/5 et 3 si elle vaut 5/5. La difficulté détermine les Flop Points. Un changement de note remplace le bonus précédent.
- Textures facultatives dans assets/ pour remplacer les dessins intégrés : orb_red.png, orb_purple.png, pad_red.png, pad_purple.png et portal_robot.png.

## Mise à jour de la physique, de l’éditeur et des comptes

- Dans Build, choisis Speed pour poser le portail orange 0,5×. Dans Level, choisis 0,5× pour commencer à cette vitesse. Le déplacement horizontal vaut 8,372 cases/s.
- Edit propose Select, Select all, Clear et Free move. Sélectionne par clic ou par rectangle. Maintiens Maj pour ajouter des objets par clic. En Free move, fais glisser un objet ou un groupe. Step règle les déplacements des touches et des boutons sur 1, 0,25, 0,1 ou 0,025 case. Le coin bas de la grille reste accessible au-dessus du panneau.
- F10 bascule entre la synchronisation verticale par défaut et la limite de 720 images/s. La simulation reste à 720 pas/s. La synchronisation verticale dépend de l’écran, du pilote et du compositeur.
- Les hauteurs du cube et du robot sont calibrées sur les mesures publiées, avec une tolérance de 0,0001 case lors des tests à plat. Les autres interactions, notamment les pentes et les changements de gravité, peuvent différer. Les anciens replays peuvent donner une autre trajectoire.
- Community synchronise les records à la connexion. Avant de changer de machine, clique sur Sync progress et attends Progress synced. Sur l’autre machine, connecte-toi au même compte et au même serveur. Pour récupérer les anciennes sauvegardes invitées de cette installation, utilise Import local sur le compte voulu. Le bouton importe aussi les records invités d’autres personnes ayant partagé cette installation.
- Seuls les scores officiels et communautaires sont synchronisés. Les meilleurs pourcentages normal et practice et le plus grand nombre de tentatives sont conservés pour une même version. Les niveaux de travail, touches, mots de passe et fichiers audio restent locaux. Les points restent calculés par le serveur à partir des validations.
- Dans Community, clique sur les trois points pour choisir Like ou Dislike. Un vote remplace le précédent. Comments est disponible dans ce menu et sur la fiche du niveau. Jusqu’à 140 caractères latins, accents inclus. L’auteur du commentaire et les modérateurs peuvent le supprimer.
- Le serveur crée ses tables au démarrage. Garde la base SQLite hors des fichiers distribués et du dépôt Git. Les anciens clients doivent être mis à jour pour les nouveaux objets et la validation des runs.
