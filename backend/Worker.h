#ifndef WORKER_H
#define WORKER_H

#include <QObject>

#include <QTimer>
#include <QString>
#include <QStringList>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QDateTime>
#include <QThread>

#include "Settings.h"
#include "FileProcessor.h"

class Worker : public QObject
{
    Q_OBJECT
public:
    explicit Worker(QObject *parent = nullptr);

    void start(const Settings &settings);

    bool isRunning() const {return m_isRunning;}

    Q_PROPERTY(bool isRunning READ isRunning NOTIFY isRunningChanged)

    Q_INVOKABLE void stop();

    Q_INVOKABLE void startFromQml(
        const QString &inputDir,
        const QString &outputDir,
        const QString &duplicateMode,
        const QString &fileMask,
        bool deleteFiles,
        const QString &runMode,
        unsigned int pollInterval,
        const QString &xorKey
        );

private:
    Settings m_settings;
    QTimer m_timer;
    bool m_isRunning = false;
    bool m_stopRequested = false;
    QString timePrefix() const;
    void finishProcessing();

signals:
    void progressChanged(qint64 current, qint64 total);
    void statusChanged(const QString &status);
    void processingFinished();
    void errorOccurred(const QString &errorMessage);
    void isRunningChanged();

private slots:
    void scanForFiles();
    void processFoundFiles(const QStringList &foundFiles);
    QString resolveOutputFileName(const QString &fileName);
};

#endif // WORKER_H
