#ifndef     TRANSLATOR_H
#define     TRANSLATOR_H

#include    <QString>
#include    <QMap>

class Translator
{
public:

    Translator();
    ~Translator();
    bool process(const QString& routeDir, const QString& outputDir);

private:

    QString routeDirectory;
    QMap<QChar, QString> alphabet;



    bool translateFileContent(const QString& path,
                              std::function<bool(QString&)> check_no_transliterate);

    bool translateFiles(const QString& routeDir);

    QString latin(QString& str);
};

#endif // TRANSLATOR_H
