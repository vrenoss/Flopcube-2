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

La police personnalisée n'est pas redistribuée ; le jeu utilise sa police Raylib de secours. Les textures ufo.png et ground.png étaient déjà absentes de la source.
