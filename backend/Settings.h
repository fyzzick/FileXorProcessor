#ifndef SETTINGS_H
#define SETTINGS_H

#include <QString>
#include <QByteArray>

enum class DuplicateNameMode
{
    AddCounter,
    Overwrite
};

enum class RunMode
{
    SingleRun,
    Timer
};

class Settings
{
public:
    Settings() = default;

    QString inputDirectory;

    QString inputFileMask;
    bool deleteInputFiles = false;

    QString outputDirectory;

    DuplicateNameMode duplicateNameMode = DuplicateNameMode::AddCounter;

    RunMode runMode = RunMode::SingleRun;

    unsigned int pollIntervalMs = 1000;

    QByteArray xorKey;
};

#endif // SETTINGS_H
