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
  (GPL-3.0) pour l'historique du projet MultiACE U1.
- Multi-diamètre (rev46, version à part base rev37 Release) :
  fonction copiée/adaptée de FOrcaSlicer
  (jiyang1018/FOrcaSlicer,
  https://github.com/jiyang1018/FOrcaSlicer, licence
  AGPL-3.0 : une taille de buse par tête, onglets par buse,
  choix par tête mémorisé) et de Snorca MultiAce
  (Mnemonic3D/Snorca-MultiAce,
  https://github.com/Mnemonic3D/Snorca-MultiAce, licence
  AGPL-3.0 : correspondance filament → buse et grille par
  buse, lui-même construit sur FOrcaSlicer). Ici : taille
  seulement par tête T1-T4, onglet Buses avec couleurs ACE
  affectées, tailles mémorisées projet + application ;
  aucun patch SSH Companion Snorca utilisé ni requis,
  aucun réglage imprimante/multiACE touché. Code de cette
  version sous AGPL-3.0, source dans le zip de test.
- Code MultiACE de ce paquet : cœur C++ natif voies/état/synchro/
  impression directe, bouton Sync Préparer, aide de lancement
  direct, identité séparée. AGPL-3.0.
- Interpréteur CPython 3.12 embarqué (paquet embeddable python.org
  épinglé et vérifié par empreinte dans le workflow) : licence PSF,
  texte de licence dans le paquet embarqué.
- Aucune adresse personnelle, aucun identifiant, aucune clé dans ce
  paquet : chaque utilisateur saisit l'adresse de sa propre U1.
