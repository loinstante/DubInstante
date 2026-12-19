# DubInstante — Documentation Utilisateur & Technique

DubInstante est un studio de doublage vidéo open-source construit avec **Qt 6 / C++17**, **100 % local et sans IA**. Il permet aux comédiens de doublage, fandubbers, monteurs vidéo et étudiants en cinéma de lire une vidéo, écrire du texte sur une bande rythmo défilante (jusqu'à 4 pistes), enregistrer plusieurs prises avec *comping*, et exporter le résultat final via FFmpeg.

Ce guide couvre :
- **Partie I — Guide Utilisateur** : installation, prise en main, bande rythmo, enregistrement, timecode SMPTE, raccourcis, export et applications tablettes.
- **Partie II — Référence Technique & Architecture** : organisation du code, couches Core/GUI/Utils, flux de données, format `.dbi` et conventions de contribution.

---

## Table des Matières

### Partie I — Guide Utilisateur
1. [Installation & Prérequis](#installation--prérequis)
2. [Démarrage Rapide](#démarrage-rapide)
3. [Interface, Thèmes & Langues](#interface-thèmes--langues)
4. [Bande Rythmo](#bande-rythmo)
5. [Enregistrement, Prises Multiples & Comping](#enregistrement-prises-multiples--comping)
6. [Timecode & Format SMPTE](#timecode--format-smpte)
7. [Raccourcis Clavier Configurables](#raccourcis-clavier-configurables)
8. [Profils Audio & Export Audio/Vidéo](#profils-audio--export-audiovidéo)
9. [Applications Tablettes Compagnons](#applications-tablettes-compagnons)
10. [Dépannage / FAQ](#dépannage--faq)

### Partie II — Référence Technique & Architecture
11. [Structure du Projet](#structure-du-projet)
12. [Architecture](#architecture)
13. [Couche Core — Logique Métier](#couche-core--logique-métier)
14. [Couche GUI — Interface Utilisateur](#couche-gui--interface-utilisateur)
15. [Couche Utils](#couche-utils)
16. [Flux de Données & Signaux/Slots](#flux-de-données--signauxslots)
17. [Système de Sauvegarde (format `.dbi`)](#système-de-sauvegarde-format-dbi)
18. [Pipeline d'Export & Dépendances Externes](#pipeline-dexport--dépendances-externes)
19. [Conventions de Code](#conventions-de-code)
20. [Roadmap](#roadmap)

---

# Partie I — Guide Utilisateur

## Installation & Prérequis

### Paquets précompilés (recommandé)

Les paquets publiés (AppImage Linux, Windows, macOS) **embarquent `ffmpeg` et `ffprobe`** : aucune installation externe n'est nécessaire pour exporter.

#### Linux (AppImage)
Deux builds AppImage sont disponibles depuis l'onglet **Actions** sur GitHub :

- `DubInstante_debian_<version>` — compilée sur Ubuntu 22.04, pour les distributions de la famille Debian/Ubuntu (Debian, Ubuntu, Mint…).
- `DubInstante_arch_<version>` — compilée sur Arch Linux avec les bibliothèques système à jour (backend Qt Multimedia FFmpeg, sans GStreamer embarqué), pour les distributions basées sur Arch et autres *rolling releases* (Arch, EndeavourOS, Manjaro…). Nécessite une glibc tout aussi récente.

Rendez le fichier exécutable puis lancez-le :
```bash
chmod +x DubInstante_*.AppImage
./DubInstante_*.AppImage
```

#### Windows
L'application au format ZIP est disponible depuis l'onglet **Actions** (artefact CI : `DubInstante_windows_<version>` / `DubInstante-Windows`). Décompressez l'archive et lancez `DubInstante.exe`.

#### macOS
1. Téléchargez le `.dmg` depuis l'onglet **Actions** (artefact CI : `DubInstante_macos_<version>`).
2. Ouvrez le `.dmg` et glissez `DubInstante.app` dans votre dossier **Applications**.
3. Ouvrez le **Terminal** et exécutez :
   ```bash
   xattr -c /Applications/DubInstante.app
   ```
4. Lancez `DubInstante.app` normalement.

> **Pourquoi l'étape 3 ?** L'application n'est pas signée avec un certificat Apple Developer (signature *ad-hoc* uniquement). macOS signale les apps téléchargées non signées comme « endommagées ». La commande `xattr -c` supprime l'attribut de quarantaine. Cette manipulation n'est requise qu'au premier lancement.

### Compilation depuis les sources

#### Prérequis

| Dépendance | Version | Usage |
|-----------|---------|-------|
| **Qt 6** | 6.5+ | Widgets, Multimedia, MultimediaWidgets, OpenGLWidgets, Concurrent, LinguistTools |
| **CMake** | 3.16+ | Système de build |
| **Compilateur C++** | C++17 | GCC 9+, MSVC 2019+, Clang 10+ |
| **FFmpeg / ffprobe** | 4.4+ | Export uniquement (runtime ; `amix` avec `normalize=0`) |
| **zip / unzip** | toute | Archives `.zip` de projet (Linux/macOS uniquement, runtime ; `tar` / PowerShell sur Windows) |
| **GStreamer** | 1.x | Support codecs vidéo sur Linux (hors variante Arch) |

#### Linux
```bash
# Installer Qt6 + codecs GStreamer + outils runtime
sudo apt install qt6-multimedia-dev libqt6multimediawidgets6 \
    libqt6opengl6-dev libqt6concurrent6 qt6-tools-dev ffmpeg zip unzip \
    gstreamer1.0-libav gstreamer1.0-plugins-good \
    gstreamer1.0-plugins-bad gstreamer1.0-plugins-ugly

# Compiler
mkdir build && cd build
cmake ..
make -j$(nproc)
./DubInstante
```

#### Construire une AppImage localement
```bash
./deploy/build_appimage.sh          # variante debian (par défaut)
./deploy/build_appimage.sh arch     # variante arch
```

---

## Démarrage Rapide

Le workflow classique de doublage tient en 4 étapes :

1. **Ouvrir une vidéo** : *Fichier → Ouvrir une vidéo* (`Ctrl+Shift+O`) pour charger un fichier vidéo local (MP4, MKV, MOV, AVI…). L'application lit directement les gros fichiers HD (50 Go+) sans conversion préalable.
2. **Écrire sur la bande rythmo** : cliquez sur la bande rythmo et saisissez votre texte directement au fil de la vidéo.
3. **Enregistrer** : armez une ou plusieurs pistes micro, puis lancez l'enregistrement (`Ctrl+R` ou bouton d'enregistrement).
4. **Exporter** : *Fichier → Exporter le doublage…* (`Ctrl+E`) pour générer la vidéo finale mixée avec FFmpeg.

### Gestion des projets (`.dbi` / `.zip`)

- **Enregistrer** : *Fichier → Enregistrer .dbi / .zip* (`Ctrl+S`, ou `Ctrl+Shift+S` pour *Enregistrer sous…*).
  - **`.dbi`** : fichier projet léger (texte rythmo, styles, grilles temporelles, métadonnées des prises et comping, référence relative vers la vidéo).
  - **`.zip`** : archive portable rouvrable contenant le `.dbi`, la vidéo et toutes les prises WAV (stockées sans recompression pour préserver les performances et l'espace RAM).
- **Ouvrir un projet** : *Fichier → Ouvrir un projet* (`Ctrl+O`) accepte aussi bien les fichiers `.dbi` que les archives `.zip`.
- **Fichiers récents** : *Fichier → Fichiers récents* mémorise jusqu'à **10 projets** `.dbi` / `.zip` récemment ouverts ou enregistrés (du plus récent au plus ancien). Utilisez *Effacer les fichiers récents* pour vider la liste. Ce menu est désactivé pendant un enregistrement.
- **Modifications non enregistrées & sauvegarde automatique** : la barre de titre signale tout projet modifié et demande confirmation avant de fermer, charger un projet ou ouvrir une autre vidéo. La sauvegarde automatique dans le cache (configurable toutes les 1, 3, 5, 10 ou 15 minutes dans *Application → Paramètres globaux → Général*) inclut les métadonnées des prises et propose une restauration automatique au démarrage après un plantage.

---

## Interface, Thèmes & Langues

### Thèmes visuels
Choisissez l'apparence dans *Application → Paramètres globaux → Général → Thème visuel* :
- **Automatique (système)** *(par défaut)* : suit la palette du système d'exploitation au démarrage.
- **Mode clair** (*Light Mode*) : interface claire à fort contraste.
- **Mode sombre** (*Premium Dark Mode*) : interface studio sombre reposante.

### Interface multilingue & support RTL (Arabe)
DubInstante suit automatiquement la langue de votre système, ou celle sélectionnée dans *Application → Paramètres globaux → Général → Langue* *(redémarrage requis)* :

| Langue | État |
|:---|:---|
| English, Français | Relu |
| Español, Português (Brasil), Deutsch, Italiano, 日本語, 简体中文, Русский, العربية | Traduction automatique (relectures bienvenues dans `translations/`) |

En **arabe (`العربية`)**, l'interface bascule en mode **droite-à-gauche (RTL)**. La zone vidéo, la bande rythmo, la timeline des prises et la barre de transport restent volontairement **de gauche à droite (LTR)** afin que le défilement du temps et la lecture des repères demeurent cohérents.

---

## Bande Rythmo

DubInstante permet d'afficher et d'éditer jusqu'à **4 bandes rythmo simultanées** :
- Ajoutez ou retirez des bandes via *Bande Rythmo → Ajouter une bande (+)* / *Retirer une bande (−)*.
- Ajustez la vitesse de défilement de **1 % à 400 %** (pas de 10 %, défaut 100 %) depuis la barre de contrôle.
- Le rendu tourne sur une boucle d'animation dédiée à **60 FPS** indépendamment du framerate vidéo, avec *seek debouncing* pour rester fluide même sur des fichiers très lourds.

### Navigation & édition
- **Souris** : cliquez ou glissez directement sur la bande pour déplacer la tête de lecture (*scrubbing*).
- **Clavier** :
  - `←` / `→` : déplace la position caractère par caractère sur la grille.
  - Saisie directe : écrit le texte à la position du curseur.
  - `Échap` *(hors enregistrement plein écran)* : insère un espace (pousse le texte vers la droite) et lance immédiatement la lecture.
  - `Retour arrière` (*Backspace*) / `Suppr` (*Delete*) : efface avant ou après le curseur. (Au-delà de la fin du texte, `Retour arrière` recule simplement le curseur.)

### Mode d'édition anti-domino
Accessible depuis *Bande Rythmo → Mode d'édition anti-domino* *(activé par défaut, mémorisé entre les sessions)* :
- **Activé (recommandé en doublage)** : lorsque vous tapez sur un **espace existant**, le caractère **remplace** cet espace au lieu de décaler tout le texte situé en aval. De même, `Retour arrière` et `Suppr` à l'intérieur d'un texte remplacent le caractère supprimé par un espace (sauf sur le dernier caractère), préservant ainsi la synchronisation des répliques suivantes.
- **Désactivé (mode insertion classique)** : taper insère et pousse tout le texte vers la droite ; supprimer ramène tout le texte vers la gauche.

> **Astuce** : si vous tapez à la fin du texte ou directement sur une lettre non-espace en mode anti-domino, le texte est inséré/ajouté normalement (avec remplissage d'espaces si le curseur se trouve après la fin de la chaîne).

### Grille temporelle (`char_ms`)
Chaque piste stocke la durée d'un caractère en millisecondes (`char_ms`) dans le projet `.dbi`. Seules des **polices à chasse fixe (monospaces)** sont proposées afin de garantir un alignement exact d'un caractère par cellule de la grille temporelle. Changer la taille de police ou rouvrir le projet sur une autre machine ne décale plus la synchronisation.

### Personnalisation & presets
Ouvrez *Bande Rythmo → Personnaliser* pour afficher le panneau non modal avec **aperçu animé en temps réel** :
- Sélection indépendante de la piste à éditer (1 à 4).
- **6 presets intégrés** : *Classic* (texte sombre sur blanc), *Dark* (blanc sur sombre), *Blue*, *Red*, *Green* et *Yellow*.
- Réglages fins : police à chasse fixe, taille globale (**10 à 50**), couleur du texte et couleur de fond (avec gestion de la transparence / canal alpha).

---

## Enregistrement, Prises Multiples & Comping

### Préparation des pistes audio
Chaque panneau de piste dans la console inférieure propose :
- Un **bouton d'armement** pour l'enregistrement.
- Un **sélecteur de microphone** (persistant par piste ; sinon utilise le micro par défaut défini dans *Paramètres globaux → Audio & Microphones*).
- Un **VU-mètre** en temps réel.
- Un **slider de volume** pour l'écoute et le mix.

> **Sécurités intégrées** : l'enregistrement est refusé si aucune piste n'est armée ou si aucun micro n'est sélectionné. Pendant un enregistrement, l'ouverture d'un fichier/projet, les fichiers récents et l'export sont désactivés. Appuyer sur Lecture/Pause pendant une prise arrête proprement l'enregistrement pour éviter toute désynchronisation.

### Décompte, pré-roll & plein écran
Dans *Application → Paramètres globaux → Général* :
- **Décompte avant enregistrement** : configurable (défaut **3 s** ; **0 s** pour un départ instantané).
- **Pré-roll avant le punch-in** : configurable (défaut **2 s** ; **0 s** désactivé). La lecture démarre quelques secondes avant la tête de lecture pour entendre l'amorce ; la piste armée continue de jouer la prise précédente jusqu'au point de *punch-in*.
- **Enregistrement plein écran** : activez *Application → Plein écran pendant l'enregistrement* pour afficher la vidéo et les bandes rythmo en plein écran pendant la prise (`Échap` quitte le plein écran).

### Enregistrement non destructif (prises multiples)
Enregistrer une nouvelle prise **n'écrase jamais** les précédentes :
- Chaque prise est conservée dans le projet.
- La nouvelle prise n'est entendue que sur sa propre plage temporelle (*punch-in*).
- L'arrêt de l'enregistrement se fait avec `Espace` (ou le bouton d'arrêt), et la validation de la prise attend que le fichier WAV soit finalisé.

### Timeline des prises & Comping
Sous la vidéo se trouve la **timeline des prises** (séparateur redimensionnable) :
- **Déplier / replier une piste** : cliquez sur l'en-tête de la piste à gauche pour afficher chaque prise sur sa propre ligne (la plus récente en haut).
- **Choisir la prise entendue** : cliquez simplement sur la zone d'une prise dépliée pour la rendre active dans ce segment de montage (*comp*).
- **Ajouter une coupe (*cut*)** : placez la tête de lecture et appuyez sur `S` *(configurable)*, ou faites un **clic droit → Couper ici**.
- **Menu contextuel (clic droit)** :
  - *Couper ici* / *Supprimer la coupe* (sur la piste de comp).
  - *Utiliser cette prise ici* (sur une ligne de prise dépliée).
  - *Supprimer la prise N…* (avec confirmation).
- **Navigation dans la timeline** :
  - `Ctrl + molette` : zoom horizontal centré sur le curseur.
  - `Shift + molette` (ou molette horizontale) : défilement horizontal.
  - **Double-clic sur la règle** : réinitialise le zoom pour afficher toute la vidéo.

### Annuler / Rétablir (Undo / Redo)
Via le menu *Édition* ou `Ctrl+Z` / `Ctrl+Shift+Z` :
- Saisie sur une bande rythmo (regroupée jusqu'à une pause).
- Enregistrements (annuler une prise rétablit la prise précédente).
- Éditions de comping (coupes, choix de prises, suppressions).
- Ajout ou suppression d'une bande rythmo.

---

## Timecode & Format SMPTE

Par défaut, la barre de transport affiche le temps au format standard **`MM:SS`** (ou **`HH:MM:SS`** au-delà d'une heure).

Pour le travail de précision en studio, activez **Application → Timecode SMPTE (HH:MM:SS:FF)** :
- Le compteur bascule au format **`HH:MM:SS:FF`** (heures, minutes, secondes, images).
- Le nombre d'images par seconde (*FF*) est **synchronisé sur le FPS détecté de la vidéo** (repli par défaut à **25 fps** si le débit n'est pas connu).
- Le choix est mémorisé entre les sessions.

---

## Raccourcis Clavier Configurables

Tous les raccourcis sont personnalisables dans **Application → Paramètres globaux → Raccourcis clavier**, classés en 4 catégories (*Contrôles vidéo*, *Enregistrement*, *Contrôles audio*, *Projet*).

- Cliquez sur le bouton d'une action puis appuyez sur la touche ou combinaison souhaitée (`Échap` est également assignable ; cliquez de nouveau pour annuler la capture).
- Le bouton `×` efface un raccourci.
- En cas de conflit, une boîte de dialogue propose de réassigner la touche et de libérer l'autre action.
- Le bouton **Restaurer les raccourcis par défaut** réinitialise l'ensemble.

> **À noter** : `Espace` est volontairement partagé entre *Lecture / Pause* et *Arrêter l'enregistrement* : pendant une prise il arrête l'enregistrement, puis redevient *Lecture / Pause* immédiatement après. Un nouveau raccourci par défaut ne vole jamais une touche déjà réassignée par l'utilisateur.

| Catégorie | Action | Raccourci par défaut |
|:---|:---|:---|
| **Vidéo** | Lecture / Pause | `Espace` |
| **Vidéo** | Reculer / Avancer d'une image | `←` / `→` |
| **Vidéo** | Reculer / Avancer de 5 secondes | `Shift+←` / `Shift+→` |
| **Vidéo** | Aller au début | `Début` (`Home`) |
| **Vidéo** | Plein écran (fenêtre) | `F11` |
| **Enregistrement** | Démarrer l'enregistrement | `Ctrl+R` |
| **Enregistrement** | Arrêter l'enregistrement | `Espace` (`Échap` pour quitter le plein écran) |
| **Enregistrement** | Ajouter une coupe au montage (*comp cut*) | `S` |
| **Enregistrement** | Annuler / Rétablir | `Ctrl+Z` / `Ctrl+Shift+Z` |
| **Audio** | Volume + / − | `↑` / `↓` |
| **Audio** | Muet / Son actif | `M` |
| **Projet** | Ouvrir un projet | `Ctrl+O` |
| **Projet** | Ouvrir une vidéo | `Ctrl+Shift+O` |
| **Projet** | Enregistrer le projet | `Ctrl+S` |
| **Projet** | Enregistrer sous… | `Ctrl+Shift+S` |
| **Projet** | Exporter le doublage | `Ctrl+E` |
| **Bande rythmo** | Insérer espace & lecture *(hors enregistrement)* | `Échap` |

---

## Profils Audio & Export Audio/Vidéo

### Profils de sortie audio rapides
Dans *Application → Paramètres globaux → Audio & Microphones*, créez des **favoris de sortie** (casque, enceintes de monitoring…) avec un nom personnalisé. Ils sont ensuite accessibles directement depuis le menu **Audio** pour basculer rapidement de périphérique (les noms de périphériques contenant des parenthèses, fréquents sous Windows, sont gérés sans corruption).

### Fenêtre d'export (*Fichier → Exporter le doublage…*, `Ctrl+E`)

DubInstante utilise **FFmpeg** (embarqué dans les paquets officiels ; ≥ 4.4 requis depuis les sources) et génère un graphe audio fidèle à votre comping exact (`adelay` / `atrim` par segment, `amix` avec `normalize=0` afin de respecter vos volumes sans atténuation). Le graphe est transmis via un fichier temporaire (`-/filter_complex` sous FFmpeg 7+, `-filter_complex_script` sur les versions antérieures) pour éviter toute limite de longueur de ligne de commande sous Windows.

#### Mode Basique
- **Format conteneur** : `MP4`, `MKV`, `MOV`, `AVI`.
- **Résolution** : Originale (sans redimensionnement), Full HD (1080p), HD (720p).
- **Qualité vidéo** : Rapide (CRF 26), Standard recommandé (CRF 21), Élevée (CRF 16).
- **Qualité audio** : Économie (128 kbps), Standard (192 kbps), Supérieure (256 kbps), Studio (320 kbps).

#### Mode Expert (*Activer le mode expert — ingénieur son & vidéo*)
Divisé en 3 onglets :
1. **Flux & Codecs** : conteneur (`MP4`, `MKV`, `MOV`, `AVI`), codec vidéo (`H.264 / libx264`, `HEVC / libx265`, `VP9 / libvpx-vp9`, `ProRes`, `Copie sans réencodage`), codec audio (`AAC`, `MP3 / libmp3lame`, `AC-3`, `PCM 16-bit`, `PCM 24-bit`, `Copie sans réencodage`).
2. **Image & Qualité** : résolutions (Originale, 4K, 2K, 1080p, 720p, 576p PAL, 480p NTSC, Personnalisée avec verrouillage du ratio), contrôle du débit (CRF 0–51 ou débit cible 1–150 Mbps), preset de vitesse (`ultrafast` à `placebo`).
3. **Audio & Drapeaux** : débit audio (32–512 kbps), fréquence d'échantillonnage (Originale, 44.1 kHz, 48.0 kHz, 96.0 kHz), options FFmpeg supplémentaires.

#### Options communes
- **Plage temporelle** : *Tout le projet (vidéo complète)* ou *Dernier enregistrement uniquement* (exporte l'extrait vidéo correspondant).
- **Mixage des volumes** : réglage de la piste audio originale (0 à 200 %) et de chaque piste voix, avec boutons muet individuels.
- **Annulation & nettoyage** : un bouton **Annuler** interrompt l'encodage en cours ; tout fichier de sortie partiel issu d'un échec ou d'une annulation est automatiquement supprimé.

---

## Applications Tablettes Compagnons

DubInstante propose deux applications tablettes natives pour le doublage mobile :

### Android Tablet (`src/tablet`)
Application native haute performance construite avec **Kotlin** et **Jetpack Compose**, interfaçant avec un moteur C++ via **JNI** :
- Écran de démarrage animé, lecture vidéo avec coalescence des *seeks* (`SeekCoalescer`), bande rythmo personnalisable qui reste visible au-dessus du clavier virtuel.
- Enregistrement microphone natif (`AndroidAudioRecorder`) et export vidéo/audio via FFmpeg embarqué (`AndroidExportService` / RxFFmpeg).
- **CI GitHub Actions** : artefact `DubInstante-Tablet-debug` généré par `.github/workflows/android.yml`.
- **Build local** : ouvrez `src/tablet` dans **Android Studio** ou exécutez :
  ```bash
  cd src/tablet
  ./gradlew assembleDebug
  ```
  APK généré dans `src/tablet/app/build/outputs/apk/debug/app-debug.apk`.

### iPadOS (`src/ipad`)
Application native **Swift / SwiftUI** (`DubInstante.xcodeproj`) s'appuyant sur **AVFoundation** :
- Lecture vidéo fluide (`VideoPlayerService`), horloge de lecture isolée (`PlaybackClock`), bande rythmo personnalisable (`RythmoBandView`, `StyleCustomizationSheet`) et thème aligné sur le studio desktop.
- Enregistrement microphone (`AudioRecordingService`) et composition/export vidéo doublé (`VideoExportService`).
- **CI GitHub Actions** : workflow `.github/workflows/ios.yml` générant l'artefact `DubInstante-iPadOS-ipa` (signature ad-hoc / Developer Mode).
- **Build local** : ouvrez `src/ipad/DubInstante.xcodeproj` dans **Xcode** sur macOS.

---

## Dépannage / FAQ

- **macOS affiche « DubInstante est endommagé »** : exécutez `xattr -c /Applications/DubInstante.app` dans le Terminal après avoir copié l'app dans *Applications*.
- **Crash `GStreamer-CRITICAL` sous Arch / EndeavourOS / Manjaro** : utilisez impérativement la variante `DubInstante_arch_<version>.AppImage` (backend FFmpeg) et non la variante `debian`.
- **FFmpeg ou ffprobe introuvable** : les paquets publiés incluent les deux outils. Si vous compilez depuis les sources, installez `ffmpeg` (≥ 4.4) et vérifiez qu'il est présent dans votre `PATH`.
- **La langue choisie ne s'applique pas** : redémarrez DubInstante après avoir modifié le paramètre *Langue*.
- **Impossible d'enregistrer** : vérifiez qu'au moins une piste est **armée**, qu'un **microphone** y est sélectionné, et qu'aucun export n'est en cours.
- **L'export échoue sur une archive `.zip` ou un grand projet** : vérifiez l'espace disque disponible sur le volume de destination (la création d'archive pré-vérifie l'espace libre).

---

# Partie II — Référence Technique & Architecture

## Structure du Projet

```
DubInstante/
├── main.cpp                         # Point d'entrée
├── CMakeLists.txt                   # Système de build (CMake + Qt6)
├── resources.qrc                    # Ressources Qt (icônes, styles, traductions)
├── translations/                    # Fichiers Qt Linguist (.ts) — 10 langues
├── src/
│   ├── core/                        # Logique métier — AUCUNE dépendance UI
│   │   ├── Constants.h              # MAX_TRACKS = 4
│   │   ├── PlaybackEngine.h/cpp     # Lecture vidéo/audio (wrapper QMediaPlayer)
│   │   ├── RythmoManager.h/cpp      # Stockage texte & styles multi-pistes
│   │   ├── AudioRecorder.h/cpp      # Enregistrement micro & VU-mètre
│   │   ├── TakeTrack.h/cpp          # Modèle de prises multiples & comping
│   │   ├── TrackPlayer.h/cpp        # Relecture des segments de prises par piste
│   │   ├── ExportService.h/cpp      # Sous-processus FFmpeg & graphe audio
│   │   ├── FFmpegFrameExtractor.h/cpp # Extraction d'images thread-safe
│   │   ├── SaveManager.h/cpp        # Sérialisation .dbi v2 & archives ZIP
│   │   └── SettingsManager.h/cpp    # Préférences persistantes (QSettings)
│   ├── gui/                         # Widgets UI passifs
│   │   ├── MainWindow.h/cpp         # Fenêtre principale — Hub de câblage
│   │   ├── VideoWidget.h/cpp        # Rendu vidéo OpenGL
│   │   ├── RythmoWidget.h/cpp       # Rendu & édition d'une bande rythmo
│   │   ├── RythmoOverlay.h/cpp      # Conteneur pour 1–4 RythmoWidgets
│   │   ├── TrackWidget.h/cpp        # Panneau de piste audio (armement, micro, gain)
│   │   ├── TakeTimeline.h/cpp       # Timeline de prises & comping sous la vidéo
│   │   ├── AudioMeterWidget.h/cpp   # VU-mètre temps réel
│   │   ├── TrackSettingsDialog.h/cpp# Personnalisation des bandes rythmo
│   │   ├── GlobalSettingsDialog.h/cpp# Paramètres globaux, audio & raccourcis
│   │   ├── ExportDialog.h/cpp       # Boîte d'export basique / expert
│   │   ├── Palette.h                # Palette de marque
│   │   └── ClickableSlider.h        # Slider custom avec clic-pour-positionner
│   ├── utils/                       # Utilitaires partagés
│   │   └── TimeFormatter.h/cpp      # ms → "MM:SS", "HH:MM:SS.mmm", SMPTE
│   ├── tablet/                      # Application tablette Android (Kotlin/Compose + JNI)
│   └── ipad/                        # Application tablette iPadOS (Swift/SwiftUI)
├── deploy/
│   └── build_appimage.sh            # Script de packaging AppImage (debian / arch)
├── docs/
│   ├── en/README.md                 # Version anglaise
│   └── fr/README.md                 # Ce fichier
└── .github/workflows/
    ├── main.yml                     # CI desktop : Windows + macOS + Linux (debian/arch)
    ├── android.yml                  # CI Android tablet APK
    ├── ios.yml                      # CI iPadOS IPA
    └── test-macos.yml               # Smoke test macOS
```

---

## Architecture

### La Règle d'Or

> **Les classes Core n'incluent JAMAIS de headers GUI. Les classes GUI ne contiennent JAMAIS de logique métier.**

| Couche | Répertoire | Responsabilité | Dépend de |
|--------|-----------|----------------|-----------|
| **Core** | `src/core/` | Calculs, I/O, encodage, persistance | Modules Qt Core uniquement |
| **GUI** | `src/gui/` | Rendu & saisie utilisateur | Core (signaux/slots) |
| **Utils** | `src/utils/` | Fonctions utilitaires partagées | Qt Core |

`MainWindow` est le **hub de câblage** : il instancie les objets Core et GUI puis les connecte via signaux/slots.

### Diagramme de Dépendances

```
┌──────────────────────────────────────────────────────┐
│                     MainWindow                        │
│                  (crée & câble)                        │
├──────────────────┬───────────────────────────────────┤
│   CORE (possède) │          GUI (possède)             │
│                  │                                    │
│  PlaybackEngine ─┼──→ VideoWidget                     │
│        │         │                                    │
│        ▼         │                                    │
│  RythmoManager ──┼──→ RythmoOverlay                   │
│                  │      └── RythmoWidget (1..4)       │
│                  │                                    │
│  TakeTrack /     │                                    │
│  TrackPlayer   ──┼──→ TakeTimeline (prises & comp)    │
│  AudioRecorder ──┼──→ TrackWidget (1..4)              │
│                  │                                    │
│  ExportService   │    ExportDialog                    │
│  SaveManager     │    GlobalSettingsDialog            │
│  SettingsManager │    TrackSettingsDialog             │
└──────────────────┴───────────────────────────────────┘
```

---

## Couche Core — Logique Métier

### `PlaybackEngine` (`src/core/PlaybackEngine.h/cpp`)
Encapsule `QMediaPlayer` + `QAudioOutput`. C'est le **battement de cœur** de l'application — les autres composants se synchronisent sur son signal `positionChanged(qint64)`.

| Méthode | Description |
|---------|-------------|
| `openFile(QUrl)` | Charge un fichier vidéo |
| `play()` / `pause()` / `stop()` | Contrôle de lecture |
| `seek(qint64 ms)` | Positionne à un timestamp |
| `setVolume(float)` | 0.0 – 1.0 |
| `setVideoSink(QVideoSink*)` | Connexion au `VideoWidget` |

**Signaux clés** : `positionChanged(qint64)`, `durationChanged(qint64)`, `playbackStateChanged(...)`, `frameExtracted(...)`, `errorOccurred(QString)`.

### `RythmoManager` (`src/core/RythmoManager.h/cpp`)
Stockage multi-pistes (jusqu'à `MAX_TRACKS = 4`) du texte et des styles (`RythmoTrackStyle` : police, couleurs, taille globale). Poussé et consommé par `RythmoWidget` via `setText()` / `setTrackStyle()`.

### `AudioRecorder` (`src/core/AudioRecorder.h/cpp`)
Encapsule `QMediaCaptureSession` + `QMediaRecorder` + `QAudioInput`. Une instance par piste : liste des micros (`availableDevices()`), sélection, gain, enregistrement WAV et monitoring VU-mètre (`levelChanged(float)`).

### `TakeTrack` & `TrackPlayer` (`src/core/TakeTrack.h/cpp`, `src/core/TrackPlayer.h/cpp`)
`TakeTrack` gère la liste des prises et les régions de *comping* d'une piste ; `TrackPlayer` lit les segments audibles correspondants en synchronisation avec la tête de lecture.

### `ExportService` (`src/core/ExportService.h/cpp`)
Construit et exécute le sous-processus FFmpeg :
- `clipSegments(...)` découpe les segments selon la plage exportée.
- `buildAudioGraph(...)` produit le graphe `-filter_complex` (`adelay`/`atrim`, `amix normalize=0`).
- `buildFFmpegArgs(...)` transmet le graphe via un fichier script (`-/filter_complex` pour FFmpeg 7+, `-filter_complex_script` sinon).
- `toolPath("ffmpeg"|"ffprobe")` privilégie les binaires embarqués à côté de l'exécutable.
- Signaux : `progressChanged(int)` (0–100) et `exportFinished(bool, QString)`.

### `SaveManager` (`src/core/SaveManager.h/cpp`)
Sérialisation atomique `.dbi` (v2) avec vérification SHA-256, archivage/extraction `.zip` hors thread UI, validation stricte des chemins (`resolveProjectPath`), et assainissement des valeurs (`sanitize`).

### `SettingsManager` (`src/core/SettingsManager.h/cpp`)
Singleton `QSettings` persistant le thème, la langue, les projets récents (max 10), le timecode SMPTE, le mode anti-domino, le décompte, le pré-roll, l'autosave, les micros/profils de sortie et les raccourcis clavier (avec migration automatique des anciennes touches par défaut).

---

## Couche GUI — Interface Utilisateur

- **`MainWindow`** (`src/gui/MainWindow.h/cpp`) : hub de câblage, menus, `QUndoStack`, raccourcis, conteneur plein écran.
- **`VideoWidget`** (`src/gui/VideoWidget.h/cpp`) : rendu vidéo `QOpenGLWidget` via `QVideoSink`, maintien du ratio d'aspect.
- **`RythmoWidget`** (`src/gui/RythmoWidget.h/cpp`) : rendu d'une bande défilante à 60 FPS, grille `char_ms`, seek debouncing, saisie directe et mode anti-domino.
- **`RythmoOverlay`** (`src/gui/RythmoOverlay.h/cpp`) : conteneur gérant 1 à 4 instances de `RythmoWidget`.
- **`TrackWidget`** (`src/gui/TrackWidget.h/cpp`) : panneau de piste audio (armement, périphérique, VU-mètre, volume).
- **`TakeTimeline`** (`src/gui/TakeTimeline.h/cpp`) : timeline des prises et du *comping* (déploiement, coupes, zoom/pan, menu contextuel).
- **`TrackSettingsDialog`** (`src/gui/TrackSettingsDialog.h/cpp`) : personnalisation non modale des bandes avec 6 presets et aperçu animé.
- **`GlobalSettingsDialog`** (`src/gui/GlobalSettingsDialog.h/cpp`) : onglets *Général*, *Audio & Microphones* et *Raccourcis clavier*.
- **`ExportDialog`** (`src/gui/ExportDialog.h/cpp`) : modes Basique et Expert, mixage, plage temporelle.
- **`ClickableSlider`** (`src/gui/ClickableSlider.h`) : sous-classe header-only de `QSlider` avec clic-pour-positionner.

---

## Couche Utils

### `TimeFormatter` (`src/utils/TimeFormatter.h/cpp`)
- `format(qint64 ms)` → `"MM:SS"` ou `"HH:MM:SS"`
- `formatWithMillis(qint64 ms)` → `"MM:SS.mmm"`
- `formatSMPTE(qint64 ms, double fps = 25.0)` → `"HH:MM:SS:FF"`

---

## Flux de Données & Signaux/Slots

### Synchronisation Lecture
```
PlaybackEngine::positionChanged(ms)
    ├──→ RythmoOverlay::sync(ms) → RythmoWidget::sync(ms)
    ├──→ MainWindow::syncTrackPlayers() → TrackPlayer
    ├──→ MainWindow : met à jour le label de temps (standard ou SMPTE)
    └──→ TakeTimeline : déplace la tête de lecture
```

### Enregistrement & Comping
```
MainWindow::toggleRecording()
    ├──→ [décompte optionnel] → [pré-roll optionnel]
    ├──→ AudioRecorder[i]::startRecording(sessionTakePath)  [pistes armées]
    ├──→ [si plein écran coché] enterFullscreenRecording()
    └──→ PlaybackEngine::play()

Arrêt (Espace / bouton)
    ├──→ AudioRecorder[i]::stopRecording()  (asynchrone)
    ├──→ checkRecordedTake(i) une fois le WAV finalisé
    └──→ TakeTrack + TrackPlayer + TakeTimeline + QUndoStack mis à jour
```

### Sauvegarde / Chargement
```
MainWindow::onSaveProject()
    ├──→ SaveManager::save() (atomique) ou saveWithMedia() (ZIP background)
    └──→ SettingsManager::addRecentProject() → rebuildRecentFilesMenu()

MainWindow::onLoadProject()
    ├──→ SaveManager::extractArchive() [si .zip]
    └──→ SaveManager::load(path, data) → restaure UI, textes, styles, prises & comp
```

---

## Système de Sauvegarde (format `.dbi`)

### Structure Binaire

```
┌─────────────────────┬──────────┬───────┬──────────────────┬────────────────┬──────────┐
│ Header (15 octets)  │ Version  │ Flags │ Taille Payload   │ Payload JSON   │ Checksum │
│ "DubInstanteFile"   │ (1 oct.) │ (1 o) │ (4 o, LE)        │ XOR-masqué     │ SHA-256  │
│                     │  v2      │       │                  │ (N octets)     │ (32 o)   │
└─────────────────────┴──────────┴───────┴──────────────────┴────────────────┴──────────┘
```

- **Version 2** : stocke plusieurs prises et régions de *comping* par piste (les builds antérieurs refusent la v2 au lieu de perdre des prises ; les anciens fichiers v1/0.12 s'ouvrent avec leur prise unique).
- **Taille du payload** en *little-endian*.
- **Masque XOR** (`0x5A`) appliqué au JSON (obfuscation basique contre l'édition manuelle, ce n'est pas du chiffrement).
- **Checksum SHA-256** calculé sur le JSON **non masqué** et vérifié au chargement.

### Structures `SaveData`

```cpp
struct TrackSaveData {
    QString text;
    RythmoTrackStyle style;
    double charMs = 0.0;        // Grille temporelle (0 = ancien fichier)
};

struct TrackAudioSaveData {
    QString audioInput;
    float audioGain = 1.0f;
    TakeTrack takes;            // Prises & comp (chemins relatifs au projet)
};

struct SaveData {
    QString videoUrl;
    float videoVolume = 1.0f;
    int trackCount = 1;
    int scrollSpeed = 100;
    bool isTextWhite = false;   // Conservé pour compatibilité ascendante
    int nextTakeId = 1;
    QList<TrackSaveData> tracks;
    QList<TrackAudioSaveData> audioTracks;
};
```

### Archives ZIP
- Sauvegarde `.dbi` + vidéo + toutes les prises WAV (sans recompression de la vidéo).
- Utilise `zip -r` (Unix) ou PowerShell `Compress-Archive` (Windows) en tâche de fond (`QtConcurrent::run`) avec vérification préalable de l'espace disque sur le volume de destination.
- Réouverture directe via `SaveManager::extractArchive()` (`unzip` ou `tar` sous Windows).

---

## Pipeline d'Export & Dépendances Externes

Le projet n'utilise **aucune bibliothèque C++ externe** en dehors de Qt 6. Outils invoqués au runtime :

| Outil | Utilisé par | Requis ? |
|-------|------------|----------|
| `ffmpeg` / `ffprobe` | `ExportService`, `ExportDialog`, `FFmpegFrameExtractor` | Pour l'export (embarqué dans les paquets officiels) |
| `zip` / `unzip` | `SaveManager` | Pour les archives `.zip` (Unix uniquement) |
| `powershell` / `tar` | `SaveManager` | Pour les archives `.zip` (Windows uniquement) |

---

## Conventions de Code

1. **Séparation stricte des couches** : les classes Core n'incluent jamais de headers GUI.
2. **GUI = rendu passif** : les widgets reçoivent des données via slots et émettent des signaux pour les actions utilisateur.
3. **MainWindow = câblage uniquement** : la logique métier appartient au Core.
4. **Forward declarations** dans les headers, `#include` dans les `.cpp`.
5. **Commentaires Doxygen** sur les méthodes publiques.
6. **Nommage Qt** : préfixe `m_` pour les membres, méthodes en camelCase.
7. **CMakeLists.txt** : sources groupées par couche (`CORE_SOURCES`, `GUI_SOURCES`, `UTILS_SOURCES`).

---

## Roadmap

- **v0.4.0 — Gestion de Projet** ✅ : format `.dbi`, archives ZIP multi-plateformes.
- **v0.5.0 — Enregistrement Plein Écran & Raccourcis** ✅ : mode plein écran, menu raccourcis.
- **v0.6.0 — Port Android Natif** ✅ : interface Kotlin/Jetpack Compose + JNI.
- **v0.9.0 — Personnalisation** ✅ : styles par piste, 6 presets, aperçu temps réel.
- **v0.10.0 — Multi-bandes dynamique** ✅ : jusqu'à 4 bandes rythmo et mixage N-pistes.
- **v0.11.0 / v0.11.1 — UI & Build Arch Linux** ✅ : refonte visuelle, AppImages `debian` et `arch`.
- **v0.12.0 — Stabilité & Grille Temporelle** ✅ : `char_ms`, sauvegardes atomiques, archives rouvrables, autosave complet, FFmpeg embarqué.
- **En cours — v1.0.0** 🎯 : prises multiples & *comping*, pré-roll, Undo/Redo, raccourcis configurables, multilingue + RTL arabe, timecode SMPTE, mode anti-domino, fichiers récents, applications tablettes Android & iPadOS.
