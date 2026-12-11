#pragma once

#include <QProcess>
#include <QString>
#include <QVariantList>

class ChatController final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(bool ready READ ready NOTIFY statusChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QVariantList messages READ messages NOTIFY messagesChanged)

public:
    explicit ChatController(QObject* parent = nullptr);
    ~ChatController() override;

    QString status() const { return status_; }
    bool ready() const { return ready_; }
    bool busy() const { return busy_; }
    QVariantList messages() const { return messages_; }

    Q_INVOKABLE void sendMessage(const QString& text);
    Q_INVOKABLE void newChat();
    Q_INVOKABLE void saveMemory(const QString& category, const QString& text);

signals:
    void statusChanged();
    void busyChanged();
    void messagesChanged();

private:
    void setStatus(const QString& status, bool ready);
    void appendMessage(const QString& role, const QString& text);
    void handleStdout();
    void handleLine(const QByteArray& line);
    void writeCommand(const QByteArray& command);
    QString findProjectRoot() const;
    QString findServicePath(const QString& root) const;

    QProcess* process_{};
    QString status_{QStringLiteral("Starting GRUG…")};
    bool ready_{};
    bool busy_{};
    QVariantList messages_;
    QByteArray stdoutBuffer_;
};
