# 🎙️ DubInstante v0.13.0 — Rendu GPU, Multi-prises, i18n & Applications Tablettes

Cette version **v0.13.0** marque un grand pas vers la v1.0.0 avec le rendu vidéo GPU OpenGL, le mode d'édition anti-domino sur la bande rythmo, le timecode SMPTE, l'enregistrement multi-prises avec comping, l'interface traduite en 10 langues, la stabilisation des profils audio et l'arrivée des applications compagnons Android et iPadOS.

---

### 🇫🇷 Points clés de la v0.13.0

#### 🖥️ Studio Desktop & Performance
- **Rendu vidéo GPU (OpenGL)** : `VideoWidget` remplace le chemin logiciel `QPainter` par un rendu par texture OpenGL (support HiDPI, redimensionnement/plein écran sécurisé, upload direct RGBA/BGRA sans conversion `QImage`).
- **Bande rythmo anti-domino** : Nouveau mode d'édition (*Bande Rythmo → Mode d'édition anti-domino*, activé par défaut) qui remplace les espaces adjacents lors de la frappe et préserve l'alignement aval lors des suppressions.
- **Timecode SMPTE (`HH:MM:SS:FF`)** : Nouveau mode d'affichage synchronisé sur le framerate vidéo et formatage temporel unifié via `TimeFormatter`.
- **Fichiers récents** : Sous-menu *Fichier → Fichiers récents* (jusqu'à 10 projets, dédoublonné, effaçable) avec fermeture immédiate à la sortie du curseur.
- **Profils audio stabilisés** : Prévention des doublons, nettoyage des profils orphelins, détection de branchement/débranchement à chaud (`QMediaDevices::audioOutputsChanged`), badge `[déconnecté]`, bascule automatique vers la sortie système par défaut et ouverture directe de l'onglet *Audio & Micros* depuis *Audio → Gérer les sorties...*.
- **Multi-prises & Comping** : Enregistrement et découpe multi-prises sur la timeline avec sauvegarde/restauration et raccourcis dédiés.
- **Internationalisation (10 langues)** : Interface traduite en `fr`, `en`, `es`, `pt_BR`, `de`, `it`, `ja`, `zh_CN`, `ru` et `ar` (chaînes v0.13 incluses).
- **Thème & lisibilité** : Harmonisation de la palette C++, amélioration des contrastes (tête de lecture, alertes, étiquettes de prises, curseurs) et priorité donnée à la timeline.

#### 📱 Applications compagnons & CI
- **Tablette Android (`src/tablet/`)** : Console studio refondue, alignement Kotlin/Compose 2.0, écran de démarrage animé, bande rythmo maintenue au-dessus du clavier, CI Gradle stabilisée et suppression du fichier résiduel `ffmpeg-kit-full.aar` (0 octet).
- **iPadOS (`src/ipad/`)** : Nouvelle application native Swift/SwiftUI avec thème et icône de marque, optimisation du scrubbing et workflow GitHub Actions migré sur `macos-26` (Xcode par défaut).

#### 📚 Documentation
- Guides utilisateur et référence d'architecture mis à jour en parité FR/EN (`docs/fr/README.md` et `docs/en/README.md`).

---

### 🇬🇧 English Highlights

#### 🖥️ Desktop Studio & Performance
- **GPU Video Rendering (OpenGL)**: `VideoWidget` replaces the software `QPainter` path with OpenGL texture rendering (HiDPI aware, safe fullscreen reparenting, direct RGBA/BGRA upload without `QImage` conversion).
- **Anti-domino Rythmo Editing**: New mode (*Rythmo Band → Anti-domino editing mode*, enabled by default) that overwrites adjacent spaces while typing and preserves downstream alignment when deleting.
- **SMPTE Timecode (`HH:MM:SS:FF`)**: Optional timecode display synced to the video frame rate with unified formatting via `TimeFormatter`.
- **Recent Files Menu**: *File → Recent files* submenu (up to 10 deduplicated projects with clear action) featuring instant close on mouseout.
- **Stabilized Audio Output Profiles**: Duplicate prevention, orphaned active-profile cleanup, hot-plug detection (`QMediaDevices::audioOutputsChanged`), `[disconnected]` indicator, automatic fallback to system default, and direct access to the *Audio & Microphones* tab via *Audio → Manage outputs...*.
- **Multi-take Recording & Comping**: Record, split, and comp multiple takes per track directly on the timeline.
- **10-language Internationalization**: Localized across `en`, `fr`, `es`, `pt_BR`, `de`, `it`, `ja`, `zh_CN`, `ru`, and `ar` (including all new v0.13 strings).
- **Theme & Contrast Polish**: Aligned C++ palette colors, improved contrast across alerts/playhead/sliders/take labels, and better timeline vertical priority.

#### 📱 Companion Apps & CI
- **Android Tablet (`src/tablet/`)**: Overhauled tablet studio console, Kotlin/Compose 2.0 alignment, animated splash screen, keyboard-safe rythmo band, stabilized Gradle CI, and removal of the empty leftover `ffmpeg-kit-full.aar`.
- **iPadOS (`src/ipad/`)**: New native Swift/SwiftUI studio app with brand theme and icons, coalesced seek scrubbing, and GitHub Actions IPA build on `macos-26`.

#### 📚 Documentation
- Updated FR and EN user guides and architecture reference in parity (`docs/fr/README.md` and `docs/en/README.md`).

---

### 📦 Binaires disponibles / Downloads
- **Linux** : `DubInstante-0.13.0-x86_64.AppImage`
- **Windows** : `DubInstante-0.13.0-Setup.exe`
- **macOS** : `DubInstante-0.13.0-macOS.dmg`
- **Android** : `DubInstante-0.13.0-arm64.apk` (Bêta)
- **iPadOS** : `DubInstante-0.13.0-iPadOS.ipa` (non signé / unsigned)
