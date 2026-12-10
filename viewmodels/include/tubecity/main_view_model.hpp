#pragma once

#include <QObject>
#include <QString>
#include <QVector>
#include <array>

namespace tubecity {

// State and commands for the main window. Links Qt Core and Gui only; widgets bind to it.
class MainViewModel final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)

public:
    struct Junction {
        quint32 splitMeters;
        quint32 mergeMeters;
    };

    struct PillMarker {
        quint32 distanceMeters;
        int branch;
        int lane;
        quint32 kind;
    };

    explicit MainViewModel(QObject* parent = nullptr);

    // The release version, available before any QApplication exists.
    [[nodiscard]] static QString applicationVersion();

    [[nodiscard]] QString version() const;
    [[nodiscard]] QString status() const;
    [[nodiscard]] int laneCount() const;
    [[nodiscard]] quint32 lengthMeters() const;
    [[nodiscard]] quint32 stopMeters() const { return stopMeters_; }
    [[nodiscard]] quint32 terminalMeters() const { return terminalMeters_; }
    [[nodiscard]] const std::array<int, 8>& laneBranches() const { return laneBranches_; }
    [[nodiscard]] const QVector<Junction>& junctions() const;
    [[nodiscard]] const QVector<PillMarker>& pills() const;

signals:
    void statusChanged();

private:
    void setStatus(const QString& status);

    QString status_;
    QVector<Junction> junctions_;
    QVector<PillMarker> pills_;
    quint32 lengthMeters_ = 0;
    quint32 stopMeters_ = 0;
    quint32 terminalMeters_ = 0;
    std::array<int, 8> laneBranches_{};
    int laneCount_ = 0;
};

}
