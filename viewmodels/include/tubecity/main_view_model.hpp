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
    Q_PROPERTY(int lane READ lane NOTIFY laneChanged)

public:
    struct Junction {
        quint32 splitMeters;
        quint32 mergeMeters;
    };

    enum class PillKind { Faster, Slower, Reset, Points };

    struct PillMarker {
        quint32 distanceMeters;
        int branch;
        int lane;
        PillKind kind;
    };

    explicit MainViewModel(QObject* parent = nullptr);

    // The release version, available before any QApplication exists.
    [[nodiscard]] static QString applicationVersion();

    [[nodiscard]] QString version() const;
    [[nodiscard]] QString status() const;
    [[nodiscard]] int lane() const;
    [[nodiscard]] int laneCount() const;
    [[nodiscard]] quint32 lengthMeters() const;
    [[nodiscard]] quint32 stopMeters() const { return stopMeters_; }
    [[nodiscard]] quint32 terminalMeters() const { return terminalMeters_; }
    [[nodiscard]] const std::array<int, 8>& laneBranches() const { return laneBranches_; }
    [[nodiscard]] const QVector<Junction>& junctions() const;
    [[nodiscard]] const QVector<PillMarker>& pills() const;
    [[nodiscard]] double speed() const;
    [[nodiscard]] quint32 pointsMultiplier() const;
    [[nodiscard]] double pointsPerMeter() const;

    void roll(int steps);
    void tryPill(PillKind kind);
    void resetTally();

signals:
    void statusChanged();
    void laneChanged();
    void tallyChanged();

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
    int lane_ = 0;
    double speed_ = 1;
    quint32 pointsMultiplier_ = 1;
    double pointsPerMeter_ = 0;
};

}
