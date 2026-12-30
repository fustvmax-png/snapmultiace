<p align="center">
  <img src="images/hero.png" alt="SnapMultiACE U1 Slicer rev9" width="100%">
</p>

<h1 align="center">SnapMultiACE U1 Slicer — rev9</h1>

<p align="center">
  <b>Toutes vos bobines ACE dans Préparer, impression directe sans Preflight.</b><br>
  <b>All your ACE spools in Prepare, direct printing with no Preflight step.</b>
</p>

<p align="center">
  🇫🇷 <a href="#-français">Français</a> &nbsp;•&nbsp; 🇬🇧 <a href="#-english">English</a>
</p>

<p align="center">
  <img alt="Windows" src="https://img.shields.io/badge/Windows-x64-0078D4">
  <img alt="Base" src="https://img.shields.io/badge/Base-Snapmaker%20Orca%202.4.3-10B981">
  <img alt="Licence" src="https://img.shields.io/badge/Licence-AGPL--3.0-blue">
  <img alt="Unofficial" src="https://img.shields.io/badge/Projet-non%20officiel-orange">
</p>

---

## 🇫🇷 Français

### C'est quoi ?

**SnapMultiACE U1 Slicer** est un trancheur complet pour la **Snapmaker U1**
avec **MultiACE**, construit sur la base **Snapmaker Orca 2.4.3** (Full Spectrum
d'origine gardé tel quel). MultiACE est intégré **dans le logiciel**, sans plugin :
les vraies couleurs de vos bobines ACE arrivent dans **Préparer**, et
**Imprimer** lance directement, sans l'étape de confirmation Preflight.

> ⚠️ **Projet indépendant et non officiel**, non affilié à Snapmaker, Anycubic
> ou OrcaSlicer. Les noms cités le sont pour la compatibilité et les crédits.

### ✨ Fonctions (rev9)

| Installation | Filaments dans Préparer |
|---|---|
| **Normal** (sans ACE) | **4** têtes d'origine |
| **Multi** — 1 / 2 / 3 / 4 ACE | **4 / 8 / 12 / 16** |
| **Head** — 1 / 2 / 3 / 4 ACE | **7 / 10 / 13 / 16** (chargeurs d'origine inclus) |

- 🎨 **Synchro exacte** : Préparer reçoit **exactement les bobines présentes**
  selon votre installation — rien en plus, rien en moins. Sans projet, synchro
  directe de toutes les bobines ; avec projet, fenêtre d'attribution des
  couleurs présentes sur le plateau.
- 🖼️ **Miniature avant et après découpage, plateau par plateau** : le modèle
  du plateau choisi s'affiche avant même de découper, et se **recolore en
  direct** quand vous changez une bobine. Après découpage, la miniature réelle
  du G-code reste prioritaire.
- 🪟 **Fenêtres entières, sans défilement** dans le cas courant (8 couleurs
  sur portable 1366×768, toutes échelles) : Sync et Impression tiennent d'un
  seul bloc, boutons toujours visibles.
- 🚀 **Impression directe sans Preflight** : découper → **Imprimer la plaque**
  → choisissez la bobine de chaque couleur de l'objet parmi **toutes** vos
  bobines → options **Nivellement / Dynamic flow / Timelapse** → **Imprimer**.
  Une **barre de progression** suit la préparation et l'envoi (pourcentage
  réel), puis la fenêtre se ferme toute seule quand l'impression démarre.
  Annulation possible avant l'envoi ; en cas d'échec, message clair sur la
  page et secours « confirmation Preflight » proposé.
- 🔄 **Échanges ACE automatiques** pendant l'impression, comme l'origine.
- 🗂️ **Onglet MultiACE** : la vraie page MultiACE de votre imprimante, telle
  quelle, dans le trancheur.
- 📺 **Onglet Appareil** : page d'origine intacte (caméra, contrôles) avec un
  **panneau ACE** à côté — bobines aux vraies couleurs selon votre
  installation, cadre vert = bobine chargée, seule la bobine qui imprime
  vraiment tourne ; clic sur une bobine pour couleur/matière/poids, charger,
  décharger, sécher.
- 🌈 **Full Spectrum d'origine Snapmaker** gardé tel quel.
- 🏠 Installation **séparée** : ne remplace ni Snapmaker Orca ni sa
  configuration. Aucun réglage firmware ou multiACE n'est touché, hors les
  options de lancement que vous cochez.

<p align="center">
  <img src="images/preview-sync.png" alt="Aperçu illustré de la fenêtre MultiACE Sync" width="49%">
  <img src="images/preview-print.png" alt="Aperçu illustré de la page Imprimer" width="49%">
</p>
<p align="center">
  <img src="images/preview-device.png" alt="Aperçu illustré de l'onglet Appareil avec panneau ACE" width="70%">
</p>

> Les visuels ci-dessus sont des **aperçus illustrés** du fonctionnement,
> pas des captures d'écran.

### 📥 Téléchargement et installation (Windows)

Dans la **Release** de ce dépôt :

| Fichier | Pour qui |
|---|---|
| `SnapMultiACE-U1-Slicer-rev9_Windows_Installer.exe` | Installation classique (recommandé) |
| `SnapMultiACE-U1-Slicer-rev9_Windows-x64-portable.zip` | Version portable, sans installation |
| `SnapMultiACE-rev9-source.zip` | Code source (patch + overlay + tests) |
| `SHA256SUMS.txt` | Empreintes de vérification |

1. Téléchargez l'installeur et lancez-le. Il s'installe **à côté** de
   Snapmaker Orca, sans le remplacer.
2. **SmartScreen** : le programme n'étant pas signé, Windows peut afficher
   « Windows a protégé votre ordinateur ». Cliquez sur **Informations
   complémentaires** puis **Exécuter quand même** — seulement si vous avez
   téléchargé le fichier depuis cette Release. Vérifiez au besoin
   l'empreinte SHA256 avec `SHA256SUMS.txt`.
3. Au premier lancement, choisissez le profil **Snapmaker U1** et saisissez
   l'adresse de **votre** imprimante (réseau local ou Tailscale). Aucune
   adresse n'est intégrée au programme : chacun configure sa propre machine.

### ✅ Prérequis

- Une **Snapmaker U1** sous firmware **paxx12**, avec **multiACE** installé
  sur l'imprimante (pour les modes Multi/Head ; le mode Normal 4 têtes
  fonctionne sans ACE).
- **Windows x64**. Aucune version Mac pour le moment : elle n'a pas été
  testée sur un vrai Mac, donc elle n'est pas proposée.
- Première impression : petite pièce, surveillée, comme toujours avec un
  nouveau trancheur.

### 🔒 Vie privée

Aucune donnée personnelle dans ce programme : ni adresse IP, ni identifiant,
ni clé. L'adresse de l'imprimante que vous saisissez reste sur votre PC et
n'est utilisée que pour parler à votre U1 sur votre réseau (local ou
Tailscale). Aucun compte, aucun envoi vers un service tiers.

### 🙏 Crédits

- **Snapmaker** — Snapmaker Orca (base 2.4.3, Full Spectrum) et la U1.
- **OrcaSlicer** (et Bambu Studio / PrusaSlicer / Slic3r avant lui).
- **decay71** — multiACE côté imprimante.
- **paxx12** — firmware de la U1.
- Logique Preflight d'origine : **Dragg30000** (MultiACE Bridge, GPL-3.0),
  pour l'historique du projet MultiACE U1.
 - **Bruno** (@Brunofly51) — merci pour les tests du slicer et sa participation.

### 📄 Licence

**AGPL-3.0** — voir [`LICENSE`](LICENSE) et [`NOTICE.md`](NOTICE.md).
Le code source de cette version est dans `SnapMultiACE-rev9-source.zip`
(patch sur Snapmaker Orca 2.4.3 + fichiers overlay + tests) et dans ce dépôt.

---

## 🇬🇧 English

### What is it?

**SnapMultiACE U1 Slicer** is a complete slicer for the **Snapmaker U1**
with **MultiACE**, built on **Snapmaker Orca 2.4.3** (the original Full
Spectrum is kept as is). MultiACE is built **into the program**, with no
plugin: the real colours of your ACE spools land in **Prepare**, and
**Print** starts directly, with no Preflight confirmation step.

> ⚠️ **Independent, unofficial project**, not affiliated with Snapmaker,
> Anycubic or OrcaSlicer. Names are mentioned for compatibility and credits
> only.

### ✨ Features (rev9)

| Setup | Filaments in Prepare |
|---|---|
| **Normal** (no ACE) | **4** stock toolheads |
| **Multi** — 1 / 2 / 3 / 4 ACE | **4 / 8 / 12 / 16** |
| **Head** — 1 / 2 / 3 / 4 ACE | **7 / 10 / 13 / 16** (stock feeders included) |

- 🎨 **Exact sync**: Prepare receives **exactly the spools present** for your
  setup — nothing extra, nothing missing. With no project open, all spools
  sync directly; with a project, an assignment window covers the colours
  present on the plate.
- 🖼️ **Thumbnail before and after slicing, plate by plate**: the selected
  plate's model is shown even before slicing, and it **recolours live** when
  you change a spool. After slicing, the real G-code thumbnail takes over.
- 🪟 **Whole windows, no scrolling** in the common case (8 colours on a
  1366×768 laptop at any scaling): Sync and Print fit in a single block,
  with buttons always visible.
- 🚀 **Direct printing, no Preflight**: slice → **Print plate** → pick the
  spool for each colour on the object from **all** your spools → **Bed
  levelling / Dynamic flow / Timelapse** options → **Print**. A **progress
  bar** follows preparation and upload (real percentage), then the window
  closes by itself once printing starts. Cancel is available before the
  upload; on failure you get a clear message on the page and a Preflight
  confirmation fallback.
- 🔄 **Automatic ACE swaps** during printing, as in the original system.
- 🗂️ **MultiACE tab**: your printer's real MultiACE page, as is, inside the
  slicer.
- 📺 **Device tab**: the original page untouched (camera, controls) with an
  **ACE panel** beside it — spools in their real colours for your setup,
  green frame = loaded spool, only the spool actually printing spins; click
  a spool for colour/material/weight, load, unload and drying.
- 🌈 **Original Snapmaker Full Spectrum** kept as is.
- 🏠 **Separate install**: it replaces neither Snapmaker Orca nor its
  configuration. No firmware or multiACE setting is touched, apart from the
  launch options you tick yourself.

<p align="center">
  <img src="images/preview-sync.png" alt="Illustrated preview of the MultiACE Sync window" width="49%">
  <img src="images/preview-print.png" alt="Illustrated preview of the Print page" width="49%">
</p>
<p align="center">
  <img src="images/preview-device.png" alt="Illustrated preview of the Device tab with the ACE panel" width="70%">
</p>

> The visuals above are **illustrated previews** of how it works,
> not screenshots.

### 📥 Download and install (Windows)

From this repository's **Release**:

| File | Who it is for |
|---|---|
| `SnapMultiACE-U1-Slicer-rev9_Windows_Installer.exe` | Standard install (recommended) |
| `SnapMultiACE-U1-Slicer-rev9_Windows-x64-portable.zip` | Portable build, no install |
| `SnapMultiACE-rev9-source.zip` | Source code (patch + overlay + tests) |
| `SHA256SUMS.txt` | Verification hashes |

1. Download the installer and run it. It installs **alongside** Snapmaker
   Orca, without replacing it.
2. **SmartScreen**: the program is unsigned, so Windows may show "Windows
   protected your PC". Click **More info**, then **Run anyway** — only if you
   downloaded the file from this Release. You can verify the SHA256 hash
   against `SHA256SUMS.txt`.
3. On first launch, pick the **Snapmaker U1** profile and enter **your**
   printer's address (local network or Tailscale). No address is built into
   the program: everyone configures their own machine.

### ✅ Requirements

- A **Snapmaker U1** running the **paxx12** firmware, with **multiACE**
  installed on the printer (for Multi/Head modes; Normal 4-toolhead mode
  works without an ACE).
- **Windows x64**. No Mac build for now: it has not been tested on a real
  Mac, so it is not offered.
- First print: a small part, supervised, as always with a new slicer.

### 🔒 Privacy

No personal data in this program: no IP address, no account, no key. The
printer address you enter stays on your PC and is only used to talk to your
U1 on your own network (local or Tailscale). No account, nothing sent to a
third-party service.

### 🙏 Credits

- **Snapmaker** — Snapmaker Orca (2.4.3 base, Full Spectrum) and the U1.
- **OrcaSlicer** (and Bambu Studio / PrusaSlicer / Slic3r before it).
- **decay71** — multiACE on the printer side.
- **paxx12** — U1 firmware.
- Original Preflight logic: **Dragg30000** (MultiACE Bridge, GPL-3.0), from
  the MultiACE U1 project history.
 - **Bruno** (@Brunofly51) — thanks for testing the slicer and for his contributions. 

### 📄 Licence

**AGPL-3.0** — see [`LICENSE`](LICENSE) and [`NOTICE.md`](NOTICE.md).
The source code for this version is in `SnapMultiACE-rev9-source.zip`
(patch against Snapmaker Orca 2.4.3 + overlay files + tests) and in this
repository.
