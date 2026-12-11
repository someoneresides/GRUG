#include "chatcontroller.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <QVariantMap>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {
QString decode(const QByteArray& input) {
    return QString::fromUtf8(QByteArray::fromBase64(input));
}

QByteArray encode(const QString& input) {
    return input.toUtf8().toBase64();
}

QString candidateRoot(const QString& path) {
    const QDir dir(path);
    if (QFileInfo::exists(dir.filePath("models/foundation/Qwen3.5-0.8B-Q8_0.gguf")) &&
        QFileInfo::exists(dir.filePath("config/personality.conf")))
        return dir.absolutePath();
    return {};
}
} // namespace

ChatController::ChatController(QObject* parent) : QObject(parent), process_(new QProcess(this)) {
    connect(process_, &QProcess::readyReadStandardOutput, this, &ChatController::handleStdout);
    connect(process_, &QProcess::readyReadStandardError, this, [this] {
        const auto errors = QString::fromUtf8(process_->readAllStandardError()).trimmed();
        if (!errors.isEmpty() && !ready_) setStatus("Loading GRUG's local model…", false);
    });
    connect(process_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError) {
        if (process_->state() == QProcess::NotRunning)
            setStatus("Could not start GRUG's local backend", false);
    });
    connect(process_, &QProcess::finished, this, [this] {
        setStatus("GRUG backend stopped", false);
        if (busy_) {
            busy_ = false;
            emit busyChanged();
        }
    });

    const auto root = findProjectRoot();
    if (root.isEmpty()) {
        setStatus("Model files were not found. Keep the app beside the GRUG models folder.", false);
        return;
    }
    const auto service = findServicePath(root);
    if (service.isEmpty()) {
        setStatus("The GRUG backend is missing. Build the grug_service target first.", false);
        return;
    }

    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert("GRUG_DATA_DIR", QDir(root).filePath("data"));
    environment.insert("GRUG_CONFIG", QDir(root).filePath("config/personality.conf"));
    environment.insert("GRUG_MODEL_PATH", QDir(root).filePath("models/foundation/Qwen3.5-0.8B-Q8_0.gguf"));

    const QString cudaRoot = environment.value("CUDA_PATH", "C:/Program Files/NVIDIA GPU Computing Toolkit/CUDA/v13.5");
    QStringList pathEntries{QDir(cudaRoot).filePath("bin/x64"), QDir(cudaRoot).filePath("bin")};
    const auto systemPath = environment.value("PATH");
    if (!systemPath.isEmpty()) pathEntries.append(systemPath.split(';', Qt::SkipEmptyParts));
    environment.insert("PATH", pathEntries.join(';'));

    process_->setProcessEnvironment(environment);
    process_->setWorkingDirectory(root);
#ifdef Q_OS_WIN
    process_->setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments* args) {
        args->flags |= CREATE_NO_WINDOW;
    });
#endif
    process_->start(service);
}

ChatController::~ChatController() {
    if (process_->state() != QProcess::NotRunning) {
        writeCommand("QUIT\n");
        if (!process_->waitForFinished(3000)) {
            process_->terminate();
            if (!process_->waitForFinished(1000)) process_->kill();
        }
    }
}

QString ChatController::findProjectRoot() const {
    const auto appDir = QCoreApplication::applicationDirPath();
    const QStringList candidates{
        appDir,
        QDir(appDir).filePath(".."),
        QDir(appDir).filePath("../.."),
        QDir::currentPath(),
        QStringLiteral(GRUG_SOURCE_ROOT)
    };
    for (const auto& candidate : candidates) {
        const auto root = candidateRoot(candidate);
        if (!root.isEmpty()) return root;
    }
    return {};
}

QString ChatController::findServicePath(const QString& root) const {
    const auto appDir = QCoreApplication::applicationDirPath();
    const QStringList candidates{
        QDir(appDir).filePath("grug_service.exe"),
        QDir(root).filePath("build-vs-cuda/Release/grug_service.exe"),
        QDir(root).filePath("build-vs/Release/grug_service.exe")
    };
    for (const auto& candidate : candidates)
        if (QFileInfo(candidate).isFile()) return QDir::toNativeSeparators(candidate);
    return {};
}

void ChatController::setStatus(const QString& status, bool ready) {
    if (status_ == status && ready_ == ready) return;
    status_ = status;
    ready_ = ready;
    emit statusChanged();
}

void ChatController::appendMessage(const QString& role, const QString& text) {
    messages_.append(QVariantMap{{QStringLiteral("role"), role}, {QStringLiteral("text"), text}});
    emit messagesChanged();
}

void ChatController::handleStdout() {
    stdoutBuffer_.append(process_->readAllStandardOutput());
    qsizetype newline = -1;
    while ((newline = stdoutBuffer_.indexOf('\n')) >= 0) {
        const auto line = stdoutBuffer_.left(newline).trimmed();
        stdoutBuffer_.remove(0, newline + 1);
        handleLine(line);
    }
}

void ChatController::handleLine(const QByteArray& line) {
    const auto tab = line.indexOf('\t');
    if (tab < 0) return;
    const auto kind = line.left(tab);
    const auto text = decode(line.mid(tab + 1));

    if (kind == "READY") {
        setStatus(text, true);
    } else if (kind == "REPLY") {
        appendMessage("assistant", text);
        if (busy_) {
            busy_ = false;
            emit busyChanged();
        }
    } else if (kind == "NOTICE") {
        appendMessage("notice", text);
    } else if (kind == "ERROR") {
        appendMessage("error", text);
        if (busy_) {
            busy_ = false;
            emit busyChanged();
        }
    }
}

void ChatController::writeCommand(const QByteArray& command) {
    if (process_->state() == QProcess::Running) process_->write(command);
}

void ChatController::sendMessage(const QString& text) {
    const auto message = text.trimmed();
    if (message.isEmpty() || busy_ || !ready_) return;
    appendMessage("user", message);
    busy_ = true;
    emit busyChanged();
    writeCommand("MSG\t" + encode(message) + '\n');
}

void ChatController::newChat() {
    messages_.clear();
    emit messagesChanged();
    writeCommand("CLEAR\n");
}

void ChatController::saveMemory(const QString& category, const QString& text) {
    const auto content = text.trimmed();
    if (content.isEmpty()) return;
    writeCommand("MEMORY\t" + category.toUtf8() + '\t' + encode(content) + '\n');
}
