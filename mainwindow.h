#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSlider>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QFileDialog>
#include <QFileInfoList>
#include <QImage>
#include "slicerviewer.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow() = default;

private slots:
    void onOpenFolder();
    void onSliceSliderChanged(int value);
    void onWindowingChanged();
    void onToolModeChanged();

private:
    void loadSlice(int index);
    void applyWindowing(const QImage &sourceImage);

    // UI elements
    SlicerViewer *m_viewer;
    QSlider *m_sliceSlider;
    QSlider *m_brightnessSlider;
    QSlider *m_contrastSlider;

    QLabel *m_statusLabel;
    QLabel *m_sliceInfoLabel;
    QLabel *m_measurementLabel;

    QRadioButton *m_panRadio;
    QRadioButton *m_lineRadio;

    // Data tracking
    QFileInfoList m_imageFiles;
    int m_currentSliceIndex;
    QImage m_rawCurrentImage;
};

#endif // MAINWINDOW_H
