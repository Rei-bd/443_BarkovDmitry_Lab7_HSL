#pragma once

#include <QMainWindow>
#include <QImage>
#include <QLabel>
#include <QSlider>
#include <QPushButton>
#include <QRadioButton>
#include <QGroupBox>
#include <QSpinBox>
#include <QTabWidget>

struct HSL { double h, s, l; };
struct HSV { double h, s, v; };

HSL  rgbToHsl(double r, double g, double b);
void hslToRgb(const HSL &hsl, double &r, double &g, double &b);
HSV  rgbToHsv(double r, double g, double b);
void hsvToRgb(const HSV &hsv, double &r, double &g, double &b);

QImage buildHueChannel(const QImage &src, bool useHSV);
QImage buildSatChannel(const QImage &src, bool useHSV);
QImage buildLumChannel(const QImage &src, bool useHSV);

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void loadImage();
    void saveImage();
    void resetSliders();
    void onSliderChanged();
    void onModeChanged();

private:
    void buildUi();
    void applyAdjustments();
    void refreshChannelViews();
    void setThirdLabel();

    // Tab 1 views
    QLabel       *m_originalView = nullptr;
    QLabel       *m_resultView   = nullptr;

    // Tab 2 channel views
    QLabel       *m_chanOrig  = nullptr;
    QLabel       *m_chanH     = nullptr;
    QLabel       *m_chanS     = nullptr;
    QLabel       *m_chanL     = nullptr;
    QLabel       *m_lblChanH  = nullptr;
    QLabel       *m_lblChanS  = nullptr;
    QLabel       *m_lblChanL  = nullptr;

    // Controls
    QLabel       *m_hLabel    = nullptr;
    QLabel       *m_sLabel    = nullptr;
    QLabel       *m_lLabel    = nullptr;
    QSlider      *m_hSlider   = nullptr;
    QSlider      *m_sSlider   = nullptr;
    QSlider      *m_lSlider   = nullptr;
    QSpinBox     *m_hSpin     = nullptr;
    QSpinBox     *m_sSpin     = nullptr;
    QSpinBox     *m_lSpin     = nullptr;
    QLabel       *m_hueIndicator = nullptr;
    QRadioButton *m_hslRadio  = nullptr;
    QRadioButton *m_hsvRadio  = nullptr;
    QLabel       *m_statusLabel = nullptr;
    QTabWidget   *m_tabs      = nullptr;

    QImage  m_original;
    QImage  m_result;
    bool    m_useHSV       = false;
    bool    m_blockSignals = false;

    static constexpr int SLIDER_SCALE = 1000;
    static constexpr int DISP_W = 440;
    static constexpr int DISP_H = 400;
    static constexpr int CHAN_W = 190;
    static constexpr int CHAN_H = 140;

    QImage scaleFor(const QImage &img, int w, int h) const;
    void   updateHueIndicator();
};
