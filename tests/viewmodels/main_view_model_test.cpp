#include <tubecity/main_view_model.hpp>
#include <tubecity/ride_view_model.hpp>
#include <tubecity/version.hpp>

#include <catch2/catch_session.hpp>
#include <catch2/catch_test_macros.hpp>

#include <QCoreApplication>
#include <QEventLoop>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>

TEST_CASE("main view model exposes the draft profile and wraps preview lanes")
{
    tubecity::MainViewModel viewModel;
    CHECK(viewModel.version().toStdString() == tubecity::version());
    CHECK(viewModel.status().isEmpty());
    CHECK(viewModel.lengthMeters() == 49440);
    CHECK(viewModel.laneCount() == 8);
    CHECK(viewModel.junctions().size() == 24);
    CHECK(viewModel.pills().size() == 125);
    viewModel.roll(-1);
    CHECK(viewModel.lane() == 7);
    viewModel.roll(1);
    CHECK(viewModel.lane() == 0);
}

TEST_CASE("pill preview changes the shared Rust tally")
{
    using Pill = tubecity::MainViewModel::PillKind;
    tubecity::MainViewModel viewModel;
    const auto baseTally = viewModel.pointsPerMeter();
    viewModel.tryPill(Pill::Faster);
    CHECK(viewModel.speed() == 1.5);
    CHECK(viewModel.pointsPerMeter() > baseTally);
    viewModel.tryPill(Pill::Points);
    CHECK(viewModel.pointsMultiplier() == 2);
    viewModel.tryPill(Pill::Reset);
    CHECK(viewModel.speed() == 1);
    CHECK(viewModel.pointsMultiplier() == 2);
}

TEST_CASE("a completed ride produces independent score and time records")
{
    using Model = tubecity::RideViewModel;
    Model ride(Model::Storage::Memory);
    ride.start();
    ride.advance(120);
    ride.pause();
    const auto beforePause = ride.frame().time;
    ride.advance(120);
    CHECK(ride.frame().time == beforePause);
    CHECK(ride.records().fastestMs == 0);
    ride.resume();
    for (int second = 0; second < 1500 && ride.state() == Model::State::Running; ++second) {
        ride.advance(120);
    }
    REQUIRE(ride.state() == Model::State::Finished);
    CHECK(ride.frame().distance == 49365);
    CHECK(ride.frame().collected == 1);
    CHECK(ride.records().highestScore > 0);
    CHECK(ride.records().fastestMs > 0);
    CHECK(ride.newRecords().score);
    CHECK(ride.newRecords().time);

    auto records = ride.records();
    const auto firstTime = records.fastestMs;
    const auto firstScore = records.highestScore;
    const auto betterScore = records.observe(firstScore + 1, firstTime + 1000);
    CHECK(betterScore.score);
    CHECK_FALSE(betterScore.time);
    const auto betterTime = records.observe(firstScore - 1, firstTime - 1000);
    CHECK_FALSE(betterTime.score);
    CHECK(betterTime.time);
    CHECK(records.highestScore == firstScore + 1);
    CHECK(records.fastestMs == firstTime - 1000);
}

TEST_CASE("a finished ride saves both records and restores them in a new model")
{
    using Model = tubecity::RideViewModel;
    const QTemporaryDir storage;
    REQUIRE(storage.isValid());
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setOrganizationName(QStringLiteral("Tube City Test"));
    QCoreApplication::setApplicationName(QStringLiteral("Ride Records"));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, storage.path());
    QSettings previous;
    previous.setValue(QStringLiteral("records/expanded-course-1/result"), QVariantMap{
        {QStringLiteral("score"), 999999999}, {QStringLiteral("timeMs"), 1},
    });
    previous.sync();

    Model original(Model::Storage::Local);
    QEventLoop writeLoop;
    bool saved = false;
    bool error = false;
    QObject::connect(&original, &Model::recordWriteFailed, &writeLoop, [&] { error = true; });
    QObject::connect(&original, &Model::recordWritesFinished, &writeLoop, [&] {
        saved = true;
        writeLoop.quit();
    });
    original.start();
    for (int second = 0; second < 1500 && original.state() == Model::State::Running; ++second) {
        original.advance(120);
    }
    REQUIRE(original.state() == Model::State::Finished);
    QTimer::singleShot(4000, &writeLoop, &QEventLoop::quit);
    writeLoop.exec();
    REQUIRE(saved);
    REQUIRE_FALSE(error);

    Model restored(Model::Storage::Local);
    QEventLoop readLoop;
    QObject::connect(&restored, &Model::recordsChanged, &readLoop, &QEventLoop::quit);
    QTimer::singleShot(4000, &readLoop, &QEventLoop::quit);
    readLoop.exec();
    CHECK(restored.records().highestScore == original.records().highestScore);
    CHECK(restored.records().fastestMs == original.records().fastestMs);
    CHECK(restored.records().fastestMs > 0);
    CHECK(restored.records().highestScore < restored.previousRecords()[0].highestScore);
    CHECK(restored.records().fastestMs > restored.previousRecords()[0].fastestMs);
    CHECK(restored.previousRecords()[0].fastestMs == 1);
}

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    return Catch::Session().run(argc, argv);
}
