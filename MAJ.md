# FlopCube • Community

Base Git a56bf67676c4a0f42e54147f55202414cd15882b. Les sources sont à compiler sur Fedora avec Raylib 5.5 et libcurl. Le client et le serveur doivent être mis à jour ensemble.

1. Arrêter le serveur. Conserver une copie privée du projet et de la base réelle. Ne pas reprendre la base d'un dépôt public.
2. Extraire les sources dans le dossier du jeu. L'archive ne contient ni base ni sauvegardes. Les tables friends et awards sont créées au premier démarrage.
3. Exécuter make -B app verify puis make test. Démarrer sh serveur-local.sh une fois si le dossier .venv est absent. Arrêter ce serveur local avant de lancer sh serveur-public.sh.
4. Lancer ./app ou extraire le client Windows et ouvrir FlopCube.exe. Les joueurs doivent se connecter dans Community avant de jouer pour recevoir les points. Pour un test local sous Linux utiliser FLOPCUBE_API=http://127.0.0.1:8000 ./app.
5. Les tests de l'API utilisent une base temporaire. Lancer .venv/bin/python server/test_api.py après compilation de verify.

Profile permet de rechercher un pseudo, puis Add friend. Le destinataire ouvre My profile, sélectionne la demande et clique sur Accept request. Friends montre les dernières publications des amis confirmés. Published levels liste les créations visibles. Cliquer sur le nom du créateur depuis une fiche ouvre son profil. Revenir avec Back pour noter, télécharger ou modérer un niveau sélectionné.

Les points sont égaux à la note sur 10. Les niveaux officiels utilisent pour cette version une note de 5. Un seul gain par compte et niveau, toutes révisions confondues. Les Creator Points comptent les niveaux visibles avec une version approuvée. Un niveau non noté, une copie hors ligne, un départ avancé, le mode Practice et le noclip ne rapportent rien. Seuls les replays de 10 minutes maximum sont transmis. Attendre la confirmation avant de quitter. Les anciennes victoires locales ne sont pas importées.

Accuracy = pourcentage de pas physiques sans contact mortel. Portail rose = mini (60 %), vert = taille normale. Pour le pad bleu, sol vers le haut et plafond vers le bas. Pour les poses latérales, position à gauche vers le haut, à droite vers le bas. Tester les anciens niveaux avec les nouvelles trajectoires.

Le dépôt d'origine suit déjà community.sqlite. Un .gitignore ne retire pas les fichiers déjà suivis. Retirer cette base du suivi avant toute nouvelle publication. Les exécutables app et verify doivent également être reconstruits localement.
