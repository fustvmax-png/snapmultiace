# SnapMultiACE — lancement direct sans Preflight

Projet non officiel, base **Snapmaker Orca officiel stable 2.4.3**
(Full Spectrum d'origine gardé), différent de MultiACE U1 Slicer.
Identité **SnapMultiACE** partout depuis la rev20 : titre de
fenêtre, `SnapMultiACE.exe`, dossier d'installation `SnapMultiACE`,
raccourci bureau et menu Démarrer « SnapMultiACE », installateur
`SnapMultiACE_Windows_Installer_…`, portable
`SnapMultiACE-Windows-x64-portable.zip` (dossier `SnapMultiACE`),
config séparée `%APPDATA%\SnapMultiACE` (`SnapMultiACE.conf`),
logo n°2 « S filaments » (application, raccourci, installeur,
splash, À propos). Au premier lancement, les réglages de l'ancienne
identité « MultiACE U1 Snapmaker Test Etape 3 »
(`%APPDATA%\MultiACEU1SnapmakerTest3`) sont **copiés** dans la
nouvelle config (adresse imprimante, profils, options ; ancien
dossier intact, jamais écrasé si SnapMultiACE a déjà sa config).
S'installe à côté de Snapmaker Orca et de MultiACE U1 Slicer, sans
rien désinstaller ni tuer de processus. Première installation rev20
conseillée à la main (nouveau dossier), puis désinstaller
l'ancienne version ; la mise à jour auto depuis rev19 installe par
dessus l'ancien dossier et peut relancer l'ancien exe une fois :
fermer et ouvrir le raccourci SnapMultiACE.

Compilation Windows par workflow manuel sur branche test visible
séparée, **artefact seulement, aucune Release, rien publié**.

## Dans ce build étape 3

- Étapes 1 et 2 incluses : bouton **MultiACE Sync** dans Préparer,
  palette réelle (nombre, couleurs badges et objet, identité de
  voie), attribution de chaque filament parmi **toutes** les voies
  synchronisées (ACE et feeders Head), changement manuel possible,
  options **Nivellement / Dynamic flow / Timelapse** décochées par
  défaut et mémorisées, nom « Snapmaker U1 », jamais Artisan.
  Comptes : Normal 4 ; Multi 1/2/3/4 ACE = 4/8/12/16 ;
  Head 1/2/3/4 ACE = 7/10/13/16 feeders inclus ; tête sur ACE
  déconnecté = aucune voie ; voie vide sans couleur inventée.
- Rev45 (**préparée, rien compilé, rien publié**) : base rev44
  complète, **taille des buses persistante par tête + coût
  total affiché**. La taille choisie par tête T1-T4 (onglet
  Buses ou Préparer) est maintenant **mémorisée** comme chez
  FOrcaSlicer (AGPL-3.0, idée adaptée sans copier son code) :
  dans le projet (sauvegardée dans le 3MF) et dans la config
  de l'application. Elle **reste après le découpage**, après
  un rechargement de profil, au redémarrage et sur un nouveau
  projet — fini le retour à 0,4 (avant, seul le profil
  imprimante modifié non sauvegardé la portait). Uniforme
  mémorisée comprise (4×0,6 reste 4×0,6). Couleurs ACE
  inchangées : chaque bobine ACE reste découpée à la taille
  de sa tête et affichée sous elle dans Buses. **Coût
  total** : les grammes viennent maintenant des densités
  composées des filaments (avant lus là où ils n'existent
  pas, grammes toujours 0, « Coût total : -- € »), secours
  poids du G-code découpé ; tarifs ailleurs inchangés.
  Détail dans README-MULTIACE.md.
- Rev44 (**préparée, rien compilé, rien publié**) : base rev43
  complète, **onglet Buses comme FOrca, taille par tête,
  affectation couleurs visible**. Nouvel onglet **Buses** en
  haut, à côté de MultiACE (idée des onglets par buse de
  FOrcaSlicer, AGPL-3.0, adaptée sans copier son code) :
  4 cartes **T1 T2 T3 T4**, chacune avec sa taille
  (0.2 / 0.4 / 0.6 / 0.8 mm) modifiable avant de découper et,
  dessous, les **couleurs affectées à cette tête** en
  pastilles vraie couleur + numéro de filament (bobines ACE
  comprises, selon la tête enregistrée à la synchro
  MultiACE). Filament sans tête connue = affiché tel quel
  avec « relance MultiACE Sync », jamais deviné. Même donnée
  que les onglets T1-T4 de Préparer (rev40) : changer une
  taille dans Buses met Préparer à jour, et l'onglet se
  reconstruit à chaque ouverture. **Taille seulement** :
  ni largeur/vitesse par buse ni paroi extérieure/intérieure
  séparées comme FOrca, aucun autre réglage touché, une seule
  hauteur de couche. Détail dans README-MULTIACE.md.
- Rev43 (**préparée, rien compilé, rien publié**) : base rev42
  complète, **coût total seulement + animation Android exacte
  dans Appareil, page actuelle gardée**. La page Imprimer
  affiche seulement « **Coût total : Y €** » (ou « Coût total :
  -- € » si grammes inconnus), plus les grammes sur cette
  ligne ; les tarifs restent ailleurs (fenêtre **Tarifs
  bobine**, onglet MultiACE et menu Aide, mêmes valeurs
  mémorisées). Onglet Appareil, même page qu'en rev42 (page
  d'origine à côté, ACE en haut, imprimante dessous) : seule
  l'animation devient celle d'U1 Home Android — image toutes
  les 16 ms, la navette blanche glisse vers la tête active
  (1,45 s), la prend (tête cachée derrière la blanche),
  revient au centre (1,2 s) puis oscille gauche/droite avec
  pauses aux extrémités, étiquette « T<n> matière » sur la
  blanche, tube qui suit la blanche ; seule la bobine qui
  imprime vraiment tourne, dans le bon sens Android (stries
  de gauche à droite, moyeu ACE dans le sens des aiguilles
  d'une montre), bobines Origine/Normal comprises ; pause =
  blanche attachée au centre, immobile, rien ne tourne.
  Détail dans README-MULTIACE.md.
- Rev42 (**préparée, rien compilé, rien publié**) : base rev41
  complète, **tarifs bobine ailleurs + Appareil ACE comme
  Android mêmes images**. La page Imprimer garde seulement la
  ligne « Matière estimée : X g · Coût : Y € » ; Prix bobine /
  Poids bobine se règlent dans la fenêtre **Tarifs bobine**
  (bouton de l'onglet MultiACE et menu **Aide → Tarifs bobine
  (coût d'impression)…**), mêmes valeurs mémorisées qu'en
  rev41, « € par kg » affiché, Annuler sans effet. Onglet
  Appareil : mêmes images qu'U1 Home Android (photo ACE,
  U1 blanche, et `multiace_live_original.jpg` exact pour les
  têtes garées et la navette blanche découpées comme sur le
  téléphone, étiquette « U1 » au repos / « T<n> matière » en
  impression), panneau **ORIGINE** Head comme Android
  (bobines verticales vraies couleurs, pastilles T/matière,
  « EN ACTION » seulement si impression réelle), Normal
  inchangé, page d'origine et séchage inchangés. Détail dans
  README-MULTIACE.md.
- Rev41 (**préparée, rien compilé, rien publié**) : base rev40
  complète (buses T1-T4 comprises), **coût d'impression sur la
  page Imprimer**. Dans la carte Model Information, la ligne
  matière devient « Matière estimée : X g · Coût : Y € », avec
  juste en dessous **Prix bobine** (€) et **Poids bobine** (g,
  bobine pleine, exemple 1000 pour 1 kg), mémorisés d'une fois
  sur l'autre (défaut 20 € / 1000 g). Coût = grammes découpés
  (pièce + supports + tour de purge, estimation du découpage)
  × prix ÷ poids, recalculé en direct quand on change un des
  deux nombres ; grammes inconnus = « -- € », rien d'inventé.
  Un seul prix/poids pour toutes les bobines, électricité non
  comprise. Affichage et réglage local seulement : attribution
  des bobines, options et lancement direct inchangés, aucun
  réglage imprimante/multiACE touché. Détail dans
  README-MULTIACE.md.
- Rev40 (**préparée, rien compilé, rien publié**) : base rev37
  complète, **plusieurs tailles de buses dans le même projet,
  simple, taille seulement**. Onglets buses renommés **T1 T2 T3
  T4** : chaque onglet montre et change **sa** taille
  (0.2 / 0.4 / 0.6 / 0.8) avant le découpage, les trois autres
  têtes ne bougent plus (l'origine synchronisait tout et
  changeait de profil imprimante). Aucun autre réglage touché :
  ni hauteur de couche, ni profil process/filament, ni
  température. Ensuite le slicer gère seul : chaque filament
  est découpé à la taille de sa tête, bobines ACE comprises
  (la tête de chaque voie est enregistrée à la synchro
  MultiACE ; projet synchronisé avant la rev40 = relancer
  MultiACE Sync avant de découper, le slicer le dit au lieu de
  deviner). Si l'imprimante rapporte des tailles différentes,
  elles sont appliquées tête par tête au lieu du refus
  d'origine « choisissez une seule buse ». Tailles toutes
  égales = comportement d'origine inchangé. Détail dans
  README-MULTIACE.md.
- Rev37 (**préparée, rien compilé, rien publié**) : base rev36
  complète, **page MakerWorld supprimée du slicer** (barre
  Snapmaker Cloud / MakerWorld, bouton de récupération, bouton
  vert, téléchargement et connexion intégrés : tout sort,
  l'Accueil redevient la page Snapmaker Cloud d'origine seule).
  **Tout le reste est gardé tel quel**, convertisseur compris :
  un `.3mf` étranger téléchargé ailleurs (par exemple depuis
  MakerWorld dans un navigateur) puis ouvert/glissé à la main
  s'ouvre toujours converti pour la U1 sur Préparer, réglages
  du créateur gardés, aucune synchronisation proposée. Sync,
  impression directe, Appareil/séchage, attente Print Hub +
  imprimante, onglet MultiACE et sa récupération automatique,
  mise à jour auto : inchangés. Détail dans README-MULTIACE.md.
- Rev21 (page MakerWorld **supprimée en rev37**, ci-dessous pour
  l'historique) : base rev20 complète + **page
  MakerWorld dans l'Accueil, sous Snapmaker Cloud** (barre
  Snapmaker Cloud / MakerWorld, même onglet Accueil, page cloud
  d'origine inchangée, indices d'onglets inchangés). Vraie page
  officielle makerworld.com chargée à la première ouverture
  seulement, navigation Retour/Avancer/Recharger/Accueil,
  **aucun compte Bambu forcé**, aucun identifiant demandé ni
  gardé par nous, aucune API non officielle. Un téléchargement
  public .3mf/.stl démarré par la page est intercepté, récupéré
  sans cookies ni en-têtes de compte (TLS vérifié, 200 Mo max),
  enregistré sans écraser dans le dossier de téléchargement,
  puis ouvert automatiquement : 3MF par le convertisseur rev20
  (projet converti U1, résumé, MultiACE Sync), STL en géométrie.
  Si MakerWorld demande une connexion, message clair et arrêt :
  connexion libre sur la vraie page ou fichier glissé à la main,
  aucun contournement. Détail dans README-MULTIACE.md.
- Rev20 (**préparée, non compilée, non publiée**, en attente du
  retour de publication rev19) : **base rev18 complète**
  (convertisseur 3MF MakerWorld/Bambu rev17 + « Envoyer sans
  imprimer » Print Hub ET fichiers imprimante rev18), erreur de
  compilation `u8string` corrigée (`into_u8(from_path(...))`,
  `boost::filesystem::path` n'a pas `u8string()`), et **vraie
  cause du séchage qui fermait le slicer** (rev15/rev16/rev19) :
  POST à corps vide sans `CURLOPT_POSTFIELDS`, libcurl passait
  en upload chunked et appelait le callback de lecture fichier
  de `Http::priv` sur son pointeur par défaut `stdin` casté en
  `form_file*` — crash avant la fin de la requête, `ACE_DRY`
  jamais exécuté. Corps vide explicite `Content-Length: 0`
  comme Android, callback de lecture seulement pour les uploads
  formulaire/PUT, envoi séchage après fermeture du dialogue,
  journal avec statut HTTP. **Et renommage intérieur complet
  SnapMultiACE** (fenêtre, exe, raccourcis, dossier installation,
  installeur/portable, config séparée + migration des anciens
  réglages, logo n°2 S filaments), séchage et convertisseur
  inchangés. Détail dans README-MULTIACE.md.
- Rev18 : **séchage Appareil aligné sur le flux Charger prouvé**
  (crash rev16 après « Démarrer le séchage » : suppression de
  l'envoi sur thread séparé + `CallAfter`, envoi synchrone dans
  le handler du dialogue comme `ACE_LOAD_HEAD`, journal
  d'étapes `multiace-device.log` sans adresse) + **« Envoyer
  sans imprimer » visible Print Hub ET fichiers imprimante**
  (même fichier préparé, même nom, copie racine + copie file
  `multiace_queue/`, les deux `print=false`, rien ne démarre
  tout seul, échec net = deux copies retirées). Détail dans
  README-MULTIACE.md.
- Rev17 : **glisser / ouvrir un 3MF MakerWorld / Bambu = conversion
  automatique pour la Snapmaker U1** (plateau vide ou non, ouvrir,
  récents, double-clic ; import géométrie seule gardé sans
  conversion). Un projet Bambu (X1, P1, A1, A1 mini, H2…) est posé
  sur le plateau U1 avec le profil
  imprimante U1 de l'utilisateur : objets, plateaux (recentrés
  256/180 → 270, multi-plateaux compris), couleurs et peinture,
  réglages du projet compatibles gardés. Réglages incompatibles
  retirés et listés dans un résumé (G-code machine/filament Bambu,
  AMS mapping/purge, script post-traitement, découpage Bambu
  contenu dans le fichier, plateau Bambu adapté) ; bobines ACE via
  la fenêtre MultiACE Sync proposée juste après (annuler garde les
  couleurs du projet). Fichier d'origine jamais modifié :
  conversion en mémoire, projet renommé « nom - U1 », enregistrer
  écrit un nouveau fichier. Fichier déjà U1 ou non Bambu : aucun
  changement. Détail dans README-MULTIACE.md.
- Rev16 : **séchage Appareil réparé (piste à confirmer en vrai)**
  + **« Envoyer sans imprimer » dans la file MultiACE** : le
  fichier préparé (attribution, options, miniature gardées) est
  déposé une seule fois dans `multiace_queue/` et enregistré par
  `POST /multiace/api/queue`, visible dans Print Hub / Queue du
  site MultiACE et sur l'imprimante, lancement plus tard depuis
  Print Hub avec revérification des bobines. Refus de la file =
  fichier retiré et erreur claire ; issue inconnue = rien
  supprimé ni renvoyé. Séchage : un seul dialogue, envoi hors
  thread UI, timers en pause, commande ACE_DRY inchangée.
  Détail dans README-MULTIACE.md.
- Rev15 : **mise à jour automatique sans réinstallation manuelle**
  (fenêtre impression rev14 gardée telle quelle, design plus beau
  reporté). Au démarrage, proposition avec les **nouveautés de la
  Release**, boutons **Mettre à jour / Plus tard** ; bandeau
  « Mise à jour disponible » ensuite, revérification discrète
  toutes les 6 h, menu Aide « Check for Update » redirigé chez
  nous. Source unique : **nos Releases GitHub
  fustvmax-png/snapmultiace**, jamais Orca/Snapmaker officiel
  (les deux vérifications amont sont neutralisées). Mettre à jour
  télécharge l'installateur officiel de la Release, vérifie son
  **SHA256** (SHA256SUMS.txt + digest GitHub si présent), ferme le
  slicer proprement (enregistrement proposé), installe en silence
  **par-dessus le même dossier, réglages gardés**, puis relance.
  Jamais pendant un découpage ni pendant une impression connue en
  cours sur la U1 ; tout échec = message clair, version actuelle
  intacte. Convention Release à garder : tag `vX.Y.Z-revN`,
  installateur `SnapMultiACE-U1-Slicer-revN_Windows_Installer.exe`,
  `SHA256SUMS.txt` le listant, sinon refus par sécurité. La rev15
  est la première avec ce système : elle propose rev16 et
  suivantes ; les rev9-rev14 déjà installées ne se mettront pas à
  jour toutes seules vers la rev15. Détail dans README-MULTIACE.md.
- Rev14 : **affectation par couleur la plus proche, pas par
  position** (photo Fabrice Multi 8, projet Iron Man rouge /
  jaune-orange / turquoise affecté ACE 1-1 noir, 1-2 violet,
  1-3 marron par position). Une identité de voie restée dans le
  projet n'est une présélection que si la ligne décrit encore
  cette bobine ; sinon couleur d'origine du projet = présélection
  automatique même matière d'abord, couleur la plus proche parmi
  toutes les voies (Multi / Head / Normal), couleur exacte
  présente choisie, bobines distinctes d'abord, menus
  modifiables, même bobine deux fois toujours possible (rev13),
  miniature recolorée selon le choix. Même présélection Sync
  Match Mapping et page Imprimer, synchro exacte/Direct Override
  et Reconnecter cohérents. Détail dans README-MULTIACE.md.
- Rev13 : **même bobine pour plusieurs couleurs présentes**
  (retours photos Fabrice, Head 7, Sync 4 couleurs, ACE 1-1 choisi
  deux fois refusé ; « au moment impression aussi »). Autorisé dans
  Sync Match Mapping **et** sur la page Imprimer, miniature
  recolorée (les deux zones prennent la couleur de la bobine),
  impression directe et Envoyer sans imprimer : les filaments qui
  partagent une bobine sont regroupés sur le premier d'entre eux
  avant le code de l'imprimante (aucun échange entre les deux
  couleurs, bobine chargée une fois), en Normal les références
  d'outil de la copie préparée pointent sur la tête feeder choisie.
  Plus de couleurs présentes que de voies = plus un blocage.
  Détail dans README-MULTIACE.md.
- Rev12 : **Reconnecter** dans le bloc **Select Printer** de la
  page impression (capture Fabrice, Head 7 voies) : état clair
  « ● Connectée · Mode Head · 7 voies » / « ○ Déconnectée », bouton
  **Reconnecter** discret si connectée, orange bien visible si
  déconnectée. Il relit l'adresse configurée (réseau local ou
  Tailscale), reteste multiACE/imprimante en lecture seule,
  resynchronise mode et voies dans les menus bobines (choix gardés
  par identité de voie), aucun réglage touché, message clair si
  échec. Fenêtre ouverte même si la U1 est injoignable au départ
  (dernier état connu, envoi désactivé jusqu'à reconnexion).
  Image U1 de l'application Android (`u1_printer.png`) dans Select
  Printer à la place de l'icône dessinée, **sans cadre**.
  Détail dans README-MULTIACE.md.
- Rev11 : bouton **Envoyer sans imprimer** sur la page impression,
  à côté d'Imprimer : même attribution de bobines et mêmes options
  gardées dans le fichier préparé, envoi Moonraker `print=false`,
  fichier **en attente sur la U1, aucun démarrage** (lancement plus
  tard depuis son écran ou Fluidd), accepté pendant une impression
  sans toucher à son état, barre de progression puis message clair
  et fermeture automatique. Impression directe rev9/rev10 inchangée.
  Détail dans README-MULTIACE.md.
- Rev10 : onglet Appareil comme l'application Android (capture
  Fabrice) : ACE en photo côte à côte en haut, imprimante U1 en
  dessin centrée dessous entre les deux ACE, sans cadres, fond
  sombre, vraies couleurs, « En action », chemins filaments,
  badges/pastilles T, bouton Sécher séparé par ACE (arrêt par ACE,
  confirmation). Caméra/contrôles d'origine gardés à gauche.
  Détail dans README-MULTIACE.md.
- Rev9 : au lancement, plus de message bloquant « ne ferme pas le
  slicer » : la page impression reste ouverte avec barre de
  progression et étape en cours (lecture bobines, préparation,
  envoi en pourcentage réel, démarrage), boutons désactivés,
  annulation seulement avant l'envoi, succès = fenêtre fermée
  automatiquement, échec = message clair sur la page ouverte avec
  secours Preflight en bouton. Détail dans README-MULTIACE.md.
- Rev8 : fenêtres Sync et Impression d'un seul bloc entièrement
  visible sur portable (plan compact écran/DPI/couleurs, défilement
  seulement en secours petit écran / beaucoup de couleurs) ;
  panneau ACE natif à droite de l'onglet Appareil (page d'origine
  Flutter intacte à gauche : ses 4 têtes restent visibles, aucun
  bricolage du JS compilé), bobines suivant l'installation, seule
  la bobine qui imprime tourne, clic = modifier/charger/décharger/
  sécher via les contrôles multiACE d'origine. Détail et limite
  Appareil dans README-MULTIACE.md.
- Rev7 : Sync sans projet = synchro directe de toutes les bobines
  dans Préparer (sans fenêtre) ; avec projet = fenêtre attribution.
  Fenêtres Sync et Impression toujours entières dans l'écran utile
  portable/DPI (boutons toujours visibles, milieu défilant, cartes
  adaptées, options en rangée), textes plus gros, Actualiser relit
  imprimante + projet, recoloration miniature complète chaque zone
  (ombres/reflets/blanc/beige/couleurs proches, fond/plateau intacts).
- Rev4 : la fenêtre d'origine **Sync Filament Information** est
  remplacée pour la U1 par notre fenêtre Sync (Match Mapping /
  Direct Override, Original/Mapped Model, plaques, Sync Now) :
  Source = couleurs présentes sur la plaque, Printer = toutes les
  bobines présentes ACE/feeders. Le bouton MultiACE Sync ouvre la
  même fenêtre. Autres imprimantes inchangées.
- **Imprimer lance directement, sans confirmation Preflight.**
  Il n'existe aucun endpoint multiACE/Moonraker d'origine qui prépare
  un fichier avec nos choix (l'inbox ouvre le Preflight web, la file
  n'enregistre qu'un fichier déjà préparé, les endpoints directs
  Snorca exigent son patch SSH Companion, écarté ici). Le slicer fait
  donc exactement ce que fait le chemin prouvé MultiACE U1 Pro :
  l'aide embarquée (`resources/multiace/multiace_direct_prepare.py`,
  interpréteur CPython 3.12 embarqué épinglé et vérifié par empreinte
  dans le workflow, aucun Python à installer, aucun plugin) lit
  l'état et le livedata, récupère le code Preflight de l'imprimante
  en lecture seule (`GET /multiace/api/preflight/pysrc`), le vérifie
  statiquement (taille, fonctions et paramètres attendus) avant de
  l'exécuter localement avec l'attribution choisie
  (`remap_override` en Multi, `head_assignment` en Head, feeders
  inclus), ajoute les options, vérifie le fichier préparé (marque
  multiACE, bobines utilisées présentes), revérifie que les bobines
  n'ont pas changé, envoie les préférences de lancement, puis envoie
  à Moonraker avec `print=true` et vérifie `print_started`.
  Les commandes de chargement/déchargement/échange ACE dans le
  fichier sont celles du code de l'imprimante, comme son Preflight
  web : échanges automatiques, suivant la version multiACE installée.
- Miniature écran d'origine : en-tête « Snapmaker Orca » reconnu,
  miniatures 48x48/300x300 et M73 par défaut en 2.4.3 ; gros fichiers
  envoyés en `.ufp` avec `/Metadata/thumbnail.png` (correctif
  build 35/39 repris), petit fichier en clair.
- Garde-fous : U1 occupée ou échange en cours = refus ; bobine vide
  ou absente choisie = refus avant envoi ; bobines changées pendant
  la préparation = rien lancé ; options refusées = rien lancé ;
  double clic sans double envoi ; échec avant envoi = confirmation
  Preflight de l'étape 2 proposée en secours ; envoi au résultat
  inconnu = jamais renvoyé à l'aveugle, vérifier l'écran de la U1.
- Sans ACE (Normal) : identité = fichier envoyé tel que découpé ;
  rev13, même feeder pour plusieurs couleurs (ou tête choisie
  différente) = copie préparée avec références d'outil réécrites
  sur la tête choisie, original jamais modifié, refus avant envoi
  si référence d'outil non reconnue.
- Export fichier inchangé. Aucun réglage multiACE/firmware/écran
  d'origine touché, hors options de lancement cochées par
  l'utilisateur. Adresses LAN et Tailscale seulement, aucune
  redirection suivie, délais et tailles bornés.

## Limites dites plainement

- La préparation exécute localement le code Python fourni par
  l'imprimante de l'utilisateur sur son réseau local, comme le fait
  déjà MultiACE U1 Pro. Vérifications statiques avant exécution,
  mais ce code vient de la U1 : ne lancer que vers sa propre
  imprimante de confiance, adresse saisie par l'utilisateur.
- Marques de restauration multiACE 1.99+ non écrites dans ce test
  (l'impression est la même, la restauration de l'export d'origine
  depuis le fichier préparé n'est pas promise).
- Rev9 : fenêtre non gelée pendant préparation/envoi (barre de
  progression sur la page, annulation avant envoi seulement) ;
  fermer le slicer pendant l'envoi reste à éviter, le résultat
  deviendrait inconnu.
- Non vérifié avant le test réel : compilation Windows, signatures
  wx/Http relues en texte, dialogue, envoi réel, miniature écran,
  options appliquées, projet Full Spectrum avec voies synchronisées.

## Test demandé (petite pièce multicolore surveillée)

1. Installer à côté, ouvrir « SnapMultiACE » (vérifier titre,
   raccourci, logo S filaments, réglages repris : adresse U1,
   profils).
2. MultiACE Sync : Préparer = 8 vraies couleurs chez Fabrice (Multi
   2 ACE), badges et objet, capture.
3. Petite pièce 2 couleurs ou plus, découper, Imprimer la plaque :
   vérifier l'attribution parmi les 8, changer une couleur à la
   main, cocher une option, cliquer **Imprimer**.
4. L'impression doit partir **sans ouvrir le Preflight** : surveiller
   chargement initial, échanges ACE visibles, miniature sur l'écran
   d'origine, nom « Snapmaker U1 », option choisie bien appliquée.
5. Dire ce qui diffère, avec capture touche/fenêtre/écran. En cas de
   refus avant envoi, dire si le secours confirmation a été proposé.

Rien n'est « réglé » avant ce test réel, puis Head 7 et Normal 4.
Non officiel, non affilié à Snapmaker. AGPL-3.0, crédits dans
`NOTICE-MULTIACE.md`. Aucune donnée personnelle dans ce paquet.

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
