#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QDir>
#include <QStatusBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_currentSliceIndex(-1) {

    setWindowTitle("Mini CT Viewer (Qt + C++)");

    // Left Panel Control System
    QWidget *leftPanel = new QWidget(this);
    QVBoxLayout *panelLayout = new QVBoxLayout(leftPanel);

    QPushButton *btnOpen = new QPushButton("Open Slice Folder", this);
    connect(btnOpen, &QPushButton::clicked, this, &MainWindow::onOpenFolder);
    panelLayout->addWidget(btnOpen);

    // Group: Slice Info Navigation
    QGroupBox *sliceGroup = new QGroupBox("Slice Navigation", this);
    QVBoxLayout *sliceLayout = new QVBoxLayout(sliceGroup);
    m_sliceInfoLabel = new QLabel("No slices loaded", this);
    m_sliceSlider = new QSlider(Qt::Horizontal, this);
    m_sliceSlider->setEnabled(false);
    connect(m_sliceSlider, &QSlider::valueChanged, this, &MainWindow::onSliceSliderChanged);
    sliceLayout->addWidget(m_sliceInfoLabel);
    sliceLayout->addWidget(m_sliceSlider);
    panelLayout->addWidget(sliceGroup);

    // Group: Real-time Contrast/Windowing
    QGroupBox *windowGroup = new QGroupBox("Windowing / Contrast", this);
    QVBoxLayout *windowLayout = new QVBoxLayout(windowGroup);

    windowLayout->addWidget(new QLabel("Brightness (Level):", this));
    m_brightnessSlider = new QSlider(Qt::Horizontal, this);
    m_brightnessSlider->setRange(-100, 100);
    m_brightnessSlider->setValue(0);
    windowLayout->addWidget(m_brightnessSlider);

    windowLayout->addWidget(new QLabel("Contrast (Width):", this));
    m_contrastSlider = new QSlider(Qt::Horizontal, this);
    m_contrastSlider->setRange(-100, 100);
    m_contrastSlider->setValue(0);
    windowLayout->addWidget(m_contrastSlider);

    connect(m_brightnessSlider, &QSlider::valueChanged, this, &MainWindow::onWindowingChanged);
    connect(m_contrastSlider, &QSlider::valueChanged, this, &MainWindow::onWindowingChanged);

    panelLayout->addWidget(windowGroup);

    // Group: Tool Selection
    QGroupBox *toolGroup = new QGroupBox("Interaction Tools", this);
    QVBoxLayout *toolLayout = new QVBoxLayout(toolGroup);
    m_panRadio = new QRadioButton("Pan & Zoom Mode", this);
    m_lineRadio = new QRadioButton("Measurement Line Tool", this);
    m_panRadio->setChecked(true);

    connect(m_panRadio, &QRadioButton::toggled, this, &MainWindow::onToolModeChanged);
    connect(m_lineRadio, &QRadioButton::toggled, this, &MainWindow::onToolModeChanged);

    toolLayout->addWidget(m_panRadio);
    toolLayout->addWidget(m_lineRadio);
    panelLayout->addWidget(toolGroup);

    // Measurement display readout
    m_measurementLabel = new QLabel("Distance: —", this);
    panelLayout->addWidget(m_measurementLabel);
    panelLayout->addStretch(); // Push components up

    // Main Layout Assembly
    QWidget *centralWidget = new QWidget(this);
    QHBoxLayout *mainLayout = new QHBoxLayout(centralWidget);

    m_viewer = new SlicerViewer(this);
    connect(m_viewer, &SlicerViewer::measurementChanged,this, [this](double dist){
        m_measurementLabel->setText(QString("Distance: <b>%1 px</b>").arg(dist, 0, 'f', 2));
    });

    mainLayout->addWidget(leftPanel, 1);
    mainLayout->addWidget(m_viewer, 4); // Viewport gets more scaling space
    setCentralWidget(centralWidget);

    m_statusLabel = new QLabel("Ready. Please open a folder containing slice images.", this);
    statusBar()->addWidget(m_statusLabel);
}

void MainWindow::onOpenFolder() {
    QString dirPath = QFileDialog::getExistingDirectory(this, "Select CT Slice Folder", QString());
    if (dirPath.isEmpty()) return;

    QDir directory(dirPath);
    // Filter standard image formats representing slices
    QStringList filters;
    filters << "*.png" << "*.jpg" << "*.jpeg" << "*.bmp" << "*.tif";
    m_imageFiles = directory.entryInfoList(filters, QDir::Files, QDir::Name);

    if (m_imageFiles.isEmpty()) {
        m_statusLabel->setText("No valid sequence images found inside selected folder!");
        return;
    }

    m_sliceSlider->setEnabled(true);
    m_sliceSlider->setRange(0, m_imageFiles.size() - 1);
    m_sliceSlider->setValue(0);

    m_statusLabel->setText(QString("Successfully targeted directory: %1").arg(directory.dirName()));
    loadSlice(0);
}

void MainWindow::onSliceSliderChanged(int value) {
    loadSlice(value);
}

void MainWindow::loadSlice(int index) {
    if (index < 0 || index >= m_imageFiles.size()) return;

    m_currentSliceIndex = index;
    m_sliceInfoLabel->setText(QString("Slice: <b>%1</b> / %2").arg(index + 1).arg(m_imageFiles.size()));

    // Clear out previous active measurement tracks when flipping indexes
    m_viewer->clearAnnotations();
    m_measurementLabel->setText("Distance: —");

    m_rawCurrentImage.load(m_imageFiles.at(index).filePath());
    onWindowingChanged(); // Render slice through window processing pipeline
}

void MainWindow::onWindowingChanged() {
    if (m_rawCurrentImage.isNull()) return;
    applyWindowing(m_rawCurrentImage);
}

void MainWindow::applyWindowing(const QImage &sourceImage) {
    // Generate a deep copy formatting layout safely into 32-bit RGB spaces
    QImage processedImage = sourceImage.convertToFormat(QImage::Format_RGB32);

    int brightness = m_brightnessSlider->value();
    int contrast = m_contrastSlider->value();

    // Contrast adjustment factor math
    double factor = (259.0 * (contrast + 255.0)) / (255.0 * (259.0 - contrast));

    // Dynamic pixel correction loop running through spatial image buffers
    for (int y = 0; y < processedImage.height(); ++y) {
        QRgb *line = reinterpret_cast<QRgb*>(processedImage.scanLine(y));
        for (int x = 0; x < processedImage.width(); ++x) {
            QRgb pixel = line[x];

            // Extract channels
            int r = qRed(pixel);
            int g = qGreen(pixel);
            int b = qBlue(pixel);

            // 1. Adjust brightness
            r += brightness; g += brightness; b += brightness;

            // 2. Adjust contrast around midpoint 128
            r = static_cast<int>(factor * (r - 128) + 128);
            g = static_cast<int>(factor * (g - 128) + 128);
            b = static_cast<int>(factor * (b - 128) + 128);

            // Clamp overflows cleanly across boundary limits [0, 255]
            r = qBound(0, r, 255);
            g = qBound(0, g, 255);
            b = qBound(0, b, 255);

            line[x] = qRgb(r, g, b);
        }
    }

    m_viewer->setPixmap(QPixmap::fromImage(processedImage));
}

void MainWindow::onToolModeChanged() {
    if (m_panRadio->isChecked()) {
        m_viewer->setToolMode(SlicerViewer::PanZoom);
    } else if (m_lineRadio->isChecked()) {
        m_viewer->setToolMode(SlicerViewer::DrawLine);
    }
}
