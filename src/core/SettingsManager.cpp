#include "SettingsManager.h"

#include <QDir>
#include <QFileInfo>
#include <QTranslator>

SettingsManager& SettingsManager::instance() {
    static SettingsManager inst;
    return inst;
}

SettingsManager::SettingsManager(QObject *parent) : QObject(parent) {
    migrateLegacyShortcuts();
}

void SettingsManager::migrateLegacyShortcuts() {
    QSettings settings;
    const int version = settings.value("shortcuts_migration_version", 0).toInt();
    if (version >= 2) {
        return;
    }

    settings.beginGroup("shortcuts");

    QStringList changedDefaults;
    if (version < 1) {
        // record_stop used to default to Ctrl+S, which now belongs to "project_save".
        // Only the old default is dropped, not a deliberate user rebind.
        if (QKeySequence(settings.value("record_stop").toString()) == QKeySequence("Ctrl+S")) {
            settings.remove("record_stop");
        }
        changedDefaults << "project_save" << "project_save_as";
    }
    // record_stop moved from Escape to Space: drop the old default like Ctrl+S above
    if (QKeySequence(settings.value("record_stop").toString()) == QKeySequence(Qt::Key_Escape)) {
        settings.remove("record_stop");
    }
    changedDefaults << "record_stop" << "take_split" << "edit_undo" << "edit_redo" << "project_open"
                    << "video_open" << "project_export" << "video_go_start"
                    << "view_fullscreen";

    // A new default must not steal a key the user already gave to another
    // action: that action would silently stop working. Leave the new one unset.
    const QStringList storedActions = settings.childKeys();
    for (const QString &actionId : changedDefaults) {
        if (settings.contains(actionId)) {
            continue;
        }
        const QKeySequence newDefault = defaultShortcut(actionId);
        for (const QString &other : storedActions) {
            if (!sharesKeyByDesign(actionId, other) &&
                QKeySequence(settings.value(other).toString()) == newDefault) {
                settings.setValue(actionId, "none");
                break;
            }
        }
    }

    settings.endGroup();
    settings.setValue("shortcuts_migration_version", 2);
}

QString SettingsManager::theme() const {
    QSettings settings;
    return settings.value("theme", "system").toString();
}

void SettingsManager::setTheme(const QString &theme) {
    QSettings settings;
    settings.setValue("theme", theme);
}

QString SettingsManager::language() const {
    QSettings settings;
    return settings.value("language", "system").toString();
}

void SettingsManager::setLanguage(const QString &language) {
    QSettings settings;
    settings.setValue("language", language);
}

// dubinstante_<code>.qm: the file name is the code, not the language the .ts
// declares inside ("fr_FR", "es_ES"), which names a region
static QString languageCode(const QString &qmPath) {
    const QString file = QFileInfo(qmPath).completeBaseName();
    return file.mid(file.indexOf('_') + 1);
}

QStringList SettingsManager::shippedLanguages() {
    QStringList codes;
    const QStringList files = QDir(":/i18n").entryList({"dubinstante_*.qm"}, QDir::Files);
    for (const QString &file : files)
        codes << languageCode(file);
    return codes;
}

QString SettingsManager::shippedLanguage(const QLocale &locale) {
    // QTranslator walks the locale's UI languages: fr-CA falls back to fr
    QTranslator probe;
    return probe.load(locale, "dubinstante", "_", ":/i18n") ? languageCode(probe.filePath())
                                                             : QString();
}

bool SettingsManager::autoSaveEnabled() const {
    QSettings settings;
    return settings.value("autosave/enabled", true).toBool();
}

void SettingsManager::setAutoSaveEnabled(bool enabled) {
    QSettings settings;
    settings.setValue("autosave/enabled", enabled);
}

int SettingsManager::autoSaveInterval() const {
    QSettings settings;
    return settings.value("autosave/interval", 5).toInt();
}

void SettingsManager::setAutoSaveInterval(int minutes) {
    QSettings settings;
    settings.setValue("autosave/interval", minutes);
}

int SettingsManager::countdownDuration() const {
    QSettings settings;
    return settings.value("countdown", 3).toInt();
}

void SettingsManager::setCountdownDuration(int seconds) {
    QSettings settings;
    settings.setValue("countdown", seconds);
}

int SettingsManager::preRollSeconds() const {
    QSettings settings;
    return settings.value("recording/pre_roll", 2).toInt();
}

void SettingsManager::setPreRollSeconds(int seconds) {
    QSettings settings;
    settings.setValue("recording/pre_roll", seconds);
}

QString SettingsManager::defaultMicrophone() const {
    QSettings settings;
    return settings.value("audio/default_microphone", "").toString();
}

void SettingsManager::setDefaultMicrophone(const QString &micName) {
    QSettings settings;
    settings.setValue("audio/default_microphone", micName);
}

QString SettingsManager::trackMicrophone(int trackIdx) const {
    QSettings settings;
    return settings.value(QString("tracks/mic_%1").arg(trackIdx), "").toString();
}

void SettingsManager::setTrackMicrophone(int trackIdx, const QString &micName) {
    QSettings settings;
    settings.setValue(QString("tracks/mic_%1").arg(trackIdx), micName);
}

QStringList SettingsManager::preferredOutputs() const {
    QSettings settings;
    return settings.value("audio/preferred_outputs").toStringList();
}

void SettingsManager::setPreferredOutputs(const QStringList &outputs) {
    QSettings settings;
    settings.setValue("audio/preferred_outputs", outputs);
}

QString SettingsManager::formatOutputProfile(const QString &label, const QString &deviceName) {
    QString safeLabel = label.trimmed();
    safeLabel.replace('|', '-');
    return safeLabel + "|" + deviceName.trimmed();
}

bool SettingsManager::parseOutputProfile(const QString &raw, QString &label, QString &deviceName) {
    const int sep = raw.indexOf('|');
    if (sep <= 0) {
        return false;
    }
    const QString parsedLabel = raw.left(sep).trimmed();
    const QString parsedDevice = raw.mid(sep + 1).trimmed();
    if (parsedLabel.isEmpty() || parsedDevice.isEmpty()) {
        return false;
    }
    label = parsedLabel;
    deviceName = parsedDevice;
    return true;
}

QString SettingsManager::activeOutputProfile() const {
    QSettings settings;
    return settings.value("audio/active_output_profile", "").toString();
}

void SettingsManager::setActiveOutputProfile(const QString &profileName) {
    QSettings settings;
    settings.setValue("audio/active_output_profile", profileName);
}

bool SettingsManager::expertMode() const {
    QSettings settings;
    return settings.value("expert_mode", false).toBool();
}

void SettingsManager::setExpertMode(bool enabled) {
    QSettings settings;
    settings.setValue("expert_mode", enabled);
}

QStringList SettingsManager::recentProjects() const {
    QSettings settings;
    return settings.value("recent_projects").toStringList();
}

void SettingsManager::addRecentProject(const QString &path) {
    const QString cleaned = path.trimmed();
    if (cleaned.isEmpty()) {
        return;
    }
    const QString normalized = QDir::cleanPath(cleaned);
    QStringList list = recentProjects();
    list.removeAll(normalized);
    list.prepend(normalized);
    constexpr int kMaxRecentProjects = 10;
    while (list.size() > kMaxRecentProjects) {
        list.removeLast();
    }
    QSettings settings;
    settings.setValue("recent_projects", list);
}

void SettingsManager::clearRecentProjects() {
    QSettings settings;
    settings.remove("recent_projects");
}

bool SettingsManager::smpteTimecode() const {
    QSettings settings;
    return settings.value("display/smpte_timecode", false).toBool();
}

void SettingsManager::setSmpteTimecode(bool enabled) {
    QSettings settings;
    settings.setValue("display/smpte_timecode", enabled);
}

bool SettingsManager::rythmoAntiDomino() const {
    QSettings settings;
    return settings.value("rythmo/anti_domino", true).toBool();
}

void SettingsManager::setRythmoAntiDomino(bool enabled) {
    QSettings settings;
    settings.setValue("rythmo/anti_domino", enabled);
}

QKeySequence SettingsManager::defaultShortcut(const QString &actionId) const {
    if (actionId == "video_play_pause") return QKeySequence(Qt::Key_Space);
    if (actionId == "video_frame_back") return QKeySequence(Qt::Key_Left);
    if (actionId == "video_frame_forward") return QKeySequence(Qt::Key_Right);
    if (actionId == "video_seek_back_5s") return QKeySequence(Qt::SHIFT | Qt::Key_Left);
    if (actionId == "video_seek_forward_5s") return QKeySequence(Qt::SHIFT | Qt::Key_Right);
    if (actionId == "record_start") return QKeySequence("Ctrl+R");
    if (actionId == "record_stop") return QKeySequence(Qt::Key_Space);
    if (actionId == "project_save") return QKeySequence(QKeySequence::Save); // Ctrl+S
    if (actionId == "project_save_as") {
        // Qt only binds SaveAs on GNOME and macOS: empty on KDE and Windows
        const QKeySequence saveAs(QKeySequence::SaveAs);
        return saveAs.isEmpty() ? QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S) : saveAs;
    }
    if (actionId == "audio_volume_up") return QKeySequence(Qt::Key_Up);
    if (actionId == "audio_volume_down") return QKeySequence(Qt::Key_Down);
    if (actionId == "audio_volume_mute") return QKeySequence("M");
    if (actionId == "take_split") return QKeySequence("S");
    if (actionId == "edit_undo") return QKeySequence(QKeySequence::Undo);
    if (actionId == "edit_redo") return QKeySequence(QKeySequence::Redo);
    if (actionId == "project_open") return QKeySequence(QKeySequence::Open);
    if (actionId == "video_open") return QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_O);
    if (actionId == "project_export") return QKeySequence(Qt::CTRL | Qt::Key_E);
    if (actionId == "video_go_start") return QKeySequence(Qt::Key_Home);
    if (actionId == "view_fullscreen") {
        const QKeySequence fullScreen(QKeySequence::FullScreen);
        return fullScreen.isEmpty() ? QKeySequence(Qt::Key_F11) : fullScreen;
    }
    return QKeySequence();
}

// Space plays and pauses, and stops a take while recording: the stop shortcut
// only fires during a take and hands the key back otherwise.
bool SettingsManager::sharesKeyByDesign(const QString &a, const QString &b) {
    const QStringList pair = {"video_play_pause", "record_stop"};
    return a != b && pair.contains(a) && pair.contains(b);
}

QKeySequence SettingsManager::shortcut(const QString &actionId) const {
    QSettings settings;
    if (!settings.contains("shortcuts/" + actionId)) {
        return defaultShortcut(actionId);
    }
    QString val = settings.value("shortcuts/" + actionId).toString();
    if (val == "none" || val.isEmpty()) {
        return QKeySequence();
    }
    return QKeySequence(val);
}

void SettingsManager::setShortcut(const QString &actionId, const QKeySequence &sequence) {
    QSettings settings;
    if (sequence.isEmpty()) {
        settings.setValue("shortcuts/" + actionId, "none");
    } else {
        settings.setValue("shortcuts/" + actionId, sequence.toString());
    }
}
