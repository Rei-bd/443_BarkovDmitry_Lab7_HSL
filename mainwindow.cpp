#include "mainwindow.h"
#include <QApplication>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <algorithm>
#include <cmath>

// Ползунки работают как ДЕЛЬТА от оригинала:
//   dH  ∈ [−180, +180]°   — поворот оттенка
//   dS  ∈ [−100, +100]%   — добавка к насыщенности
//   dLV ∈ [−100, +100]%   — добавка к светлоте / яркости
// Центр ползунка (0) = изображение не изменяется.

static constexpr int SC  = 1000;   // внутренних единиц на 1 единицу
static constexpr int H_MAX  = 180;
static constexpr int SL_MAX = 100;

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle("RGB ↔ HSL / HSV  —  Вариант 3");
    setMinimumSize(1050, 700);
    buildUi();
}

void MainWindow::buildUi()
{
    auto *central = new QWidget(this);
    auto *root    = new QHBoxLayout(central);

    // ── Tab widget ────────────────────────────────────────────────────────────
    m_tabs = new QTabWidget;

    // Tab 1: Коррекция
    auto *tab1  = new QWidget;
    auto *t1lay = new QHBoxLayout(tab1);

    auto makeImgBox = [&](const QString &title, QLabel *&view) {
        auto *box = new QGroupBox(title);
        auto *lay = new QVBoxLayout(box);
        view = new QLabel("Загрузите изображение");
        view->setAlignment(Qt::AlignCenter);
        view->setMinimumSize(DISP_W, DISP_H);
        view->setStyleSheet("background:#111122;color:#555;border-radius:4px;");
        lay->addWidget(view);
        return box;
    };
    t1lay->addWidget(makeImgBox("Оригинал (RGB)", m_originalView));
    t1lay->addWidget(makeImgBox("Результат",      m_resultView));

    // Tab 2: Каналы
    auto *tab2  = new QWidget;
    auto *t2lay = new QGridLayout(tab2);
    t2lay->setSpacing(8);

    auto makeThumb = [&](QLabel *&lbl, const QString &tip) {
        lbl = new QLabel; lbl->setAlignment(Qt::AlignCenter);
        lbl->setMinimumSize(CHAN_W, CHAN_H);
        lbl->setStyleSheet("background:#111122;color:#555;border-radius:3px;");
        lbl->setToolTip(tip);
    };
    makeThumb(m_chanOrig, "Оригинал");
    makeThumb(m_chanH,    "Канал H — оттенок (псевдоцвет)");
    makeThumb(m_chanS,    "Канал S — насыщенность");
    makeThumb(m_chanL,    "Канал L / V — светлота / яркость");

    m_lblChanH = new QLabel("H — оттенок");
    m_lblChanS = new QLabel("S — насыщенность");
    m_lblChanL = new QLabel("L — светлота");
    for (auto *l : {m_lblChanH, m_lblChanS, m_lblChanL})
        l->setAlignment(Qt::AlignCenter);

    t2lay->addWidget(new QLabel("Оригинал"), 0, 0, Qt::AlignCenter);
    t2lay->addWidget(m_chanOrig,             1, 0);
    t2lay->addWidget(m_lblChanH,             0, 1, Qt::AlignCenter);
    t2lay->addWidget(m_chanH,                1, 1);
    t2lay->addWidget(m_lblChanS,             2, 0, Qt::AlignCenter);
    t2lay->addWidget(m_chanS,                3, 0);
    t2lay->addWidget(m_lblChanL,             2, 1, Qt::AlignCenter);
    t2lay->addWidget(m_chanL,                3, 1);

    m_tabs->addTab(tab1, "🎛  Коррекция");
    m_tabs->addTab(tab2, "📊  Каналы");

    // ── Controls panel ────────────────────────────────────────────────────────
    auto *ctrl    = new QGroupBox("Управление");
    ctrl->setFixedWidth(300);
    auto *ctrlLay = new QVBoxLayout(ctrl);

    // Режим
    auto *modeBox = new QGroupBox("Цветовая модель");
    auto *modeLay = new QHBoxLayout(modeBox);
    m_hslRadio = new QRadioButton("HSL");
    m_hsvRadio = new QRadioButton("HSV");
    m_hslRadio->setChecked(true);
    modeLay->addWidget(m_hslRadio);
    modeLay->addWidget(m_hsvRadio);
    ctrlLay->addWidget(modeBox);

    // Ползунки (дельта-режим)
    auto *slBox = new QGroupBox("Коррекция (δ от оригинала)");
    auto *slLay = new QGridLayout(slBox);
    slLay->setColumnStretch(1, 1);

    // Вспомогательная лямбда создания строки
    auto makeRow = [&](int row, const QString &name,
                       QLabel *&lbl, QSlider *&sl, QSpinBox *&sp,
                       int lo, int hi, const QString &suffix)
    {
        lbl = new QLabel(name); lbl->setFixedWidth(32);
        sl  = new QSlider(Qt::Horizontal);
        sl->setRange(lo * SC, hi * SC);
        sl->setValue(0);                    // центр = 0
        sl->setSingleStep(SC / 100);
        sp  = new QSpinBox;
        sp->setRange(lo, hi);
        sp->setValue(0);
        sp->setSuffix(suffix);
        sp->setFixedWidth(68);
        sp->setPrefix(0 >= 0 ? "+" : "");  // будет переопределено ниже
        slLay->addWidget(lbl, row, 0);
        slLay->addWidget(sl,  row, 1);
        slLay->addWidget(sp,  row, 2);
    };

    makeRow(0, "ΔH", m_hLabel, m_hSlider, m_hSpin, -H_MAX,  +H_MAX,  "°");
    makeRow(1, "ΔS", m_sLabel, m_sSlider, m_sSpin, -SL_MAX, +SL_MAX, "%");
    makeRow(2, "ΔL", m_lLabel, m_lSlider, m_lSpin, -SL_MAX, +SL_MAX, "%");

    // Пометка нулевой линии через tick
    for (auto *sl : {m_hSlider, m_sSlider, m_lSlider}) {
        sl->setTickPosition(QSlider::TicksBelow);
        sl->setTickInterval(sl->maximum());   // только крайние + центр (0)
    }

    // Цветовой индикатор текущего оттенка
    m_hueIndicator = new QLabel;
    m_hueIndicator->setFixedSize(200, 18);
    m_hueIndicator->setToolTip("Текущий δH (при S=100%, L=50%)");
    slLay->addWidget(new QLabel("Тон:"), 3, 0);
    slLay->addWidget(m_hueIndicator,    3, 1, 1, 2);

    ctrlLay->addWidget(slBox);

    // Подсказка
    auto *hint = new QLabel("Центр ползунка = оригинал (δ=0)");
    hint->setStyleSheet("color:#888;font-size:10px;font-style:italic;");
    hint->setAlignment(Qt::AlignCenter);
    ctrlLay->addWidget(hint);

    // Файл
    auto *btnBox = new QGroupBox("Файл");
    auto *btnLay = new QVBoxLayout(btnBox);
    auto *ldBtn  = new QPushButton("📂  Открыть изображение");
    auto *svBtn  = new QPushButton("💾  Сохранить результат");
    auto *rsBtn  = new QPushButton("↺  Сбросить (δ = 0)");
    for (auto *b : {ldBtn, svBtn}) b->setMinimumHeight(36);
    btnLay->addWidget(ldBtn);
    btnLay->addWidget(svBtn);
    btnLay->addWidget(rsBtn);
    ctrlLay->addWidget(btnBox);

    m_statusLabel = new QLabel("Загрузите изображение");
    m_statusLabel->setWordWrap(true);
    m_statusLabel->setStyleSheet("color:#888;font-size:11px;");
    ctrlLay->addWidget(m_statusLabel);
    ctrlLay->addStretch();

    root->addWidget(m_tabs, 1);
    root->addWidget(ctrl,   0);
    setCentralWidget(central);

    // ── Соединения ────────────────────────────────────────────────────────────
    connect(ldBtn,     &QPushButton::clicked,      this, &MainWindow::loadImage);
    connect(svBtn,     &QPushButton::clicked,      this, &MainWindow::saveImage);
    connect(rsBtn,     &QPushButton::clicked,      this, &MainWindow::resetSliders);
    connect(m_hslRadio,&QRadioButton::toggled,     this, &MainWindow::onModeChanged);
    connect(m_hsvRadio,&QRadioButton::toggled,     this, &MainWindow::onModeChanged);

    // Синхронизация slider ↔ spinbox
    auto sl2sp = [&](QSlider *sl, QSpinBox *sp) {
        connect(sl, &QSlider::valueChanged, this, [=](int v) {
            if (m_blockSignals) return;
            m_blockSignals = true;
            sp->setValue(v / SC);
            m_blockSignals = false;
            onSliderChanged();
        });
    };
    auto sp2sl = [&](QSpinBox *sp, QSlider *sl) {
        connect(sp, QOverload<int>::of(&QSpinBox::valueChanged), this, [=](int v) {
            if (m_blockSignals) return;
            m_blockSignals = true;
            sl->setValue(v * SC);
            m_blockSignals = false;
            onSliderChanged();
        });
    };
    sl2sp(m_hSlider, m_hSpin); sl2sp(m_sSlider, m_sSpin); sl2sp(m_lSlider, m_lSpin);
    sp2sl(m_hSpin, m_hSlider); sp2sl(m_sSpin, m_sSlider); sp2sl(m_lSpin, m_lSlider);

    updateHueIndicator();
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::setThirdLabel()
{
    bool hsv = m_useHSV;
    m_lLabel->setText(hsv ? "ΔV" : "ΔL");
    if (m_lblChanL) m_lblChanL->setText(hsv ? "V — яркость (HSV)" : "L — светлота (HSL)");
}

void MainWindow::onModeChanged()
{
    m_useHSV = m_hsvRadio->isChecked();
    setThirdLabel();
    refreshChannelViews();
    applyAdjustments();
}

void MainWindow::resetSliders()
{
    m_blockSignals = true;
    for (auto *sl : {m_hSlider, m_sSlider, m_lSlider}) sl->setValue(0);
    for (auto *sp : {m_hSpin,   m_sSpin,   m_lSpin  }) sp->setValue(0);
    m_blockSignals = false;
    onSliderChanged();
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::loadImage()
{
    QString p = QFileDialog::getOpenFileName(
        this, "Открыть", {},
        "Изображения (*.png *.jpg *.jpeg *.bmp)");
    if (p.isEmpty()) return;
    m_original = QImage(p).convertToFormat(QImage::Format_RGB32);
    if (m_original.isNull()) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл."); return;
    }
    m_originalView->setPixmap(
        QPixmap::fromImage(scaleFor(m_original, DISP_W, DISP_H)));
    m_statusLabel->setText(
        QString("Загружено: %1×%2 px").arg(m_original.width()).arg(m_original.height()));
    resetSliders();          // δ=0 → показать оригинал
    refreshChannelViews();
}

void MainWindow::saveImage()
{
    if (m_result.isNull()) {
        QMessageBox::information(this, "", "Нет результата."); return; }
    QString p = QFileDialog::getSaveFileName(
        this, "Сохранить", "result.png",
        "PNG (*.png);;JPEG (*.jpg);;BMP (*.bmp)");
    if (!p.isEmpty()) { m_result.save(p); m_statusLabel->setText("Сохранено: " + p); }
}

void MainWindow::onSliderChanged()
{
    updateHueIndicator();
    applyAdjustments();
}

// ─────────────────────────────────────────────────────────────────────────────
//  Основная обработка: к каждому пикселю прибавляем дельту
// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::applyAdjustments()
{
    if (m_original.isNull()) return;

    // Читаем дельты
    double dH  =  m_hSlider->value() / double(SC);          // °,  [-180..+180]
    double dS  =  m_sSlider->value() / double(SC) / 100.0;  // [−1..+1]
    double dLV =  m_lSlider->value() / double(SC) / 100.0;  // [−1..+1]

    auto clamp = [](double x){ return std::max(0.0, std::min(1.0, x)); };

    m_result = QImage(m_original.size(), QImage::Format_RGB32);

    if (!m_useHSV)
    {
        // ── HSL режим ────────────────────────────────────────────────────────
        for (int y = 0; y < m_original.height(); ++y) {
            const QRgb *src = reinterpret_cast<const QRgb*>(m_original.constScanLine(y));
            QRgb       *dst = reinterpret_cast<QRgb*>(m_result.scanLine(y));
            for (int x = 0; x < m_original.width(); ++x) {
                double r = qRed(src[x])/255.0,
                       g = qGreen(src[x])/255.0,
                       b = qBlue(src[x])/255.0;
                HSL hsl = rgbToHsl(r, g, b);
                // прибавляем дельту к каждому каналу
                hsl.h = std::fmod(hsl.h + dH + 360.0, 360.0);
                hsl.s = clamp(hsl.s + dS);
                hsl.l = clamp(hsl.l + dLV);
                double ro, go, bo;
                hslToRgb(hsl, ro, go, bo);
                dst[x] = qRgb(int(ro*255+.5), int(go*255+.5), int(bo*255+.5));
            }
        }
    }
    else
    {
        // ── HSV режим ────────────────────────────────────────────────────────
        for (int y = 0; y < m_original.height(); ++y) {
            const QRgb *src = reinterpret_cast<const QRgb*>(m_original.constScanLine(y));
            QRgb       *dst = reinterpret_cast<QRgb*>(m_result.scanLine(y));
            for (int x = 0; x < m_original.width(); ++x) {
                double r = qRed(src[x])/255.0,
                       g = qGreen(src[x])/255.0,
                       b = qBlue(src[x])/255.0;
                HSV hsv = rgbToHsv(r, g, b);
                hsv.h = std::fmod(hsv.h + dH + 360.0, 360.0);
                hsv.s = clamp(hsv.s + dS);
                hsv.v = clamp(hsv.v + dLV);
                double ro, go, bo;
                hsvToRgb(hsv, ro, go, bo);
                dst[x] = qRgb(int(ro*255+.5), int(go*255+.5), int(bo*255+.5));
            }
        }
    }

    m_resultView->setPixmap(QPixmap::fromImage(scaleFor(m_result, DISP_W, DISP_H)));
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::refreshChannelViews()
{
    if (m_original.isNull()) return;
    m_chanOrig->setPixmap(QPixmap::fromImage(scaleFor(m_original, CHAN_W, CHAN_H)));
    m_chanH->setPixmap(QPixmap::fromImage(
        scaleFor(buildHueChannel(m_original, m_useHSV), CHAN_W, CHAN_H)));
    m_chanS->setPixmap(QPixmap::fromImage(
        scaleFor(buildSatChannel(m_original, m_useHSV), CHAN_W, CHAN_H)));
    m_chanL->setPixmap(QPixmap::fromImage(
        scaleFor(buildLumChannel(m_original, m_useHSV), CHAN_W, CHAN_H)));
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::updateHueIndicator()
{
    // Показываем чистый цвет с текущим δH (от красного, S=1, L/V=0.5/1)
    double h = std::fmod(m_hSlider->value() / double(SC) + 360.0, 360.0);
    double ro, go, bo;
    if (!m_useHSV) hslToRgb({h, 1.0, 0.5}, ro, go, bo);
    else           hsvToRgb({h, 1.0, 1.0}, ro, go, bo);
    QPixmap pm(m_hueIndicator->size());
    pm.fill(QColor::fromRgbF(ro, go, bo));
    m_hueIndicator->setPixmap(pm);
}

// ─────────────────────────────────────────────────────────────────────────────
QImage MainWindow::scaleFor(const QImage &img, int w, int h) const
{
    if (img.width() <= w && img.height() <= h) return img;
    return img.scaled(w, h, Qt::KeepAspectRatio, Qt::SmoothTransformation);
}
