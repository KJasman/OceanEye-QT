#include <QtTest/QtTest>
#include "core/mainwindow.h"
#include "core/welcomewindow.h"
#include "testenv.h"

// Paths to the read-only fixtures, supplied by tests/CMakeLists.txt.
#ifndef OCEANEYE_TEST_MODEL
#error "OCEANEYE_TEST_MODEL must be defined"
#endif
#ifndef OCEANEYE_TEST_VIDEO
#error "OCEANEYE_TEST_VIDEO must be defined"
#endif

class MainWindowTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir settingsDir;
    std::unique_ptr<QTemporaryDir> projectDir;
    std::shared_ptr<Project> project;
    std::unique_ptr<MainWindow> mainWindow;

private slots:
    void initTestCase();
    void init();
    void cleanup();
    void testConstructor();
    void testLoadModel();
    void testFilterDeadVideo();
};

void MainWindowTest::initTestCase() {
    setUpIsolatedSettings(settingsDir);
}

void MainWindowTest::init() {
    // Every test gets a fresh, empty project directory.
    projectDir = std::make_unique<QTemporaryDir>();
    QVERIFY(projectDir->isValid());

    WelcomeWindow welcomeWindow(project);
    welcomeWindow.loadProjectFromPath(projectDir->path());
    QVERIFY(project != nullptr);

    mainWindow = std::make_unique<MainWindow>(project);
}

void MainWindowTest::cleanup() {
    mainWindow.reset();
    project.reset();
    projectDir.reset();
}

void MainWindowTest::testConstructor() {
    QVERIFY(mainWindow->ui != nullptr);
    QVERIFY(mainWindow->currentProject == project);
}

void MainWindowTest::testLoadModel() {
    QVERIFY(!project->isModelLoaded());

    mainWindow->loadModel(OCEANEYE_TEST_MODEL);

    QVERIFY(project->isModelLoaded());
    QVERIFY(project->model->loaded);
    QCOMPARE(project->settings.value("Model Path").toString(), QString(OCEANEYE_TEST_MODEL));
}

void MainWindowTest::testFilterDeadVideo() {
    mainWindow->loadModel(OCEANEYE_TEST_MODEL);
    QVERIFY(project->isModelLoaded());

    // Must be set before slicing starts: the slicer reads it per frame.
    project->settings.setValue("Automatically Filter Dead Video", true);

    QSignalSpy spy(&mainWindow->videoSlicer, &VideoSlicer::doneSlicing);
    QVERIFY(spy.isValid());

    mainWindow->addMedia({OCEANEYE_TEST_VIDEO});

    QVERIFY2(spy.wait(120000), "video slicing did not finish within 120 s");

    // Only frames with at least one detection are kept.
    qInfo() << "Frames kept after filtering:" << project->media.size();
    QCOMPARE(project->media.size(), qsizetype(13));
}

QTEST_MAIN(MainWindowTest)
#include "test_mainwindow.moc"
