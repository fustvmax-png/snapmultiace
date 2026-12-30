# SnapMultiACE U1 Slicer rev9 — première version publique / first public release

Base Snapmaker Orca 2.4.3 (Full Spectrum d'origine), MultiACE intégré
sans plugin. Projet non officiel, AGPL-3.0.

Built on Snapmaker Orca 2.4.3 (original Full Spectrum), MultiACE built
in with no plugin. Unofficial project, AGPL-3.0.

## 🇫🇷

- Synchro exacte des bobines présentes selon l'installation :
  Normal 4, Multi 4/8/12/16, Head 7/10/13/16.
- Miniature avant et après découpage, plateau par plateau, recolorée
  en direct au changement de bobine.
- Fenêtres Sync et Impression entières, sans défilement dans le cas
  courant (8 couleurs sur portable).
- Impression directe sans Preflight, barre de progression, fermeture
  automatique au démarrage, annulation avant envoi, secours Preflight
  en cas d'échec.
- Onglet MultiACE (vraie page de l'imprimante) et onglet Appareil avec
  panneau ACE (vraies couleurs, charger/décharger/sécher).
- Windows x64 uniquement. Pas de version Mac : non testée sur vrai Mac.
- Prérequis : U1 sous firmware paxx12 + multiACE (modes Multi/Head).
- Programme non signé : SmartScreen peut demander confirmation
  (Informations complémentaires → Exécuter quand même). Vérifiez
  `SHA256SUMS.txt`.

## 🇬🇧

- Exact sync of the spools present for your setup:
  Normal 4, Multi 4/8/12/16, Head 7/10/13/16.
- Thumbnail before and after slicing, plate by plate, recoloured live
  when you change a spool.
- Whole Sync and Print windows, no scrolling in the common case
  (8 colours on a laptop).
- Direct printing with no Preflight step, progress bar, automatic
  close on start, cancel before upload, Preflight fallback on failure.
- MultiACE tab (the printer's real page) and Device tab with an ACE
  panel (real colours, load/unload/drying).
- Windows x64 only. No Mac build: not tested on a real Mac.
- Requirements: U1 on the paxx12 firmware + multiACE (Multi/Head modes).
- Unsigned program: SmartScreen may ask for confirmation
  (More info → Run anyway). Check `SHA256SUMS.txt`.
