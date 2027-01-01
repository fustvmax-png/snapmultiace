# Notice — SnapMultiACE (projet non officiel)

Projet indépendant et non officiel, non affilié à Snapmaker, Anycubic
ou OrcaSlicer. Aucun logo de ces marques n'est repris comme le nôtre ;
les noms cités le sont pour compatibilité et crédits seulement.

- Base : Snapmaker Orca officiel stable 2.4.3
  (https://github.com/Snapmaker/OrcaSlicer), lui-même dérivé
  d'OrcaSlicer / Bambu Studio / PrusaSlicer / Slic3r. Licence
  AGPL-3.0, voir LICENSE.txt de l'arbre amont.
- Full Spectrum d'origine Snapmaker gardé tel quel.
- multiACE côté imprimante : projet de decay71. État et code
  Preflight lus en lecture seule (`/multiace/api/state`, livedata,
  `/preflight/pysrc`, `print_task_config`) ; le code de l'imprimante
  est exécuté localement pour préparer le fichier, comme le fait
  MultiACE U1 Pro. Aucun réglage multiACE ou firmware n'est touché,
  hors options de lancement cochées par l'utilisateur.
- Firmware paxx12 : environnement d'exécution de la U1, non modifié.
- Logique Preflight d'origine : MultiACE Bridge de Dragg30000
  (GPL-3.0) pour l'historique du projet MultiACE U1 ; aucun code
  Snorca (Mnemonic3D) copié, référence comportementale seulement.
- Onglet Buses (rev44) et taille persistante par tête
  (rev45) : idées des onglets par buse et du choix par tête
  stocké (survit redémarrage/changement de profil) de
  FOrcaSlicer (jiyang1018/FOrcaSlicer,
  https://github.com/jiyang1018/FOrcaSlicer), licence AGPL-3.0,
  adaptées ici en taille par tête seulement ; aucun code
  FOrcaSlicer copié.
- Code MultiACE de ce paquet : cœur C++ natif voies/état/synchro/
  impression directe, bouton Sync Préparer, aide de lancement
  direct, identité séparée. AGPL-3.0.
- Interpréteur CPython 3.12 embarqué (paquet embeddable python.org
  épinglé et vérifié par empreinte dans le workflow) : licence PSF,
  texte de licence dans le paquet embarqué.
- Aucune adresse personnelle, aucun identifiant, aucune clé dans ce
  paquet : chaque utilisateur saisit l'adresse de sa propre U1.
