// CHECK-based tests for SettingsManager shortcut defaults + shortcut migrations.
// Build: cmake --build build --target test_settingsmanager && ./build/test_settingsmanager
// Headless: QT_QPA_PLATFORM=offscreen ./build/test_settingsmanager

#include "SettingsManager.h"

#include <QGuiApplication>
#include <QKeySequence>
#include <QSettings>
#include <QTemporaryDir>

#include "check.h"
#include <cstdio>

int main(int argc, char *argv[]) {
  // QKeySequence::Save/SaveAs resolve through the platform theme, which
  // needs a QGuiApplication (a plain QCoreApplication segfaults here).
  QGuiApplication app(argc, argv);

  QTemporaryDir tempDir;
  CHECK(tempDir.isValid());
  QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, tempDir.path());
  QSettings::setDefaultFormat(QSettings::IniFormat);
  QCoreApplication::setOrganizationName("DubInstanteTest");
  QCoreApplication::setApplicationName("SettingsManagerTest");

  // Existing profile, written before SettingsManager::instance() runs the
  // migration: record_stop still on the old Ctrl+S default, and the user gave
  // Ctrl+Shift+S (the new "Save as" default) to mute.
  {
    QSettings raw;
    raw.setValue("shortcuts/record_stop", QKeySequence("Ctrl+S").toString());
    raw.setValue("shortcuts/audio_volume_mute", QKeySequence("Ctrl+Shift+S").toString());
    // Saved by the settings dialog: shares Space with record_stop by design
    raw.setValue("shortcuts/video_play_pause", QKeySequence(Qt::Key_Space).toString());
    // Home, the later "go to start" default, already taken by the user
    raw.setValue("shortcuts/video_frame_back", QKeySequence(Qt::Key_Home).toString());
  }

  SettingsManager &sm = SettingsManager::instance();

  // Literal sequences, not the StandardKey enums: SaveAs is empty on offscreen,
  // KDE and Windows, which an enum-to-enum comparison would not catch.
  CHECK(sm.defaultShortcut("record_stop") == QKeySequence(Qt::Key_Space));
  CHECK(sm.defaultShortcut("project_save") == QKeySequence("Ctrl+S"));
  CHECK(sm.defaultShortcut("project_save_as") == QKeySequence("Ctrl+Shift+S"));

  QSettings raw;

  // The stale Ctrl+S override is gone: record_stop falls back to Space, which
  // play/pause holding it does not block.
  CHECK(!raw.contains("shortcuts/record_stop"));
  CHECK(sm.shortcut("record_stop") == QKeySequence(Qt::Key_Space));
  CHECK(SettingsManager::sharesKeyByDesign("record_stop", "video_play_pause"));
  CHECK(!SettingsManager::sharesKeyByDesign("record_stop", "audio_volume_mute"));

  // Ctrl+S was freed before the collision check, so project_save keeps it.
  CHECK(!raw.contains("shortcuts/project_save"));
  CHECK(sm.shortcut("project_save") == QKeySequence("Ctrl+S"));

  // Ctrl+Shift+S stays with mute; "Save as" was explicitly left unassigned.
  CHECK(sm.shortcut("audio_volume_mute") == QKeySequence("Ctrl+Shift+S"));
  CHECK(raw.value("shortcuts/project_save_as").toString() == "none");
  CHECK(sm.shortcut("project_save_as").isEmpty());

  // Shortcuts added in version 2 get their default unless the user holds the key
  CHECK(sm.shortcut("video_frame_back") == QKeySequence(Qt::Key_Home));
  CHECK(raw.value("shortcuts/video_go_start").toString() == "none");
  CHECK(sm.shortcut("video_go_start").isEmpty());
  CHECK(sm.shortcut("project_export") == QKeySequence("Ctrl+E"));
  CHECK(sm.shortcut("video_open") == QKeySequence("Ctrl+Shift+O"));

  CHECK(raw.value("shortcuts_migration_version").toInt() == 2);

  // Recent projects: newest first, deduplicated, capped at 10, clearable
  CHECK(sm.recentProjects().isEmpty());
  for (int i = 1; i <= 12; ++i) {
    sm.addRecentProject(QString("/tmp/project_%1.dbi").arg(i));
  }
  const QStringList recent = sm.recentProjects();
  CHECK(recent.size() == 10);
  CHECK(recent.first() == "/tmp/project_12.dbi");
  CHECK(recent.last() == "/tmp/project_3.dbi");

  sm.addRecentProject("/tmp/project_5.dbi");
  CHECK(sm.recentProjects().size() == 10);
  CHECK(sm.recentProjects().first() == "/tmp/project_5.dbi");
  CHECK(sm.recentProjects().count("/tmp/project_5.dbi") == 1);

  sm.addRecentProject("   ");
  CHECK(sm.recentProjects().size() == 10);

  sm.clearRecentProjects();
  CHECK(sm.recentProjects().isEmpty());

  // Display / editing preferences defaults and persistence
  CHECK(!sm.smpteTimecode());
  sm.setSmpteTimecode(true);
  CHECK(sm.smpteTimecode());

  CHECK(sm.rythmoAntiDomino());
  sm.setRythmoAntiDomino(false);
  CHECK(!sm.rythmoAntiDomino());

  // Output profile formatting & parsing (safe against '|' in label or device name)
  {
    const QString normal = SettingsManager::formatOutputProfile("Studio", "USB DAC");
    CHECK(normal == "Studio|USB DAC");
    QString label, dev;
    CHECK(SettingsManager::parseOutputProfile(normal, label, dev));
    CHECK(label == "Studio" && dev == "USB DAC");

    const QString pipeInLabel = SettingsManager::formatOutputProfile("A|B", "Headphones");
    CHECK(pipeInLabel == "A-B|Headphones");
    CHECK(SettingsManager::parseOutputProfile(pipeInLabel, label, dev));
    CHECK(label == "A-B" && dev == "Headphones");

    const QString pipeInDevice = SettingsManager::formatOutputProfile("Desk", "Line|Out 1/2");
    CHECK(SettingsManager::parseOutputProfile(pipeInDevice, label, dev));
    CHECK(label == "Desk" && dev == "Line|Out 1/2");

    CHECK(!SettingsManager::parseOutputProfile("", label, dev));
    CHECK(!SettingsManager::parseOutputProfile("NoSeparator", label, dev));
    CHECK(!SettingsManager::parseOutputProfile("|OnlyDevice", label, dev));
    CHECK(!SettingsManager::parseOutputProfile("OnlyLabel|", label, dev));
    CHECK(!SettingsManager::parseOutputProfile("  |  ", label, dev));
  }

  printf("test_settingsmanager: OK\n");
  return 0;
}
