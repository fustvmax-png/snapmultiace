# SnapMultiACE — lancement direct sans Preflight

Copie du README de la branche test, embarquée dans l'arbre compilé.
Test non officiel, base Snapmaker Orca 2.4.3, aucun plugin.
Bouton « MultiACE Sync » dans Préparer, attribution toutes voies,
options Nivellement / Dynamic flow / Timelapse, puis Imprimer lance
directement sans confirmation Preflight : l'aide embarquée exécute
localement le code Preflight de l'imprimante (lecture seule,
vérifié statiquement), comme le chemin prouvé MultiACE U1 Pro.
Échanges ACE automatiques, miniature écran d'origine, secours
confirmation étape 2 si le direct refuse avant envoi.
Rev1 (2026-12-29) : tous les chemins Imprimer de la U1 (bouton
principal, menu Print, Print all, raccourci) ouvrent la fenêtre
MultiACE avec toutes les voies synchronisées ; avant, le bouton
principal ouvrait la page d'origine Print Preprocessing limitée
aux 4 têtes/palette. Page d'origine gardée pour les autres
imprimantes, l'export et l'envoi sans impression.
Non affilié à Snapmaker. Voir NOTICE-MULTIACE.md.
Rev2 (2026-12-29) : fenêtre d'impression refaite comme la page
d'origine (cartes Modèle / Imprimante / Choisir les bobines /
Options, gros bouton bleu Imprimer), vraies couleurs en pastilles
pour chaque filament et chaque bobine du menu, plus de codes
hexadécimaux. Affichage seulement : attribution, options et
lancement direct inchangés.
Rev3 (2026-12-29) : page entière comme l'originale Print
Preprocessing (Modèle avec miniature à gauche, Imprimante,
cartes filaments horizontales, options à droite, gros bouton
Imprimer). Seuls les filaments réellement utilisés sur la plaque
découpée sont affichés et comptés (volumes du résultat de
tranchage ; 1 couleur = 1 carte), choix parmi toutes les voies.
Miniature réelle de la plaque (en-tête G-code) recolorée
entièrement et en direct quand on change une bobine, ombres et
reflets gardés, fond inchangé. Indices d'origine préservés :
les filaments non utilisés ne décalent rien dans le lancement
direct.
Rev4 (2026-12-29) : la fenêtre d'origine « Sync Filament
Information » est remplacée, pour la Snapmaker U1 seulement, par
notre fenêtre Sync même présentation (Match Mapping / Direct
Override, Source Filament, Printer Filament, Original Model /
Mapped Model, navigation plaques, Sync Now). Cartes Source =
seulement les couleurs présentes/utilisées sur la plaque choisie
(volumes du tranchage, repli toutes couleurs si non découpée) ;
menus Printer = bobines présentes sur l'imprimante, toutes voies
ACE et feeders Head, vraies couleurs. Match Mapping écrit
couleur/matière/identité des lignes montrées seulement, annulation
sans changement, rollback si échec ; Direct Override = palette
devient toutes les bobines présentes, manuels/hors ACE gardés.
Miniature réelle recolorée entièrement en direct. Le bouton
MultiACE Sync ouvre la même fenêtre. Autres imprimantes : fenêtre
d'origine inchangée. Limites : preset filament non renommé par
Match Mapping (couleur/matière/identité écrites), miniature
seulement si la plaque est découpée.

## Rev5 — onglet MultiACE (demande Fabrice 2026-12-29)

- Onglet **MultiACE** en haut, juste à côté de **Projet**, affichant le
  site MultiACE d'origine de l'imprimante tel quel
  (`http://<adresse U1>/multiace/`, même origine que
  `/multiace/api/state`), dans une deuxième vue web du type de
  l'onglet Appareil. Chargement au premier clic seulement, boutons
  **Recharger** et **Changer d'adresse**, message clair si adresse
  non configurée, imprimante injoignable ou autre imprimante que la
  Snapmaker U1 (onglet visible, rien chargé alors).
- Même adresse mémorisée et même garde réseau local/Tailscale que
  MultiACE Sync et l'impression directe. Nous ne touchons aucun
  réglage multiACE : l'utilisateur agit dans la page d'origine.
- Basé sur rev4 (fenêtre Sync incluse, impression directe intacte).
- À prouver en vrai : onglet visible à côté de Projet, page
  d'origine affichée et utilisable, rechargement, adresse changée,
  message si U1 éteinte, autre imprimante sans chargement.

## Rev6 — page d'impression verticale comme l'originale (2026-12-29)

- Page d'impression **verticale en hauteur** comme l'originale Print
  Preprocessing (correction Fabrice : « C'est en hauteur l'original »),
  de haut en bas : Model Information (miniature réelle recolorée
  entièrement au changement de bobine, plaque, temps, matière),
  Select Printer (visuel U1, nom, mode/voies), Configure Filaments
  (cartes des seules couleurs présentes sur l'objet, bande matière/
  grammes, pastille numéro, menu choix parmi toutes les voies
  ACE/feeders, grille 4 par rangée, défilement si beaucoup de cartes),
  Print Preferences (Nivellement / Dynamic flow / Timelapse), gros
  bouton bleu Imprimer en bas, Annuler à côté.
- Disposition seulement : attribution, options, lancement direct,
  fenêtre Sync rev4 et onglet MultiACE rev5 inchangés.
- À prouver en vrai : page verticale lisible sans chevauchement,
  1 couleur = 1 carte, multicolore = cartes des couleurs présentes,
  miniature recolorée, lancement direct petite pièce surveillée.

## Rev7 — Sync sans/avec projet, fenêtres entières, recoloration complète (2026-12-29)

Retours réels Fabrice (photos portable, projet Loup) : sans projet la
fenêtre Sync s'ouvrait sans rien actualiser et mal visible ; avec
projet elle marchait mais coupée ; page impression coupée aussi
(miniature en haut, carte filament 4 à droite, options invisibles) ;
recoloration miniature partielle.

- **Sync comme avant, jamais bloqué** : sans projet préparé (aucun
  objet sur une plaque), synchro directe de toutes les bobines
  présentes dans Préparer selon l'installation (8 en Multi 2 ACE),
  sans fenêtre d'attribution. Avec projet préparé : fenêtre
  d'attribution sur les couleurs présentes, menus toutes bobines,
  Sync Now. Bouton d'origine et bouton MultiACE Sync : même routage.
- **Fenêtres Sync et Impression entières** : taille plafonnée à la
  zone écran utile (barre des tâches exclue) quelle que soit la
  résolution / l'échelle DPI, centrées dans cette zone, rien coupé
  haut/bas/côtés. Onglets/statut et boutons Sync Now/Annuler (Sync),
  Imprimer/Annuler (impression) toujours visibles hors défilement ;
  seul le milieu défile (barre visible). Cartes en 4/3/2 colonnes
  selon la largeur, menus à largeur adaptée, miniature entière,
  visuels compacts sur écran bas, options Nivellement / Dynamic
  flow / Timelapse en une rangée. Textes/cartes/menus plus gros et
  contrastés ; plaque non découpée = message clair au lieu des
  grands carrés noirs Original/Mapped.
- **Actualisation** : état imprimante et couleurs projet relus à
  l'ouverture (bandeau de statut mode/bobines/couleurs), bouton
  **Actualiser** relit les deux sans fermer la fenêtre.
- **Recoloration miniature complète** (impression + Sync Mapped) :
  chaque zone de chaque filament présent prend la couleur choisie —
  plat, ombre profonde, reflet, bords anti-aliasés, blanc/beige/
  gris/noir, couleurs proches (rouge/orange, bleu/turquoise) —
  fond transparent et plateau intacts. Prouvé sur image synthétique
  multi-couleurs (tests), à confirmer sur le Loup réel.
- Inchangés : page impression verticale rev6 (logique), onglet
  MultiACE rev5, lancement direct, attribution, options.
- À prouver en vrai : sans projet = 8 couleurs synchronisées sans
  fenêtre ; avec Loup = fenêtre entière visible, Sync Now visible,
  page impression entière (miniature, 4 cartes, options, Imprimer),
  chaque couleur modifiée change toute sa zone sur la miniature.

## Rev8 — fenêtres en un seul bloc + panneau ACE Appareil (2026-12-29)

Retours réels Fabrice : rev7 parfaite (direct, changements de
bobines, fenêtres), mais il veut les deux fenêtres Sync et
Impression d'un seul bloc entièrement visible sur son portable,
sans défilement dans le cas courant ; puis l'onglet Appareil.

- **Un seul bloc, sans défilement (cas courant)** : plan compact
  calculé selon écran / DPI / nombre de couleurs
  (`sync_compact_plan` / `print_compact_plan`, tests matrice
  portable 1366×768 à 100/125/150 % et 1920×1080, 1/4/8/16
  couleurs). Sync : cartes à gauche, Original/Mapped + navigation
  plaque à droite, même rangée. Impression : Modèle à gauche,
  Imprimante + options à droite, cartes compactes dessous,
  Imprimer toujours visible. Miniature/cartes/boutons réduits
  intelligemment par paliers lisibles ; défilement seulement en
  secours (petit écran / beaucoup de couleurs), fenêtre jamais
  coupée. Attribution, options, lancement direct inchangés
  (en-tête direct et runner identiques à rev7, vérifié par diff).
- **Appareil : limite précise + alternative sûre**. La page
  Appareil U1 d'origine est une page web Flutter compilée
  (`flutter_web/device_control`) qui remplit tout l'onglet : il
  n'y a aucun widget natif « 4 têtes » à remplacer, et masquer
  ses filaments exigerait de bricoler le JavaScript Flutter
  compilé (fragile, touche à l'origine) — refusé. Alternative
  livrée : panneau ACE natif ancré à droite de l'onglet
  Appareil, page d'origine intacte à gauche (caméra, contrôles,
  tâche d'impression inchangés, juste plus étroite), composition
  de l'aperçu validé. Les 4 têtes d'origine restent donc aussi
  visibles dans la page web : duplication assumée et dite, pas
  un remplacement littéral.
- Panneau ACE suivant l'installation : Normal 4 têtes d'origine,
  Multi 4/8/12/16, Head feeders + ACE 7/10/13/16. Bobines aux
  vraies couleurs sur fond sombre par ACE, cadre vert = chargée,
  seule la bobine qui imprime vraiment tourne (« En action »,
  rien ne tourne à l'arrêt ou si inconnu). Clic bobine :
  couleur/matière/poids (étiquette slot-override + poids bobine
  liée), Charger (tête câblée seulement), Décharger, Sécher /
  Arrêter séchage — contrôles multiACE d'origine, confirmation
  explicite, avertissement si impression en cours, aucun réglage
  decay71 touché. Feeders/Normal : pas d'étiquette ACE, note
  claire (réglage sur l'écran d'origine). État relu légèrement :
  seulement onglet Appareil affiché, toutes les 5 s, une lecture
  à la fois. Panneau masqué pour toute autre imprimante que la
  Snapmaker U1 (page d'origine pleine largeur alors).
- Isolé : Préparer / Sync / Imprimer / direct validés rev7 non
  touchés hors disposition des deux fenêtres.
- À prouver en vrai : Sync et Impression entières sans défilement
  sur le portable de Fabrice (4 et 8 couleurs), panneau Appareil
  visible à côté de la caméra, 8 bobines Multi, bobine active qui
  tourne pendant une impression, clic modifier/charger/décharger/
  sécher sur petite pièce surveillée, retour onglet = état relu.
- **Correctif crash avant découpage (retour réel 19 h 51)** :
  affecter les couleurs avant de découper crashait, découper puis
  Sync marchait. Cause : plaque non découpée = toutes les couleurs
  du projet montrées ; avec plus de couleurs que de bobines,
  l'affectation automatique levait une exception non rattrapée.
  Corrigé : plus aucun crash (couleurs en trop sans présélection,
  message clair, Direct Override disponible), couleur illisible
  tolérée, gardes d'indices dans la fenêtre, Sync Now refuse
  proprement si une couleur montrée n'a pas de bobine, annulation
  sans écriture. Parcours après découpage inchangé. Tests hors
  ligne : non découpé Match/Direct, changement de menu, Sync Now
  8/8, refus propre 12 couleurs/8 bobines, annulation, découpé.
- **Correctif compilation rev8 (échec MSVC Plater.cpp)** : le plan
  compact rev8 de la fenêtre Sync s'appelait `plan`, comme le
  `SyncPlan plan` Match Mapping déjà présent plus bas dans la même
  fonction : redéfinition, puis erreurs en cascade (`apply` /
  `reason` / `rows` absents de `CompactPlan`, `show_error`).
  Corrigé en renommant le plan compact en `layout` dans les deux
  fenêtres Sync et Impression (déclarations + usages, aucun
  comportement changé) ; le `SyncPlan plan` d'origine est intact.
  Audit des déclarations du code ajouté : aucune autre
  redéclaration dans une même portée. À prouver : compilation
  Windows complète, puis test réel rev8 ci-dessus.

## Rev9 — barre de progression sur la page impression (2026-12-29)

Retour réel Fabrice (22 h 23) : au lancement, un message disait de
ne pas fermer le slicer. Il veut une barre de progression sur la
page impression, et la fenêtre qui se ferme toute seule une fois
fini.

- **Page impression gardée ouverte** pendant préparation/envoi :
  barre de progression + étape en cours en français (Lecture des
  bobines → Préparation du fichier → Options de lancement → Envoi
  du fichier à la U1, pourcentage réel en octets → Démarrage de
  l'impression → Impression lancée). Pourcentage des étapes locales
  estimé et plafonné sous l'étape suivante ; envoi réel.
- **Aucun message modal bloquant** : le `wxBusyInfo` synchrone
  (« ne ferme pas le slicer ») et celui du secours Preflight sont
  supprimés. Le lancement direct tourne en asynchrone
  (`wxExecute` async + fichier de progression atomique écrit par
  l'aide embarquée, relu toutes les 200 ms) ; le secours Preflight
  tourne sur un fil séparé avec la même barre.
- **Boutons désactivés proprement** pendant le lancement (menus
  bobines, options, Imprimer) ; **Annuler seulement avant l'envoi**
  (drapeau vérifié par l'aide à des points sûrs, dernier point
  juste avant l'envoi ; une fois l'envoi commencé, Annuler et la
  croix sont sans effet, l'envoi n'est jamais interrompu donc le
  résultat n'est jamais rendu inconnu par une annulation).
- **Succès = fermeture automatique** de la fenêtre (barre à 100 %
  visible un court instant, aucun message à valider). Secours
  Preflight envoyé = navigateur ouvert sur la page d'origine puis
  fermeture automatique aussi.
- **Échec = message clair sur la page, fenêtre ouverte** :
  refus avant envoi = erreur en rouge, correction/réessai possible,
  bouton « Envoyer en confirmation Preflight » proposé sur la page
  (plus de question modale) ; résultat inconnu = Imprimer reste
  désactivé (pas de renvoi à l'aveugle), bouton Fermer, vérifier
  l'écran de la U1 ; annulé avant envoi = page réutilisable.
- Inchangés : lancement direct validé (même aide, mêmes
  garde-fous, progression/annulation optionnelles dans le job),
  fenêtres rev8, panneau Appareil/Device, Sync, onglet MultiACE.
- À prouver en vrai : barre qui avance par étapes sur petite pièce
  surveillée, envoi en pourcentage, fenêtre qui se ferme seule au
  départ, annulation avant envoi (rien lancé), échec propre
  (U1 occupée) avec fenêtre ouverte, secours Preflight depuis le
  bouton de la page.

### Rev9, retours réels 22 h 30 / 22 h 32 / 22 h 34

- **Miniature avant découpage, plateau par plateau** (22 h 30 :
  Sync avant découpe sans miniatures, « on peut pas faire avant
  découpe, plateau par plateau ») : Original/Mapped affichent le
  modèle non découpé de la plaque choisie, rendu par la miniature
  de plaque d'origine (`PartPlate::thumbnail_data`, même source que
  la fenêtre Sync AMS d'origine, `update_all_plate_thumbnails(false)`
  seulement si le cache est invalide, aucun tranchage). Navigation
  plaques = modèle et couleurs de chaque plaque ; cartes = couleurs
  présentes sur la plaque (`get_extruders`, objets/peinture/support,
  repli toutes couleurs si illisible) ; Mapped recolorée en direct
  au changement de bobine. Après découpage, la miniature G-code
  réelle reste prioritaire, inchangée. Rendu impossible = message
  clair, jamais de carré noir.
- **Affichages couleurs réduits, sans défilement à 8 couleurs**
  (22 h 32, page impression : haut coupé, toujours défilement,
  « réduit les affichages de couleurs ») : cartes Sync et
  Impression réduites à une ligne compacte (pastille lisible
  ≥ 20 + numéro/matière/grammes) au-dessus du menu bobine ; la
  bande couleur pleine + grosse pastille en double disparaissent.
  Cause du défilement : le plan compact rev8 sous-estimait la
  hauteur réelle des cartes et ignorait la barre de titre. Plans
  rev9 honnêtes (tous les blocs budgétés, recherche palier ×
  colonnes, largeur et hauteur) : 8 couleurs tiennent sans
  défilement sur portable 1366×768 à 100/125/150 % et 1920×1080,
  miniature/options/Imprimer visibles, menus ≥ 30, pastilles ≥ 20.
  16 couleurs : tient en 125 %, défilement secours seulement en
  150 %. Note Sync déplacée sous la navigation plaque, note
  options impression retirée (texte sur les boutons).
- **Synchro exacte, exactement les bobines présentes** (22 h 34 :
  « 11 filaments dans Préparer, 8 voies », « il devrait
  synchroniser que celle que j'ai ») : synchro directe et Direct
  Override donnent exactement les bobines présentes selon
  l'installation (Normal 4, Multi 4/8/12/16, Head 7/10/13/16),
  plus aucun extra projet/manuel conservé. Réduction de palette =
  confirmation claire (de X à Y, lignes retirées, filaments
  utilisés remappés ; annuler = rien ne change). Objets utilisant
  un filament supprimé : remappés proprement vers la bobine
  présente la plus proche (matière puis couleur) — config
  objet/volume/plages de couches, peinture MMU, clés
  support/infill, G-code personnalisé — avant le rafraîchissement
  qui rognerait la peinture. Filament mixte/virtuel utilisé ou
  aucune bobine prête : refus clair, palette et objets intacts.
  Match Mapping inchangé (nombre de lignes gardé).
- Tests hors ligne verts : plans compacts matrice portable
  (8 couleurs sans défilement partout), couleurs présentes +
  retournement miniature plaque, synchro exacte 11 et 16 couleurs
  projet → 8 exact, déjà-exact sans confirmation, refus mixte et
  refus sans bobine prête, plus toute la suite rev9 (progression
  comprise). Patch vérifié applicable proprement sur l'arbre
  Snapmaker Orca 2.4.3 (`git apply --check`), aucune donnée
  personnelle. Rien compilé, rien publié.
- À prouver en vrai : Sync avant découpe sur projet multi-plaques
  (miniature chaque plaque, Mapped au changement), fenêtres Sync
  et Impression 8 couleurs entières sans défilement sur le
  portable, synchro directe projet 11 couleurs → exactement 8
  après confirmation, objet utilisant une couleur supprimée
  remappé sans corruption, annulation sans changement.


## Rev10 — Appareil comme l'application Android (2026-12-30)

Demande Fabrice (capture U1 Home) : « Comme application », les deux
ACE en dessin et l'imprimante en dessin, sans cadres autour,
imprimante bien au milieu entre les deux ACE, bouton Sécher séparé
pour chaque ACE, caméra/contrôles d'origine gardés à côté.

- **Présentation Android exacte portée** (MultiAceProLiveView /
  AcePhotoView, composition virtuelle 945 px mise à l'échelle du
  panneau élargi à 540 DIP) : fond sombre studio, ACE 1/2 côte à
  côte en haut en photo (`ace_photo.jpg`, même image que
  l'application, marque de la photo masquée comme Android),
  bobines opaques aux vraies couleurs sur les compartiments
  (mêmes fractions AcePhotoLogic), pilule ACE avec température
  (et humidité si connue), étiquettes T1-T4 / 1-4 + matière
  (+ grammes si connus), languette orange + LED verte si chargée,
  cadre orange + pilule « En action » + raies qui défilent
  **seulement** sur la bobine qui imprime vraiment, chemins
  filaments des bobines chargées vers leurs têtes (points animés
  sur l'active), imprimante U1 blanche en dessin centrée dessous
  entre les deux ACE (`u1_printer.png`, conversion sans perte de
  `u1_photo.webp` Android, même image), badges T1-T4, carte tête
  blanche « T·matière » en action, pilule « Impression · T en
  action · matière », pastilles T·matière en bas aux vraies
  couleurs. **Aucun cadre ni carte bordée autour de l'imprimante
  ni des ACE** : dessins directs sur le fond sombre.
- **Suivant l'installation** : Multi 1 ACE centré, 2 côte à côte,
  3/4 en deux rangées (placements Android) ; Head = bobines
  d'origine verticales à gauche, ACE à droite ; Normal = 4
  bobines d'origine verticales + imprimante. Clic bobine =
  modifier/charger/décharger comme rev8/rev9.
- **Sécher séparé par ACE** : rangée sous chaque ACE (état
  « ♨ Séchage : en cours · °C/cible · reste », arrêté ou inconnu,
  rien inventé) + bouton **Sécher/Arrêter** propre à cet ACE,
  parcours Android (température 45/50/55 °C, durée 2/4/6 h,
  confirmation explicite, arrêt par ACE), commandes d'origine
  `ACE_DRY` / `ACE_STOP_DRYING` seulement, aucun réglage decay71
  touché. Le bouton Sécher disparaît du dialogue bobine.
- Inchangés : page Appareil d'origine à gauche (caméra, contrôles,
  tâche, juste plus étroite ; ses 4 têtes restent visibles, limite
  rev8 dite), Sync, fenêtres rev9, impression directe, onglet
  MultiACE. Images : `overlay/resources/multiace/ace_photo.jpg`
  (copie identique de l'asset Android) et `u1_printer.png`
  (depuis `u1_photo.webp` Android) ; aucune image Mehran.
- À prouver en vrai : ACE 1/2 côte à côte + U1 centrée dessous
  sans cadres à côté de la caméra, températures, bobine active
  encadrée qui tourne seule, chemins filaments, Sécher ACE 1 puis
  Arrêter, Sécher ACE 2 indépendant, clic bobine, Head/Normal.

## Rev11 — Envoyer sans imprimer, en attente (2026-12-30)

Demande Fabrice : ajouter « envoyer sans imprimer, en attente ».

- **Bouton « Envoyer sans imprimer »** sur la page impression, à
  côté du gros bouton bleu **Imprimer** (même rangée, aucune
  hauteur ajoutée ; le bouton secours Preflight le remplace quand
  il apparaît, la fenêtre rev9 reste entière sans défilement).
- **Même préparation que l'impression directe** : attribution des
  bobines choisie (Multi/Head/Normal, toutes voies), options
  Nivellement / Dynamic flow / Timelapse gardées **dans le fichier
  préparé** (ligne d'options explicite même si tout est décoché,
  pour que ce soient ces options-là au lancement plus tard), échanges
  ACE écrits par le code de l'imprimante comme en direct, miniature
  gardée (.ufp + miniature pour les gros fichiers comme en direct).
- **Envoi Moonraker `print=false`** : le fichier préparé arrive sur
  la U1 et y reste **en attente, aucun démarrage**. On le lance
  ensuite depuis l'écran de l'imprimante ou Fluidd. Si la U1
  répondait qu'elle l'a lancé ou mis en file automatique, c'est
  signalé comme erreur, jamais comme succès.
- **Imprimante occupée acceptée** : envoyer le fichier suivant
  pendant qu'une impression tourne est le but ; aucune préférence
  de lancement n'est envoyée à l'imprimante dans ce mode (l'état
  actuel / l'impression en cours n'est pas touché), les options
  sont dans le fichier.
- **Barre de progression rev9 gardée** : lecture bobines →
  préparation → envoi en pourcentage réel → mise en attente →
  message clair « Envoyé sans imprimer : « nom » en attente sur la
  U1, lance-le depuis son écran ou Fluidd » à 100 %, puis
  **fermeture automatique** de la fenêtre. Annulation seulement
  avant l'envoi, comme en direct. Échec avant envoi = message sur
  la page ouverte, réessai possible (pas de secours Preflight :
  il perdrait l'attribution choisie). Envoi interrompu = pas de
  renvoi à l'aveugle, vérifier les fichiers sur l'écran.
- **Impression directe rev9/rev10 inchangée** : Imprimer reste le
  lancement direct validé (`print=true`, refus si occupée,
  préférences envoyées, secours Preflight après refus avant envoi).
- À prouver en vrai : bouton visible à côté d'Imprimer sans
  fenêtre coupée, envoi petite pièce surveillée U1 libre (rien ne
  démarre, fichier visible en attente, lancement depuis l'écran
  avec bons échanges ACE et options), envoi pendant une impression
  (l'impression en cours inchangée, fichier en attente après),
  gros fichier .ufp en attente avec miniature, annulation avant
  envoi, Head et Normal.

## Rev12 — Reconnecter dans Select Printer + image U1 (2026-12-30)

Demandes Fabrice (capture page impression, Select Printer
Snapmaker U1 Mode Head 7 voies) : pouvoir reconnecter
l'imprimante si elle se déconnecte, et photo/dessin Snapmaker U1
dans Select Printer à la place de l'icône, même image que
l'application Android, sans cadre.

- **État clair dans Select Printer** : « ● Connectée · Mode Head ·
  7 voies » en vert, « ○ Déconnectée · Mode Head · 7 voies » en
  rouge, « ◌ Reconnexion… », ou connectée avec trop peu de voies
  pour la plaque. Bouton **Reconnecter** dans la même rangée (aucune
  hauteur ajoutée, fenêtre rev9 toujours entière) : discret
  blanc/gris si connectée (retest/resynchro manuelle), orange gras
  bien visible si déconnectée ou voies insuffisantes.
- **Reconnecter** relit l'adresse configurée (notre
  `multiace/printer_host`, sinon `print_host` du preset ; garde
  réseau local/Tailscale inchangée, demande l'adresse seulement si
  celle configurée est refusée), reteste multiACE/imprimante en
  **lecture seule** (`GET /multiace/api/state`, livedata,
  `print_task_config` en Head — exactement les lectures de
  l'ouverture), puis resynchronise mode et voies dans **tous les
  menus bobines** (vraies couleurs relues, miniature recolorée).
  Les bobines choisies dans les menus sont gardées par identité de
  voie (ACE n°/slot, feeder T) même si leur couleur a changé ou si
  l'adresse passe du réseau local à Tailscale ; une voie disparue
  (mode changé, ACE débranché) est réattribuée proprement, jamais
  deux fois la même bobine (rev13 : un doublon choisi
  est gardé tel quel). **Aucun réglage multiACE/firmware/écran
  touché.** Échec = message clair sur la page (adresse configurée
  réseau local/Tailscale injoignable, réponse illisible, voies
  insuffisantes), rien envoyé, bobines affichées inchangées.
- **Fenêtre ouverte même déconnectée** : si la U1 est injoignable
  à l'ouverture, plus d'erreur bloquante sans issue — la page
  s'ouvre sur le dernier état connu (voies synchronisées dans la
  palette, ex. Head 7 feeders + ACE ; sinon bobines du projet),
  Imprimer / Envoyer sans imprimer **désactivés**, Reconnecter
  orange ; l'envoi ne redevient possible qu'après une reconnexion
  réussie qui a resynchronisé les vraies voies. Même chose si la
  U1 répond mais avec moins de voies que de couleurs sur la plaque.
  Si un lancement échoue sur le réseau (déconnexion pendant que la
  fenêtre était ouverte), l'état bascule en « Déconnectée »,
  Reconnecter devient orange, le secours Preflight n'est pas
  proposé (même connexion). Pas de sondage permanent : lectures
  légères seulement, état relu à l'ouverture, au clic Reconnecter
  et en cas d'échec réseau au lancement.
- **Image U1 Android sans cadre** : `u1_printer.png` (même image
  que l'application, déjà embarquée rev10 pour l'onglet Appareil)
  à la place de l'icône dessinée dans Select Printer, PNG
  transparent composé sur le blanc de la carte, aucun cadre ni
  bordure. Icône dessinée gardée seulement en secours si l'image
  est absente de l'installation.
- Inchangés : attribution, options, impression directe,
  Envoyer sans imprimer rev11, fenêtre Sync, onglet Appareil,
  onglet MultiACE, runner d'envoi.
- À prouver en vrai : Head 7 connectée (état vert, bouton discret,
  image U1 sans cadre, fenêtre entière), U1 éteinte/déconnectée
  avant Imprimer (fenêtre ouverte déconnectée, envoi désactivé),
  rallumer puis Reconnecter (état vert, 7 voies resynchronisées,
  choix de bobines gardés), déconnexion fenêtre ouverte puis
  Reconnecter, échec clair si toujours injoignable, adresse
  Tailscale, Multi et Normal.

## Rev13 — Même bobine pour plusieurs couleurs (2026-12-30)

Retours photos Fabrice (Head 7 voies) : Sync, 4 couleurs
présentes, même bobine ACE 1-1 choisie deux fois, erreur « La
même bobine est choisie deux fois : une bobine par couleur
présente ». Demande : pouvoir mettre deux fois la même
couleur/bobine, et précision : « au moment impression aussi, si
on veut même bobine plusieurs couleurs ».

- **Sync Match Mapping** : la même bobine peut être choisie pour
  plusieurs couleurs présentes (Head, Multi, Normal). Nombre de
  filaments Préparer inchangé ; les lignes concernées partagent
  couleur/matière/identité de la bobine, les autres lignes ne
  bougent pas, annulation sans changement. Bobine vide toujours
  refusée. Note dans la fenêtre : « La même bobine peut servir
  pour plusieurs couleurs. »
- **Palette Préparer pas cassée** : après un doublon Match, une
  synchro exacte / Direct Override fusionne les lignes doublons
  sur l'unique ligne de la voie (objets/peinture remappés sur
  cette ligne, preset de la première ligne doublon), palette
  exacte = chaque bobine présente une seule fois, rien perdu ni
  remappé ailleurs. Ouverture déconnectée : la liste des voies
  affichées reste sans doublon.
- **Page Imprimer, au moment de l'impression** : même bobine
  choisie dans plusieurs menus = accepté, présélectionnée pour
  chaque couleur synchronisée dessus, miniature recolorée en
  direct (toutes les zones des deux couleurs prennent la couleur
  de la bobine, fond inchangé). Plus de couleurs utilisées que
  de voies n'est plus « voies insuffisantes » : impression et
  envoi possibles, Reconnecter garde un doublon choisi tel quel.
  Attribution automatique : bobines distinctes d'abord quand il
  y en a assez (échanges inchangés), réutilisation de la
  meilleure bobine seulement quand les couleurs dépassent les
  voies libres.
- **Impression directe + Envoyer sans imprimer, échanges
  corrects** : avant que le code Preflight de l'imprimante
  tourne, les filaments qui partagent une bobine sont regroupés
  sur le premier d'entre eux dans une **copie** du fichier
  découpé (références `T<t>` et `M104`/`M109 T<t>` pointées sur
  le représentant, température gardée) et marqués non utilisés
  dans l'attribution transmise — exactement la forme prouvée
  d'un filament absent de la plaque. Le code de l'imprimante ne
  voit donc qu'une attribution sans doublon : bobine partagée
  chargée une fois, **aucun échange** entre les deux couleurs,
  échanges normaux vers les autres bobines, options et
  progression rev9/rev11 inchangées. Les mouvements de
  purge/wipe découpés restent (inoffensifs, même bobine). En
  **Normal**, les références d'outil de la copie pointent sur la
  tête feeder choisie (même feeder deux fois compris) ;
  identité = fichier envoyé tel que découpé, comme validé.
  Référence d'outil non reconnue pour un filament regroupé
  (AMS `M62x`, commande `ACE_…`, paramètre de macro) = refus
  clair **avant envoi**, rien envoyé, secours confirmation.
  Sans doublon : chemin rev12 inchangé, fichier original, aucune
  copie. L'original découpé n'est jamais modifié.
- Inchangés : fenêtre Sync (hors note), onglet Appareil, onglet
  MultiACE, Reconnecter rev12, Envoyer sans imprimer rev11,
  aucun réglage multiACE/firmware/écran touché.
- À prouver en vrai : Head 7, Sync 4 couleurs avec ACE 1-1 deux
  fois (Sync Now accepté, Préparer aux vraies couleurs), découper,
  page Imprimer même bobine deux fois (miniature recolorée),
  petite pièce surveillée en direct (chargement unique, pas
  d'échange entre les deux couleurs, échanges normaux ensuite),
  Envoyer sans imprimer même cas (fichier en attente, lancement
  depuis l'écran), puis Multi et Normal même feeder. Rien n'est
  « réglé » avant ce test réel.
- **Correctif compilation (échec rev12 build #61, run
  52733297077)** : `MainFrame.cpp` ligne 450,
  `SetPixelSize(int)` → `SetPixelSize(wxSize(0, …))` ;
  dialogue voie Appareil, boutons `save_btn` / `load_btn` /
  `unload_btn` et sizer `buttons` redéclarés une fois
  (Enregistrer / Charger / Décharger, perdus en rev10 quand
  Sécher est passé par ACE) ; `Plater.cpp`,
  `wxEVT_CLOSE` → `wxEVT_CLOSE_WINDOW`. Aucun comportement
  changé. Patch rev13 revérifié applicable sur Snapmaker
  Orca 2.4.3 ; compilation Windows à reprouver, rien de
  « réglé » avant.

## Rev14 — Affectation par couleur la plus proche, pas par position (2026-12-30)

Photo Fabrice (Multi 8 voies) : projet Iron Man, couleurs
d'origine Filament 1 rouge, 2 jaune/orange, 3 turquoise ; la
fenêtre impression affectait **par position** ACE 1-1 noir,
ACE 1-2 violet, ACE 1-3 marron, miniature violet/noir. Demande :
détecter l'affectation des couleurs au lancement d'un projet aux
couleurs d'origine.

- **Cause** : une identité de voie synchronisée avant
  (`multiace_lane_id`) restée à cette position dans le projet
  était traitée comme un choix manuel, même quand la couleur du
  projet ne correspondait plus du tout à la bobine de cette voie.
- **Règle rev14** : l'identité n'est une présélection que si la
  ligne décrit encore cette bobine (synchro / Match Mapping ont
  copié sa couleur et sa matière dans la ligne). Si la couleur
  ou la matière du projet diffère prouvablement de la bobine,
  c'est une couleur d'origine du projet : présélection
  automatique **même matière d'abord, puis couleur la plus
  proche** (distance perceptuelle, un marron bat un noir pour un
  rouge) parmi **toutes les voies de l'installation** (Multi,
  Head feeders + ACE, Normal), **couleur exacte présente
  choisie**, bobines distinctes d'abord, réutilisation seulement
  si les couleurs dépassent les voies. Menus toujours
  modifiables, même bobine deux fois toujours autorisée à la
  main (rev13), miniature recolorée selon le choix.
- **Cohérent partout** : même présélection dans Sync Match
  Mapping et sur la page Imprimer (même fonction) ; synchro
  exacte / Direct Override remappe les lignes utilisées aux
  couleurs d'origine vers les mêmes bobines les plus proches
  (confirmation claire gardée, palette = exactement les bobines
  présentes) au lieu de les écraser par position ; Reconnecter
  ne réintroduit pas l'affectation par position (menu non touché
  après une ouverture déconnectée = recalculé sur les vraies
  bobines, menu changé à la main = choix gardé par identité).
- **Limites dites** : couleur de bobine inconnue = rien inventé
  (feeders Normal sans couleur lue sur l'imprimante : identité
  gardée) ; sans bobine proche, c'est la plus proche distincte
  qui est proposée (ex. rouge/jaune/turquoise contre seulement
  noir/violet/marron), à corriger dans les menus si besoin ;
  voie ACE vide jamais présélectionnée.
- Tests hors ligne verts : cas photo Iron Man (rouge/jaune/
  turquoise contre noir/violet/marron + bobines proches en
  ACE 2, miniature recolorée), couleur exacte présente, matière
  d'abord contre couleur exacte mauvaise matière, aucune bobine
  proche, lignes synchronisées et doublon rev13 gardés, Head 7,
  Normal connu/inconnu, Match Mapping + synchro exacte
  cohérents, plus de couleurs que de voies, Reconnecter, plus
  toute la suite rev13. Patch vérifié applicable sur Snapmaker
  Orca 2.4.3 (`git apply --check`). Rien compilé, rien publié.
- À prouver en vrai : rouvrir le projet Iron Man en Multi 8,
  page Imprimer = bobines les plus proches de rouge/jaune/
  turquoise (plus noir/violet/marron par position), miniature
  aux couleurs choisies, changer un menu puis imprimer petite
  pièce surveillée, Sync Match Mapping même présélection, puis
  Head et Normal.

## Rev15 — Mise à jour automatique (2026-12-30)

Demande Fabrice : mise à jour sans réinstallation manuelle ;
fenêtre impression actuelle gardée, design plus beau reporté
(le travail design commencé en rev15 est conservé à part dans
`build-step3-rev15-design-reportee/`, pas dans ce paquet).

- **Source unique** : Releases GitHub `fustvmax-png/snapmultiace`
  (`/releases/latest`). Jamais Orca/Snapmaker officiel :
  `check_new_version_sf` (déjà neutralisé) et
  `request_version_from_config` (serveur config Snapmaker, appelé
  au démarrage et par le menu Aide) sont tous deux coupés ; le
  menu Aide « Check for Update » lance notre vérification.
- **Au démarrage** (~6 s après ouverture) : si une rev plus
  récente existe, fenêtre avec les **nouveautés de la Release**
  (corps de la Release, images retirées, longueur bornée),
  boutons **Mettre à jour / Plus tard**. Plus tard = bandeau vert
  « Mise à jour SnapMultiACE revN disponible » gardé en haut,
  proposition à nouveau au prochain lancement. Revérification
  discrète toutes les 6 h (bandeau seulement, pas de fenêtre).
  Pendant un découpage : bandeau seulement, aucune fenêtre.
- **Mettre à jour** : garde découpage/impression connue en cours
  sur la U1 (lecture `print_stats`, avant téléchargement et juste
  avant fermeture) ; téléchargement de l'installateur officiel de
  la Release avec progression dans le bandeau ; **SHA256 vérifié**
  contre `SHA256SUMS.txt` de la Release et le digest GitHub de
  l'asset quand il existe ; confirmation ; fermeture propre du
  slicer (enregistrement proposé, annulation = rien installé) ;
  aide détachée PowerShell qui attend la sortie du processus,
  installe en silence (`/S /D=<même dossier>`) par-dessus,
  réglages du dossier config utilisateur intacts, puis relance le
  slicer. Échec d'installation = relance de la version actuelle +
  message clair + journal dans `%TEMP%\SnapMultiACE-update\`.
- **Refus par sécurité** (rien proposé/installé, version intacte) :
  tag sans numéro de rev, rev pas plus récente, brouillon/
  pré-version, installateur absent/en double/rev différente du
  tag, URL hors `github.com/fustvmax-png/snapmultiace/releases/
  download/`, `SHA256SUMS.txt` absent, SHA256 incohérent,
  téléchargement incomplet, taille anormale.
- **Convention Release obligatoire** pour que ça marche : tag
  `vX.Y.Z-revN`, asset
  `SnapMultiACE-U1-Slicer-revN_Windows_Installer.exe`,
  `SHA256SUMS.txt` listant cet installateur. Windows seulement
  (Mac non testé, dit clairement dans l'application).
- **Limite honnête** : la rev15 est la première avec ce système ;
  elle proposera rev16+. Les installations rev9-rev14 ne
  recevront pas la rev15 automatiquement (une dernière
  installation manuelle).
- Cœur pur `overlay/src/libslic3r/MultiAceUpdate.hpp` (parsing
  Release, SHA256, garde-fous, nouveautés, script d'aide),
  interface dans `MainFrame` (bandeau + fenêtre), `Plater.cpp`
  strictement identique à la rev14 (fenêtre impression inchangée,
  vérifié par comparaison des hunks du patch).
- Tests simulation verts : `tests/test_multiace_update.cpp`
  (Release rev16 simulée acceptée, rev15/rev9 à jour, pré-version,
  installateur d'un autre dépôt refusé, SHA256SUMS absent refusé,
  rev installateur ≠ tag refusée, digest incohérent refusé,
  vecteurs SHA256 connus, garde découpage/impression, nouveautés,
  script d'aide et échappement) + toute la suite rev14.
  Patch vérifié applicable sur Snapmaker Orca 2.4.3
  (`git apply --check`). Rien compilé, rien publié.
- À prouver en vrai : compiler, installer rev15, publier une
  rev16 de test (ou Release simulée) et vérifier proposition au
  démarrage avec nouveautés, Plus tard puis bandeau, Mettre à
  jour complet (téléchargement, SHA256, fermeture, installation
  par-dessus, réglages gardés, relance en rev16), refus pendant
  découpage et pendant impression, échec réseau = message clair
  version intacte.

## Rev16 — Séchage Appareil + envoi en file MultiACE (2026-12-30)

Deux bugs réels rev15 rapportés par Fabrice, correctifs isolés,
rien d'autre touché (Sync, fenêtre impression, lancement direct,
mise à jour rev15 inchangés ; `kCurrentRev = 16`).

- **Séchage onglet Appareil fermait le slicer.** Piste à confirmer
  en vrai (flux jamais prouvé avant rev15, code inchangé depuis
  rev10) : enchaînement de deux dialogues `wxGetSingleChoiceIndex`
  + confirmation, parentés au panneau et ouverts dans le handler
  mouse-down pendant l'itération des zones de clic que `paint()`
  efface/reconstruit, timers 5 s/120 ms et refresh mutant l'état
  sous les modales, puis POST synchrone `ACE_DRY` sur le thread UI
  (gel jusqu'à 30 s). Commande elle-même identique à Android
  (prouvée), inchangée. Rev16 : un seul dialogue `wxDialog`
  (température + durée, même patron que le dialogue bobine)
  parenté à la fenêtre principale, clic différé hors handler,
  timers/refresh en pause pendant dialogue/envoi (`m_dry_busy`),
  envoi sur thread séparé avec résultat relu sur le thread UI,
  gardes de bornes dans le dessin séchage. Mapping
  température/durée en logique pure testée
  (`dry_start_command_for_indices`, index invalide = aucune
  commande). Arrêter séchage suit le même chemin.
- **« Envoyer sans imprimer » visible dans la file MultiACE.**
  Avant : fichier préparé déposé seulement dans les fichiers
  Moonraker (`print=false`), invisible dans Print Hub / Queue du
  site MultiACE. Rev16 : même fichier préparé (attribution,
  options explicites et miniature gardées, `.ufp` miniature pour
  les gros fichiers), un seul envoi dans
  `gcodes/multiace_queue/<hash>_<nom>` puis un seul
  `POST /multiace/api/queue {filename, path, used_slots, mode,
  estimate, swaps}` — mécanisme d'origine exact du chemin
  « mettre en file » prouvé dans MultiACE U1 Pro. Visible dans
  Print Hub / Queue du site MultiACE et dans les fichiers de
  l'imprimante ; lancement plus tard depuis Print Hub avec
  revérification des bobines par l'origine. Aucun réglage
  touché : pas de POST prefs, pas de dépôt inbox (qui exigerait
  un nouveau Preflight et perdrait attribution/options).
  Refus net de la file (réponse HTTP ou corps d'erreur) :
  fichier de file retiré, erreur claire, réessai possible, rien
  en attente. Issue inconnue (réseau) : rien supprimé, rien
  renvoyé, message « vérifie Print Hub avant de renvoyer ».
  Lancement direct inchangé, jamais enregistré en file.
  Mode Normal sans ACE : `used_slots=[]`, `mode="slicer"`
  (vocabulaire d'origine), à confirmer en vrai.
- Tests simulation verts : suite C++ complète (dont mapping
  séchage rev16 et `kCurrentRev=16`, rev16 à jour / rev17
  proposée) + `tests/test_direct_runner.py` (un seul upload
  `multiace_queue/` + un seul POST `/queue` avec slots, refus =
  suppression, inconnu = ni suppression ni renvoi, direct sans
  file, multipart `path=multiace_queue`). Patch vérifié
  applicable sur Snapmaker Orca 2.4.3 (`git apply --check`),
  diff rev15→rev16 confiné au panneau Appareil et aux messages
  d'envoi en attente. Rien compilé, rien publié.
- À prouver en vrai : Sécher ACE 1 (45 °C, 2 h) sans fermeture,
  Arrêter, Sécher ACE 2 indépendant ; Envoyer sans imprimer en
  Multi 8 pendant une impression, entrée visible dans Print Hub
  / Queue du site MultiACE et sur l'imprimante, miniature et
  options gardées, lancement depuis Print Hub ; Head et Normal
  ensuite. Tant que ce test n'est pas fait : piste, pas « réglé ».

## Rev17 — Ouverture 3MF MakerWorld / Bambu convertie pour la U1 (2026-12-30)

Demande Fabrice : ouvrir un fichier 3MF MakerWorld/Bambu d'origine
sur le plateau, conversion automatique Snapmaker U1 comme les
convertisseurs existants, sans casser le projet ni le fichier.

- **Parcours vérifiés dans le code 2.4.3** : **glisser le fichier
  sur le plateau** (plateau vide ou non), bouton Ajouter, Fichier >
  Ouvrir, projets récents et double-clic convertissent toujours un
  projet Bambu (lecture seule de `project_settings.config` avant le
  choix projet/géométrie d'origine, qui présélectionne la géométrie
  seule sur plateau non vide et aurait sauté la conversion). ZIP
  contenant un projet : même parcours que le glisser-déposer.
  Fichier déjà Snapmaker U1 ou autre imprimante non Bambu (même avec
  un filament « Bambu PLA » ou un preset « @BBL ») : **aucun
  changement**, parcours d'origine exact. Import géométrie seule
  (Fichier > Import) : parcours d'origine gardé, sans conversion,
  c'est la porte de sortie si on veut juste les objets. Plusieurs
  3MF glissés ensemble : le premier est converti, les suivants
  entrent en géométrie seule (origine) — glisser les fichiers
  MakerWorld un par un pour tout convertir.
- **Conversion en mémoire, avant sélection des presets** (même
  endroit que l'import d'origine, aucun fichier temporaire) :
  objets, plateaux, couleurs/peinture (indices filaments inchangés)
  et réglages du projet compatibles gardés (couches, murs,
  remplissage, supports, vitesses, températures/débit filaments,
  Full Spectrum). Chaque plateau est recentré sur le plateau U1
  (256 ou 180 → 270, H2 plus grand recentré et signalé, pas entre
  plateaux 1,2 × taille comme l'origine, multi-plateaux compris ;
  appartenance d'un objet à son plateau déduite géométriquement
  comme l'origine ; tour de purge recentrée elle aussi, ses
  coordonnées sont relatives au plateau). Profil
  imprimante = profil Snapmaker U1 de l'utilisateur s'il est
  sélectionné (variante buse et réglages personnels gardés), sinon
  le profil système « Snapmaker U1 (0.4 nozzle) » ; toutes les clés
  imprimante (G-code machine, plateau, limites, têtes) viennent de
  ce profil, identifiants d'hôte jamais copiés dans le projet.
  Preset imprimante Bambu embarqué retiré, presets
  processus/filament embarqués assainis comme le projet.
- **Incompatibles retirés et dits dans un résumé** affiché une fois
  le projet sur le plateau (gardé / à vérifier) : G-code machine et
  filament Bambu (macros AMS seulement, G-code filament générique
  gardé), mapping et volumes de purge AMS, volume de purge Bambu
  (valeur par défaut reprise, à vérifier), listes de compatibilité
  Bambu, script de post-traitement (jamais exécuté), découpage
  Bambu contenu dans le fichier et ses statistiques (re-découper),
  G-code personnalisé Bambu des plateaux (pauses et changements de
  couleur gardés), plateau Bambu hors U1 adapté par plateau
  (Cool/Engineering/Supertack → High Temp, Textured Cool →
  Textured PEI, température à vérifier), buse d'origine différente
  de la U1, objet plus grand
  que 270³, plus de 16 couleurs, chambre chauffée et timelapse
  Bambu signalés. Taille de plateau d'origine inconnue : positions
  gardées et signalées, jamais devinées. Aucun profil U1 trouvé :
  fichier ouvert sans conversion, message clair, rien cassé.
- **Bobines ACE selon l'installation** : le résumé propose
  **MultiACE Sync** (fenêtre existante, toutes les voies
  Multi/Head/Normal, attribution par couleur la plus proche) ou
  **Plus tard** ; annuler la Sync garde les couleurs du projet,
  peinture intacte. Aucune lecture imprimante sans ce clic.
- **Fichier d'origine jamais modifié** : lecture seule, conversion
  en mémoire, projet renommé « nom - U1 » après chargement pour
  qu'enregistrer écrive un nouveau fichier à côté, jamais par-dessus
  l'original MakerWorld.
- Cœur pur `overlay/src/libslic3r/MultiAceConvert3mf.hpp`
  (détection, translations plateaux, incompatibles, résumé FR),
  adaptateur dans `Plater::priv::load_files` + lecture préalable
  dans `open_3mf_file` / `load_project` ; `kCurrentRev = 17`.
  Sync, fenêtre impression, lancement direct, envoi en file,
  séchage et mise à jour rev15/rev16 inchangés (diff patch confiné
  à l'ouverture 3MF + liste d'en-têtes). Principes repris des
  convertisseurs existants (identité imprimante remplacée par le
  profil U1 de référence, réglages du créateur gardés, fichier
  « - U1 », conversion locale sans envoi sur un serveur, vérifier
  avant d'imprimer), aucun code copié ; ici en plus les bobines ACE
  de l'installation via MultiACE Sync, pas un remappage 4 slots.
- Tests simulation verts : `tests/test_multiace_convert3mf.cpp`
  (X1C 4 couleurs, P1S 4 plateaux + tour de purge, A1 mini 180,
  H2D plus grand que la U1, modèle inconnu, incompatibles complets,
  G-code générique gardé, déjà U1 / non Bambu / imprimante tierce
  avec filament Bambu intacts, plateau même taille) +
  `tests/test_3mf_fixtures.py` (vrais fichiers .3mf variés
  construits et relus, original byte-identique) +
  `tests/test_convert_paths.py` (glisser plateau vide/non vide,
  ouvrir, récents, import géométrie, multi-fichiers, ZIP, nom
  « - U1 ») + toute la suite rev16. Patch vérifié applicable sur
  Snapmaker Orca 2.4.3 (`git apply --check` sur arbre propre).
  Rien compilé (slicer), rien publié, en attente du test rev16.
- À prouver en vrai : glisser un 3MF MakerWorld X1/P1 multicolore
  sur le plateau (objets recentrés, profil U1 affiché, couleurs et
  peinture gardées, résumé juste), même chose plateau déjà occupé,
  MultiACE Sync depuis le résumé puis découpage et petite pièce
  surveillée, fichier multi-plateaux (tour de purge sur chaque
  plateau), fichier A1 mini, enregistrer = nouveau fichier
  « - U1 » et original inchangé, rouvrir un projet U1 = aucun
  résumé ni changement. Tant que ce test n'est pas fait : piste,
  pas « réglé ».

## Rev18 — Séchage Appareil (crash rev16) + attente Print Hub ET imprimante (2026-12-30)

Base rev17 (convertisseur 3MF MakerWorld/Bambu inclus, inchangé),
`kCurrentRev = 18`. Rien compilé (slicer), rien publié.

- **Séchage onglet Appareil fermait tout le slicer (rev15 et
  rev16, vidéo rev16 : dialogue ACE 1, 45 °C, 2 h, clic
  « Démarrer le séchage », bureau, séchage jamais lancé).** Audit
  complet contre le flux bobine « Charger » qui marche en vrai :
  zones de clic, clic différé, dialogue, timers, parent, commande
  `ACE_DRY ACE=0 TEMP=45 DURATION=120` et encodage URL sont
  identiques à Android et à Charger. Le seul enchaînement après
  validation que Charger n'utilise jamais était celui de la
  rev16 : lecture des choix après retour de `ShowModal`, envoi
  sur un thread séparé capturant un `wxString`, résultat relu par
  `CallAfter` avec fenêtre active comme parent. Rev18 supprime
  tout cet enchaînement et copie exactement le patron prouvé de
  Charger : un seul dialogue parenté au panneau, bouton
  « Démarrer le séchage » en `wxID_ANY` avec handler explicite
  dans la boucle modale, choix lus là, `send_script` synchrone
  sur le thread UI (même appel que `ACE_LOAD_HEAD`), puis
  `EndModal` et compte rendu parenté au dialogue. Aucun thread,
  aucun `CallAfter`, aucun `wxString` entre threads. Arrêter le
  séchage suit le même envoi synchrone. Timers/refresh restent en
  pause pendant le dialogue (`m_dry_busy`, garde de sortie).
- **Journal de diagnostic séchage sûr** : une ligne flushée par
  étape dans `multiace-device.log` (dossier de données
  utilisateur), étapes `dry_click`, `dry_dialog_open`,
  `dry_start_click`, `dry_before_send` (script), `dry_after_send`
  (ok=0/1), `dry_report_done`, `dry_dialog_closed_ok` /
  `dry_dialog_cancelled`, `dry_exception`. Aucune adresse IP,
  aucun identifiant : étape + script/indices/ok seulement,
  format pur testé (`dry_journal_line`), rotation à 256 Kio,
  échec du journal sans effet sur l'action. Si ça fermait
  encore, la dernière ligne nomme l'étape exacte.
- **« Envoyer sans imprimer » visible Print Hub ET fichiers
  imprimante (retour réel rev16 : Print Hub OK, fichier absent
  des fichiers imprimante).** Le contrat d'origine exige le
  fichier enregistré sous `gcodes/multiace_queue/`, que la liste
  de fichiers d'origine de l'imprimante ne montre pas (racine
  seulement) : un seul fichier physique ne peut pas être aux
  deux endroits. Même fichier préparé, même nom, deux
  emplacements liés, les deux `print=false`, rien ne démarre
  tout seul : d'abord la copie racine `gcodes/<nom>` (fichiers
  imprimante, prouvée rev11), puis la copie file
  `gcodes/multiace_queue/<hash>_<nom>` enregistrée dans Print
  Hub (prouvée rev16, revérification des bobines au lancement
  depuis Print Hub). Même nom = même travail préparé : lancer
  depuis Print Hub OU depuis les fichiers imprimante, pas les
  deux. Échec net après la copie racine (envoi file refusé ou
  enregistrement refusé) : les deux copies sont retirées, rien
  en attente, réessai possible. Issue inconnue : rien supprimé,
  rien renvoyé, message « vérifie Print Hub et les fichiers de
  la U1 ». Résultat runner : `queue_path` + `printer_path`.
- Tests simulation verts : suite C++ complète (dont journal
  séchage rev18 et `kCurrentRev=18`, rev18 à jour / rev19
  proposée, convertisseur rev17) + `tests/test_direct_runner.py`
  (attente deux emplacements même nom/bytes, les deux
  `print=false`, refus enregistrement = deux copies retirées,
  refus envoi file = copie racine retirée, inconnu = rien
  supprimé/renvoyé, direct sans file) + tests convertisseur
  rev17. Patch vérifié applicable sur Snapmaker Orca 2.4.3
  propre (`git apply --check`), diff rev17→rev18 confiné au
  panneau Appareil séchage, au runner d'attente et au message
  d'envoi. Rien compilé (slicer), rien publié.
- À prouver en vrai : Sécher ACE 1 (45 °C, 2 h) sans fermeture,
  séchage réellement lancé, Arrêter, Sécher ACE 2 indépendant ;
  Envoyer sans imprimer : entrée visible Print Hub / Queue ET
  fichier visible dans les fichiers de l'imprimante, lancement
  depuis l'un des deux seulement. Tant que ce test n'est pas
  fait : piste, pas « réglé ».


## Rev20 — Base rev18 + u8string + vraie cause séchage (2026-12-30)

Préparée, **rien compilé (slicer), rien publié**, en attente du
retour de publication rev19. `kCurrentRev = 20`.

- **Base = rev18 complète, pas rev16/rev19** : convertisseur 3MF
  MakerWorld/Bambu rev17 (`MultiAceConvert3mf`, glisser/ouvrir/
  récents/double-clic, résumé + MultiACE Sync, original jamais
  modifié) et « Envoyer sans imprimer » aux **deux endroits**
  rev18 (copie racine fichiers imprimante + copie
  `multiace_queue/` Print Hub, même nom, les deux `print=false`,
  échec net = deux copies retirées) repris tels quels.
- **Erreur de compilation `u8string` corrigée** : les 3 appels
  `filename.u8string()`, `path.stem().u8string()` et
  `file_path.u8string()` du convertisseur ne compilent pas, car
  dans `Plater.cpp` `fs` est `boost::filesystem` et
  `boost::filesystem::path` n'a pas de membre `u8string()` (c'est
  `std::filesystem`). Remplacés par l'idiome du code d'origine
  `into_u8(from_path(...))`, qui garde l'UTF-8 sous Windows
  (contrairement à `.string()`, page de codes ANSI) : noms de
  fichiers accentués préservés pour la détection, le résumé et le
  renommage « nom - U1 ». Aucun `u8string` ne reste dans le patch.
- **Séchage : vraie cause trouvée, différente des pistes
  rev16/rev18/rev19.** Le séchage fermait encore tout le slicer
  en rev19 malgré le patron « Charger » synchrone, comme en
  rev15 (dialogues enchaînés) et rev16 (thread + `CallAfter`) :
  le point commun n'était ni le dialogue, ni le thread, ni les
  timers, mais le transport `send_script`. Il POSTait un corps
  **vide** via `Http::set_post_body("")`, et `Http::priv` ne
  posait `CURLOPT_POSTFIELDS` que pour un corps non vide. Sans
  `POSTFIELDS`, libcurl passe en upload **chunked** et appelle
  le callback de lecture — que `Http::priv` posait
  inconditionnellement à `form_file_read_cb`, lequel caste son
  pointeur utilisateur en `form_file*`. Aucun `CURLOPT_READDATA`
  n'étant posé pour un POST simple, ce pointeur est le `stdin`
  par défaut de libcurl : comportement indéfini, crash pendant
  l'envoi du corps, requête jamais terminée, donc Moonraker
  n'exécutait jamais `ACE_DRY` (séchage jamais lancé, comme vu
  en vidéo). Reproduit hors ligne avec libcurl : corps non posé
  = `Transfer-Encoding: chunked` + callback de lecture appelé
  sur `stdin` ; corps vide explicite = `Content-Length: 0`,
  aucun appel au callback, exactement le contrat Android
  `postGcode()` (écriture de 0 octet). Charger/Décharger/
  Enregistrer partagent `send_script` : ils portaient le même
  crash latent, le séchage était juste la commande essayée.
- **Correctif transport (dans `Http::priv`, pas un contournement
  séchage)** : un corps POST explicitement posé, même vide, est
  envoyé en `Content-Length: 0` (`post_body_set`) ;
  `form_file_read_cb` n'est installé que là où un vrai
  `form_file` le soutient (parties formulaire `CURLFORM_STREAM`
  et uploads PUT `READDATA = putFile`), sinon callback et
  `READDATA` à `nullptr`. Les uploads fichier/formulaire et les
  POST avec corps (étiquette bobine, préférences Preflight)
  gardent leur chemin exact. Contrat filaire verrouillé en
  logique pure testée (`gcode_script_request` : chemin encodé
  identique Android, corps vide, type de contenu).
- **Audit séchage complet refait** : journal rev19 (étapes
  flushées, aucune adresse), `send_script`, hôte (normalisé et
  gardé LAN/Tailscale à la lecture, **re-validé à l'envoi**,
  hôte vide/périmé = rien envoyé), URL
  (`/printer/gcode/script?script=` encodé `%20`/`%3D` comme
  Android), index ACE (0-based depuis l'unité de l'état,
  `ACE=0` pour ACE 1, borné 0-3 à l'entrée et dans le
  constructeur de commande), destruction du dialogue, timers/
  refresh (en pause pendant tout le flux, garde de sortie),
  exceptions (`std::exception` **et** `catch (...)` : rien ne
  s'échappe dans la boucle wx, ce qui terminerait le slicer).
  En plus du transport : le bouton « Démarrer le séchage » ne
  fait plus que noter les deux indices et fermer le dialogue
  (double-clic gardé, un seul envoi) ; l'envoi et le compte
  rendu se font **après** `ShowModal`, parentés au panneau,
  comme l'arrêt — plus d'envoi ni de `wxMessageBox` imbriqués
  dans la boucle modale, plus de compte rendu parenté à un
  dialogue caché, enfants du dialogue jamais relus après
  fermeture. Réponse bornée à 64 Kio, statut HTTP journalisé
  (`dry_after_send status=200 ok=1`). Commandes `ACE_DRY` /
  `ACE_STOP_DRYING` inchangées, aucun réglage decay71 touché.
- Tests simulation : suite C++ complète (dont contrat corps
  vide rev20, journal avec statut, `kCurrentRev=20`, rev20 à
  jour / rev21 proposée, convertisseur rev17) +
  `tests/test_direct_runner.py` (attente deux emplacements) +
  tests convertisseur rev17. Patch vérifié textuellement hunk
  par hunk contre Snapmaker Orca 2.4.3 propre (contexte et
  lignes retirées exacts), sans compilation du slicer.
- **Renommage intérieur SnapMultiACE (rev20, demande Fabrice)** :
  l'application ne s'appelle plus « MultiACE U1 Snapmaker Test
  Etape 3 » à l'intérieur. Titre de fenêtre / splash / À propos /
  version affichée « SnapMultiACE » (`SLIC3R_APP_NAME`,
  `SLIC3R_APP_FULL_NAME`), exe **`SnapMultiACE.exe`**
  (`OUTPUT_NAME`, vérifié dans le workflow, échec de compilation
  si l'ancre amont bouge), raccourci bureau + menu Démarrer
  « SnapMultiACE » (ancien raccourci bureau retiré à
  l'installation), dossier d'installation `SnapMultiACE`,
  registre/désinstallation `SnapMultiACE`, installateur
  `SnapMultiACE_Windows_Installer_V2.4.3.exe` (Release :
  convention `SnapMultiACE-U1-Slicer-rev20_Windows_Installer.exe`
  inchangée pour la mise à jour auto), portable
  `SnapMultiACE-Windows-x64-portable.zip` contenant le dossier
  `SnapMultiACE/`, `CompanyName` de l'exe « SnapMultiACE
  unofficial » (ProductName suit déjà le nom d'application).
- **Config séparée + migration des anciens réglages** :
  `SLIC3R_APP_KEY = SnapMultiACE`, donc
  `%APPDATA%\SnapMultiACE\SnapMultiACE.conf`, séparée de
  Snapmaker Orca et de l'ancienne identité. Au premier lancement
  (avant chargement de la config, `init_app_config`), si
  `SnapMultiACE.conf` n'existe pas et que l'ancien dossier
  `%APPDATA%\MultiACEU1SnapmakerTest3` existe, tout est
  **copié** (profils, imprimantes, plugins, adresse U1 et options
  MultiACE dans le `.conf`, chemins absolus réécrits vers le
  nouveau dossier ; logs et payloads de mise à jour non copiés),
  `.conf` en dernier via fichier temporaire, ancien dossier
  intact, jamais d'écrasement d'une config SnapMultiACE
  existante, échec = démarrage en config neuve. Portable :
  `data_dir` à côté de l'exe, seul le nom du `.conf` change.
  Cœur pur `overlay/src/libslic3r/MultiAceConfigMigration.hpp`,
  tests `tests/test_multiace_config_migration.cpp` +
  `tests/test_identity_rename.py` verts, suite complète verte.
  Transition : installation manuelle rev20 conseillée la première
  fois (nouveau dossier, réglages migrés, puis désinstaller
  l'ancienne) ; mise à jour auto depuis rev19 = installation par
  dessus l'ancien dossier, relance possible de l'ancien exe une
  fois (le nouvel installeur crée le raccourci SnapMultiACE ; à
  partir de rev20, l'aide de mise à jour relance toujours
  `SnapMultiACE.exe`).
- **Logo n°2 « S filaments »** (choisi par Fabrice) : famille
  d'icônes amont remplacée par overlay
  (`overlay/resources/images/Snapmaker_Orca*.ico/png`,
  `SnapMultiACE.ico/png`, splash vectoriel `splash_app_icon.svg`)
  donc exe, installeur, raccourcis, barre des tâches, dialogues
  et À propos portent le même logo, sans toucher aux références
  de code amont. Séchage rev20 et convertisseur rev17 inchangés
  par le renommage (vérifié par test).
- À prouver en vrai, seulement après le retour rev19 et un feu
  vert de compilation : titre/logo/raccourci SnapMultiACE,
  réglages repris au premier lancement (adresse U1, profils),
  Sécher ACE 1 (45 °C, 2 h) sans
  fermeture et séchage réellement lancé, Arrêter, Sécher ACE 2
  indépendant, Charger/Décharger une bobine (même transport
  réparé) ; glisser un 3MF MakerWorld (conversion, résumé,
  Sync) ; Envoyer sans imprimer visible Print Hub ET fichiers
  imprimante. Tant que ce test n'est pas fait : piste étayée
  par la reproduction libcurl, pas « réglé ».

## Rev21 — Page MakerWorld dans l'Accueil, sous Snapmaker Cloud (2026-12-31)

Préparée sur **base rev20 complète**, **rien compilé, rien
publié** : compilation seulement après le test réel rev20 par
Fabrice et son feu vert. `kCurrentRev = 21`.

- **Où** : onglet Accueil inchangé (même indice, Préparer /
  Aperçu / Appareil / Projet / MultiACE / Calibration ne bougent
  pas), petite barre en haut de l'Accueil : **Snapmaker Cloud**
  puis **MakerWorld** en dessous dans l'ordre de lecture. La page
  Snapmaker Cloud d'origine est intacte (même `WebViewPanel`,
  même URL, mêmes messages récents/connexion) ; les liens
  `EVT_LOAD_URL` reviennent toujours sur Snapmaker Cloud.
- **Vraie page** : `https://makerworld.com/fr/` si l'interface
  est en français, sinon `https://makerworld.com/`, chargée
  seulement à la première ouverture de MakerWorld (aucun réseau
  MakerWorld au démarrage). Navigation Retour / Avancer /
  Recharger / Accueil MakerWorld, état de la page conservé quand
  on repasse par Snapmaker Cloud. Vue web simple
  (`wxWebView::New`), pas `PrinterWebView` : la page externe ne
  reçoit ni pont script Snapmaker, ni clé API, ni outils de
  développement. Pages MakerWorld/Bambu Lab (redirections de
  connexion comprises) et fournisseurs d'identité Google/Apple
  restent dans la vue ; tout autre site s'ouvre dans le
  navigateur par défaut ; `http://` MakerWorld est remonté en
  `https://` ; `javascript:`, `file:` et URL avec identifiants
  intégrés sont refusées avec message.
- **Aucun compte forcé** : aucun identifiant demandé, lu, gardé
  ou envoyé par SnapMultiACE, aucune API non officielle, aucun
  contournement de connexion. Si l'utilisateur veut se connecter,
  il le fait librement sur la vraie page. Le téléchargement
  intercepté est récupéré **sans cookies et sans les en-têtes
  globaux de compte/appareil** (`Http::suppress_extra_headers`,
  en-têtes globaux désormais ajoutés à l'envoi pour pouvoir être
  supprimés avant tout envoi ; les autres requêtes gardent les
  mêmes en-têtes), **TLS vérifié** (`Http::ssl_verify`, l'amont
  le désactive), redirections suivies, délai borné, **200 Mo
  maximum**.
- **Téléchargement intercepté → projet converti** : une
  navigation `.3mf`/`.stl` (CDN compris) ou l'endpoint profil du
  site (`/instance/…/f3mf`, `…/download`) est interceptée au lieu
  de quitter la page. La réponse est classée avant tout
  enregistrement : un vrai 3MF est un zip (`PK`), une page de
  connexion servie en 200 ou un 401/403 donne le message clair
  « MakerWorld demande une connexion… Aucun compte n'est forcé »
  et rien n'est enregistré ni ouvert ; HTML/JSON, erreur HTTP et
  fichier trop gros ont chacun leur message. Un vrai fichier est
  enregistré dans le dossier de téléchargement configuré, nom
  sûr (nom du site, aucun chemin, caractères Windows réservés
  retirés, jamais d'écrasement : `nom (1).3mf`), via un `.part`
  renommé seulement une fois complet, puis ouvert
  automatiquement : **3MF par `Plater::load_project`, donc le
  convertisseur rev20** (projet Bambu/MakerWorld converti U1,
  résumé, proposition MultiACE Sync, onglet Préparer ; projet en
  cours protégé par la confirmation d'origine, fichier gardé dans
  Téléchargements si l'ouverture est reportée), STL en géométrie.
  Un seul téléchargement à la fois, second clic = message.
  Téléchargement `blob:`/`data:` non public dans la page :
  message clair, fichier à télécharger soi-même puis glisser.
- **Logique pure** `overlay/src/libslic3r/MultiAceMakerWorld.hpp`
  (décisions de navigation, nom sûr/unique, classification,
  messages), tests `tests/test_multiace_makerworld.cpp` +
  `tests/test_makerworld_home.py` (intégration statique : onglet
  Accueil et indices inchangés, page cloud intacte, aucun pont
  script, ouverture par `load_project`, rev21). Suite complète
  verte hors ligne, patch régénéré proprement et vérifié par
  `git apply --check` sur Snapmaker Orca 2.4.3 propre (le hunk
  Http.cpp rev20 refusé par `git apply` local est régénéré avec
  contexte complet, contenu identique).
- **À prouver en vrai, après test rev20 et feu vert de
  compilation** : Accueil Snapmaker Cloud inchangé, bascule
  MakerWorld, vraie page affichée et navigation, modèle public
  → Télécharger 3MF → fichier dans Téléchargements → projet
  converti U1 ouvert dans Préparer (résumé + Sync), modèle
  demandant une connexion → message clair sans fichier cassé,
  retour Snapmaker Cloud intact. Tant que ce test n'est pas
  fait : piste préparée, pas « réglé ».

## Rev22 — Téléchargement MakerWorld bloqué (A400M), correctif piste (2026-12-31)

Base **rev21 complète**, **rien compilé, rien publié** :
compilation seulement après feu vert de Fabrice. `kCurrentRev = 22`.
Retour réel rev21 : modèle A400M, clic Télécharger → message
« Téléchargement du modèle MakerWorld… » puis rien.

- **Audit rev21** : (1) l'endpoint profil
  `/instance/…/f3mf` ne renvoie pas le fichier mais un petit JSON
  `{"name","url"}` vers une URL signée temporaire, et peut exiger
  la session de la page (cookie de session / anti-robot) ; rev21
  le récupérait sans cookies et classait le JSON « pas un modèle »,
  ou attendait. (2) Aucune progression, aucune annulation, délai
  total silencieux de 300 s : un gros fichier ou un site qui ne
  répond pas ressemblait à un blocage définitif, et le drapeau
  « déjà en cours » restait coincé. (3) Après ouverture 3MF,
  l'onglet Préparer n'était pas montré : on restait sur
  MakerWorld, impression de « rien ». (4) Une page anti-robot
  403 était annoncée comme demande de connexion.
- **Correctif** : l'endpoint profil est demandé **par la page
  elle-même**, dans sa propre session navigateur
  (`fetch` même origine, exactement comme le bouton du site) ;
  les cookies restent dans la vue web, SnapMultiACE ne les lit
  jamais, aucun compte forcé, aucun identifiant touché, aucune
  API construite par nous (l'URL vient de la navigation du site).
  La navigation vers l'URL signée `.3mf`/`.stl` est interceptée
  et récupérée sans cookies ni en-têtes de compte, TLS vérifié,
  200 Mo maximum (arrêt immédiat si la taille annoncée dépasse).
  Un JSON reçu en direct est suivi une fois vers son URL signée
  validée (https, sans identifiants intégrés, fichier modèle),
  nom du site gardé. Refus du site (401/403/autre) : navigation
  sentinelle interceptée, message clair visible, page du modèle
  inchangée.
- **Plus jamais de silence** : progression visible
  « 12,0 Mo / 48,0 Mo (25 %) » (ou Mo reçus sans pourcentage
  inventé), bouton **Annuler le téléchargement**, chien de garde
  45 s sans aucun octet → arrêt et message « bloqué », délai
  total 1800 s seulement tant que les données arrivent (gros
  modèles multi-plateaux), réponses tardives après annulation /
  blocage ignorées (génération), messages distincts connexion /
  protection du site / annulé / bloqué / trop gros / HTTP.
- **Ouverture** : fichier enregistré comme avant (nom sûr,
  jamais d'écrasement, `.part` renommé une fois complet), 3MF
  par `Plater::load_project` (convertisseur rev20, résumé, Sync)
  **avec bascule visible sur l'onglet Préparer**, STL en
  géométrie dans Préparer aussi ; projet en cours = message en
  fenêtre, pas seulement en statut.
- **Tests** : `test_multiace_makerworld.cpp` étendu (endpoint
  profil, sentinelle, JSON nom/URL signée et refus, nom annoncé,
  anti-robot ≠ connexion, progression FR, blocage 45 s,
  messages) + `test_makerworld_home.py` rev22 (fetch page sans
  lecture de cookies, progression/annulation/chien de garde,
  Préparer montré, ancien délai silencieux absent). Suite
  complète verte hors ligne, `git apply --check` OK sur
  Snapmaker Orca 2.4.3 propre.
- **À prouver en vrai, après feu vert de compilation** : même
  A400M → Télécharger → progression visible → projet converti
  ouvert dans Préparer ; annulation pendant un gros
  téléchargement ; modèle demandant une connexion → message
  clair ; retour Snapmaker Cloud intact ; points rev20/rev21
  restants. Tant que ce test n'est pas fait : piste étayée par
  l'audit, pas « réglé ».

## Rev23 — Boutons MakerWorld Retour / Avancer / Recharger / Accueil (2026-12-31)

Base **rev22 complète** (téléchargement MakerWorld A400M inclus),
**rien compilé (slicer), rien publié** : compilation seulement
après feu vert de Fabrice, la rev22 étant en cours de build.
`kCurrentRev = 23`.

- **Audit rev21/rev22** : les quatre boutons existaient mais
  toujours actifs, sans état : Retour à l'accueil pouvait
  retomber sur la page blanche initiale (`about:blank`),
  Recharger sur une page jamais chargée rechargeait le blanc,
  Accueil passait par un drapeau `loaded` remis à faux. Surtout,
  MakerWorld est une SPA : la plupart des déplacements dans le
  site sont des `history.pushState`, qui ne déclenchent aucun
  événement de navigation wxWebView — un état de boutons basé
  sur les seuls événements serait resté faux.
- **Historique SPA propre** (`MakerWorldHistory`, logique pure
  dans `MultiAceMakerWorld.hpp`) : alimenté par les événements
  de navigation pleine page (`NAVIGATED` / `LOADED` /
  `TITLE_CHANGED`) et par un sondage léger de l'URL courante
  toutes les 500 ms **seulement quand la page MakerWorld est à
  l'écran** (appels locaux, aucun réseau). Seules les vraies
  pages deviennent des entrées (jamais `about:blank`, un
  téléchargement, la sentinelle d'erreur rev22 ou un site
  externe) ; un `replaceState` (filtres de recherche, tri…)
  met à jour l'entrée sans créer de faux pas Retour ; une
  nouvelle page efface les entrées Avancer, comme un navigateur ;
  100 entrées maximum.
- **Boutons fonctionnels** : Retour / Avancer utilisent d'abord
  l'historique natif de la vue (`GoBack` / `GoForward`, état de
  la page préservé par `popstate`), avec notre historique en
  repli si le moteur n'expose pas les entrées SPA. Recharger
  recharge la page courante, ou charge l'accueil si rien n'est
  encore chargé / page blanche après erreur. Accueil MakerWorld
  charge directement l'accueil officiel (langue de l'interface),
  sans toucher au drapeau de chargement paresseux.
- **État activé / désactivé** (`makerworld_nav_buttons`, pur et
  testé) : pas de vue web = tout désactivé ; pendant que la page
  demande le fichier profil (rev22), les quatre boutons sont
  désactivés quelques secondes pour ne pas tuer cette demande
  (Annuler reste actif) ; à l'accueil, Retour et Accueil sont
  désactivés (jamais de retour à la page blanche), Recharger
  actif ; sur une page modèle atteinte en SPA, Retour et Accueil
  actifs ; Avancer actif seulement s'il existe une page suivante
  (historique natif ou le nôtre). Infobulles en français.
- **Inchangé** : page officielle sous Snapmaker Cloud, aucun
  compte forcé, aucun cookie lu, téléchargement rev22 complet
  (progression, annulation, chien de garde, conversion rev20,
  bascule Préparer), tout le reste de la rev22.
- **Tests** : `test_multiace_makerworld.cpp` étendu (accueil
  toutes variantes de langue, marche SPA accueil → recherche →
  modèle, Retour/Avancer natifs observés, `replaceState` sans
  faux pas, troncature Avancer, téléchargement/sentinelle/externe
  jamais en historique, cibles de repli, matrice d'état des
  boutons) + `test_makerworld_home.py` rev23 (boutons membres,
  sondage local seulement, anciens handlers toujours actifs
  absents) + `test_multiace_update.cpp` rev23. Suite complète
  verte hors ligne, `git apply --check` OK sur Snapmaker Orca
  2.4.3 propre.
- **À prouver en vrai, après feu vert de compilation** :
  accueil MakerWorld (Retour/Accueil grisés) → recherche →
  modèle (Retour actif) → Retour revient à la recherche →
  Avancer revient au modèle → Accueil → Recharger ; téléchargement
  A400M toujours OK ; retour Snapmaker Cloud intact. Tant que ce
  test n'est pas fait : préparé et testé hors ligne, pas « réglé ».

## Rev24 — Convertisseur tous 3MF étrangers vers U1, filaments tels quels (2026-12-31)

Base **rev23 complète**, **rien compilé (slicer), rien publié** :
compilation seulement après feu vert de Fabrice.
`kCurrentRev = 24`. Demande : convertisseur comme any2orca
(principes publics, aucun code copié), tous les 3MF
Bambu/Prusa/Orca/Creality etc. vers la U1, filaments, couleurs
et réglages tels quels, **aucune proposition MultiACE Sync,
aucun changement de filament**.

- **Tout projet d'une autre imprimante convertit** : Bambu
  Studio/MakerWorld, OrcaSlicer (Voron, Sovol…), PrusaSlicer,
  Creality Print, Anycubic, Elegoo, QIDI, Flashforge,
  Snapmaker non-U1 (Artisan, J1…), toute identité imprimante
  non-U1 dans `project_settings.config`, indices MakerWorld
  sans identité, et projets PrusaSlicer via
  `Metadata/Slic3r_PE.config`. Déjà Snapmaker U1 ou géométrie
  sans identité : parcours d'origine exact, rien touché.
  Mêmes parcours qu'en rev17 : glisser sur le plateau (vide ou
  non), Ajouter, Fichier > Ouvrir, récents, double-clic, ZIP,
  téléchargement MakerWorld rev22/rev23 ; Import géométrie
  seule reste la porte de sortie ; plusieurs 3MF glissés
  ensemble = premier converti, suivants en géométrie (origine).
- **Filaments, couleurs, réglages tels quels** : objets,
  plateaux, peinture, chaque filament (nom, ordre, couleur,
  type, températures, débit, ventilateur, G-code filament
  générique) et les réglages du créateur (couches, murs,
  remplissage, supports, vitesses, volumes de purge et prime
  volume compris, désormais gardés) sont inchangés, quel que
  soit leur nombre. Seule l'identité imprimante vient du
  profil Snapmaker U1 de l'utilisateur (sinon profil système
  0.4) : G-code machine, plateau, limites, têtes. Recentrage
  de chaque plateau sur le 270×270 (taille d'origine lue dans
  le fichier, repli modèles connus Bambu/Prusa/Creality/
  Anycubic/Elegoo/QIDI/Flashforge/Sovol, inconnue = positions
  gardées et signalées, jamais devinées), tour de purge
  recentrée. Retirés et dits dans le résumé, seulement ce qui
  ne peut pas exister sur la U1 : mapping multi-matériau
  AMS/MMU/CFS, macros G-code filament/plateau étrangères
  (AMS Bambu, MMU et contrôles imprimante Prusa M862…),
  script de post-traitement (jamais exécuté), identifiants
  d'hôte, découpage fait pour l'autre imprimante, plateau
  hors U1 adapté et signalé, compatibilités étrangères.
- **PrusaSlicer** : l'importeur d'origine charge la géométrie
  mais pas `Slic3r_PE.config` ; rev24 le lit en lecture seule
  et injecte les clés connues traduites en clés Orca avec les
  valeurs du créateur inchangées (filaments/couleurs/types,
  températures, débit, couches, murs, remplissage, supports,
  vitesses, accélérations, tour de purge), sans jamais écraser
  une valeur déjà chargée par l'origine. Clé sans équivalent
  direct ou valeur inconnue : sautée, comptée et dite dans le
  résumé, jamais devinée. Clés machine Prusa jamais injectées.
- **Aucune proposition Sync** : le résumé de conversion n'a
  plus qu'un bouton OK (avant : « MultiACE Sync » / « Plus
  tard »), et dit « filaments, couleurs et réglages tels
  quels : aucun changement de filament, aucune
  synchronisation proposée ». Le bouton MultiACE Sync de
  Préparer et la fenêtre Sync existent toujours si Fabrice les
  ouvre lui-même ; la conversion ne les propose plus et ne
  lit jamais l'imprimante. Fichier d'origine jamais modifié,
  projet renommé « nom - U1 », enregistrer écrit un nouveau
  fichier.
- **Tests** : `test_multiace_convert3mf.cpp` rev24 (détection
  Bambu/Creality/Prusa/Anycubic/Elegoo/QIDI/Flashforge/Sovol/
  Voron/Artisan, U1 et géométrie intacts, X1C/P1S/A1 mini/H2D,
  MK4 250×210 recentré, K1 Max et Voron plus grands que la U1,
  repli plateaux connus, purges gardées, résumé sans Sync,
  G-code étranger AMS/MMU/CFS contre générique gardé, parser
  et mapper Prusa valeurs inchangées) +
  `test_3mf_fixtures.py` (vrais .3mf Bambu/Creality/U1/Prusa,
  original byte-identique) + `test_convert_paths.py` (peek
  étranger tous parcours, Prusa, géométrie, contrôles statiques
  patch : entrée étrangère, injection Prusa, aucun bouton Sync
  dans le résumé, filaments jamais réinitialisés) + suite
  complète. Principes publics any2orca seulement (tout filament
  gardé dans l'ordre, réglages du créateur gardés, identité
  imprimante remplacée par la U1, fichier « - U1 », local sans
  envoi), aucun code copié, et plus strict : aucun remappage
  de filament, aucune Sync proposée.
- **À prouver en vrai, après feu vert de compilation** : un
  3MF de chaque famille (MakerWorld Bambu multicolore, Prusa
  MK4, Creality, Orca Voron) glissé sur le plateau → profil U1,
  filaments/couleurs/réglages identiques à l'origine, résumé
  juste sans proposition Sync, découpage puis petite pièce
  surveillée ; rouvrir un projet U1 = aucun résumé ; enregistrer
  = nouveau fichier « - U1 », original inchangé. Tant que ce
  test n'est pas fait : préparé et testé hors ligne, pas
  « réglé ».

## Rev25 — Reprise propre depuis la rev19 publiée (2026-12-31)

Base **rev19 publiée** (Latest v1.1.0-rev19), reprise proprement :
chaque bloc ajouté depuis a été ré-audité fichier par fichier
contre la rev19, rien d'autre n'a été repris. **Rien compilé
(slicer), rien publié** : zip de test seulement, compilation
après feu vert de Fabrice. `kCurrentRev = 25`. Les rev20 à rev24
sont des étapes de test dépassées par cette rev25 ; le build
rev22 en cours doit être arrêté et ne pas être utilisé/testé.

Blocs repris, un par un, sur la rev19 :

- **Renommage SnapMultiACE + logo n°2 « S filaments »** :
  titre/splash/À propos, `SnapMultiACE.exe`, raccourcis bureau et
  menu Démarrer (ancien retiré), dossier d'installation et
  registre `SnapMultiACE`, config `%APPDATA%\SnapMultiACE` avec
  migration par copie depuis l'ancien dossier de test (ancien
  intact, jamais d'écrasement), famille d'icônes logo 2 partout.
- **Séchage transport** : corps POST vide explicite envoyé en
  `Content-Length: 0` (`post_body_set`), callback de lecture
  libcurl installé seulement là où un vrai `form_file` le
  soutient ; même transport réparé pour Charger/Décharger/
  Enregistrer. Envoi après fermeture du dialogue, compte rendu
  parenté au panneau, journal avec statut HTTP, hôte re-validé
  LAN/Tailscale à l'envoi. Piste étayée, pas « réglé » avant le
  test réel.
- **Attente Print Hub + imprimante** : « Envoyer sans imprimer »
  dépose le même fichier aux deux endroits (copie racine fichiers
  imprimante + copie `multiace_queue/` Print Hub, les deux
  `print=false`, échec net = deux copies retirées).
- **MakerWorld page + boutons + téléchargement** : vraie page
  officielle dans l'Accueil sous Snapmaker Cloud (cloud intact,
  aucun compte forcé, aucun cookie lu), boutons Retour/Avancer/
  Recharger/Accueil fonctionnels avec historique SPA et état
  activé/désactivé, téléchargement profil par la page elle-même
  puis fichier signé récupéré sans cookies (TLS vérifié,
  200 Mo max), progression visible, annulation, chien de garde
  45 s sans octet, messages distincts, ouverture convertie avec
  bascule sur Préparer.
- **Convertisseur any2orca, filaments tels quels, sans synchro
  forcée** : tout 3MF d'une autre imprimante/slicer (Bambu/
  MakerWorld, Prusa, Orca, Creality, Anycubic, Elegoo, QIDI,
  Flashforge, Snapmaker non-U1…) converti vers la U1 selon les
  principes publics any2orca, aucun code copié : objets,
  plateaux, peinture, chaque filament (nom, ordre, couleur,
  type, températures, débit) et réglages du créateur gardés
  tels quels ; seule l'identité imprimante vient du profil U1.
  Retirés et dits : mapping AMS/MMU/CFS, macros étrangères,
  post-traitement, identifiants d'hôte, découpage étranger.
  **Aucune proposition MultiACE Sync** après conversion (résumé
  bouton OK seul), aucun filament changé/remappé. Prusa :
  `Slic3r_PE.config` lu en lecture seule, clés connues injectées
  valeurs inchangées. Original jamais modifié, projet
  « nom - U1 ».

- **Audit rev19 → rev25** : seuls les fichiers de ces blocs
  diffèrent de la rev19 publiée (patch, workflow identité/logo,
  overlay logo 2 + migration + convertisseur + MakerWorld,
  runner d'envoi deux endroits, en-tête Appareil séchage,
  identité de rev, tests et notes). Aucune adresse personnelle
  (exemples génériques seulement, déjà en rev19). Patch vérifié
  `git apply --check` sur Snapmaker Orca 2.4.3 propre.
- **Tests** : suite complète hors ligne verte (14 C++ + 5
  Python) : identité/renommage, migration config, séchage/
  transport, attente deux endroits, MakerWorld page/boutons/
  téléchargement, convertisseur toutes familles filaments tels
  quels sans Sync, mise à jour rev25.
- **À prouver en vrai, après feu vert de compilation** :
  titre/logo/raccourci/migration ; Sécher ACE 1 puis ACE 2,
  Arrêter, Charger/Décharger ; Envoyer sans imprimer visible
  Print Hub ET fichiers imprimante ; MakerWorld navigation
  complète + A400M téléchargé converti dans Préparer ; un 3MF
  de chaque famille converti filaments identiques sans
  proposition Sync. Tant que ce test n'est pas fait : préparé
  et testé hors ligne, pas « réglé ».

## Rev26 — Valeurs 3MF invalides normalisées + MakerWorld débloqué (2026-12-31)

Base **rev25 complète**, **rien compilé (slicer), rien publié** :
zip de test seulement, compilation après feu vert de Fabrice.
`kCurrentRev = 26`.

- **Valeurs invalides des 3MF récents normalisées** : les
  slicers récents écrivent des valeurs « auto / par défaut »
  que le slicer U1 (2.4.3) refuse en rouge. À la conversion
  d'un projet étranger, exactement ces cinq valeurs sont
  normalisées en valeurs compatibles U1 et dites dans le
  résumé : `prime_tower_brim_width` -1 → 3,
  `solid_infill_filament` 0 → 1, `sparse_infill_filament`
  0 → 1, `wall_filament` 0 → 1,
  `tree_support_wall_count` -1 → 0. Appliqué au projet, au
  preset intégré gardé et aux réglages de plateau ; valeur
  valide du créateur jamais touchée, rôle pointant au-delà du
  nombre actuel de filaments gardé (lanes Sync futures).
  **Filaments inchangés** : liste, ordre, couleurs, peinture
  et réglages tels quels, aucune Sync proposée ; le résumé
  prévient de vérifier murs/remplissage sur pièce multicolore
  (le filament « par défaut » 0 n'existe pas sur la U1).
- **MakerWorld : téléchargement bloqué « connexion au site »**
  audité et borné. Fetch dans la page refait en logique pure
  testée : échappement JS correct, timeout AbortController
  20 s dans la page, redirections vers l'URL signée suivies,
  réponses non-JSON et formes JSON variées gérées, erreurs
  par type (`timeout`, `reseau`, `non-json`, `sans-lien`,
  statut HTTP) au lieu du texte d'exception brut. Timeout ou
  échec réseau/CORS du fetch : **repli une seule fois par
  navigation directe** vers l'endpoint du profil dans la vue
  (session et redirections du site, URL signée interceptée
  comme avant) ; refus de connexion 401/403 sans repli,
  message clair. Chien de garde page 25 s (avant 45 s sans
  message utile), puis message de délai dépassé explicite.
  Récupération directe du fichier : **premier octet attendu
  sous 20 s**, sinon arrêt et message « connexion au site
  sans réponse depuis 20 secondes » (avant : attente sur
  « connexion au site » jusqu'au chien de garde 45 s) ;
  blocage en cours de transfert toujours 45 s. Statuts
  affichent le délai attendu, bouton Annuler inchangé.
  Aucun cookie lu, aucun compte forcé, TLS vérifié, 200 Mo max.
- **Tests** : `test_multiace_convert3mf.cpp` rev26 (les cinq
  valeurs exactes normalisées et dites, valeurs valides et
  rôle futur intacts, filaments jamais réinitialisés) +
  `test_multiace_makerworld.cpp` rev26 (échappement JS,
  script fetch timeout/types d'erreur, matrice de repli
  navigation, messages délai, premier octet 20 s contre
  blocage 45 s) + statiques `test_convert_paths.py` /
  `test_makerworld_home.py` rev26 + mise à jour rev26.
  Suite hors ligne : 7 C++ et 5 Python verts dans cet
  environnement ; 7 C++ (état/Sync/Appareil/mise à jour)
  non compilables ici faute de `nlohmann/json.hpp` système,
  échec identique sur la rev25, aucun rapport avec rev26.
  Patch vérifié `git apply --stat` (compteurs de hunks
  recalculés) ; pas de `git apply --check` sur source propre
  dans cet environnement.
- **À prouver en vrai, après feu vert de compilation** : le
  3MF qui affichait les cinq valeurs en rouge s'ouvre converti
  sans valeur invalide, filaments identiques, résumé qui les
  dit ; MakerWorld : téléchargement du modèle qui restait sur
  « connexion au site » aboutit (fetch, ou repli navigation
  visible dans le statut), ou message clair sous 25 s, jamais
  d'attente muette ; annulation pendant l'attente OK. Tant que
  ce test n'est pas fait : préparé et testé hors ligne, pas
  « réglé ».

## Rev27 — Touches MakerWorld Retour / Avancer / Recharger / Accueil vraiment fonctionnelles (2026-12-31)

Base **rev26 complète**, **rien compilé (slicer), rien publié** :
zip de test seulement, compilation après feu vert de Fabrice.
`kCurrentRev = 27`. Système, séchage, convertisseur et
téléchargement rev26 inchangés (audit diff rev26 → rev27 :
seuls la navigation MakerWorld, l'identité de rev et les
tests diffèrent).

- **Audit rev23-rev26** : les quatre touches existaient, mais
  Retour/Avancer essayaient d'abord l'historique natif de la
  vue web, qui peut retomber sur la page blanche initiale
  (`about:blank`), une redirection de connexion ou une
  variante de recherche (même page, autre requête) — effet
  « Retour ne fait rien » — puis désynchronisaient notre
  historique SPA (la page atteinte était poussée comme une
  nouvelle page, Avancer perdu). Boutons grisés à l'accueil
  lus comme morts, aucun retour visuel au clic, sondage de
  l'URL seulement quand la page était physiquement affichée,
  handler timer sans id sur MainFrame (risque de conflit avec
  le timer de mise à jour), boutons de navigation encore
  actifs un instant au début du fetch profil.
- **Historique propre autoritaire** (`MakerWorldHistory`,
  logique pure) : chaque touche navigue explicitement
  (`LoadURL`) vers la cible choisie par notre historique SPA,
  indice déplacé dès le clic ; pendant le chargement
  (« pending »), les URL intermédiaires de redirection vues
  par le sondage sont ignorées, la page finale confirme
  l'entrée ou la remplace (redirection/connexion), jamais de
  page fantôme ; chargement qui n'aboutit jamais = expiration
  après ~20 s de sondage et auto-réparation sur la page
  réellement affichée. Compromis assumé : la page cible se
  recharge au lieu de restaurer l'état SPA (défilement) —
  prévisible plutôt que malin. Accueil réutilise l'entrée
  accueil déjà dans l'historique (Avancer revient où on
  était), déjà à l'accueil = rechargement, jamais de silence.
  Recharger sur page blanche/erreur = accueil officiel.
- **Touches toujours actives** avec une vue (sauf pendant le
  fetch profil rev22/rev26, Annuler reste actif, désactivation
  immédiate dès le début du fetch) : un clic sans page
  précédente/suivante dit plainement « déjà sur la première
  page » / « aucune page suivante » dans la ligne de statut ;
  chaque action écrit son message (« Retour : page
  précédente… »), effacé à la fin du chargement sans jamais
  toucher aux messages de téléchargement. Chaque handler
  observe d'abord l'URL réellement affichée (déplacement SPA
  pas encore sondé inclus) avant de décider.
- **Sondage SPA fiabilisé** : timer lié par id (aucun conflit
  avec le timer de mise à jour), sondage 500 ms dès que
  MakerWorld a été ouvert une fois, même derrière Snapmaker
  Cloud (redirection de connexion terminée en arrière-plan
  comptée) ; appels locaux seulement, aucun réseau.
  `NAVIGATED`/`LOADED` = observation finale, erreur web =
  pending annulé.
- **Inchangé** : page officielle sous Snapmaker Cloud, aucun
  compte forcé, aucun cookie lu, téléchargement rev26 complet
  (fetch page, repli navigation, progression, annulation,
  chien de garde, conversion, bascule Préparer), convertisseur
  rev26, séchage, système/mise à jour.
- **Tests** : `test_multiace_makerworld.cpp` rev27 (marche
  accueil → recherche → modèle, Retour/Avancer explicites,
  redirection intermédiaire sans page fantôme, Accueil +
  Avancer, Recharger, pending expiré auto-réparé, messages
  de chaque clic, boutons toujours actifs) +
  `test_makerworld_home.py` rev27 (handlers observent puis
  écrivent le statut, ancien historique natif absent, timer
  par id, désactivation immédiate pendant fetch) + mise à
  jour rev27. Suite hors ligne : 5 Python et 7 C++ verts ;
  7 C++ non compilables ici faute de `nlohmann/json.hpp`
  système, échec identique sur la rev26. Patch vérifié
  `git apply --stat` (compteurs et offsets de hunks
  recalculés) ; pas de `git apply --check` sur source propre
  dans cet environnement.
- **À prouver en vrai, après feu vert de compilation** :
  accueil MakerWorld → recherche → modèle → Retour revient à
  la recherche → Avancer revient au modèle → Accueil →
  Avancer revient à la recherche → Recharger ; Retour à la
  première page = message clair, pas de page blanche ;
  téléchargement modèle toujours OK ; retour Snapmaker Cloud
  intact. Tant que ce test n'est pas fait : préparé et testé
  hors ligne, pas « réglé ».

## Rev28 — Barre de progression MakerWorld visible, conversion, bascule Préparer (2026-12-31)

Base **rev27 complète**, **rien compilé (slicer), rien publié** :
zip de test seulement, compilation après feu vert de Fabrice
(rev27 en compilation de son côté). `kCurrentRev = 28`.
Navigation rev27, téléchargement rev26, convertisseur,
séchage, système/mise à jour inchangés (audit diff
rev27 → rev28 : seuls la progression MakerWorld,
l'identité de rev et les tests diffèrent).

- **Audit rev22-rev27** : la progression n'était qu'une
  petite ligne de texte grise (« 12,0 Mo / 48,0 Mo
  (25 %) »), facile à rater ; à la fin du téléchargement,
  l'état « en cours » était coupé avant l'enregistrement et
  la conversion, donc plus aucun retour visuel pendant
  l'ouverture convertie (synchrone, interface figée sans
  explication), puis bascule Préparer.
- **Vraie barre de progression** (`wxGauge` pleine largeur,
  22 DIP, au-dessus de la page, sous les touches
  Retour/Avancer/Recharger/Accueil), cachée au repos,
  visible du clic jusqu'à la fin, libellé en gras foncé :
  préparation du fichier / connexion = barre qui pulse
  (taille inconnue, aucun faux %) ; téléchargement = %
  réel + Mo reçus/total, rafraîchi à chaque % (petits
  fichiers compris) ou tous les 256 Ko si le site
  n'annonce pas de total (Mo seuls, barre qui pulse,
  jamais de % inventé) ; conversion = barre pleine,
  « Téléchargement terminé (X Mo) — conversion pour la U1
  et ouverture sur le plateau… », peinte avant
  l'ouverture synchrone (`Update()`, sans pomper
  d'événements : aucun clic ne peut rentrer pendant la
  conversion ; pas de faux % de conversion, la barre
  reste pleine pendant l'ouverture).
- **Annuler seulement quand ça peut arrêter quelque
  chose** : visible pendant préparation/téléchargement,
  caché pendant la conversion (non interruptible en
  sécurité). Barre + Annuler disparaissent ensemble à
  chaque fin : projet ouvert, annulation, refus du site,
  blocage chien de garde, échec d'enregistrement, projet
  en cours protégé, STL non ouvert.
- **Fini = bascule Préparer** : projet converti ouvert
  sur le plateau (`load_project` rev25/rev26 inchangé),
  onglet Préparer affiché, barre cachée, statut « Modèle
  ouvert converti pour la U1, sur le plateau : <fichier> »
  (STL : même bascule, « Modèle ouvert sur le plateau »).
  Résumé de conversion et protection du projet en cours
  inchangés.
- **Logique pure testée** (`makerworld_progress` /
  `makerworld_progress_percent` dans
  `MultiAceMakerWorld.hpp`) : phases
  Preparing/Downloading/Converting/Done/Hidden, % borné,
  total inconnu = indéterminé, annulable seulement avant
  conversion. GUI = dessin seulement.
- **Tests** : `test_multiace_makerworld.cpp` rev28
  (phases, %, Mo, conversion non annulable) +
  `test_makerworld_home.py` rev28 (barre, pulse, ordre
  conversion → ouverture → Préparer, peinture avant
  conversion, barre cachée à chaque fin) + mise à jour
  rev28. Suite hors ligne : 5 Python et 7 C++ verts ;
  7 C++ non compilables ici faute de `nlohmann/json.hpp`
  système, échec identique sur la rev27. Patch vérifié
  `git apply --stat` (compteurs et offsets de hunks
  recalculés, algorithme validé à 0 changement sur la
  rev27) ; pas de `git apply --check` sur source propre
  dans cet environnement.
- **À prouver en vrai, après feu vert de compilation** :
  modèle MakerWorld (gros si possible) → barre visible
  dès le clic, pulse pendant la préparation, % + Mo qui
  avancent, barre pleine + libellé conversion, puis
  Préparer avec le projet converti sur le plateau ;
  annulation pendant le téléchargement = barre partie,
  message clair ; petit modèle = % quand même visible.
  Tant que ce test n'est pas fait : préparé et testé
  hors ligne, pas « réglé ».

## Rev29 — Convertisseur durci (gros fichiers) + téléchargement MakerWorld natif (2026-12-31)

Base **rev28 complète**, **rien compilé (slicer), rien publié** :
zip de test seulement, compilation après feu vert de Fabrice.
`kCurrentRev = 29`. Retours rev27 : certains fichiers plantent
ou affichent des erreurs à la conversion (ex. La Cosa Bella
Santa ; un Sonic passe), touches de téléchargement MakerWorld
toujours sans effet.

- **Audit convertisseur** : le projet, les presets intégrés et
  les plateaux étaient normalisés (rev26), mais **pas les
  overrides par objet / par volume** — un créateur peut mettre
  une accélération énorme ou une valeur invalide sur un seul
  objet, et elle arrivait telle quelle sur la U1. Rien ne
  bornait non plus les accélérations / vitesses / jerks du
  projet au maximum machine de la U1, ni les autres valeurs
  numériques hors de la plage acceptée par le slicer (valeurs
  rouges), ni les enums inconnus des slicers récents, ni les
  incohérences listes de filaments / matrice de purge
  (n×n) / positions de tour de purge par plateau. Les gros
  modèles n'étaient pas comptés : chargement long lu comme un
  plantage.
- **Normalisation compatible U1, filaments tels quels** :
  accélérations, vitesses et jerks au-dessus du maximum de
  **ton profil U1** (lu dans le preset, jamais inventé ;
  inconnu = aucun clamp) ramenés à ce maximum, formes en %
  ramenées à 100 % de leur base ; toute autre valeur
  numérique de process hors plage acceptée par le slicer
  ramenée dans la plage ; hauteur de couche ≤ 0 → 0,2 ;
  enum inconnu retiré (défaut U1) ; appliqué au projet, aux
  presets intégrés, aux plateaux **et aux overrides objets /
  volumes**. Matrice de purge rendue n×n et tour de purge par
  plateau, entrées existantes gardées ; couleur de filament
  illisible seulement remplacée par un gris neutre et dite.
  **Filaments jamais clampés** : noms, ordre, couleurs,
  types, températures, débit tels quels, aucune Sync proposée.
  Résumé : nombre de valeurs normalisées + détail.
- **Gros triangles comptés, jamais retirés** : total et plus
  gros objet comptés sans copier les maillages ; au-delà de
  1,5 M de triangles (4 M = très gros), le résumé le dit et
  prévient que chargement/découpage peuvent être longs.
  Aucune décimation, peinture gardée. Recentrage des
  plateaux durci (objet/instance nuls, boîte vide ou non
  finie ignorés au lieu de planter).
- **MakerWorld, autre piste** : un bouton de téléchargement
  ne navigue pas forcément — le site peut récupérer le
  fichier lui-même et le remettre au navigateur en
  blob / Content-Disposition, ce qui ne déclenche **aucun**
  événement de navigation wxWebView : toutes les
  interceptions rev21-rev28 ne voyaient alors rien, touche
  « sans effet ». Rev29 enregistre le gestionnaire natif
  **WebView2 DownloadStarting** (Windows) : tout
  téléchargement démarré par la page, blob compris, est
  décidé en logique pure ; un .3mf/.stl est téléchargé par
  WebView2 lui-même dans ton dossier de téléchargement
  (session de la page, URL signée et blob fonctionnent,
  cookies toujours jamais lus), barre rev28 avec %/Mo,
  Annuler réel sur l'opération, puis ouverture convertie
  U1 et bascule Préparer comme avant ; autre fichier =
  refusé et dit, jamais enregistré en silence ailleurs.
  L'endpoint profil qui répond du JSON en natif est rerouté
  vers le fetch dans la page ; la navigation de repli qui
  atterrit **sur** le document JSON suit maintenant l'URL
  signée qu'il annonce. Hôtes makerworld.com.cn /
  bambulab.cn reconnus. Journal : début de téléchargement
  natif + nom suggéré, pour trancher au prochain test.
- **Tests** : `test_multiace_convert3mf.cpp` rev29 (clamp
  listes/%/négatifs, Santa-like accélération 20000 → max
  U1, vitesse/jerk, 5 M triangles, matrice incohérente ;
  Sonic-like petit fichier intact ; limite inconnue = aucun
  clamp inventé ; filaments jamais clampés) +
  `test_multiace_makerworld.cpp` rev29 (décision native
  blob/disposition/signé/profil, refus pdf, script JSON,
  hôtes .cn) + statiques rev29 + mise à jour rev29. Suite
  hors ligne : 5 Python et 7 C++ verts ; 7 C++ non
  compilables ici faute de `nlohmann/json.hpp` système,
  échec identique sur la rev28. Patch régénéré depuis la
  source v2.4.3 patchée rev28, `git apply --check` OK sur
  source propre (voir rapport).
- **À prouver en vrai, après feu vert de compilation** :
  La Cosa Bella Santa s'ouvre convertie sans erreur rouge
  (résumé : valeurs normalisées + triangles), Sonic toujours
  OK, filaments identiques ; MakerWorld : touche
  téléchargement d'un modèle → barre rev28 dès le clic,
  fichier dans le dossier de téléchargement, projet converti
  dans Préparer ; annulation pendant le téléchargement natif
  OK. Tant que ce test n'est pas fait : préparé et testé
  hors ligne, pas « réglé ».

## Rev30 — Vues web isolées, onglet MultiACE blanc récupéré tout seul (2026-12-31)

Base **rev29 complète**, **rien compilé (slicer), rien publié** :
zip de test seulement, compilation après feu vert de Fabrice.
`kCurrentRev = 30`. Retour réel rev29 : après un clic
téléchargement MakerWorld, le site MultiACE est blanc ; fermer
et rouvrir le slicer le fait remarcher. Convertisseur,
téléchargement MakerWorld rev29, séchage, système/mise à jour
inchangés (audit diff rev29 → rev30 : seuls l'isolation /
récupération des vues web, l'identité de rev et les tests
diffèrent).

- **Audit rev29** : l'onglet MultiACE ne retenait que son URL
  chargée et, à l'activation, repartait aussitôt si l'URL
  correspondait — une vue blanchie pendant qu'elle était
  cachée (processus WebView2 mort, erreur de chargement, page
  morte après le gel de l'interface pendant la conversion)
  restait donc blanche pour toujours, seul un redémarrage ou
  le bouton Recharger manuel la relançait. Une erreur de
  chargement gardait aussi l'URL en cache : revenir sur
  l'onglet ne réessayait jamais. Et la progression du
  téléchargement natif repeignait / recalculait la mise en
  page à chaque événement `BytesReceivedChanged`, sans
  limite, ce qui peut affamer le repeint des autres vues.
- **État propre à chaque vue** : l'onglet MultiACE suit son
  propre état (chargée / en cours / en échec / à recharger),
  décidé en logique pure (`multiace_tab_action`) : page saine
  = repeint seulement (Show/Layout/Refresh), état gardé, un
  téléchargement MakerWorld en cours seul ne la recharge
  jamais ; page marquée à recharger, en échec, blanche
  (`about:blank`) ou jamais chargée = **rechargement
  automatique** à l'activation, sans redémarrer le slicer ;
  chargement déjà en cours laissé tranquille (le relancer à
  chaque changement d'onglet le garderait blanc), borné par
  un chien de garde (15 s sans réponse = échec dit, nouvel
  essai automatique).
- **Le téléchargement ne casse plus MultiACE** : démarrer un
  téléchargement ne touche rien dans l'onglet MultiACE ; sa
  fin (ouvert, annulé, refusé, bloqué) marque seulement
  l'onglet « à recharger », en différé — rien n'est chargé en
  arrière-plan pendant qu'il est caché, le prochain affichage
  recharge. Le gestionnaire natif `DownloadStarting` vérifie
  maintenant l'émetteur : un téléchargement d'une autre vue
  (MultiACE, Appareil, Cloud) est laissé complètement
  tranquille, aucun état changé, rien annulé. Progression
  limitée (même % à moins de 250 ms ignoré ; changement de %
  et 100 % toujours affichés) pour ne plus affamer les
  autres vues.
- **Récupération ProcessFailed par vue** (Windows/WebView2) :
  si le processus d'une vue meurt, son gestionnaire marque
  seulement son propre onglet à recharger (émetteur vérifié
  contre sa propre vue) ; l'onglet MultiACE se recharge tout
  seul à l'écran (au plus 2 essais automatiques, puis message
  clair + Recharger manuel, jamais de boucle infinie), la
  page MakerWorld se recharge sur la page où elle était, à
  l'écran ou à la prochaine ouverture. Hors Windows :
  LOADED/ERROR + décision d'activation restent actifs.
- **Limite dite plainement** : cette version de wxWidgets
  n'expose pas de dossier de données WebView2 par vue, le
  profil navigateur reste donc partagé par le processus.
  L'isolation rev30 est état, événements, émetteurs vérifiés
  et récupération automatique — pas un profil séparé, pas
  vendu comme tel.
- **Tests** : `test_multiace_makerworld.cpp` rev30 (page
  saine repeinte même pendant un téléchargement, blanc /
  autre URL / marquée / échec = rechargement, en cours laissé
  tranquille, chien de garde 15 s, auto-rechargement borné et
  jamais en caché, limitation de progression) +
  `test_makerworld_home.py` rev30 (ancien retour anticipé
  rev29 absent, code de téléchargement sans aucun accès direct
  à la vue/statut MultiACE, émetteur vérifié avant traitement,
  activation sans écriture de l'état de téléchargement,
  compteur borné) + mise à jour rev30. Suite hors ligne :
  5 Python verts, C++ verts (voir rapport ; les tests
  nlohmann compilés avec l'en-tête local de la source).
  Patch : compteurs et offsets de hunks recalculés par script
  validé à 0 changement sur la rev29, `git apply --stat` OK ;
  pas de `git apply --check` sur source propre dans cet
  environnement.
- **À prouver en vrai, après feu vert de compilation** :
  onglet MultiACE ouvert une fois → MakerWorld → clic
  téléchargement d'un modèle → projet converti dans Préparer
  → onglet MultiACE : le site s'affiche (rechargement
  automatique dit dans le statut), sans fermer le slicer ;
  pendant un téléchargement, aller voir l'onglet MultiACE :
  pas de page blanche durable ; imprimante éteinte : message
  clair, pas de boucle de rechargement, Recharger manuel
  repart quand elle est rallumée. Tant que ce test n'est pas
  fait : préparé et testé hors ligne, pas « réglé ».

## Rev31 — MakerWorld : route fiable navigateur + Téléchargements, site HS dit clairement (2026-12-31)

Base **rev30 complète**, **rien compilé (slicer), rien publié** :
zip de test seulement, compilation après feu vert de Fabrice.
`kCurrentRev = 31`. Retour réel rev30 : le téléchargement
MakerWorld ne part toujours pas, malgré le gestionnaire natif
WebView2 rev29. Convertisseur, séchage, isolation rev30,
système/mise à jour inchangés.

- **Audit profond rev21-rev30** : toutes les couches
  attendent un événement que le **site** doit démarrer —
  navigation vers l'endpoint profil (rev21), réponse du fetch
  dans la page (rev22), navigation vers le fichier signé
  (rev26), téléchargement natif WebView2 (rev29). Or le
  bouton du site appelle son endpoint en fetch/XHR **dans la
  page** : aucune navigation et aucun téléchargement
  navigateur n'existent tant que le site n'a pas décidé de
  donner le fichier. S'il refuse là (connexion demandée pour
  télécharger — la recherche, elle, marche sans compte),
  s'il est en panne/maintenance (signalé le 2026-12-31 :
  pages « try refreshing », maintenance), ou s'il bloque la
  vue intégrée, le clic ne produit **aucun événement visible**
  pour ces couches : silence, même si elles sont correctes.
  Une quatrième couche en attente ne peut pas corriger ça.
- **Autre solution, fiable** (celle qui marche déjà dans
  U1 Home Android : « importer le dernier téléchargement ») :
  deux boutons sous la barre MakerWorld. **« Ouvrir dans mon
  navigateur »** ouvre la page du modèle dans le navigateur
  habituel de l'utilisateur (sa session, sa connexion s'il le
  souhaite — aucun compte forcé, aucun identifiant lu par
  nous, aucune API non officielle) ; SnapMultiACE surveille
  le(s) dossier(s) Téléchargements (dossier du slicer + dossier
  Windows, toutes les ~2 s, liste locale seulement) et dès
  qu'un nouveau .3mf/.stl a fini d'arriver (taille/heure
  stables sur 2 relevés, partiels `.crdownload`/`.part`
  ignorés, 200 Mo max, magie zip vérifiée), il l'ouvre
  **converti pour la U1 sur le plateau**, comme un
  téléchargement intercepté. **« Ouvrir le dernier
  téléchargé »** ouvre le modèle le plus récent à la demande
  (fichier récupéré avant l'armement). Les fichiers déjà
  ouverts par les couches rev21-rev30 sont marqués et jamais
  rouverts ; un fichier que nous n'avons pas créé n'est
  **jamais supprimé**, même invalide. Les couches rev21-rev30
  restent intactes pour les cas où elles partent.
- **MakerWorld HS possible, message clair** : la page chargée
  est sondée une fois par document (titre + texte visible,
  aucun cookie/formulaire lu) ; maintenance/panne, blocage
  anti-bot ou mur de connexion donnent un message explicite
  (« MakerWorld semble hors service ou en maintenance, c'est
  le site, pas SnapMultiACE… » + route navigateur), boîte une
  fois par type et par session, statut à chaque fois. Page
  injoignable : même message clair au lieu de « vérifie ta
  connexion ». Première page affichée : astuce route
  navigateur montrée une fois, pour qu'un bouton du site mort
  ne soit jamais une impasse silencieuse.
- **Tests** : `test_multiace_makerworld.cpp` rev31 (noms
  modèle/partiels refusés, nouvel arrivant vs ancien jamais
  rouvert, réécriture = nouveau, vide/trop gros refusés,
  dernier téléchargé, stabilité ; santé du site : page
  normale avec « Se connecter » = OK, maintenance/refresh,
  blocage, mur connexion, messages, script sonde synchronisé
  avec le classifieur, sentinelle) + `test_makerworld_home.py`
  rev31 (boutons/méthodes présents, watcher sans aucun
  `remove()`, baseline armée avant lancement navigateur,
  sentinelle santé traitée en premier, couches rev21-rev30
  gardées) + mise à jour rev31. Suite hors ligne : voir
  rapport. Patch : compteurs/offsets de hunks recalculés par
  script validé à 0 changement sur la rev30, application
  simulée complète sur source propre v2.4.3 (14 fichiers,
  52 hunks, contexte conforme), `git apply --stat` OK.
- **À prouver en vrai, après feu vert de compilation** :
  MakerWorld → modèle → « Ouvrir dans mon navigateur » →
  Télécharger là-bas → le modèle s'ouvre converti dans
  Préparer tout seul, sans toucher au slicer ; bouton du site
  intégré s'il repart : pas de double ouverture ; « Ouvrir le
  dernier téléchargé » sur un fichier déjà là ; site en
  maintenance/blocage/connexion : message clair, pas de
  silence. Tant que ce test n'est pas fait : préparé et testé
  hors ligne, pas « réglé ».

## Rev32 — Convertisseur : seuls les réglages incompatibles U1 changent (2026-12-31)

Base **rev31 complète**, **rien compilé (slicer), rien publié** :
zip de test seulement, compilation après feu vert de Fabrice.
`kCurrentRev = 32`. MakerWorld rev31, isolation rev30,
téléchargement, séchage, système/mise à jour inchangés
(audit diff rev31 → rev32 : seuls le convertisseur,
l'identité de rev et les tests diffèrent).

- **Hauteur de couche gardée telle quelle, sauf invalide** :
  0,08 / 0,12 / 0,16 / 0,28 / 0,32 mm et première couche en
  % (75 %…) restent exactement comme le créateur les a
  mises, dans le projet, les presets embarqués, les
  plateaux et les overrides objet/volume. Avant, une
  hauteur valide retombait dans le clamp générique de plage
  après le contrôle « ≤ 0 ». Seule une hauteur invalide
  (≤ 0) devient 0,2 mm (100 % en forme %), et c'est dit
  dans le résumé.
- **La sélection de preset n'écrase plus les réglages du
  créateur** : la liste « différent du système » du fichier
  ne nomme que ce qui différait du preset système du
  créateur ; un réglage égal à ce preset (hauteur 0,12 d'un
  preset 0,12, murs, remplissage, températures filament…)
  pouvait donc être remplacé par celui du preset U1 choisi
  après conversion. Toutes les clés processus/filament du
  créateur encore présentes sont maintenant marquées
  différentes du système : la sélection garde les valeurs
  telles quelles, seuls les réglages retirés/normalisés
  (incompatibles U1) diffèrent.
- **Valeur sous le minimum accepté** (sentinelle auto -1
  des slicers récents, ou invalide) : la clé est retirée et
  le défaut U1 s'applique, au lieu d'être clampée à 0 / au
  minimum, qui est un autre réglage réel (0 mur, 0 %
  remplissage…). Au-dessus du maximum accepté : clamp au
  maximum, comme avant. Accélérations/vitesses/jerks
  au-dessus du maximum machine de ton profil U1 : inchangé.
- **Pourcentages gardés** : une valeur en % d'un réglage
  mm-ou-% (largeur de ligne 120 %…) n'est plus clampée à
  la borne de définition, qui est en millimètres ; seuls
  les réglages purement en % (densité de remplissage…)
  sont clampés à leur maximum.
- Résumé : « seuls les réglages incompatibles avec la U1
  sont modifiés et dits », hauteur de couche gardée sauf
  valeur invalide ; filaments, ordre, couleurs, peinture
  toujours tels quels, aucune Sync proposée.
- **Tests** : `test_multiace_convert3mf.cpp` rev32
  (hauteurs valides 0,08→0,6 et 75 %/150 % intactes,
  invalides 0/négatif → 0,2/100 %, plan sans aucune
  normalisation quand tout est compatible, résumé) +
  statiques `test_convert_paths.py` rev32 (ancien clamp
  hauteur absent, borne basse, pourcentages, préservation
  preset) + mise à jour rev32. Suite hors ligne : voir
  rapport. Patch : compteurs/offsets de hunks recalculés
  par script validé à 0 changement sur la rev31.
- **À prouver en vrai, après feu vert de compilation** :
  ouvrir un 3MF étranger en 0,12 mm (et un en 0,28) →
  hauteur affichée identique après conversion, murs/
  remplissage/températures identiques ; un fichier avec
  hauteur invalide → 0,2 dit dans le résumé ; Santa-like
  toujours sans erreur rouge, Sonic toujours OK, filaments
  identiques. Tant que ce test n'est pas fait : préparé et
  testé hors ligne, pas « réglé ».

## Rev33 — MakerWorld : touche native, touches haut et navigateur retirés (2026-12-31)

Base **rev32 complète**, **rien compilé (slicer), rien publié** :
zip de test seulement, compilation après feu vert de Fabrice.
`kCurrentRev = 33`. Retour réel rev32 : la touche native
récupère bien le fichier, ouvert converti sur le plateau,
réglages du créateur gardés. Convertisseur rev32 inchangé
(audit diff rev32 → rev33 : seuls MakerWorld, l'identité de
rev et les tests diffèrent ; `MultiAceConvert3mf.hpp`
identique).

- **Une seule touche native au-dessus de la page** :
  « Récupérer ce modèle sur le plateau ». Elle demande à la
  page du modèle de démarrer son propre téléchargement
  (script pur `makerworld_native_retrieve_script` : lien
  fichier du profil d'abord, sinon touche Télécharger/
  Download du site, libellés application exclus ; aucun
  cookie lu, aucune API non officielle, aucun endpoint
  deviné). Le gestionnaire natif rev29 / l'interception
  rev22 récupèrent ensuite le fichier et l'ouvrent converti
  sur le plateau Préparer, réglages gardés tels quels.
  Seulement sur une page modèle (`/models/<id>`) : ailleurs,
  message clair, rien n'est attrapé. Rien démarré sous
  25 s (choix de profil en attente, connexion demandée,
  site HS) : message clair, pas d'attente silencieuse.
  Pas de touche de téléchargement sur la page : refus dit
  (`native-not-found`), page gardée.
- **Touches haut inutiles retirées** : Retour / Avancer /
  Recharger / Accueil MakerWorld supprimées, navigation =
  celle du site. L'historique SPA et le relevé léger d'URL
  restent pour la récupération après panne WebView2 et
  l'URL réelle de la touche native. Annuler le
  téléchargement, barre de progression et statut gardés.
- **Navigateur retiré** : « Ouvrir dans mon navigateur »,
  « Ouvrir le dernier téléchargé », surveillance du dossier
  Téléchargements et logique dossier supprimés (interface,
  fonctions et cœur pur). Un fichier téléchargé à la main
  se glisse toujours dans SnapMultiACE, converti pareil.
  Messages santé du site gardés, sans route navigateur ni
  Recharger.
- **Tests** : `test_multiace_makerworld.cpp` rev33 (page
  modèle oui/non, script touche native, messages, refus)
  + `test_makerworld_home.py` rev33 (touches haut et
  navigateur absents, touche native présente, couches
  rev22/rev29/rev30 gardées) + mise à jour rev33. Suite
  hors ligne : 5 Python verts (dont convertisseur rev32),
  14 C++ verts. Patch : compteurs/offsets de hunks
  recalculés par script validé à 0 changement sur la rev32,
  `git apply --stat` OK et `git apply --check` OK sur
  source propre v2.4.3.
- **À prouver en vrai, après feu vert de compilation** :
  MakerWorld → ouvrir un modèle → « Récupérer ce modèle
  sur le plateau » → fichier récupéré, modèle converti sur
  le plateau, hauteur/réglages du créateur identiques ;
  touche native hors page modèle : message clair, rien
  attrapé ; plus aucune touche Retour/Avancer/Recharger/
  Accueil ni navigateur ; onglet MultiACE toujours affiché
  après. Tant que ce test n'est pas fait : préparé et testé
  hors ligne, pas « réglé ».

## Rev34 — MakerWorld : menu « Télécharger en 3MF » cliqué automatiquement (2026-12-31)

Base **rev33 complète**, **rien compilé (slicer), rien publié** :
zip de test seulement, compilation après feu vert de Fabrice.
`kCurrentRev = 34`. Page réelle MakerWorld : le téléchargement
du modèle n'est pas un bouton « Télécharger » visible, le
bouton vert dit « Ouvrir dans Bambu Studio » et
« Télécharger en 3MF » est caché dans le menu de la petite
flèche à côté (avec « Télécharger en STL »), donc le script
rev33 ne trouvait aucun bouton. Convertisseur rev32/rev33
strictement inchangé (audit diff rev33 → rev34 : seuls
MakerWorld, l'identité de rev et les tests diffèrent ;
`multiace.patch` et `MultiAceConvert3mf.hpp` identiques).

- **La touche « Récupérer ce modèle sur le plateau » fait
  les deux clics toute seule** : elle ouvre le menu de la
  petite flèche à côté de « Ouvrir dans Bambu Studio »
  (flèche trouvée par `aria-haspopup`, par la petite touche
  juste à droite du bouton sur la même ligne, ou par le
  chevron dans le bord droit du bouton), puis clique
  « Télécharger en 3MF » / « Download 3MF » dès qu'il
  apparaît (attente jusqu'à ~6 s, animation du menu
  comprise). Si « Télécharger en 3MF » est déjà visible
  (menu déjà ouvert, ou bouton vert réglé sur télécharger),
  clic direct. **Le bouton « Ouvrir dans Bambu Studio »
  lui-même n'est jamais cliqué** (il enverrait le modèle
  dans Bambu Studio) et **« Télécharger en STL » n'est
  jamais cliqué** (géométrie seule, réglages du créateur
  perdus).
- **Ensuite inchangé** : gestionnaire natif rev29 /
  interception rev22 récupèrent le fichier, ouvert converti
  sur le plateau **Préparer**, réglages du créateur gardés
  tels quels (convertisseur rev32). Replis rev33 gardés
  (lien fichier du profil, bouton Télécharger générique),
  aucun cookie lu, aucune API non officielle, aucun
  endpoint deviné : seuls les contrôles du site sont
  cliqués, dans la session de la page. Menu sans 3MF ou
  rien trouvé : message clair qui nomme le menu, rien
  ouvert au hasard ; rien démarré sous 25 s : message clair
  dit aussi de toucher « Télécharger en 3MF » si le menu
  est ouvert.
- **Tests** : `test_multiace_makerworld.cpp` rev34 (script :
  ouvrir/open + bambu studio + 3MF, ordre direct → menu →
  repli, `main.click` absent, messages menu) +
  `test_makerworld_home.py` rev34 + mise à jour rev34.
  Harnais JS sur fausse page MakerWorld (node) : menu fermé
  FR → flèche puis 3MF, bouton Bambu et STL non cliqués ;
  menu ouvert EN → 3MF direct ; bouton vert 3MF direct ;
  rien sur la page → message clair ; menu STL seul → STL
  jamais cliqué, message clair ; chevron dans le bouton et
  `aria-haspopup` OK. Suite hors ligne : 5 Python verts,
  14 C++ verts, `git apply --check` OK sur source propre
  v2.4.3.
- **À prouver en vrai, après feu vert de compilation** :
  MakerWorld → ouvrir un modèle → « Récupérer ce modèle
  sur le plateau » → le menu s'ouvre tout seul,
  « Télécharger en 3MF » se clique tout seul, fichier
  récupéré, modèle converti sur le plateau Préparer,
  hauteur/réglages du créateur identiques, Bambu Studio ne
  s'ouvre pas ; hors page modèle : message clair, rien
  attrapé ; onglet MultiACE toujours affiché après. Tant
  que ce test n'est pas fait : préparé et testé hors ligne,
  pas « réglé ».

## Rev35 — MakerWorld : bouton vert récupéré par SnapMultiACE, touche secours (2026-12-31)

Base **rev34 complète**, **rien compilé (slicer), rien publié** :
zip de test seulement, compilation après feu vert de Fabrice.
`kCurrentRev = 35`. Convertisseur rev32 strictement inchangé
(`MultiAceConvert3mf.hpp` identique, audit diff rev34 → rev35 :
seuls MakerWorld, l'identité de rev et les tests diffèrent).

- **Le bouton vert du modèle est récupéré par SnapMultiACE** :
  un garde en page, installé sur la page modèle seulement
  (chargement complet + navigation SPA vers un modèle),
  intercepte le clic sur « Ouvrir dans Bambu Studio » /
  « Open in Bambu Studio » avant le site — **Bambu Studio ne
  s'ouvre jamais** — et lance exactement le chemin rev34 :
  menu de la petite flèche ouvert tout seul, « Télécharger
  en 3MF » cliqué tout seul, fichier récupéré (gestionnaire
  natif rev29 / interception rev22), **ouvert converti pour
  la U1 sur le plateau Préparer**, réglages du créateur
  gardés tels quels. Le libellé du bouton vert n'est pas
  réécrit : seul son clic est détourné, l'astuce affichée
  au-dessus de la page le dit.
- **Touche secours gardée** : « Récupérer ce modèle sur le
  plateau », au-dessus de la page, même libellé, même chemin,
  si le bouton vert ne part pas (site changé, connexion
  demandée, menu déjà ouvert…). La petite flèche / le chevron
  à droite du bouton vert ouvrent toujours le menu du site à
  la main (choix 3MF/STL manuel gardé) ; les entrées du menu
  et tout autre contrôle ne sont pas interceptés. Double clic
  sur le bouton vert : le second est avalé pendant 8 s.
  Aucun cookie lu, aucune API non officielle, aucun endpoint
  deviné.
- **Tests** : `test_multiace_makerworld.cpp` rev35 (script
  garde : capture, page modèle, libellés FR/EN, flèche/chevron
  laissés, anti-double-clic, sentinelle exacte, aucun clic ni
  réécriture par le garde, messages bouton vert/secours) +
  `test_makerworld_home.py` rev35 (sentinelle traitée en
  premier vers le chemin secours, installation chargement +
  SPA, touche secours gardée) + mise à jour rev35. Harnais JS
  sur fausse page MakerWorld (node) : bouton vert FR/EN
  intercepté + sentinelle, double clic avalé, flèche et
  chevron laissés au menu manuel, entrées 3MF/STL et autre
  bouton laissés, hors page modèle laissé ; régression rev34 :
  flèche puis 3MF, bouton vert et STL jamais cliqués, rien
  trouvé = message clair. Suite hors ligne : 5 Python verts,
  14 C++ verts, `git apply --check` OK sur source propre
  v2.4.3 (compteurs/offsets de hunks recalculés par script
  validé à 0 changement sur la rev34).
- **À prouver en vrai, après feu vert de compilation** :
  MakerWorld → ouvrir un modèle → toucher **son bouton vert**
  → Bambu Studio ne s'ouvre pas, menu + « Télécharger en
  3MF » tout seuls, modèle converti sur le plateau Préparer,
  hauteur/réglages du créateur identiques ; touche secours
  toujours fonctionnelle ; petite flèche = menu manuel ;
  onglet MultiACE toujours affiché après. Tant que ce test
  n'est pas fait : préparé et testé hors ligne, pas « réglé ».

## Rev36 — MakerWorld : connexion en vraie fenêtre, plus de page blanche (2026-12-31)

Base **rev35 complète**, **rien compilé (slicer), rien publié** :
zip de test seulement, compilation après feu vert de Fabrice.
`kCurrentRev = 36`. Convertisseur rev32 strictement inchangé
(`MultiAceConvert3mf.hpp` identique), bouton vert rev35 et
touche secours inchangés : modèle récupéré, **ouvert converti
pour la U1 sur le plateau Préparer**, réglages du créateur
gardés tels quels.

- **Cause de la page blanche à la connexion** : « Se
  connecter » ouvre une **fenêtre popup** du site, et un
  `window.open()` de connexion démarre sur `about:blank`
  (le site envoie ensuite sa popup vers le formulaire).
  La rev35 chargeait l'adresse de la popup **dans la page
  du modèle** : elle devenait donc blanche, et le
  formulaire de connexion n'existait jamais. En plus,
  wxWebView ne fait rien tout seul pour une nouvelle
  fenêtre (« il faut gérer l'événement si on veut qu'il
  se passe quelque chose »).
- **Solution** : une demande de popup ne navigue **plus
  jamais** la page du modèle. Une popup de confiance
  (blanche au départ, connexion MakerWorld/Bambu,
  Google/Apple) reçoit une **vraie fenêtre séparée**
  « Connexion MakerWorld », même session navigateur que
  la page MakerWorld : gestionnaire natif WebView2
  `NewWindowRequested` + `put_NewWindow` (Windows, avec
  deferral borné le temps que la fenêtre démarre), donc
  le lien avec la page d'origine que la connexion attend
  est gardé et le site peut envoyer sa popup du blanc
  vers le formulaire, puis la fermer lui-même quand
  c'est fini (`WindowCloseRequested` ferme notre
  fenêtre). Repli si ce chemin natif n'est pas là :
  la même fenêtre séparée charge l'adresse de confiance
  elle-même ; une popup blanche impossible à ouvrir est
  dite clairement, page du modèle toujours affichée.
  Téléchargement / site extérieur / lien refusé en
  popup : décisions rev21 inchangées. Popup dans la
  popup (connexion Google…) : page de confiance gardée
  dans la même fenêtre.
- **Après connexion** : fermer la fenêtre de connexion
  **recharge la page du modèle** (elle revient connectée,
  garde du bouton vert réinstallée au chargement), avec
  le message qui dit de toucher le bouton vert (ou la
  touche secours) : modèle converti sur Préparer comme
  en rev35. Aucun compte forcé, aucun mot de passe vu,
  demandé ou stocké par nous : le formulaire est celui
  du site, dans sa fenêtre, et c'est écrit en haut de
  la fenêtre.
- **Lien fluide connexion → bouton vert** : si le bouton
  vert (ou la touche secours) a été touché **avant** la
  connexion et que le site a répondu par la fenêtre de
  connexion au lieu du fichier, cette demande est
  mémorisée (même modèle, 15 minutes maximum). Fermer la
  fenêtre de connexion recharge la page connectée et la
  récupération **repart toute seule, une seule fois**,
  sans retoucher le bouton vert : menu de la flèche →
  « Télécharger en 3MF » → fichier récupéré → **ouvert
  converti pour la U1 sur le plateau Préparer**, réglages
  du créateur gardés. Le statut le dit dès l'ouverture
  de la fenêtre (« repartira toute seule ») puis à la
  relance. Garde-fous : connexion en simple navigation
  (aucune demande avant) = rien n'est récupéré tout
  seul ; autre modèle après rechargement ou demande de
  plus de 15 minutes = rien attrapé, message bouton vert
  habituel ; deuxième demande de connexion = pas de
  boucle, l'utilisateur retouche le bouton vert ;
  téléchargement démarré = mémoire effacée, aucun second
  téléchargement tout seul ; pendant la connexion, pas
  de fausse alerte « téléchargement pas démarré ».
- **Tests** : `test_multiace_makerworld.cpp` rev36
  (décisions popup : blanc/connexion/Google/Apple =
  fenêtre, fichier = interception, extérieur = navigateur,
  javascript/blob/identifiants dans l'adresse = refus ;
  détection connexion ; adresse de repli de confiance
  seulement, https ; messages ; lien fluide : clé modèle
  langue/slug ignorés, reprise même modèle/fraîche/une
  fois seulement, autre modèle/périmée/déjà reprise =
  refus, messages en attente/reprise) +
  `test_makerworld_home.py` rev36 (ancien chargement
  popup dans la page principale absent, branche nouvelle
  fenêtre sans `LoadURL`, gestionnaire natif + deferral
  + fermeture par le site, rechargement à la fermeture,
  demande mémorisée par le bouton vert/secours seulement,
  relance sans réarmement, mémoire effacée au démarrage
  du téléchargement, bouton vert/convertisseur/Préparer
  gardés, aucun cookie lu) + mise à jour rev36.
  Suite hors ligne : voir rapport. Patch :
  compteurs/offsets de hunks recalculés par script
  validé à 0 changement sur la rev36 d'avant ce lien.
- **À prouver en vrai, après feu vert de compilation** :
  MakerWorld déconnecté → ouvrir un modèle → toucher
  **son bouton vert** → fenêtre de connexion par-dessus,
  formulaire visible (pas de page blanche), page du
  modèle intacte dessous, statut « repartira toute
  seule » → connexion → fermer la fenêtre (ou elle se
  ferme toute seule) → page rechargée connectée →
  récupération relancée **toute seule sans retoucher le
  bouton vert** → modèle converti sur le plateau
  Préparer, hauteur/réglages du créateur identiques,
  Bambu Studio ne s'ouvre pas. Aussi : connexion en
  simple navigation = rien récupéré tout seul ; touche
  secours toujours fonctionnelle ; onglet MultiACE
  toujours affiché après. Tant que ce test n'est pas
  fait : préparé et testé hors ligne, pas « réglé ».

## Rev37 — MakerWorld supprimé du slicer, reste gardé (2027-01-01)

Base **rev36 complète**, **rien compilé (slicer), rien publié** :
zip de test seulement, compilation après feu vert de Fabrice.
`kCurrentRev = 37`. Décision : la page MakerWorld intégrée
(rev21-rev36) sort du slicer ; tout le reste est gardé tel quel.

- **Supprimé** : barre Snapmaker Cloud / MakerWorld et page
  MakerWorld de l'Accueil (l'Accueil redevient la page
  Snapmaker Cloud d'origine exacte, le patch ne la touche plus
  du tout), bouton « Récupérer ce modèle sur le plateau »,
  garde du bouton vert, téléchargement intercepté/natif
  WebView2, fenêtre de connexion, barre de progression et
  annulation de téléchargement, historique de navigation,
  `MultiAceMakerWorld.hpp` (2295 lignes) et ses tests, options
  Http `suppress_extra_headers`/`ssl_verify` qui ne servaient
  qu'à ce téléchargement (constructeur Http d'origine restauré ;
  le correctif séchage rev20 `post_body_set` est gardé).
  Patch : 9552 → 7056 lignes. Seule mention MakerWorld restante
  dans le patch : un commentaire historique du convertisseur.
- **Gardé, inchangé** : convertisseur tout 3MF étranger → U1
  (`MultiAceConvert3mf.hpp` identique à la rev36, filaments /
  couleurs / réglages tels quels, aucune synchronisation
  proposée) — un `.3mf` téléchargé ailleurs, par exemple depuis
  MakerWorld dans un navigateur, puis ouvert/glissé à la main,
  s'ouvre toujours converti sur Préparer. Aussi inchangés :
  MultiACE Sync, impression directe sans Preflight, Appareil et
  séchage, attente Print Hub + fichiers imprimante, renommage
  SnapMultiACE/logo, mise à jour automatique, workflow Windows.
- **Onglet MultiACE** : sa récupération automatique rev30
  (page blanche → rechargement borné) vivait dans l'en-tête
  MakerWorld ; elle est déplacée telle quelle dans
  `MultiAceTab.hpp` (seul le drapeau `makerworld_downloading`,
  devenu sans objet, est retiré). Le minuteur de santé de
  l'onglet installe toujours la récupération WebView2
  ProcessFailed, qui ne concerne plus que cet onglet.
- **Tests** : `test_multiace_makerworld.cpp` et
  `test_makerworld_home.py` remplacés par `test_multiace_tab.cpp`
  (récupération onglet) et `test_no_makerworld.py` (absence
  MakerWorld + Accueil d'origine + fonctions gardées) ;
  `test_convert_paths.py` adapté (fichier ouvert à la main) ;
  mise à jour rev37. Suite hors ligne : 5 Python verts,
  14 C++ verts, `git apply --check` OK sur source propre
  v2.4.3, patch appliqué et contrôlé dans une copie temporaire
  (Accueil d'origine au caractère près, aucun symbole
  MakerWorld). Compteurs/offsets de hunks recalculés par script
  validé à 0 changement sur la rev36.
- **À prouver en vrai, après feu vert de compilation** :
  Accueil = Snapmaker Cloud d'origine seule, sans barre ni
  bouton MakerWorld ; ouvrir/glisser un 3MF étranger (dont un
  fichier MakerWorld téléchargé dans le navigateur) → converti
  sur Préparer, réglages du créateur gardés ; onglet MultiACE
  affiché et récupéré tout seul après page blanche ; séchage
  Appareil sans fermeture ; Sync et impression directe comme
  en rev36. Tant que ce test n'est pas fait : préparé et testé
  hors ligne, pas « réglé ».


## Rev40 — plusieurs tailles de buses, même projet, taille seulement (2027-01-01)

Base **rev37 complète** (MakerWorld supprimé, convertisseur,
Sync, impression directe, Appareil/séchage, onglet MultiACE,
mise à jour auto : inchangés), **rien compilé (slicer), rien
publié** : zip de test seulement, compilation après feu vert de
Fabrice. `kCurrentRev = 40`. Demande : multi-buses simple,
juste la taille par tête T1/T2/T3/T4 avant découpage, puis le
slicer gère seul ACE et couleurs.

- **Constat d'origine** : l'interface a déjà un onglet par
  buse, mais changer une taille synchronisait les quatre et
  sélectionnait le profil imprimante uniforme correspondant ;
  et une imprimante rapportant des diamètres différents était
  refusée (« Current version does not support mixed diameter
  printing. Please select one nozzle for this print »). Le
  moteur, lui, indexe `nozzle_diameter` par filament et
  accepte déjà des diamètres différents (avertissement tour de
  purge, hauteur de couche ≤ plus petite buse utilisée).
- **Choix simple, taille seulement** : onglets renommés
  **T1 T2 T3 T4**, chaque onglet montre la taille de sa tête
  et ne change qu'elle (0.2 / 0.4 / 0.6 / 0.8, liste fixe U1).
  Aucun profil imprimante/process/filament sélectionné, aucune
  hauteur de couche, largeur, température ou autre réglage
  réécrit. Découpage invalidé comme un changement de réglage
  d'origine. Autres imprimantes : comportement d'origine
  inchangé, dialogue de synchronisation compris.
- **Le slicer gère seul ensuite** : le profil imprimante garde
  les 4 tailles de têtes ; la configuration composée du
  découpage (`full_fff_config`) les étend à un diamètre par
  filament quand les tailles sont mixtes, chaque filament à la
  taille de la tête où sa voie est branchée. La tête de chaque
  voie est enregistrée à la synchro MultiACE
  (`multiace_lane_head`, à côté de `multiace_lane_id`, synchro
  exacte et Match Mapping, retour arrière compris) : Multi
  (emplacement = tête), Head (ACE = sa tête, chargeurs
  d'origine = leur tête), Normal (filaments 1-4 = T1-T4).
  Sans cet enregistrement (projet synchronisé avant la rev40)
  et tailles mixtes, aucune taille n'est devinée : l'extension
  est refusée, le vecteur d'origine est gardé, et le slicer dit
  de relancer MultiACE Sync avant de découper. Tailles toutes
  égales : vecteur d'origine inchangé, comportement actuel
  préservé au caractère près.
- **Imprimante rapportant des tailles mixtes** : appliquées
  tête par tête (T1..T4 dans l'ordre rapporté) au lieu du
  refus d'origine ; rapport illisible = dialogue d'origine
  gardé. Rapport uniforme : chemin d'origine inchangé.
- **Limites dites plainement** : une seule hauteur de couche
  pour tout le projet (le moteur refuse une couche plus haute
  que la plus petite buse utilisée : choisir le profil process
  en conséquence, le slicer ne le change pas tout seul) ;
  tour de purge avec diamètres différents = avertissement
  d'origine, expérimental ; largeurs de ligne en % suivent le
  diamètre de chaque filament, largeurs absolues inchangées ;
  `num_extruders` du G-code composé vaut le nombre de
  filaments en tailles mixtes (à vérifier sur la U1) ;
  attribution des couleurs à l'impression inchangée, mais une
  couleur découpée pour une tête doit être imprimée par une
  bobine de cette tête pour garder sa largeur de ligne.
- **Tests** : `test_multiace_nozzles.cpp` (4 tailles, analyse
  « 0.4mm », une tête à la fois, têtes de voies, extension
  Normal / Multi 8 / Head 7, refus sans tête connue en mixte,
  uniforme inchangé, plans de synchro enregistrant les têtes)
  + `test_nozzles_integration.py` (onglets T1-T4, pas de
  synchronisation totale sur U1, rapport mixte appliqué,
  extension seulement en mixte, rev37 gardée entière) + mise
  à jour rev40. Suite hors ligne : voir rapport. Patch :
  régénéré depuis la source 2.4.3 propre + rev37, écart avec
  le patch rev37 limité à cette fonction.
- **À prouver en vrai, après feu vert de compilation** :
  onglets T1-T4 visibles, changer T3 seul (les trois autres
  tailles ne bougent pas, aucun profil ne change) ; projet
  2 couleurs sur T1 0.4 / T3 0.6 découpé sans erreur,
  largeurs visiblement différentes dans l'aperçu ; MultiACE
  Sync puis pièce ACE découpée et imprimée surveillée ;
  retour à 4×0.4 = comme avant ; synchro des buses depuis
  l'imprimante avec tailles mixtes appliquées tête par tête.
  Tant que ce test n'est pas fait : préparé et testé hors
  ligne, pas « réglé ».


## Rev41 — coût d'impression sur la page Imprimer, prix bobine + poids (2027-01-01)

Base **rev40 complète** (buses mixtes T1-T4, convertisseur,
Sync, impression directe, Appareil/séchage, onglet MultiACE,
mise à jour auto : inchangés), **rien compilé (slicer), rien
publié** : zip de test seulement, compilation après feu vert de
Fabrice. `kCurrentRev = 41`. Demande : coût d'impression sur la
page Imprimer, à partir du prix de la bobine et de son poids.

- **Où** : carte **Model Information** de la page Imprimer,
  rien d'autre ne bouge. La ligne matière devient
  « **Matière estimée : X g · Coût : Y €** » (en gras), et
  juste en dessous, sous la miniature et les infos, une ligne
  **Prix bobine [20.00] €   Poids bobine [1000] g**. Le poids
  est celui de la bobine **pleine** (1000 pour 1 kg, 500, 250,
  3000…), pas le poids restant lu sur l'ACE.
- **Calcul** : coût = grammes découpés × prix ÷ poids bobine.
  Les grammes sont l'estimation déjà affichée par la page
  (volumes du résultat de découpage × densités des filaments,
  pièce + supports + tour de purge). Exemples : 100 g avec
  20 € / 1000 g = 2,00 € ; 100 g avec 12 € / 500 g = 2,40 €.
  Grammes inconnus (pas d'estimation) = « Coût estimé : -- € »,
  aucun nombre inventé. Prix 0 € = coût 0,00 € affiché tel quel.
- **Mémorisé** : prix et poids sont gardés dans la config
  locale (`multiace/spool_price_eur`, `multiace/spool_weight_g`),
  retrouvés à la prochaine ouverture de la page, même après
  Annuler. Défaut 20 € / 1000 g (comme le coût de l'application
  écran U1). Virgule française acceptée dans la valeur gardée ;
  valeur absente/illisible/hors bornes = défaut ou borne
  (prix 0-500 €, poids 50-10000 g), jamais de division par zéro.
  Le coût se recalcule **en direct** à chaque changement d'un
  des deux nombres (flèches ou frappe), et les deux champs sont
  désactivés pendant l'envoi, comme le reste de la page.
- **Limites dites plainement** : **un seul** prix/poids pour
  toutes les bobines de la pièce (pas un prix par bobine ACE) ;
  **électricité non comprise** (pas demandée ici ; l'écran U1 a
  ses propres réglages de coût) ; coût **estimé** sur les
  grammes du découpage, pas pesé après impression. Affichage et
  réglage local seulement : attribution des couleurs, options
  Nivellement/Dynamic flow/Timelapse, lancement direct sans
  Preflight et secours inchangés, aucun réglage
  imprimante/multiACE lu ni touché.
- **Mise en page** : la ligne de coût est comptée dans le plan
  d'ajustement de la fenêtre (`print_compact_plan`, infos 96 +
  ligne 38) : 8 couleurs tiennent toujours sans défilement sur
  886×461 (miniature ≥ 100), 16 couleurs sur 1069×558, comme en
  rev40 ; défilement seulement en secours petit écran, comme
  avant.
- **Tests** : `test_multiace_cost.cpp` (défauts, exemples
  20 €/1000 g, 12 €/500 g, 250 g, 3 kg, plus d'une bobine,
  prix 0, grammes inconnus, bornes, config virgule/espace/
  illisible, ajustements fenêtre 8/16 couleurs) +
  `test_cost_integration.py` (ligne matière/coût, champs prix/
  poids mémorisés, recalcul en direct, désactivation pendant
  l'envoi, base rev40 gardée entière, pas de MakerWorld) +
  mise à jour rev41. Suite hors ligne : 16 C++ verts, 7 Python
  verts, `git apply --check` OK sur source propre v2.4.3.
  Patch : écart avec le patch rev40 limité à cette fonction
  (en-tête `MultiAceCost.hpp`, carte Modèle de la page
  Imprimer, désactivation des champs pendant l'envoi).
- **À prouver en vrai, après feu vert de compilation** :
  découper une pièce, ouvrir Imprimer : ligne matière + coût
  visibles sans défilement (8 couleurs sur le portable),
  changer Prix bobine puis Poids bobine = coût recalculé tout
  de suite et juste (vérifier un exemple à la main), fermer
  par Annuler puis rouvrir = prix/poids retrouvés, lancer une
  impression comme avant (attribution, direct sans Preflight,
  buses rev40 inchangées). Tant que ce test n'est pas fait :
  préparé et testé hors ligne, pas « réglé ».

## Rev42 — tarifs bobine ailleurs (menu), Appareil ACE comme Android mêmes images (2027-01-01)

Base **rev41 complète** (coût, buses mixtes T1-T4, convertisseur,
Sync, impression directe, Appareil/séchage, onglet MultiACE,
mise à jour auto), **rien compilé (slicer), rien publié** : zip
de test seulement, compilation après feu vert de Fabrice.
`kCurrentRev = 42`. Deux demandes : les tarifs du coût dans un
menu ailleurs que la page Imprimer, et l'onglet Appareil ACE
comme l'application Android avec les mêmes images.

- **Tarifs ailleurs** : la page Imprimer garde **seulement la
  ligne** « **Matière estimée : X g · Coût : Y €** » (ou
  « Coût estimé : -- € » si grammes inconnus), les champs
  Prix/Poids de la rev41 ont quitté la carte Modèle (fenêtre
  revenue à la hauteur rev40, 8 couleurs sans défilement sur
  886×461, 16 sur 1069×558). Les tarifs se règlent dans une
  fenêtre **Tarifs bobine** ouverte par le bouton **Tarifs
  bobine** de la barre de l'onglet MultiACE **et** par le menu
  **Aide → Tarifs bobine (coût d'impression)…** : Prix bobine
  (€), Poids bobine pleine (g), « Soit … € par kg » recalculé
  en direct, OK enregistre, Annuler ne touche à rien. **Mêmes
  clés mémorisées qu'en rev41** (`multiace/spool_price_eur`,
  `multiace/spool_weight_g`, défaut 20 € / 1000 g) : les
  valeurs déjà réglées en rev41 sont retrouvées telles
  quelles. Calcul, limites et garde-fous inchangés : un seul
  prix/poids pour toutes les bobines, électricité non
  comprise, affichage et réglage local seulement, attribution,
  options et lancement direct inchangés, aucun réglage
  imprimante/multiACE touché.
- **Appareil ACE comme Android, mêmes images** : les trois
  images de la scène sont celles d'U1 Home Android.
  `ace_photo.jpg` était déjà le fichier Android identique
  octet pour octet ; `u1_printer.png` est le jumeau PNG de
  `u1_photo` Android (856×701, pixels identiques vérifiés) ;
  **nouveau** : `multiace_live_original.jpg` (945×1215), le
  fichier Android exact, embarqué tel quel. Les têtes garées
  et la navette blanche sont **découpées dedans** avec les
  mêmes rectangles et masques arrondis qu'Android
  (`makeHeadSprites`) : tête 3 cachée derrière la blanche au
  repos avec étiquette « U1 », tête active cachée pendant
  l'impression avec étiquette « T<n> matière », rails devant
  les têtes. L'ancienne carte blanche dessinée (rev10-rev41)
  a disparu. **Panneau Origine Head comme Android** : carte
  vert foncé « ORIGINE » à gauche, bobines d'origine
  verticales aux vraies couleurs à la géométrie Android selon
  le nombre d'ACE (1/2/3), pastille « T<n> · matière » (ou
  « Vide », aucune couleur inventée), pastille verte
  « EN ACTION » et cadre orange seulement sur la bobine qui
  imprime vraiment, tube jusqu'à sa tête. Mode Normal sans
  ACE inchangé (bobines feeders rev10, pas de carte). Page
  Appareil d'origine à côté, séchage par ACE, clic bobine
  (modifier/charger/décharger) inchangés. Correction au
  passage : le cache d'images est maintenant indexé par
  largeur **et** hauteur (rev41 : largeur seule, une deuxième
  taille d'ACE pouvait réutiliser une image à la mauvaise
  hauteur). Limite dite : la navette blanche reste à sa place
  de repos, le glissement d'attache Android n'est pas rejoué.
- **Tests** : `test_cost_integration.py` réécrit rev42 (ligne
  coût seule sur Imprimer, champs rev41 absents, fenêtre
  Tarifs + bouton onglet MultiACE + menu Aide, mêmes clés,
  Annuler sans effet, budget fenêtre rev40) +
  `test_device_android_images.py` nouveau (md5 des trois
  images = fichiers Android, sprites/rectangles/masques,
  panneau Origine, cache largeur+hauteur, base gardée) +
  géométrie Android dans `test_multiace_device.cpp` +
  mise à jour rev42. Suite hors ligne : 16 C++ verts,
  8 Python verts, `git apply --check` OK sur source propre
  v2.4.3.
- **À prouver en vrai, après feu vert de compilation** :
  onglet MultiACE → Tarifs bobine, changer prix/poids, OK,
  découper puis Imprimer = coût juste avec les nouveaux
  tarifs et aucun champ prix/poids sur la page ; menu Aide →
  Tarifs bobine = mêmes valeurs ; Annuler = rien ne change.
  Onglet Appareil en Multi 2 ACE : ACE, têtes garées, blanche
  « U1 » comme sur le téléphone, puis impression réelle =
  seule la bobine utilisée tourne, étiquette T/matière sur la
  blanche ; en Head (Bruno) : panneau ORIGINE à gauche comme
  Android. Tant que ce test n'est pas fait : préparé et testé
  hors ligne, pas « réglé ».

## Rev43 — coût total seulement, animation Android exacte Appareil (2027-01-01)

Base **rev42 complète** (tarifs ailleurs, Appareil mêmes images
Android, buses mixtes T1-T4, convertisseur, Sync, impression
directe, séchage, onglet MultiACE, mise à jour auto), **rien
compilé (slicer), rien publié** : zip de test seulement,
compilation après feu vert de Fabrice. `kCurrentRev = 43`.
Deux demandes : « coût total seulement tarifs ailleurs » et
« animation Android exacte Appareil bobine bon sens têtes
bougent imprimante dessous même page, page actuelle gardée ».

- **Coût total seulement** : la page Imprimer affiche
  seulement « **Coût total : Y €** » en gras dans la carte
  Model Information (ou « Coût total : -- € » si les grammes
  du découpage sont inconnus, aucun nombre inventé). Les
  grammes ne sont plus sur cette ligne ; ils servent toujours
  au calcul (pièce + supports + tour de purge). **Tarifs
  ailleurs, inchangés** : fenêtre **Tarifs bobine** par le
  bouton de l'onglet MultiACE et par **Aide → Tarifs bobine
  (coût d'impression)…**, mêmes clés mémorisées
  (`multiace/spool_price_eur`, `multiace/spool_weight_g`,
  défaut 20 € / 1000 g), Annuler sans effet. Un seul
  prix/poids pour toutes les bobines, électricité non
  comprise, affichage et réglage local seulement :
  attribution, options et lancement direct inchangés, aucun
  réglage imprimante/multiACE touché.
- **Animation Android exacte, page actuelle gardée** : même
  page Appareil qu'en rev42 (page d'origine à côté intacte,
  ACE en haut, séchage par ACE, clic bobine, imprimante
  dessous sur le même panneau, mêmes images Android) ; seule
  la motion devient celle d'U1 Home Android
  (`MultiAceProLiveView.headPositions` / `drawSpool`,
  logique pure testée dans `MultiAceDevice.hpp`) : image
  toutes les **16 ms** seulement pendant une impression
  réelle ; la **navette blanche glisse** vers la tête active
  en **1,45 s** (adoucissement Android, léger soulèvement),
  la prend — la tête active reste **cachée derrière la
  blanche**, étiquette « T<n> matière » dessus — revient au
  centre en **1,2 s**, puis **oscille gauche/droite**
  (±52, ±54 en changement de bobine, pauses aux extrémités,
  léger haut/bas) sur l'imprimante dessous. Au repos :
  blanche à sa place, tête 3 cachée derrière, étiquette
  « U1 », rien ne bouge. Nouvelle tête ou retour après plus
  de 2 s d'arrêt : le glissement d'attache repart, comme sur
  le téléphone. **Pause** : blanche attachée au centre,
  immobile, rien ne tourne (état `paused` lu tel quel, tête
  attachée gardée).
- **Bobine dans le bon sens** : seule la bobine qui imprime
  vraiment tourne. Bobine ACE : stries qui défilent **de
  gauche à droite** et **moyeu à 4 branches dans le sens des
  aiguilles d'une montre**, vitesses Android (plus vite en
  changement de bobine), cadre orange qui pulse. Bobines
  Origine (Head) et Normal : stries gauche→droite aux
  périodes Android (11 verticale / 13 horizontale), cadre
  qui pulse ; fixes au repos et en pause. Les **tubes**
  suivent la blanche en mouvement (les autres finissent sur
  leur tête garée), points de filament animés de la bobine
  vers la tête au rythme Android.
- **Limites dites plainement** : le slicer ne connaît pas
  l'état « commande en cours » d'Android (chargement manuel
  depuis le panneau = pas d'oscillation dédiée, l'impression
  et le changement de bobine sont couverts) ; en pause le
  cadre/« En action » restent affichés (page gardée), seule
  la motion s'arrête ; animation dessinée par le panneau
  natif, la page d'origine à côté n'est pas touchée.
- **Tests** : géométrie/temps Android dans
  `test_multiace_device.cpp` (attache 1,45 s, retour 1,2 s,
  oscillation ±52/±54, pause immobile, sens des stries et du
  moyeu, état paused lu) + `test_device_animation.py`
  nouveau (câblage 16 ms, blanche mobile, ancien tick
  120 ms absent, page rev42 gardée) + `test_cost_integration.py`
  rev43 (coût total seul, grammes retirés de la ligne,
  tarifs ailleurs inchangés) + mise à jour rev43. Suite hors
  ligne : 16 C++ verts, 9 Python verts, `git apply --check`
  OK sur source propre v2.4.3. Patch : écart avec le patch
  rev42 limité à ces deux demandes.
- **À prouver en vrai, après feu vert de compilation** :
  découper puis Imprimer = « Coût total : Y € » seul, juste
  avec les tarifs réglés ailleurs ; onglet Appareil pendant
  une impression réelle Multi 2 ACE = blanche qui va chercher
  la tête, revient et oscille sur l'imprimante dessous,
  seule la bobine utilisée tourne dans le bon sens, tube qui
  suit ; changement de tête = nouveau glissement ; pause =
  tout immobile attaché au centre ; reprise = ça repart ;
  Head (Bruno) bobine Origine qui tourne, Normal idem.
  Tant que ce test n'est pas fait : préparé et testé hors
  ligne, pas « réglé ».

## Rev44 — onglet Buses comme FOrca, taille par tête, affectation couleurs visible (2027-01-01)

Base **rev43 complète** (coût total seulement, animation
Android exacte Appareil, tarifs ailleurs, buses mixtes T1-T4
rev40, convertisseur, Sync, impression directe, séchage,
onglet MultiACE, mise à jour auto), **rien compilé (slicer),
rien publié** : zip de test seulement, compilation après feu
vert de Fabrice. `kCurrentRev = 44`. Demande : « onglet Buses
comme FOrca AGPL, taille par tête, affectation couleurs
visible ».

- **Onglet Buses** : nouvel onglet en haut, juste après
  MultiACE et avant Calibration, titre « Buses — taille par
  tête ». Idée des onglets par buse de **FOrcaSlicer**
  (jiyang1018/FOrcaSlicer, **AGPL-3.0**, crédit dans
  NOTICE-MULTIACE.md), adaptée à SnapMultiACE **sans copier
  de code FOrca**. Page sombre comme Appareil, reconstruite à
  chaque ouverture de l'onglet : jamais de taille ou couleur
  périmée affichée. Imprimante autre que Snapmaker U1 =
  message clair, aucun réglage proposé.
- **Taille par tête** : 4 cartes **T1 / T2 / T3 / T4**, titre
  « T<n> - X mm » et choix **0.2 / 0.4 / 0.6 / 0.8 mm** par
  carte, avant de découper. C'est **la même donnée** que les
  onglets T1-T4 de Préparer (rev40, `nozzle_diameter[4]`) :
  changer une taille dans Buses met Préparer à jour tout de
  suite, changer dans Préparer se voit à la prochaine
  ouverture de Buses. Le découpage reste celui de la rev40 :
  chaque filament découpé à la taille de sa tête, bobines ACE
  comprises ; tailles toutes égales = comportement d'origine.
- **Affectation couleurs visible** : sous la taille de chaque
  carte, « Couleurs sur cette tête : » puis chaque filament
  affecté à cette tête en **pastille vraie couleur** +
  « Filament n · #RRGGBB » (Multi : 2 couleurs par tête avec
  2 ACE ; Head : les 4 couleurs de l'ACE sous sa tête câblée,
  feeders sous les leurs ; Normal : filament 1-4 sous T1-T4).
  Tête sans couleur = « Aucune couleur affectée ». Couleur
  illisible/absente = pastille grise sans code inventé,
  filament quand même affiché. Filament au-delà de T4 dont la
  tête n'est pas enregistrée (projet synchronisé avant la
  rev40) = ligne orange « Filaments sans tête connue :
  … Relance MultiACE Sync avant de découper », jamais affecté
  au hasard.
- **Limites dites plainement** : **taille seulement**, comme
  la rev40 — pas de largeur de ligne ni vitesse par buse, pas
  de paroi extérieure/intérieure sur des têtes différentes
  (fonctions FOrca non reprises ici) ; **une seule hauteur de
  couche** pour tout le projet, limitée par la plus petite
  buse utilisée ; tour de purge mixte expérimentale comme en
  rev40 ; redécouper après un changement de taille. Aucun
  autre réglage touché : ni hauteur de couche, ni profil
  process/filament, ni température, ni réglage imprimante /
  multiACE. L'affectation affichée est celle de la palette
  synchronisée (tête de voie enregistrée à la synchro) ; la
  fenêtre Imprimer garde son attribution parmi toutes les
  bobines, inchangée.
- **Tests** : `test_multiace_nozzles.cpp` étendu rev44
  (normalisation couleur, titres T1-T4, regroupement Multi
  2 ACE 8 couleurs, Head ACE sur T3, inconnu visible, Normal
  uniforme) + `test_nozzles_integration.py` rev44 (onglet
  Buses après MultiACE avant Calibration, rafraîchi à
  l'ouverture, couleurs visibles, crédit FOrca AGPL,
  taille seulement, base gardée) + mise à jour rev44.
  Suite hors ligne et `git apply --check` : voir le rapport
  de préparation rev44.
- **À prouver en vrai, après feu vert de compilation** :
  ouvrir Buses en Multi 2 ACE = 4 cartes T1-T4 avec les
  8 couleurs sous leurs têtes ; changer T3 en 0.6 = Préparer
  T3 passe en 0.6, les autres têtes ne bougent pas ;
  redécouper un projet T1 0.4 / T3 0.6 et imprimer une
  petite pièce surveillée ; retour 4×0.4 = comme avant ;
  Head (Bruno) : couleurs ACE sous la tête câblée.
  Tant que ce test n'est pas fait : préparé et testé hors
  ligne, pas « réglé ».

## Rev45 — taille des buses persistante par tête + coût total affiché (2027-01-01)

Base **rev44 complète** (onglet Buses, coût total seulement,
animation Android exacte Appareil, tarifs ailleurs, buses
mixtes T1-T4 rev40, convertisseur, Sync, impression directe,
séchage, onglet MultiACE, mise à jour auto), **rien compilé
(slicer), rien publié** : zip de test seulement, compilation
après feu vert de Fabrice. `kCurrentRev = 45`. Demandes :
« taille buses revient 0,4 après découpage, persister par
tête », « Faire pareil FOrca AGPL, taille persiste, couleurs
ACE », « Coût total pas affiché, corriger aussi ».

- **Cause taille** : la taille par tête n'était écrite que
  dans le profil imprimante modifié, jamais sauvegardé.
  Tout rechargement de profil (découpage compris) restaurait
  le profil d'origine uniforme 0,4 et le choix était perdu.
- **Persistance comme FOrca** : chez **FOrcaSlicer**
  (jiyang1018/FOrcaSlicer, **AGPL-3.0**) le choix par tête
  est stocké et survit au redémarrage et au changement de
  profil. Même idée adaptée ici, **sans copier de code
  FOrca**, taille seulement : les 4 tailles T1-T4 sont
  mémorisées dans **deux endroits gardés synchronisés** à
  chaque changement (onglet Buses, onglets T1-T4 de
  Préparer, synchro buses depuis l'imprimante) : le
  **projet** (`multiace_nozzle_diameter`, sauvegardé dans
  le 3MF et restauré à la réouverture) et la **config de
  l'application** (`multiace/nozzle_sizes_t1_t4`, survit au
  redémarrage et à un nouveau projet). À chaque lecture
  (Buses, Préparer, config de découpage composée) la taille
  mémorisée **gagne sur le profil rechargé à 0,4** et y est
  réappliquée : après découpage, redémarrage ou nouveau
  projet, T1-T4 affichent et découpent les tailles choisies.
  Uniforme mémorisée comprise (4×0,6 ne revient pas à
  4×0,4). Rien de mémorisé encore = comportement d'origine.
  Le sous-titre de l'onglet Buses le dit : « Tailles
  mémorisées : elles restent après le découpage et au
  redémarrage. » Changer une taille se fait là où elle se
  voit : Buses ou Préparer T1-T4.
- **Couleurs ACE gardées** : rien ne change côté ACE —
  tête de chaque voie enregistrée à la synchro MultiACE,
  chaque bobine ACE découpée à la taille de sa tête,
  couleurs affichées sous leur tête dans Buses (Multi,
  Head, Normal comme en rev44). Taille seulement, comme
  rev40/rev44 : ni largeur/vitesse par buse ni paroi
  extérieure/intérieure séparées, une seule hauteur de
  couche, aucun autre réglage touché.
- **Cause coût total** : la page Imprimer lisait les
  densités des filaments dans `project_config`, où elles
  n'existent pas (couleurs/types/voies y sont, les densités
  vivent dans les profils filament) : liste vide, grammes
  toujours 0, ligne toujours « Coût total : -- € ».
- **Coût total corrigé** : grammes = volumes du découpage
  (pièce + supports + tour de purge, voies ACE comprises)
  × densités **composées** des filaments (config complète,
  une densité par filament) ; si ça ne donne pas de grammes
  (densité absente), secours = poids filament écrit par le
  slicer dans le G-code découpé. Toujours rien d'inventé :
  inconnu = « -- € ». Ligne « **Coût total : Y €** » seule
  dans Model Information comme en rev43, tarifs ailleurs
  (fenêtre Tarifs bobine) inchangés, électricité non
  comprise, attribution/options/lancement inchangés.
- **Tests** : `test_multiace_nozzles.cpp` étendu rev45
  (sérialisation stricte, projet > config > profil, retour
  0,4 après découpage simulé, redémarrage, uniforme 0,6,
  une tête changée + expansion ACE) +
  `test_multiace_cost.cpp` étendu rev45 (grammes volumes ×
  densités voies ACE comprises, densité absente = inconnu,
  poids G-code total/par filament, mm/cm3 ignorés) +
  intégrations rev45 (stores lus/écrits partout, densités
  composées, couleurs ACE gardées) + mise à jour rev45.
  Suite hors ligne : 16 C++ verts, 9 Python verts,
  `git apply --check` OK sur source propre v2.4.3.
- **À prouver en vrai, après feu vert de compilation** :
  Buses T3 = 0,6, découper, revenir dans Buses et Préparer
  = T3 toujours 0,6, autres têtes inchangées, couleurs ACE
  sous leurs têtes ; fermer/rouvrir le slicer et nouveau
  projet = tailles toujours là ; sauvegarder/rouvrir le
  projet = tailles du projet ; retour 4×0,4 = comme avant ;
  découper puis Imprimer = « Coût total : Y € » avec un vrai
  montant (plus « -- € »), tarifs réglés ailleurs.
  Tant que ce test n'est pas fait : préparé et testé hors
  ligne, pas « réglé ».
