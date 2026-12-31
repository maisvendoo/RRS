#include "filesystem.h"

#include <QCoreApplication>
#ifndef _WIN32
#include <QDir>
#include <QFile>
#include <QFileInfo>
#endif

#ifndef _WIN32
namespace
{

//------------------------------------------------------------------------------
// Каталог изменяемых данных пользователя (логи, скриншоты, настройки).
//------------------------------------------------------------------------------
QString rrsStateDir()
{
    QString base = qEnvironmentVariable("XDG_DATA_HOME");
    if (base.isEmpty())
    {
        base = QDir::homePath() + "/.local/share";
    }
    return QDir(base + "/rrs").absolutePath();
}

//------------------------------------------------------------------------------
// Готовит пользовательский каталог конфигурации: изменяемые файлы
// копируются из установленного каталога cfg, остальные подключаются
// символическими ссылками, чтобы обновления пакета были видны сразу.
//------------------------------------------------------------------------------
QString prepareUserConfigDir(const QString &installed_cfg)
{
    const QString user_cfg = rrsStateDir() + "/cfg";
    QDir().mkpath(user_cfg);

    const QStringList writable = {
        "launcher.xml",
        "settings.xml",
        "gui-settings.xml"
    };

    QDir src(installed_cfg);
    if (!src.exists())
    {
        return user_cfg;
    }

    const QStringList entries = src.entryList(
        QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System);

    for (const QString &name : entries)
    {
        const QString src_path = src.filePath(name);
        const QString dst_path = QDir(user_cfg).filePath(name);
        const QFileInfo dst_info(dst_path);
        if (dst_info.exists() || dst_info.isSymLink())
        {
            continue;
        }

        if (writable.contains(name) && QFileInfo(src_path).isFile())
        {
            if (!QFile::copy(src_path, dst_path))
            {
                QFile::link(src_path, dst_path);
            }
        }
        else
        {
            if (!QFile::link(src_path, dst_path))
            {
                QFile::copy(src_path, dst_path);
            }
        }
    }

    return user_cfg;
}

}
#endif

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
FileSystem& FileSystem::getInstance()
{
    static FileSystem instance;
    return instance;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
FileSystem::FileSystem()
{
    QString app_dir;

    auto* const q_core_application = QCoreApplication::instance();
    if (q_core_application == nullptr)
    {
        // Если не создавали снаружи QCoreApplication или QApplication,
        // создаём временный QCoreApplication для получения пути папки
        // с исполняемым файлом
        // (можем передать пустые int и char*[] вместо argc и argv)
        int tmp_int = 0;
        char* tmp_cstr_arr[] = {};
        QCoreApplication tmp_app{tmp_int, tmp_cstr_arr};
        app_dir = tmp_app.applicationDirPath();
    }
    else
    {
        app_dir = q_core_application->applicationDirPath();
    }

    const std::string workDir = app_dir.toStdString();
    const std::string tmp = getLevelUpDirectory(workDir, 1);

#ifndef _WIN32
    const QString state_dir = rrsStateDir();
    QDir().mkpath(state_dir + "/logs");
    QDir().mkpath(state_dir + "/screenshots");
#endif

    setDir(binDir, workDir);
    setDir(routeRootDir, tmp + "routes");
#ifndef _WIN32
    setDir(configDir, prepareUserConfigDir(QString::fromStdString(tmp + "cfg")).toStdString());
#else
    setDir(configDir, tmp + "cfg");
#endif
    setDir(docsDir, tmp + "docs");
#ifndef _WIN32
    setDir(logsDir, (state_dir + "/logs").toStdString());
#else
    setDir(logsDir, tmp + "logs");
#endif
    setDir(libraryDir, tmp + "lib");
    setDir(trainsDir, configDir + separator() + "trains");
    setDir(modulesDir, tmp + "modules");
    setDir(vehiclesDir, configDir + separator() + "vehicles");
    setDir(couplingsDir, configDir + separator() + "couplings");
    setDir(devicesDir, configDir + separator() + "devices");
    setDir(dataDir, tmp + "data");
    setDir(vehicleModelsDir, combinePath(dataDir, "models"));
    setDir(vehicleTexturesDir, combinePath(dataDir, "textures"));
    setDir(pluginsDir, tmp + "plugins");
#ifndef _WIN32
    setDir(screenshotsDir, (state_dir + "/screenshots").toStdString());
#else
    setDir(screenshotsDir, tmp + "screenshots");
#endif
    setDir(fontsDir, tmp + "fonts");
    setDir(soundsDir, combinePath(dataDir, "sounds"));
    setDir(themeDir, tmp + "themes");
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
void FileSystem::setDir(std::string& dir, const std::string& path)
{
    dir = getNativePath(path);
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
const std::string& FileSystem::getRouteRootDir() const
{
    return routeRootDir;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
const std::string& FileSystem::getConfigDir() const
{
    return configDir;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
const std::string &FileSystem::getDocsDir() const
{
    return docsDir;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
const std::string& FileSystem::getLogsDir() const
{
    return logsDir;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
const std::string& FileSystem::getLibraryDir() const
{
    return libraryDir;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
const std::string& FileSystem::getTrainsDir() const
{
    return trainsDir;
}

const std::string& FileSystem::getModulesDir() const
{
    return modulesDir;
}

const std::string& FileSystem::getVehiclesDir() const
{
    return vehiclesDir;
}

const std::string& FileSystem::getCouplingsDir() const
{
    return couplingsDir;
}

const std::string& FileSystem::getDevicesDir() const
{
    return devicesDir;
}

const std::string& FileSystem::getBinaryDir() const
{
    return binDir;
}

const std::string& FileSystem::getPluginsDir() const
{
    return  pluginsDir;
}

const std::string& FileSystem::getDataDir() const
{
    return dataDir;
}

const std::string& FileSystem::getVehicleModelsDir() const
{
    return vehicleModelsDir;
}

const std::string& FileSystem::getVehicleTexturesDir() const
{
    return vehicleTexturesDir;
}

const std::string& FileSystem::getScreenshotsDir() const
{
    return screenshotsDir;
}

const std::string& FileSystem::getFontsDir() const
{
    return fontsDir;
}

const std::string& FileSystem::getSoundsDir() const
{
    return soundsDir;
}

const std::string& FileSystem::getThemeDir() const
{
    return themeDir;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
std::string FileSystem::combinePath(const std::string& path1,
    const std::string& path2) const
{
    if (path1.empty())
    {
        return path2;
    }

    if (path1.back() != separator())
    {
        return getNativePath(path1 + separator() + path2);
    }
    else
    {
        return getNativePath(path1 + path2);
    }
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
std::string FileSystem::toNativeSeparators(const std::string& path) const
{
    std::string tmp = path;

#if !defined(_WIN32)
    std::replace(tmp.begin(), tmp.end(), '\\', '/');
#else
    std::replace(tmp.begin(), tmp.end(), '/', '\\');
#endif

    return tmp;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
std::string FileSystem::getNativePath(const std::string& path) const
{
    return QDir::toNativeSeparators(QString(path.c_str())).toStdString();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
char FileSystem::separator() const
{
    return QDir::separator().toLatin1();
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
std::string FileSystem::getLevelUpDirectory(const std::string& path,
    int num_levels) const
{
    QDir dir(QString(path.c_str()));

    for (int i = 0; i < num_levels; ++i)
    {
        dir.cdUp();
    }

    QString tmp = dir.path() + QDir::separator();

    return tmp.toStdString();
}
