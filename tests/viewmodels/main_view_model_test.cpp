#include <tubecity/main_view_model.hpp>
#include <tubecity/version.hpp>

#include <catch2/catch_session.hpp>
#include <catch2/catch_test_macros.hpp>

#include <QCoreApplication>

TEST_CASE("main view model exposes the draft profile and wraps preview lanes")
{
    tubecity::MainViewModel viewModel;
    CHECK(viewModel.version().toStdString() == tubecity::version());
    CHECK(viewModel.status().isEmpty());
    CHECK(viewModel.lengthMeters() == 32960);
    CHECK(viewModel.laneCount() == 8);
    CHECK(viewModel.junctions().size() == 24);
    CHECK(viewModel.pills().size() == 96);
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

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    return Catch::Session().run(argc, argv);
}
