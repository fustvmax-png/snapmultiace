<h1 align="center">SnapMultiACE U1 Slicer — rev37</h1>

<p align="center">
  <b>Ouvrez n'importe quel 3MF : il est converti automatiquement pour votre Snapmaker U1 MultiACE.</b><br>
  <b>Open any 3MF: it is converted automatically for your Snapmaker U1 MultiACE.</b>
</p>

<p align="center">
  🇫🇷 <a href="#-français">Français</a> &nbsp;•&nbsp; 🇬🇧 <a href="#-english">English</a> &nbsp;•&nbsp; ⬇️ <a href="https://github.com/fustvmax-png/snapmultiace/releases/latest">Télécharger / Download</a>
</p>

<p align="center">
  <img alt="Windows" src="https://img.shields.io/badge/Windows-x64-0078D4">
  <img alt="Version" src="https://img.shields.io/badge/Version-v1.2.0--rev37-10B981">
  <img alt="Base" src="https://img.shields.io/badge/Base-Snapmaker%20Orca%202.4.3-10B981">
  <img alt="Licence" src="https://img.shields.io/badge/Licence-AGPL--3.0-blue">
  <img alt="Unofficial" src="https://img.shields.io/badge/Projet-non%20officiel-orange">
</p>

---

## 🇫🇷 Français

### 🔄 Le convertisseur automatique, d'abord

**C'est la fonction vedette de SnapMultiACE.** Ouvrez ou glissez-déposez un fichier `.3mf` venu d'ailleurs — Bambu Studio, PrusaSlicer, OrcaSlicer, ou un modèle téléchargé depuis MakerWorld **dans votre navigateur** — et SnapMultiACE le **convertit automatiquement pour la Snapmaker U1** :

- le projet s'ouvre directement sur **Préparer**, prêt à découper ;
- les **filaments, les couleurs et les réglages du créateur sont gardés tels quels** ;
- aucune synchronisation n'est imposée : vous attribuez ensuite vos bobines ACE quand vous le souhaitez, avec **MultiACE Sync**.


### C'est quoi ?

**SnapMultiACE U1 Slicer** est un trancheur complet pour la **Snapmaker U1** avec **MultiACE**, construit sur la base **Snapmaker Orca 2.4.3** (Full Spectrum d'origine gardé tel quel). MultiACE est intégré **dans le logiciel**, sans plugin : les vraies couleurs de vos bobines ACE arrivent dans **Préparer**, et **Imprimer** lance directement, sans l'étape de confirmation Preflight.

> ⚠️ **Projet indépendant et non officiel**, non affilié à Snapmaker, Anycubic ou OrcaSlicer. Les noms cités le sont pour la compatibilité et les crédits. Utilisez-le à vos risques.

### ✨ Fonctions (rev37)

| Installation | Filaments dans Préparer |
|---|---|
| **Normal** (sans ACE) | **4** têtes d'origine |
| **Multi** — 1 / 2 / 3 / 4 ACE | **4 / 8 / 12 / 16** |
| **Head** — 1 / 2 / 3 / 4 ACE | **7 / 10 / 13 / 16** (chargeurs d'origine inclus) |

- 🔄 **Convertisseur automatique tout 3MF étranger → U1** (voir ci-dessus).
- 🎨 **MultiACE Sync** : Préparer reçoit **exactement les bobines présentes** selon votre installation — rien en plus, rien en moins. Sans projet, synchro directe de toutes les bobines ; avec projet, fenêtre d'attribution des couleurs présentes sur le plateau.
- 🚀 **Impression directe sans Preflight** : découper → **Imprimer la plaque** → choisissez la bobine de chaque couleur parmi **toutes** vos bobines → options **Nivellement / Dynamic flow / Timelapse** → **Imprimer**. Une barre de progression suit la préparation et l'envoi, puis la fenêtre se ferme quand l'impression démarre. L'envoi **sans imprimer** dépose aussi le fichier dans la file MultiACE (Print Hub).
- 🖥️ **Onglet Appareil** : vos ACE et l'imprimante en un coup d'œil, bobine active qui tourne pendant l'impression, clic sur une bobine pour modifier couleur/matière/poids, **Charger** / **Décharger**.
- ♨️ **Séchage par ACE** : expliqué juste en dessous.
- 🔁 **Mise à jour automatique** : le slicer vérifie la dernière release GitHub, télécharge l'installeur, contrôle son empreinte SHA-256, puis s'installe par-dessus en gardant vos réglages.
- 🪟 **Fenêtres entières, sans défilement** dans le cas courant, boutons toujours visibles.

### ♨️ Le séchage, expliqué simplement

Le séchage chasse l'humidité du filament directement dans l'ACE, sans sortir les bobines. Dans SnapMultiACE, il se pilote **séparément pour chaque ACE**, depuis l'**onglet Appareil** :

1. Ouvrez l'**onglet Appareil** : sous chaque ACE, une rangée affiche l'état du séchage — *en cours* (avec la température actuelle, la cible et le temps restant), *arrêté* ou *inconnu*. Rien n'est inventé : si l'état n'est pas connu, c'est écrit.
2. Cliquez sur **Sécher** pour l'ACE voulu.
3. Choisissez la **température : 45, 50 ou 55 °C**, puis la **durée : 2, 4 ou 6 heures** (par exemple 50 °C pendant 4 h pour un PLA humide — suivez toujours les recommandations du fabricant de votre filament).
4. **Confirmez** explicitement : le séchage démarre sur cet ACE seulement. Un avertissement s'affiche si une impression est en cours.
5. Pour arrêter avant la fin, cliquez sur **Arrêter** dans la rangée du même ACE.

Ce sont les commandes de séchage d'origine de MultiACE qui sont utilisées ; aucun réglage interne de l'imprimante n'est modifié.

### 📥 Téléchargement et installation (Windows)

1. Téléchargez l'installeur de la [**dernière release (v1.2.0-rev37)**](https://github.com/fustvmax-png/snapmultiace/releases/tag/v1.2.0-rev37) : [`SnapMultiACE-U1-Slicer-rev37_Windows_Installer.exe`](https://github.com/fustvmax-png/snapmultiace/releases/latest/download/SnapMultiACE-U1-Slicer-rev37_Windows_Installer.exe), puis lancez-le. Il s'installe **à côté** de Snapmaker Orca, sans le remplacer.
2. Version sans installation : [`SnapMultiACE-U1-Slicer-rev37_Windows-x64-portable.zip`](https://github.com/fustvmax-png/snapmultiace/releases/latest/download/SnapMultiACE-U1-Slicer-rev37_Windows-x64-portable.zip) — décompressez et lancez `SnapMultiACE.exe`.
3. Vérifiez l'intégrité avec [`SHA256SUMS.txt`](https://github.com/fustvmax-png/snapmultiace/releases/latest/download/SHA256SUMS.txt) si vous le souhaitez. L'installeur n'étant pas signé, Windows SmartScreen peut demander une confirmation (*Informations complémentaires → Exécuter quand même*).

### 🍎 Version Mac (test, non testée)  **[Télécharger la version Mac rev37 (DMG arm64 / x86_64)](https://github.com/fustvmax-png/snapmultiace/releases/tag/v1.2.0-rev37-mac)** — version de **test, NON testée sur un vrai Mac** : je n'ai pas de Mac disponible pour la tester. Elle a été compilée et empaquetée en DMG sur les runners macOS de GitHub Actions, mais personne ne l'a encore ouverte sur un Mac réel. **Merci de me faire un retour de test** (modèle de Mac, version de macOS, Apple Silicon ou Intel, ouverture de l'app, avec ou sans ACE) — en issue GitHub ou en commentaire de la release. App non signée et non notarisée : ouvrez le DMG, glissez l'app dans Applications, puis clic droit sur l'app → Ouvrir.  ### ✅ Prérequis

- Windows x64.
- Une **Snapmaker U1** avec **MultiACE** installé côté imprimante, joignable sur votre réseau local.
- Vos profils Snapmaker Orca habituels sont repris ; rien d'autre à installer, aucun plugin.

### 🔒 Vie privée

Tout se passe **en local** entre le slicer et votre imprimante : aucun compte SnapMultiACE, aucun envoi vers un service tiers. La seule connexion sortante est la vérification de mise à jour sur GitHub (et l'Accueil Snapmaker Cloud d'origine, comme dans Snapmaker Orca).

### 🙏 Crédits

- **Snapmaker** — Snapmaker Orca (base 2.4.3, Full Spectrum) et la U1.
- **OrcaSlicer** (et Bambu Studio / PrusaSlicer / Slic3r avant lui).
- **decay71** — multiACE côté imprimante.
- **paxx12** — firmware de la U1.
- Logique Preflight d'origine : **Dragg30000** (MultiACE Bridge, GPL-3.0), pour l'historique du projet MultiACE U1.
- **Bruno** (@Brunofly51) — **merci Bruno** pour les tests du slicer et sa participation ! 🙏

### 📄 Licence

**AGPL-3.0** — voir [`LICENSE`](LICENSE) et [`NOTICE.md`](NOTICE.md). Le code source de cette version est dans `SnapMultiACE-rev37-source.zip` (patch sur Snapmaker Orca 2.4.3 + fichiers overlay + tests), joint à la [release rev37](https://github.com/fustvmax-png/snapmultiace/releases/tag/v1.2.0-rev37), et dans ce dépôt.

---

## 🇬🇧 English

### 🔄 The automatic converter, first

**This is SnapMultiACE's headline feature.** Open or drag-and-drop a `.3mf` file from anywhere — Bambu Studio, PrusaSlicer, OrcaSlicer, or a model downloaded from MakerWorld **in your browser** — and SnapMultiACE **converts it automatically for the Snapmaker U1**:

- the project opens straight on **Prepare**, ready to slice;
- the **creator's filaments, colours and settings are kept as they are**;
- no synchronisation is forced on you: assign your ACE spools afterwards, whenever you like, with **MultiACE Sync**.


### What is it?

**SnapMultiACE U1 Slicer** is a complete slicer for the **Snapmaker U1** with **MultiACE**, built on **Snapmaker Orca 2.4.3** (original Full Spectrum kept as is). MultiACE is integrated **inside the software**, with no plugin: the real colours of your ACE spools arrive in **Prepare**, and **Print** starts directly, with no Preflight confirmation step.

> ⚠️ **Independent, unofficial project**, not affiliated with Snapmaker, Anycubic or OrcaSlicer. Names are mentioned for compatibility and credits only. Use at your own risk.

### ✨ Features (rev37)

| Setup | Filaments in Prepare |
|---|---|
| **Normal** (no ACE) | **4** original toolheads |
| **Multi** — 1 / 2 / 3 / 4 ACE | **4 / 8 / 12 / 16** |
| **Head** — 1 / 2 / 3 / 4 ACE | **7 / 10 / 13 / 16** (original feeders included) |

- 🔄 **Automatic converter: any foreign 3MF → U1** (see above).
- 🎨 **MultiACE Sync**: Prepare receives **exactly the spools present** in your setup — nothing more, nothing less. With no project, all spools sync directly; with a project, an assignment window maps the colours on the plate.
- 🚀 **Direct printing, no Preflight**: slice → **Print plate** → pick the spool for each colour from **all** your spools → **Levelling / Dynamic flow / Timelapse** options → **Print**. A progress bar follows preparation and upload, then the window closes when printing starts. **Send without printing** also drops the file into the MultiACE queue (Print Hub).
- 🖥️ **Device tab**: your ACE units and printer at a glance, the active spool spinning while printing, click a spool to edit colour/material/weight, **Load** / **Unload**.
- ♨️ **Per-ACE drying**: explained right below.
- 🔁 **Automatic updates**: the slicer checks the latest GitHub release, downloads the installer, verifies its SHA-256 fingerprint, then installs over the top keeping your settings.
- 🪟 **Full windows, no scrolling** in the common case, buttons always visible.

### ♨️ Drying, explained simply

Drying drives moisture out of the filament right inside the ACE, without removing the spools. In SnapMultiACE it is controlled **separately for each ACE**, from the **Device tab**:

1. Open the **Device tab**: under each ACE, a row shows the drying state — *running* (with current temperature, target and time left), *stopped* or *unknown*. Nothing is made up: if the state is not known, it says so.
2. Click **Dry** for the ACE you want.
3. Choose the **temperature: 45, 50 or 55 °C**, then the **duration: 2, 4 or 6 hours** (for example 50 °C for 4 h for damp PLA — always follow your filament maker's recommendations).
4. **Confirm** explicitly: drying starts on that ACE only. A warning is shown if a print is in progress.
5. To stop early, click **Stop** in the same ACE's row.

These are MultiACE's original drying commands; no internal printer setting is modified.

### 📥 Download and install (Windows)

1. Download the installer from the [**latest release (v1.2.0-rev37)**](https://github.com/fustvmax-png/snapmultiace/releases/tag/v1.2.0-rev37): [`SnapMultiACE-U1-Slicer-rev37_Windows_Installer.exe`](https://github.com/fustvmax-png/snapmultiace/releases/latest/download/SnapMultiACE-U1-Slicer-rev37_Windows_Installer.exe), then run it. It installs **alongside** Snapmaker Orca, without replacing it.
2. No-install version: [`SnapMultiACE-U1-Slicer-rev37_Windows-x64-portable.zip`](https://github.com/fustvmax-png/snapmultiace/releases/latest/download/SnapMultiACE-U1-Slicer-rev37_Windows-x64-portable.zip) — unzip and run `SnapMultiACE.exe`.
3. Verify integrity with [`SHA256SUMS.txt`](https://github.com/fustvmax-png/snapmultiace/releases/latest/download/SHA256SUMS.txt) if you like. The installer is unsigned, so Windows SmartScreen may ask for confirmation (*More info → Run anyway*).

### 🍎 Mac version (test, untested)  **[Download the Mac rev37 build (arm64 / x86_64 DMG)](https://github.com/fustvmax-png/snapmultiace/releases/tag/v1.2.0-rev37-mac)** — a **TEST build, NOT tested on a real Mac**: I have no Mac available to test it. It was built and packaged as DMGs on GitHub Actions macOS runners, but nobody has opened it on a real Mac yet. **Please report your test result** (Mac model, macOS version, Apple Silicon or Intel, app launch, with or without ACE) — as a GitHub issue or a comment on the release. Unsigned / not notarized app: open the DMG, drag the app to Applications, then right-click the app → Open.  ### ✅ Requirements

- Windows x64.
- A **Snapmaker U1** with **MultiACE** installed on the printer side, reachable on your local network.
- Your usual Snapmaker Orca profiles are carried over; nothing else to install, no plugin.

### 🔒 Privacy

Everything happens **locally** between the slicer and your printer: no SnapMultiACE account, nothing sent to a third-party service. The only outgoing connection is the update check on GitHub (plus the original Snapmaker Cloud Home, as in Snapmaker Orca).

### 🙏 Credits

- **Snapmaker** — Snapmaker Orca (2.4.3 base, Full Spectrum) and the U1.
- **OrcaSlicer** (and Bambu Studio / PrusaSlicer / Slic3r before it).
- **decay71** — multiACE on the printer side.
- **paxx12** — U1 firmware.
- Original Preflight logic: **Dragg30000** (MultiACE Bridge, GPL-3.0), for the MultiACE U1 project history.
- **Bruno** (@Brunofly51) — **thank you, Bruno**, for testing the slicer and for his contributions! 🙏

### 📄 Licence

**AGPL-3.0** — see [`LICENSE`](LICENSE) and [`NOTICE.md`](NOTICE.md). The source code for this version is in `SnapMultiACE-rev37-source.zip` (patch on Snapmaker Orca 2.4.3 + overlay files + tests), attached to the [rev37 release](https://github.com/fustvmax-png/snapmultiace/releases/tag/v1.2.0-rev37), and in this repository.
