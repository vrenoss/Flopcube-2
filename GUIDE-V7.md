# FlopCube 2 • Éditeur et classements v7

## Installation

Cette mise à jour s’applique au dépôt vrenoss/Flopcube-2, commit 6dc97fb. Conserve une copie de tes modifications locales. Extrais l’archive dans le dossier contenant le Makefile, puis recompile le jeu et le vérificateur avec raylib 5.5 et libcurl.

```sh
make -B
./app
```

Ouvre **Editor** et saisis **Trigger_Lab_v7**. Lance **Test** et laisse le cube avancer sans sauter. Les panneaux bleus deviennent translucides, les scies montent, deux scies tournent autour du carré jaune et les pointes disparaissent avant le passage du cube. Reviens avec Échap puis Quit pour voir les hitboxes du dernier essai en rouge et bleu, échantillonnées à 60 Hz.

Les niveaux v1 à v6 restent lisibles. Chaque sauvegarde écrit la v7. Garde des copies si tu utilises encore un ancien client. L’archive ne remplace ni les sauvegardes, ni la base SQLite, ni les musiques.

## Construction

- Dans **Edit**, clique sur un objet, maintiens Maj pour en ajouter ou trace une zone. Sur une pile, le clic prend le premier objet visible au-dessus. Le cadenas lie la sélection. Reclique sur le cadenas d’un ensemble lié pour le délier. Une copie reçoit des liens indépendants.
- **Obj settings** modifie les propriétés des objets sélectionnés. Clique sur un nombre et saisis sa valeur. Maj accélère les boutons + et −. Ferme avec Done ou Échap. Les propriétés non touchées restent individuelles.
- **Z order** va de −32 768 à 32 767. Le joueur passe entre 0 et 1. À valeur égale, le dernier bloc placé apparaît au-dessus.
- **Editor layer** va de 0 à 65 535. Dans la barre, + et − changent le calque, un clic sur son nom revient à All, un clic droit permet de saisir son numéro. All pose les nouveaux blocs sur le calque 0. Un filtre garde les autres calques visibles en transparence et les protège même si les objets sont liés.
- **Group ID** assigne un groupe par objet. Le groupe 0 est sans effet. Un lien de sélection est indépendant du groupe de trigger.
- La jauge de taille va de 0,25 à 2,00 par pas de 0,01. Elle conserve le bas gauche. **Color** utilise la roue et la luminosité. La teinte multiplie les couleurs du PNG. Le carré blanc de **Blocks** permet une couleur pleine sans collision.
- **Spikes** contient les trois scies à collision circulaire et les pointes plates. Remplace les PNG de **assets/texture/** en gardant leurs noms et la transparence, puis relance le jeu. La géométrie des collisions reste indépendante du dessin.

## Triggers

Dans **Build → Triggers**, place un marqueur. Sélectionne-le en mode Edit puis ouvre Obj settings. **Target group** doit correspondre au Group ID des objets. Chaque marqueur s’active une fois quand le centre du joueur franchit sa ligne verticale. Deux marqueurs à la même abscisse démarrent dans l’ordre de placement. La durée est en millisecondes, de 0 à 65 535. Zéro donne un effet immédiat.

| Trigger | Exemple |
| --- | --- |
| Move | X = 15 et Y = 10 sur 500 ms déplacent le groupe de 1,5 case à droite et d’une case vers le haut en une demi-seconde. |
| Alpha | Opacity = 0 rend invisible, 100 rétablit l’opacité. Les collisions restent actives. Un nouveau fondu reprend à l’opacité courante. |
| Rotate | 720 fait deux tours horaires. −90 fait un quart de tour inverse. Pivot group = 0 utilise le centre moyen des objets à l’activation. Un autre groupe sert de pivot mobile. Orientation locked conserve l’orientation des images. |
| Toggle | OFF désactive le rendu et les collisions. Place un second marqueur sur ON pour les rétablir. |

Le bouton Easing parcourt 13 courbes. Les mouvements et rotations peuvent se superposer. Les marqueurs, StartPos et les changements de fond ne font pas partie des cibles. StartPos estime le temps écoulé à partir des portails de vitesse. Un parcours qui évite certains portails peut donc différer du test depuis le début.

## Community

Arrête l’ancien processus du serveur et sauvegarde ta base avant la mise à jour. Installe aussi les fichiers sur la machine du serveur, lance **make -B verify**, puis relance ton script habituel. La table runs se crée automatiquement dans la base existante. Les joueurs ont besoin du nouveau client pour la v7. La limite communautaire reste de 8 000 objets et 10 minutes. La limite locale du fichier est de 100 000 objets.

Dans la fiche d’un niveau en ligne, clique sur **Leaderboard**. Global montre le meilleur pourcentage de chacun, Friends les amis réciproques et toi, Daily le meilleur de chaque joueur depuis minuit UTC. À égalité, la première performance enregistrée passe devant. Chaque révision possède son classement.

Les scores viennent des replays vérifiés côté serveur, y compris les morts avant la fin. Il faut être connecté et jouer en mode normal. Practice, StartPos et les essais avec noclip sont exclus. Les anciennes statistiques privées ne sont pas importées dans ce classement. Les points restent réservés aux victoires approuvées, une fois par niveau.

## Vérification

```sh
make test
python3 server/test_api.py
```

Le second test utilise les dépendances de server/requirements.txt et une base temporaire. Le test de charge mesure uniquement les collisions CPU sur des objets répartis dans le niveau. Beaucoup d’objets dans la même zone, des groupes animés très grands ou des effets simultanés peuvent encore faire baisser les FPS.
