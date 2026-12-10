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
    arguments.process(app);

    tubecity::MainViewModel viewModel;
    const auto storage = arguments.isSet(smokeTest) || arguments.isSet(renderCheck)
        ? tubecity::RideViewModel::Storage::Memory : tubecity::RideViewModel::Storage::Local;
    tubecity::ui::MainWindow window(viewModel, storage);
    window.show();
    if (arguments.isSet(smokeTest)) {
        QTimer::singleShot(0, &app, [&] { app.exit(window.smokeTest() ? 0 : 1); });
    } else if (arguments.isSet(renderCheck)) {
        QTimer::singleShot(0, &app, [&] { window.startRenderCheck(arguments.value(renderCheck)); });
    }
    return app.exec();
}
