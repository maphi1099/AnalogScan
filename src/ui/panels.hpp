#pragma once

#include "ui/ui_controller.hpp"

#include <QtCore/QStringList>
#include <QtWidgets/QWidget>

#include <array>
#include <map>
#include <optional>
#include <string>
#include <vector>

class QAbstractButton;
class QButtonGroup;
class QCheckBox;
class QComboBox;
class QTimer;
class QDoubleSpinBox;
class QLabel;
class QListWidget;
class QPushButton;
class QSlider;

namespace autoneg::ui {

/// Gemeinsame Basis der Werkzeugfelder (Architektur 9.14): kennt den UiController und zeigt
/// den aktuellen Stand der Liste. bindList() ruft der MainWindow nach jeder Änderung auf.
class ToolPanel : public QWidget
{
    Q_OBJECT

public:
    explicit ToolPanel(UiController& ui, QWidget* parent = nullptr)
        : QWidget(parent)
        , ui_(ui)
    {}
    virtual void bindList(const model::EditList& l) = 0;
    /// Filmtyp des aktuellen Bilds: Bedienelemente, die für ihn nicht gelten, werden gesperrt
    /// (K-M10-08). Vor der Wahl eines Filmtyps (Unconverted) gibt es nur den Scan.
    virtual void setFilm(model::FilmType /*film*/) {}

protected:
    /// Setzt einen Parameter eines Schritts; die übrigen Parameter des Eintrags bleiben.
    [[nodiscard]] model::EditEntry withParam(const std::string& step, const std::string& name,
                                             model::ParamValue v) const;
    void commit(model::EditEntry e);
    void previewWith(model::EditEntry e);

    UiController& ui_;
};

/// Ein Regler für einen Double-Parameter eines Schritts, Bereich aus dem Parameterschema
/// der StepRegistry. Ziehen zeigt die Vorschau, Loslassen erzeugt den Befehl, Doppelklick
/// setzt auf den Neutralwert zurück (LF-EDT-16).
class ParamSlider final : public QWidget
{
    Q_OBJECT

public:
    ParamSlider(std::string step, std::string param, const QString& label, const QString& tip,
                const pipeline::StepRegistry& registry, QWidget* parent = nullptr);

    void setValue(double v);
    [[nodiscard]] double value() const;
    [[nodiscard]] double neutral() const { return neutral_; }
    [[nodiscard]] const std::string& step() const { return step_; }
    [[nodiscard]] const std::string& param() const { return param_; }
    [[nodiscard]] QSlider* slider() const { return slider_; }

Q_SIGNALS:
    void moving(double v);
    void committed(double v);
    void reset();

protected:
    bool eventFilter(QObject* o, QEvent* e) override;

private:
    [[nodiscard]] double fromTicks(int t) const;
    [[nodiscard]] int toTicks(double v) const;

    std::string step_;
    std::string param_;
    double min_ = -1.0;
    double max_ = 1.0;
    double neutral_ = 0.0;
    QSlider* slider_ = nullptr;
    QDoubleSpinBox* spin_ = nullptr;
};

/// Gradation nach Ilford-Multigrade-Filterstufen (LF-KON-09 … -12): zwölf Stufen 00 … 5 in
/// halben Schritten, „ohne Filter“ (entspricht Stufe 2), Feinwert in Zehnteln, Split-Grade.
class GradationPanel final : public ToolPanel
{
    Q_OBJECT

public:
    explicit GradationPanel(UiController& ui, QWidget* parent = nullptr);
    void bindList(const model::EditList& l) override;

    /// Stufenwert der Schaltfläche i (0 … 11), "ohne Filter" ist Index 12.
    [[nodiscard]] static double gradeOf(int button);
    [[nodiscard]] static QString labelOf(int button);
    [[nodiscard]] QAbstractButton* button(int i) const;
    void setSplit(double soft, double hard);

private:
    QButtonGroup* grades_ = nullptr;
    QDoubleSpinBox* fine_ = nullptr;
    QSlider* soft_ = nullptr;
    QSlider* hard_ = nullptr;
};

/// Konvertierung (LF-KON-01, LF-BAS-01 … -04, LF-GEO-01): Filmtyp und Automatiken.
class ConversionPanel final : public ToolPanel
{
    Q_OBJECT

public:
    explicit ConversionPanel(UiController& ui, QWidget* parent = nullptr);
    void bindList(const model::EditList& l) override;
    void setFilm(model::FilmType film) override;
    [[nodiscard]] QComboBox* filmType() const { return filmType_; }
    /// Autokonvertierung an: die einzelnen Einstellungen verschwinden (kommen beim Abwählen zurück).
    void setAutoMode(bool on);
    [[nodiscard]] bool autoMode() const;
    /// Film-Farbprofile: „Unbearbeitet“, „Neutral“ und die gespeicherten (Namen); current wie
    /// filmProfileChosen.
    void setFilmProfiles(const QStringList& names, const QString& current);
    void setShowArea(bool on);
    /// Bewertung der letzten Bildfelderkennung (Debug-Anzeige unter Auto-Bildfeld).
    void setQuality(const QString& text);
    /// Basis messen läuft (Rechteck wird gezogen): Schalter bleibt an.
    void setPickActive(bool on) { pickActive_ = on; }
    /// Automatik läuft: drehendes Symbol am Schalter (Objektname), der Schalter ist so lange gesperrt.
    void setBusy(const QString& button, bool on);
    [[nodiscard]] bool busy(const QString& button) const { return busy_.contains(button); }

Q_SIGNALS:
    /// Wahl im Feld Filmtyp: "color", "bw", "slide" oder "raw" (Filmtyp entfernen).
    void filmTypeChosen(const QString& type);
    /// Schalter an (true) oder aus (false: Schritt zurücknehmen).
    void autoFrameToggled(bool on);
    void autoBaseToggled(bool on);
    void pickBaseToggled(bool on);
    void convertToggled(bool on);
    void frameOptionsRequested();
    /// Optionen der Auto-Basis (wo gemessen wird, Erklärung der Anzeige).
    void baseOptionsRequested();
    /// Häkchen „Ergebnis in Graustufen“ (nur S/W): an = Schritt autoneg.grayscale eintragen.
    void grayscaleToggled(bool on);
    /// Film-Farbprofil gewählt: kUnprocessed, kNeutral oder der Name eines gespeicherten.
    void filmProfileChosen(const QString& key);
    void showBaseAreaToggled(bool on);
    void autoConvertToggled(bool on);

private:
    void paintSpinner();

    QCheckBox* auto_ = nullptr;
    QWidget* manual_ = nullptr; ///< alles, was bei Autokonvertierung verschwindet
    QComboBox* profiles_ = nullptr;
    QPushButton* autoFrame_ = nullptr;
    QPushButton* autoBase_ = nullptr;
    QPushButton* pickBase_ = nullptr;
    QPushButton* convert_ = nullptr;
    QCheckBox* grayscale_ = nullptr;
    QLabel* quality_ = nullptr;
    bool pickActive_ = false;
    QStringList busy_;
    QTimer* spin_ = nullptr;
    int angle_ = 0;
    QComboBox* filmType_ = nullptr;
    QCheckBox* showArea_ = nullptr;
    QLabel* hint_ = nullptr;
    std::vector<QWidget*> filmButtons_;  ///< Auto-Bildfeld, Autokonvertierung: nur mit Filmtyp
    std::vector<QWidget*> baseControls_; ///< Filmbasis: nur bei Negativen
};

/// Regler der Bildbearbeitung (LF-EDT-04 … -11): Belichtung, Weißabgleich, Kontrast, Lichter/
/// Schatten, Sättigung, Schärfen, Rauschminderung. Jeder Regler hat einen Tooltip (LF-UI-08).
class AdjustPanel final : public ToolPanel
{
    Q_OBJECT

public:
    explicit AdjustPanel(UiController& ui, QWidget* parent = nullptr);
    void bindList(const model::EditList& l) override;
    void setFilm(model::FilmType film) override;
    [[nodiscard]] const std::vector<ParamSlider*>& sliders() const { return sliders_; }
    [[nodiscard]] ParamSlider* slider(const std::string& step, const std::string& param) const;

Q_SIGNALS:
    void whitePickerRequested();

private:
    std::vector<ParamSlider*> sliders_;
    QLabel* hint_ = nullptr;
    QPushButton* picker_ = nullptr;
    QComboBox* denoiseMethod_ = nullptr;
};

class NumberSlider;

/// Staubretusche (LF-EDT-12, K-M10-23): Werkzeugwahl (Auswählen, Kreis, Pinsel, Radierer), die
/// Optionen des gewählten Werkzeugs, Einstellungen der Fehlersuche und die Liste aller Formen
/// (Name, Haken = an dieser Stelle retuschieren). Auswahl in Liste und Bild ist verknüpft.
class RetouchPanel final : public ToolPanel
{
    Q_OBJECT

public:
    explicit RetouchPanel(UiController& ui, QWidget* parent = nullptr);
    void bindList(const model::EditList& l) override;
    /// Auswahl aus dem Bild übernehmen (ohne Signal).
    void setSelection(std::optional<std::size_t> i);
    /// Größe in Pixeln der Bildbreite anzeigen: Bildbreite und aktuelle Werte (normiert).
    void setSizes(int imageWidth, double circleRadius, double brushWidth);
    [[nodiscard]] QListWidget* list() const { return list_; }

Q_SIGNALS:
    void toolChosen(int mode); ///< RetouchTool::Mode
    void circleRadiusChanged(double norm);
    void brushWidthChanged(double norm);
    void selectionChanged(std::optional<std::size_t> i);
    /// Liste geändert (Haken, Name, Löschen): neue Formenliste.
    void shapesEdited(const model::RetouchShapes& shapes);

private:
    void showOptions(int mode);

    model::RetouchShapes shapes_;
    int imageWidth_ = 1000;
    QButtonGroup* tools_ = nullptr;
    QWidget* circleOptions_ = nullptr;
    QWidget* brushOptions_ = nullptr;
    NumberSlider* circleSize_ = nullptr;
    NumberSlider* brushSize_ = nullptr;
    ParamSlider* sensitivity_ = nullptr;
    ParamSlider* defectSize_ = nullptr;
    QListWidget* list_ = nullptr;
    QPushButton* remove_ = nullptr;
};

/// Schieberegler mit Zahlenfeld für einen frei skalierten Wert (nicht an ein Parameterschema
/// gebunden, z. B. eine Komponente eines Vec3). Ziehen meldet moving, Loslassen bzw. Eingabe
/// committed; Doppelklick setzt auf neutral.
class NumberSlider final : public QWidget
{
    Q_OBJECT

public:
    NumberSlider(const QString& label, double min, double max, int decimals, double neutral,
                 const QString& tip, QWidget* parent = nullptr);
    void setValue(double v);
    [[nodiscard]] double value() const;
    void setLabel(const QString& text);
    void setTip(const QString& tip);
    [[nodiscard]] QSlider* slider() const { return slider_; }
    [[nodiscard]] QDoubleSpinBox* spin() const { return spin_; }

Q_SIGNALS:
    void moving(double v);
    void committed(double v);

protected:
    bool eventFilter(QObject* o, QEvent* e) override;

private:
    [[nodiscard]] double fromTicks(int t) const { return min_ + (max_ - min_) * t / 1000.0; }
    [[nodiscard]] int toTicks(double v) const;

    double min_;
    double max_;
    double neutral_;
    QLabel* label_ = nullptr;
    QSlider* slider_ = nullptr;
    QDoubleSpinBox* spin_ = nullptr;
};

/// Film-Farbprofil (am Ende von „Licht und Farbe“): alles, was das Konvertieren an Farbe und
/// Tonwerten setzt, als Regler mit Zahl. Filmbasis R/G/B, Schwarz- und Weißpunkt gesamt (Dichte),
/// je Kanal Abweichung von Schwarz-/Weißpunkt und Gamma; Bearbeitung in RGB oder CMY
/// (Cyan = Rotkanal usw., Vorzeichen so, dass „mehr Cyan“ das Bild cyanfarbener macht).
/// Geänderte Werte lassen sich als eigenes Profil dauerhaft speichern (für alle Rollen).
class FilmProfilePanel final : public ToolPanel
{
    Q_OBJECT

public:
    static inline const QString kUnprocessed = QStringLiteral(":unprocessed");
    static inline const QString kNeutral = QStringLiteral(":neutral");

    explicit FilmProfilePanel(UiController& ui, QWidget* parent = nullptr);
    /// Auswahl füllen: „Unbearbeitet“, „Neutral“, gespeicherte Namen (auch für die Konvertierung).
    static void fillProfiles(QComboBox* box, const QStringList& names, const QString& current);
    void bindList(const model::EditList& l) override;
    void setFilm(model::FilmType film) override;
    void setFilmProfiles(const QStringList& names, const QString& current);
    [[nodiscard]] bool cmy() const;
    void setCmy(bool on);

Q_SIGNALS:
    void filmProfileChosen(const QString& key);
    void saveRequested();
    void deleteRequested(const QString& name);

private:
    /// Eintrag autoneg.densityrange mit den Reglerwerten.
    [[nodiscard]] model::EditEntry levelsEntry() const;
    [[nodiscard]] model::EditEntry baseEntry() const;
    void relabel();

    model::EditList list_;
    QComboBox* profiles_ = nullptr;
    QComboBox* model_ = nullptr;
    QPushButton* delete_ = nullptr;
    std::array<NumberSlider*, 3> base_{};
    NumberSlider* black_ = nullptr;
    NumberSlider* white_ = nullptr;
    std::array<NumberSlider*, 3> blackOffset_{};
    std::array<NumberSlider*, 3> whiteOffset_{};
    std::array<NumberSlider*, 3> gamma_{};
    std::vector<QWidget*> negativeOnly_;
};

} // namespace autoneg::ui
