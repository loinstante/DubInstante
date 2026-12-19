#ifndef SETTINGSMANAGER_H
#define SETTINGSMANAGER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QSettings>
#include <QKeySequence>
#include <QLocale>

/**
 * @class SettingsManager
 * @brief Singleton class to handle persistent application settings using QSettings.
 */
class SettingsManager : public QObject {
    Q_OBJECT

public:
    static SettingsManager& instance();

    // Theme: "light", "dark", "system"
    QString theme() const;
    void setTheme(const QString &theme);

    // Language: "system" or a shipped translation code ("fr", "pt_BR"...)
    QString language() const;
    void setLanguage(const QString &language);
    /// Codes of the translations compiled into the resources
    static QStringList shippedLanguages();
    /// Shipped translation the locale resolves to, or empty (English source)
    static QString shippedLanguage(const QLocale &locale);

    // Auto-save config
    bool autoSaveEnabled() const;
    void setAutoSaveEnabled(bool enabled);
    
    int autoSaveInterval() const; // in minutes
    void setAutoSaveInterval(int minutes);

    // Countdown before recording (in seconds: 0, 3, 5)
    int countdownDuration() const;
    void setCountdownDuration(int seconds);

    // Playback starts this long before the punch-in point when recording
    int preRollSeconds() const;
    void setPreRollSeconds(int seconds);

    // Default global microphone
    QString defaultMicrophone() const;
    void setDefaultMicrophone(const QString &micName);

    // Track-specific persistent microphone mapping
    QString trackMicrophone(int trackIdx) const;
    void setTrackMicrophone(int trackIdx, const QString &micName);

    // Preferred output profiles: format "Label|DeviceName"
    QStringList preferredOutputs() const;
    void setPreferredOutputs(const QStringList &outputs);
    static QString formatOutputProfile(const QString &label, const QString &deviceName);
    static bool parseOutputProfile(const QString &raw, QString &label, QString &deviceName);

    // Active output device name
    QString activeOutputProfile() const;
    void setActiveOutputProfile(const QString &profileName);

    // Expert mode persistence
    bool expertMode() const;
    void setExpertMode(bool enabled);

    // Recent projects (.dbi / .zip), newest first, capped at 10 entries
    QStringList recentProjects() const;
    void addRecentProject(const QString &path);
    void clearRecentProjects();

    // Display / editing preferences
    bool smpteTimecode() const;
    void setSmpteTimecode(bool enabled);

    bool rythmoAntiDomino() const;
    void setRythmoAntiDomino(bool enabled);

    // Shortcuts management
    QKeySequence shortcut(const QString &actionId) const;
    void setShortcut(const QString &actionId, const QKeySequence &sequence);
    QKeySequence defaultShortcut(const QString &actionId) const;
    /// Two actions allowed on the same key: the settings do not report it as a conflict
    static bool sharesKeyByDesign(const QString &a, const QString &b);

private:
    explicit SettingsManager(QObject *parent = nullptr);
    ~SettingsManager() override = default;

    SettingsManager(const SettingsManager&) = delete;
    SettingsManager& operator=(const SettingsManager&) = delete;

    // One-time migration of shortcuts whose default value changed between versions
    void migrateLegacyShortcuts();
};

#endif // SETTINGSMANAGER_H
