#include "main_window.hpp"

#include <tubecity/main_view_model.hpp>

#include <titania/application.hpp>

#include <QApplication>
#include <QCommandLineParser>
#include <QTimer>

int main(int argc, char* argv[])
{
    const titania::AppIdentity identity{
        QStringLiteral("Tube City"),
        QStringLiteral("Titania.TubeCity"),
        tubecity::MainViewModel::applicationVersion(),
        QStringLiteral("MIT"),
    };
    titania::prepareProcess(identity);
    QApplication app(argc, argv);
    titania::initialize(app, identity);

    QCommandLineParser arguments;
    arguments.addHelpOption();
    arguments.addVersionOption();
    QCommandLineOption smokeTest(QStringLiteral("smoke-test"));
    smokeTest.setFlags(QCommandLineOption::HiddenFromHelp);
    arguments.addOption(smokeTest);
    QCommandLineOption renderCheck(QStringLiteral("render-check"), QStringLiteral("Write a 3D performance report."),
        QStringLiteral("report"));
    renderCheck.setFlags(QCommandLineOption::HiddenFromHelp);
    arguments.addOption(renderCheck);
    QCommandLineOption playthrough(QStringLiteral("playthrough-report"), QString{}, QStringLiteral("report"));
    playthrough.setFlags(QCommandLineOption::HiddenFromHelp);
    arguments.addOption(playthrough);
    QCommandLineOption districtPreview(QStringLiteral("district-preview"),
        QStringLiteral("Open a temporary ride in district 1–4 or the terminal (5)."), QStringLiteral("district"), QStringLiteral("1"));
    districtPreview.setFlags(QCommandLineOption::HiddenFromHelp);
    arguments.addOption(districtPreview);
    arguments.process(app);

    bool validDistrict = false;
    const int district = arguments.value(districtPreview).toInt(&validDistrict);
    if (!validDistrict || district < 1 || district > 5) {
        return 2;
    }
    tubecity::MainViewModel viewModel;
    const auto storage = arguments.isSet(smokeTest) || arguments.isSet(renderCheck) || arguments.isSet(districtPreview)
        || arguments.isSet(playthrough)
        ? tubecity::RideViewModel::Storage::Memory : tubecity::RideViewModel::Storage::Local;
    tubecity::ui::MainWindow window(viewModel, storage);
    if (arguments.isSet(smokeTest) || arguments.isSet(renderCheck) || arguments.isSet(playthrough)
        || arguments.isSet(districtPreview)) {
        window.setAttribute(Qt::WA_ShowWithoutActivating);
    }
    window.show();
    if (arguments.isSet(smokeTest)) {
        QTimer::singleShot(0, &app, [&] { app.exit(window.smokeTest() ? 0 : 1); });
    } else if (arguments.isSet(playthrough)) {
        QTimer::singleShot(0, &app, [&] { window.startPlaythrough(arguments.value(playthrough)); });
    } else if (arguments.isSet(renderCheck) || arguments.isSet(districtPreview)) {
        QTimer::singleShot(0, &app, [&] { window.startRenderCheck(arguments.value(renderCheck), district - 1); });
    }
    return app.exec();
}
