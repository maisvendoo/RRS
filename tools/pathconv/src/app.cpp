#include        "app.h"
#include        "translator.h"

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
Application::Application(int argc, char *argv[])
    : QCoreApplication (argc, argv)
{

}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
Application::~Application()
{

}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
int Application::exec()
{
    QString routeDir = "";
    QString outputDir;
    QString errorMessage = "";

    switch (parseCommandLine(routeDir, outputDir, errorMessage))
    {

    case CommandLineOK:
        {
            Translator translator;
            return translator.process(routeDir, outputDir) ? 0 : 1;
        }

    case CommandLineHelp:

        parser.showHelp();

    case CommandLineVersion:

        return 0;

    case CommandLineError:

        fputs(qPrintable(errorMessage), stderr);
        fputs("\n", stderr);
        return -1;
    }

    return 0;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
CommandLineResult Application::parseCommandLine(QString &route_dir, QString &output_dir, QString &errorMessage)
{
    QCommandLineOption optHelp = parser.addHelpOption();
    QCommandLineOption optVersion = parser.addVersionOption();

    QCommandLineOption optRouteDir(QStringList() << "r" << "route",
                                   QCoreApplication::translate("main", "Path to route's directory"),
                                   QCoreApplication::translate("main", "route directory path"));

    QCommandLineOption outputOption(QStringList() << "o" << "output-route",
        "Directory for a translated copy", "directory");
    parser.addOption(outputOption);
    parser.addOption(optRouteDir);

    if (!parser.parse(this->arguments()))
    {
        errorMessage = parser.errorText();
        return CommandLineError;
    }

    if (parser.isSet(optHelp))
        return CommandLineHelp;

    if (parser.isSet(optVersion))
        return CommandLineVersion;

    if (parser.isSet(optRouteDir))
    {
        route_dir = parser.value(optRouteDir);
    }

    output_dir = parser.value(outputOption);
    if (route_dir.isEmpty())
    {
        errorMessage = "A route directory is required.";
        return CommandLineError;
    }
    return CommandLineOK;
}
