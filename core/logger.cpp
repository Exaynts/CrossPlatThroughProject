#include "logger.h"

QFile *Logger::m_logFile = nullptr;
QTextStream *Logger::m_logStream = nullptr;
QMutex Logger::m_mutex;

void Logger::init()
{
    if (m_logFile) return;

    QString dirPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dirPath.isEmpty()) {
        // Fallback: папка рядом с исполняемым файлом
        dirPath = QCoreApplication::applicationDirPath();
    }
    QDir().mkpath(dirPath);
    const QString logPath = dirPath + "/app.log";

    m_logFile = new QFile(logPath);
    if (!m_logFile->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        // Важно: этот qWarning уйдёт в дефолтный обработчик (stderr),
        // т.к. наш ещё не установлен — ты увидишь причину в консоли
        qWarning().noquote() << "[LOGGER] Не удалось открыть:" << logPath
                             << "ошибка:" << m_logFile->errorString();
        delete m_logFile;
        m_logFile = nullptr;
        return;
    }

    m_logStream = new QTextStream(m_logFile);
    qInstallMessageHandler(Logger::messageHandler);

    // Это сообщение уже пойдёт через наш обработчик → и в файл, и в stderr
    qInfo().noquote() << "[LOGGER] Файл лога:" << logPath;
}

void Logger::close()
{
    qInstallMessageHandler(nullptr); // вернуть обработчик по умолчанию

    if (m_logStream) {
        m_logStream->flush();
        delete m_logStream;
        m_logStream = nullptr;
    }
    if (m_logFile) {
        m_logFile->close();
        delete m_logFile;
        m_logFile = nullptr;
    }
}

void Logger::messageHandler(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    QMutexLocker locker(&m_mutex);

    const QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz");
    const QString level = levelToString(type);
    const QString category = context.category ? context.category : "default";
    const QString file = context.file ? context.file : "";
    const int line = context.line;

    QString logLine;
    if (file.isEmpty()) {
        logLine = QString("[%1] [%2] [%3] %4\n").arg(timestamp, level, category, msg);
    } else {
        logLine = QString("[%1] [%2] [%3] %4 (%5:%6)\n").arg(timestamp, level, category, msg, file, QString::number(line));
    }

    // Пишем в файл
    if (m_logStream) {
        (*m_logStream) << logLine;
        m_logStream->flush();
    }

    // Дублируем в консоль (стандартный обработчик)
    fprintf(stderr, "%s", logLine.toLocal8Bit().constData());
}

QString Logger::levelToString(QtMsgType type)
{
    switch (type) {
    case QtDebugMsg:    return "DEBUG";
    case QtInfoMsg:     return "INFO ";
    case QtWarningMsg:  return "WARN ";
    case QtCriticalMsg: return "CRIT ";
    case QtFatalMsg:    return "FATAL";
    }
    return "?????";
}
