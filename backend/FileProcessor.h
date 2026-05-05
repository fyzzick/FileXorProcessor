#ifndef FILEPROCESSOR_H
#define FILEPROCESSOR_H

#include <QString>
#include <QFile>

class FileProcessor
{
public:
    static bool processFile(const QString& inputFilePath,
                     const QString& outputFilePath,
                     const QByteArray& key);
};

#endif // FILEPROCESSOR_H
