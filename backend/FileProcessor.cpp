#include "FileProcessor.h"

bool FileProcessor::processFile(const QString &inputFilePath, const QString &outputFilePath, const QByteArray &key)
{
    if(key.size() != 8)
        return false;

    QFile inputFile(inputFilePath);
    if(!inputFile.open(QFile::ReadOnly))
        return false;

    QFile outputFile(outputFilePath);
    if(!outputFile.open(QFile::WriteOnly | QFile::Truncate))
        return false;

    qint64 offset = 0;

    const qint64 bufferSize = 8192;

    QByteArray buffer;
    buffer.resize(bufferSize);

    while(true)
    {
        qint64 bytesRead = inputFile.read(buffer.data(), buffer.size());

        if(bytesRead == 0)
            break;
        else if(bytesRead < 0)
            return false;

        for(qint64 i = 0; i < bytesRead; ++i)
        {
            buffer[i] ^= key[(offset + i) % 8];
        }

        if(outputFile.write(buffer.data(), bytesRead) != bytesRead)
            return false;

        offset += bytesRead;
    }

    inputFile.close();
    outputFile.close();

    return true;
}
