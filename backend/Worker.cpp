#include "Worker.h"

Worker::Worker(QObject *parent)
    : QObject{parent}
{
    QObject::connect(&m_timer, &QTimer::timeout, this, &Worker::scanForFiles);
}

QString Worker::timePrefix() const
{
    return QDateTime::currentDateTime().toString("HH:mm:ss") + " | ";
}

void Worker::finishProcessing()
{
    m_isRunning = false;
    m_stopRequested = false;
    emit isRunningChanged();
    emit processingFinished();
}

void Worker::start(const Settings &settings)
{
    if(m_isRunning)
    {
        finishProcessing();
        return;
    }

    m_isRunning = true;
    emit isRunningChanged();

    m_settings = settings;

    QThread* thread = QThread::create([this](){
        if(m_settings.runMode == RunMode::SingleRun)
        {
            emit statusChanged(timePrefix() + "Single run started\n" + timePrefix() + "Scanning for files");
            scanForFiles();
            emit statusChanged(timePrefix() + "Single run finished");
        }

        else if(m_settings.runMode == RunMode::Timer)
        {
            emit statusChanged(timePrefix() + "Timer mode started\nScanning for files");
            scanForFiles();
            m_timer.start(m_settings.pollIntervalMs);
        }
    });

    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
}

void Worker::stop()
{
    emit statusChanged(timePrefix() + " Stopping...");
    m_timer.stop();
    m_isRunning = false;
    emit isRunningChanged();
    m_stopRequested = true;
}

void Worker::startFromQml(const QString &inputDir, const QString &outputDir, const QString &duplicateMode, const QString &fileMask, bool deleteFiles, const QString &runMode, unsigned int pollInterval, const QString &xorKey)
{
    if(inputDir == outputDir && duplicateMode == "Overwrite")
    {
        emit errorOccurred(timePrefix() + "Invalid configuration: overwrite mode ith same input and output directory");
        finishProcessing();
        return;
    }

    Settings s;
    s.inputDirectory = inputDir;
    s.outputDirectory = outputDir;

    if(duplicateMode == "Overwrite")
        s.duplicateNameMode = DuplicateNameMode::Overwrite;
    else
        s.duplicateNameMode = DuplicateNameMode::AddCounter;

    s.inputFileMask = fileMask;
    s.deleteInputFiles = deleteFiles;
    s.pollIntervalMs = pollInterval;
    s.xorKey = xorKey.toUtf8();

    if(runMode == "Timer")
        s.runMode = RunMode::Timer;
    else
        s.runMode = RunMode::SingleRun;

    start(s);
}

void Worker::scanForFiles()
{
    QDir dir(m_settings.inputDirectory);

    if(!dir.exists())
    {
        emit errorOccurred(timePrefix() + "Directory: '" + m_settings.inputDirectory + "' not found");
        finishProcessing();
        return;
    }

    QStringList foundFiles = dir.entryList(QStringList(m_settings.inputFileMask), QDir::Files);

    if(foundFiles.isEmpty())
    {
        emit statusChanged(timePrefix() + "No files found");
        finishProcessing();
        return;
    }

    emit statusChanged(timePrefix() + "Found " + QString::number(foundFiles.size()) + " files");

    processFoundFiles(foundFiles);
}

void Worker::processFoundFiles(const QStringList &foundFiles)
{
    emit statusChanged(timePrefix() + "Processing " + QString::number(foundFiles.size()) + " files");

    int i = 0;

    for(const QString &fileName : foundFiles)
    {
        if(m_stopRequested)
        {
            emit statusChanged(timePrefix() + "Processing stopped");
            finishProcessing();
            return;
        }

        emit statusChanged(timePrefix() + "Processing: " + fileName);
        emit progressChanged(i + 1, foundFiles.size());
        ++i;

        QString inputFileByPath = QDir(m_settings.inputDirectory).filePath(fileName);
        QString outputName = resolveOutputFileName(fileName);
        QString outputPath = QDir(m_settings.outputDirectory).filePath(outputName);

        if(!FileProcessor::processFile(inputFileByPath, outputPath, m_settings.xorKey))
        {
            emit errorOccurred(timePrefix() + "Failed to process file: " + inputFileByPath);
            continue;
        }

        if(m_settings.deleteInputFiles)
        {
            if(!QFile::remove(inputFileByPath))
            {
                emit errorOccurred(timePrefix() + "Failed to delete file: " + inputFileByPath);
            }
        }

        emit statusChanged(timePrefix() + "Processing of " + fileName + " file is finished");
    }

    m_isRunning = false;
    emit isRunningChanged();
    emit processingFinished();
}

QString Worker::resolveOutputFileName(const QString &fileName)
{
    if(m_settings.duplicateNameMode == DuplicateNameMode::Overwrite)
        return fileName;

    QString fileInOutputDir = QDir(m_settings.outputDirectory).filePath(fileName);

    if(!QFile::exists(fileInOutputDir))
        return fileName;

    QString fileBaseName = QFileInfo(fileName).completeBaseName();
    QString fileSuffix = QFileInfo(fileName).suffix();

    static QRegularExpression rx(R"((.*)\((\d+)\)$)");
    QRegularExpressionMatch match = rx.match(fileBaseName);

    qint64 startIndex = 1;

    if(match.hasMatch())
    {
        fileBaseName = match.captured(1);
        startIndex = match.captured(2).toInt() + 1;
    }

    for(qint64 i = startIndex; ; ++i)
    {
        QString candidateName;
        QString candidateNamePath;

        if(fileSuffix.isEmpty())
        {
            candidateName = fileBaseName + "(" + QString::number(i) + ")";
        }
        else
        {
            candidateName = fileBaseName + "(" + QString::number(i) + ")." + fileSuffix;
        }

        candidateNamePath = QDir(m_settings.outputDirectory).filePath(candidateName);

        if(!QFile::exists(candidateNamePath))
        {
            return candidateName;
        }
    }
}
