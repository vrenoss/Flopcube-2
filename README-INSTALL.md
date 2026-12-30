# FlopCube 2 — installation Linux

Depuis le dossier extrait, avec Raylib, libcurl-devel, un compilateur C, make et Python 3 installés :

    make
    make test
    sh serveur-local.sh

Dans un second terminal :

    FLOPCUBE_API=http://127.0.0.1:8000 ./app

Après installation des dépendances Python, le test API peut être lancé avec `.venv/bin/python server/test_api.py`.

Le serveur local reste sur 127.0.0.1. Le lanceur public existant est conservé ; faire vérifier la sécurité avant exposition publique. Le contrôle de disponibilité du port est confié à Uvicorn pour éviter les faux positifs de bind après arrêt.

Pour conserver les comptes et niveaux publiés, arrêter les serveurs et sauvegarder puis copier la base community.sqlite de l'ancien dossier avant le premier démarrage. Ne pas publier cette base sur GitHub.

N active ou désactive le noclip (modifiable dans Options). Pour reprendre les records, désactiver le noclip et recommencer. Le raccourci est désactivé pendant Verify.
R tourne le groupe autour du centre du rectangle de sélection des objets. Maj+R tourne en sens inverse. Déplacer le groupe si la rotation placerait des ancres sous le sol ou hors du niveau.
Community : cliquer une carte pour jouer, ou les trois points pour les actions. Les records sont locaux, par version. La police du projet est dans assets/.
