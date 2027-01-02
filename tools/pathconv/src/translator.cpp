#include    "translator.h"

#include    <QDir>
#include    <algorithm>
#include    <QFileInfo>
#include    <QDirIterator>
#include    <QStringConverter>
#include    "../../../common-headers/RouteTextEncoding.h"
#include    <QTextStream>

#include    <core/Logger.h>

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
Translator::Translator()
{
    alphabet.insert(' ', "_");

    alphabet.insert(QChar(0x404), "Ye");
    alphabet.insert(QChar(0x454), "ye");
    alphabet.insert(QChar(0x406), "I");
    alphabet.insert(QChar(0x456), "i");
    alphabet.insert(QChar(0x407), "Yi");
    alphabet.insert(QChar(0x457), "yi");
    alphabet.insert(QChar(0x490), "G");
    alphabet.insert(QChar(0x491), "g");

    alphabet.insert(QChar(0x410), "A");
    alphabet.insert(QChar(0x411), "B");
    alphabet.insert(QChar(0x412), "V");
    alphabet.insert(QChar(0x413), "G");
    alphabet.insert(QChar(0x414), "D");
    alphabet.insert(QChar(0x415), "E");
    alphabet.insert(QChar(0x416), "Zh");
    alphabet.insert(QChar(0x417), "Z");
    alphabet.insert(QChar(0x418), "I");
    alphabet.insert(QChar(0x419), "J");
    alphabet.insert(QChar(0x41A), "K");
    alphabet.insert(QChar(0x41B), "L");
    alphabet.insert(QChar(0x41C), "M");
    alphabet.insert(QChar(0x41D), "N");
    alphabet.insert(QChar(0x41E), "O");
    alphabet.insert(QChar(0x41F), "P");
    alphabet.insert(QChar(0x420), "R");
    alphabet.insert(QChar(0x421), "S");
    alphabet.insert(QChar(0x422), "T");
    alphabet.insert(QChar(0x423), "U");
    alphabet.insert(QChar(0x424), "F");
    alphabet.insert(QChar(0x425), "H");
    alphabet.insert(QChar(0x426), "C");
    alphabet.insert(QChar(0x427), "Ch");
    alphabet.insert(QChar(0x428), "Sh");
    alphabet.insert(QChar(0x429), "Shj");
    alphabet.insert(QChar(0x42A), "");
    alphabet.insert(QChar(0x42B), "Y");
    alphabet.insert(QChar(0x42C), "");
    alphabet.insert(QChar(0x42D), "E");
    alphabet.insert(QChar(0x42E), "Yu");
    alphabet.insert(QChar(0x42F), "Ya");

    alphabet.insert(QChar(0x430), "a");
    alphabet.insert(QChar(0x431), "b");
    alphabet.insert(QChar(0x432), "v");
    alphabet.insert(QChar(0x433), "g");
    alphabet.insert(QChar(0x434), "d");
    alphabet.insert(QChar(0x435), "e");
    alphabet.insert(QChar(0x436), "zh");
    alphabet.insert(QChar(0x437), "z");
    alphabet.insert(QChar(0x438), "i");
    alphabet.insert(QChar(0x439), "j");
    alphabet.insert(QChar(0x43A), "k");
    alphabet.insert(QChar(0x43B), "l");
    alphabet.insert(QChar(0x43C), "m");
    alphabet.insert(QChar(0x43D), "n");
    alphabet.insert(QChar(0x43E), "o");
    alphabet.insert(QChar(0x43F), "p");
    alphabet.insert(QChar(0x440), "r");
    alphabet.insert(QChar(0x441), "s");
    alphabet.insert(QChar(0x442), "t");
    alphabet.insert(QChar(0x443), "u");
    alphabet.insert(QChar(0x444), "f");
    alphabet.insert(QChar(0x445), "x");
    alphabet.insert(QChar(0x446), "c");
    alphabet.insert(QChar(0x447), "ch");
    alphabet.insert(QChar(0x448), "sh");
    alphabet.insert(QChar(0x449), "shj");
    alphabet.insert(QChar(0x44A), "");
    alphabet.insert(QChar(0x44B), "y");
    alphabet.insert(QChar(0x44C), "");
    alphabet.insert(QChar(0x44D), "e");
    alphabet.insert(QChar(0x44E), "yu");
    alphabet.insert(QChar(0x44F), "ya");


}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
Translator::~Translator()
{

}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
bool Translator::process(const QString& routeDir, const QString& outputDir)
{
    const QDir source(QFileInfo(routeDir).absoluteFilePath());
    if (!source.exists() || routeDir.isEmpty()) return false;
    const QString target = outputDir.isEmpty() ? source.absolutePath() : QFileInfo(outputDir).absoluteFilePath();
    if (!outputDir.isEmpty())
    {
        const QString relative = source.relativeFilePath(target);
        if (!relative.startsWith("../") && relative != "..")
        {
            LOG_WARN("Output must be outside the input route");
            return false;
        }
        if (!QDir().mkpath(target)) return false;
        const QStringList existing = QDir(target).entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden);
        const bool hasRouteFiles = std::any_of(existing.cbegin(), existing.cend(), [](const QString& name) {
            return name != "description.xml" && name != "route-type";
        });
        if (hasRouteFiles)
        {
            LOG_WARN("Translated copy requires an empty output directory");
            return false;
        }
        QDirIterator entries(source.absolutePath(), QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden,
                             QDirIterator::Subdirectories);
        while (entries.hasNext())
        {
            const QString path = entries.next();
            const QFileInfo info = entries.fileInfo();
            if (info.isSymLink())
            {
                LOG_WARN("Skipping symbolic link: %s", path.toStdString().c_str());
                continue;
            }
            QString relativePath = source.relativeFilePath(path);
            QString translated = latin(relativePath);
            const QString dest = QDir(target).filePath(translated);
            if (info.isDir())
            {
                if (!QDir().mkpath(dest)) return false;
            }
            else
            {
                if ((translated == "description.xml" || translated == "route-type") && QFile::exists(dest))
                    continue;
                if (!QDir().mkpath(QFileInfo(dest).absolutePath()) || !QFile::copy(path, dest))
                {
                    LOG_WARN("Failed to copy or name collision: %s", path.toStdString().c_str());
                    return false;
                }
            }
        }
    }
    routeDirectory = QDir(target).absolutePath() + QDir::separator();
    const auto skipRef = [](QString& line) { return line.startsWith(';') || line.startsWith('['); };
    const auto skipMap = [](QString& line) { return line.startsWith(';') || !line.trimmed().endsWith(';'); };
    if (!translateFileContent(routeDirectory + "objects.ref", skipRef) ||
        !translateFileContent(routeDirectory + "route1.map", skipMap)) return false;
    return outputDir.isEmpty() ? translateFiles(routeDirectory) : true;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
bool Translator::translateFileContent(const QString& path, std::function<bool(QString&)> check_no_transliterate)
{
    QFile old_file(path);
    QString content = "";

    if (old_file.open(QIODevice::ReadOnly))
    {
        LOG_INFO("Info: opened file: %s", path.toStdString().c_str());
        QByteArray data = old_file.readAll();
        content = RouteTextEncoding::decode(data);
        old_file.close();
    }
    else
    {
        LOG_WARN("Warn: failed to open file: %s", path.toStdString().c_str());
        return false;
    }

    QString backup_path = path + ".bak";
    if (!QFile::exists(backup_path))
    {
        if (!old_file.rename(backup_path))
        {
            LOG_WARN("Warn: failed to create backup file: %s", backup_path.toStdString().c_str());
            return false;
        }
    }

    QFile new_file(path);
    if (!new_file.open(QIODevice::WriteOnly))
    {
        LOG_WARN("Warn: failed to write transliterated file: %s", path.toStdString().c_str());
        old_file.rename(path);
        return false;
    }

    QTextStream old_stream(&content);
    QTextStream new_stream(&new_file);
    new_stream.setEncoding(QStringConverter::Utf8);

    int line_num = 0;
    while (!old_stream.atEnd())
    {
        ++line_num;
        QString line = old_stream.readLine();

        if (line.isEmpty())
        {
            new_stream << "\n";
            continue;
        }

        if (check_no_transliterate(line))
        {
            new_stream << line << "\n";
            continue;
        }

        QString new_line;
        // Preserve field separators in objects.ref; spaces within names still transliterate.
        if (QFileInfo(path).fileName() == "objects.ref")
        {
            for (QChar ch : line)
            {
                if (ch == '\t' || ch == ' ') new_line += ch;
                else
                {
                    QString character(ch);
                    new_line += latin(character);
                }
            }
        }
        else
            new_line = latin(line);
        if (line != new_line)
        {
            LOG_WARN("Warn: line %u with non-latin symbols: %s", line_num, line.toStdString().c_str());
            LOG_WARN("      rewrite to latin symbols only: %s", new_line.toStdString().c_str());
            new_stream << new_line << "\n";
        }
        else
        {
            new_stream << line << "\n";
        }
    }

    new_file.close();
    return true;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
bool Translator::translateFiles(const QString& routeDir)
{
    QString modelsDir = routeDir + "models";
    QString texturesDir = routeDir + "textures";

    QDir models(modelsDir);
    QDirIterator model_files(models.path(),
                             QStringList() << "*.dmd",
                             QDir::NoDotAndDotDot | QDir::Files,
                             QDirIterator::Subdirectories);

    while (model_files.hasNext())
    {
        QString old_path = model_files.next();
        QFile file(old_path);

        QString new_path = latin(old_path);

        if (file.rename(new_path))
        {
            LOG_WARN("Warn: renamed 3d-model file: %s", old_path.toStdString().c_str());
            LOG_WARN("      to latin symbols only: %s", new_path.toStdString().c_str());
        }
    }

    QDir textures(texturesDir);
    QDirIterator texture_files(textures.path(),
                               QStringList() << "*.bmp" << "*.tga" << "*.png" << "*.jpg" << "*.jpeg",
                               QDir::NoDotAndDotDot | QDir::Files,
                               QDirIterator::Subdirectories);

    while (texture_files.hasNext())
    {
        QString old_path = texture_files.next();
        QFile file(old_path);

        QString new_path = latin(old_path);

        if (file.rename(new_path))
        {
            LOG_WARN("Warn: renamed texture file: %s", old_path.toStdString().c_str());
            LOG_WARN("     to latin symbols only: %s", new_path.toStdString().c_str());
        }
    }

    return true;
}

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
QString Translator::latin(QString& str)
{
    QString result;

    foreach (QChar ch, str)
    {
        if (alphabet.contains(ch))
            result += alphabet[ch];
        else
            (ch.unicode() < 128) ? result += ch : result += '_';
    }

    return result;
}
