#ifndef OCEANEYE_TESTENV_H
#define OCEANEYE_TESTENV_H

#include <QCoreApplication>
#include <QDir>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest/QtTest>

#include "util/settings.h"

// Gives a test binary its own throwaway settings store, configured the same
// way main() configures the real app, so tests never read or overwrite the
// user's ~/.oceaneye settings (recent projects list, global preferences).
inline void setUpIsolatedSettings(const QTemporaryDir& settingsDir) {
    QVERIFY2(settingsDir.isValid(), "could not create a temporary settings directory");

    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setOrganizationName("oceaneye");
    QCoreApplication::setOrganizationDomain("oceaneye");
    QCoreApplication::setApplicationName("oceaneye");

    auto format = registerYAMLFormat();
    QSettings::setPath(format, QSettings::Scope::UserScope, settingsDir.path());
    QSettings::setDefaultFormat(format);

    QSettings settings {QSettings::Scope::UserScope};
    QVERIFY2(settings.fileName().startsWith(settingsDir.path()),
             qPrintable("settings are not isolated: " + settings.fileName()));
}

inline void clearProjectList() {
    QSettings settings {QSettings::Scope::UserScope};
    settings.beginWriteArray("projects");
    settings.remove("");
    settings.endArray();
    settings.sync();
}

#endif // OCEANEYE_TESTENV_H
