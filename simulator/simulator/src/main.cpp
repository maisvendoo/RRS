//------------------------------------------------------------------------------
//
//      Main train simulation program
//      (c) maisvendoo, 01/09/2018
//      Devloper: Dmitry Pritykin
//
//------------------------------------------------------------------------------
/*!
 * \file
 * \brief Main train simulation program
 * \copyright maisvendoo
 * \author Dmitry Pritykin
 * \date 01/09/2018
 */

#include    <main.h>
#include    <crash-handler.h>
#include    <sim-journal.h>
#include    <filesystem.h>

/*!
 * \fn
 * \brief Program entry point
 */
//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
int main(int argc, char *argv[])
{
    const FileSystem &fs = FileSystem::getInstance();
    const std::string crash_log = fs.combinePath(fs.getLogsDir(), "simulator-crash.log");
    setup_crash_handler(crash_log.c_str());
    init_journal();

    AppCore app(argc, argv);

    if (!app.init())
        return -1;
    else
        return app.exec();
}
