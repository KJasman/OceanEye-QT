#include <QtTest/QtTest>
#include "core/welcomewindow.h"
#include "testenv.h"

class WelcomeWindowTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir settingsDir;
    QTemporaryDir projectDir;

private slots:
    void initTestCase();
    void init();
    void testConstructor();
    void testSaveProjectPaths();
    void testLoadProjectPaths();
    void testLoadProjectFromPath();
};

void WelcomeWindowTest::initTestCase() {
    setUpIsolatedSettings(settingsDir);
    QVERIFY(projectDir.isValid());
}

void WelcomeWindowTest::init() {
    clearProjectList();
}

void WelcomeWindowTest::testConstructor() {
    std::shared_ptr<Project> project;
    WelcomeWindow welcomeWindow(project);

    QVERIFY(welcomeWindow.getUI() != nullptr);
    QVERIFY(welcomeWindow.getCurrentProject() == project);
}

void WelcomeWindowTest::testSaveProjectPaths() {
    std::shared_ptr<Project> project;
    WelcomeWindow welcomeWindow(project);

    welcomeWindow.projects = {"test_path1", "test_path2"};
    welcomeWindow.saveProjectPaths();

    QSettings settings {QSettings::Scope::UserScope};
    QCOMPARE(settings.beginReadArray("projects"), 2);
    settings.setArrayIndex(0);
    QCOMPARE(settings.value("path").toString(), QString("test_path1"));
    settings.setArrayIndex(1);
    QCOMPARE(settings.value("path").toString(), QString("test_path2"));
    settings.endArray();
}

void WelcomeWindowTest::testLoadProjectPaths() {
    std::shared_ptr<Project> project;
    WelcomeWindow welcomeWindow(project);

    welcomeWindow.loadProjectPaths();
    QCOMPARE(welcomeWindow.getProjects().size(), size_t(0));

    welcomeWindow.projects = {"older_project", "newer_project"};
    welcomeWindow.saveProjectPaths();
    welcomeWindow.loadProjectPaths();

    // The list is shown most recently opened first.
    const std::vector<QString> expected {"newer_project", "older_project"};
    QCOMPARE(welcomeWindow.getProjects(), expected);

    clearProjectList();
    welcomeWindow.loadProjectPaths();
    QCOMPARE(welcomeWindow.getProjects().size(), size_t(0));
}

void WelcomeWindowTest::testLoadProjectFromPath() {
    std::shared_ptr<Project> project;
    WelcomeWindow welcomeWindow(project);

    QSignalSpy spy(&welcomeWindow, &WelcomeWindow::projectOpened);

    welcomeWindow.loadProjectFromPath(projectDir.path());

    QVERIFY(welcomeWindow.getCurrentProject() != nullptr);
    QCOMPARE(welcomeWindow.getCurrentProject()->projectPath, projectDir.path());
    QCOMPARE(spy.count(), 1);

    // Opening a project records it in the recent-projects list.
    QSettings settings {QSettings::Scope::UserScope};
    QCOMPARE(settings.beginReadArray("projects"), 1);
    settings.setArrayIndex(0);
    QCOMPARE(settings.value("path").toString(), projectDir.path());
    settings.endArray();
}

QTEST_MAIN(WelcomeWindowTest)
#include "test_welcomewindow.moc"
