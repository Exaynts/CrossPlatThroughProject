#ifndef LOGGER_H
#define LOGGER_H

#include <QObject>
#include <QFile>
#include <QTextStream>
#include <QMutex>
#include <QDateTime>
#include <QStandardPaths>
#include <QDir>
#include <QDebug>
#include <QCoreApplication>

class Logger
{
public:
    static void init();
    static void close();

private:
    static void messageHandler(QtMsgType type, const QMessageLogContext &context, const QString &msg);
    static QString levelToString(QtMsgType type);

    static QFile *m_logFile;
    static QTextStream *m_logStream;
    static QMutex m_mutex;
};

#endif
