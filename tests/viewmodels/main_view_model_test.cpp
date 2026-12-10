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

TEST_CASE("main view model exposes the full course with red pickups")
{
    tubecity::MainViewModel viewModel;
    CHECK(viewModel.version().toStdString() == tubecity::version());
    CHECK(viewModel.status().isEmpty());
    CHECK(viewModel.lengthMeters() == 49440);
    CHECK(viewModel.laneCount() == 8);
    CHECK(viewModel.junctions().size() == 24);
    REQUIRE(viewModel.pills().size() == 25);
    for (const auto& pill : viewModel.pills()) {
        CHECK(pill.kind == 3);
    }
}

TEST_CASE("a completed ride produces independent score and time records")
{
    using Model = tubecity::RideViewModel;
    Model ride(Model::Storage::Memory);
    ride.start();
    CHECK(ride.state() == Model::State::Ready);
    CHECK_FALSE(ride.frame().pillAvailable(0));
    CHECK_FALSE(ride.frame().pillAvailable(1));
    CHECK_FALSE(ride.frame().pillAvailable(2));
    CHECK(ride.frame().pillAvailable(3));
    const auto atDeparture = ride.frame().distance;
    ride.selectLane(4);
    CHECK(ride.frame().lane == 4);
    CHECK(ride.frame().roll == 4);
    ride.advance(120);
    CHECK(ride.frame().distance == atDeparture);
    CHECK(ride.frame().time == 0);
    ride.selectLane(0);
    ride.resume();
    ride.advance(120);
    ride.pause();
    const auto beforePause = ride.frame().time;
    ride.advance(120);
    CHECK(ride.frame().time == beforePause);
    CHECK(ride.records().fastestMs == 0);
    ride.resume();
    for (int second = 0; second < 2000 && ride.state() == Model::State::Running; ++second) {
        ride.advance(120);
    }
    REQUIRE(ride.state() == Model::State::Finished);
    CHECK(ride.frame().distance == 49365);
    CHECK(ride.frame().collected == 0);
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

TEST_CASE("practice starts at the chosen approach and never updates records")
{
    using Model = tubecity::RideViewModel;
    Model ride(Model::Storage::Memory);
    ride.startPractice(23);
    REQUIRE(ride.state() == Model::State::Ready);
    CHECK(ride.practiceJunction() == 23);
    CHECK(ride.frame().distance == 47260);
    CHECK(ride.frame().time == 0);
    CHECK(ride.frame().score == 0);
    CHECK(ride.frame().junction == 23);
    ride.selectLane(3);
    ride.resume();
    for (int second = 0; second < 180 && ride.state() == Model::State::Running; ++second) {
        ride.advance(120);
    }
    REQUIRE(ride.state() == Model::State::Finished);
    CHECK(ride.records().highestScore == 0);
    CHECK(ride.records().fastestMs == 0);
    ride.start();
    CHECK_FALSE(ride.practiceJunction().has_value());
    CHECK(ride.frame().distance == 36);
}

TEST_CASE("the ride only advertises pills that can change its tally")
{
    using Model = tubecity::RideViewModel;
    Model ride(Model::Storage::Memory);
    ride.start();
    ride.enableCoursePilot();
    ride.resume();
    for (int step = 0; step < 2000 && ride.frame().junction < 7 && ride.state() == Model::State::Running; ++step) {
        ride.advance(12);
    }
    REQUIRE(ride.frame().junction == 7);
    REQUIRE(ride.frame().targetSpeed == 5);
    REQUIRE(ride.frame().multiplier == 16);
    CHECK_FALSE(ride.frame().pillAvailable(0));
    CHECK_FALSE(ride.frame().pillAvailable(1));
    CHECK_FALSE(ride.frame().pillAvailable(2));
    CHECK_FALSE(ride.frame().pillAvailable(3));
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
    previous.setValue(QStringLiteral("records/expanded-course-3/result"), QVariantMap{
        {QStringLiteral("score"), 999999998}, {QStringLiteral("timeMs"), 2},
    });
    previous.setValue(QStringLiteral("records/expanded-course-4/result"), QVariantMap{
        {QStringLiteral("score"), 999999997}, {QStringLiteral("timeMs"), 3},
    });
    previous.setValue(QStringLiteral("records/expanded-course-5/result"), QVariantMap{
        {QStringLiteral("score"), 999999996}, {QStringLiteral("timeMs"), 4},
    });
    previous.setValue(QStringLiteral("records/expanded-course-6/result"), QVariantMap{
        {QStringLiteral("score"), 999999995}, {QStringLiteral("timeMs"), 5},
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
    original.resume();
    for (int second = 0; second < 2000 && original.state() == Model::State::Running; ++second) {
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
    CHECK(restored.previousRecords()[2].fastestMs == 2);
    CHECK(restored.previousRecords()[3].fastestMs == 3);
    CHECK(restored.previousRecords()[4].fastestMs == 4);
    CHECK(restored.previousRecords()[5].fastestMs == 5);
}

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    return Catch::Session().run(argc, argv);
}
