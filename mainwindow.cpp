#include "mainwindow.h"
#include "Game.h"
#include <QWidget>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>

// Removed #include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    // --- 1. Window Setup (Matching previous .ui properties) ---
    // Size: 1111x750
    setFixedSize(1111, 750);
    setWindowTitle("MainWindow");

    // Setup Central Widget
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    // --- 2. Instantiate and Position Widgets using QWidget::setGeometry (Matching .ui geometry) ---

    // Game Frame (Custom Widget)
    main_frame = new Game(centralWidget);
    // x=40, y=50, width=1024, height=567
    main_frame->setGeometry(40, 50, 1024, 567);
    main_frame->setFocusPolicy(Qt::StrongFocus);

    // Grid Unit SpinBox
    grid_unit = new QSpinBox(centralWidget);
    // x=815, y=640, width=80, height=40
    grid_unit->setGeometry(815, 640, 80, 40);
    grid_unit->setRange(1, 100);
    grid_unit->setValue(10);

    // Grid Unit Label
    grid_unit_label = new QLabel("Grid_Unit :", centralWidget);
    // x=735, y=640, width=75, height=40
    grid_unit_label->setGeometry(735, 640, 75, 40);

    // Jump Button
    jump_button = new QPushButton("Jump ⮝", centralWidget);
    // x=445, y=640, width=100, height=40
    jump_button->setGeometry(445, 640, 100, 40);

    // Retry Button
    retry_button = new QPushButton("Retry", centralWidget);
    // x=320, y=640, width=100, height=40
    retry_button->setGeometry(320, 640, 100, 40);

    // Pause Button
    pause_button = new QPushButton("Pause", centralWidget);
    // x=195, y=640, width=100, height=40
    pause_button->setGeometry(195, 640, 100, 40);

    // Duck Button
    duck_button = new QPushButton("Duck ⮟", centralWidget);
    // x=570, y=640, width=100, height=40
    duck_button->setGeometry(570, 640, 100, 40);

    // Score Label (Title)
    score_label = new QLabel("Score", centralWidget);
    // x=630, y=5, width=40, height=35
    score_label->setGeometry(630, 5, 40, 35);

    // Score Value
    score_value_label = new QLabel("0", centralWidget); // Initial placeholder
    // x=670, y=5, width=70, height=35
    score_value_label->setGeometry(670, 5, 70, 35);

    // High Score Label (Title)
    hscore_label = new QLabel("Highest score", centralWidget);
    // x=789, y=5, width=91, height=35
    hscore_label->setGeometry(789, 5, 91, 35);

    // High Score Value
    hscore_value_label = new QLabel("0", centralWidget); // Initial placeholder
    // x=880, y=5, width=70, height=35
    hscore_value_label->setGeometry(880, 5, 70, 35);

    // --- 3. Connections (Matching previous .ui connections) ---

    // UI to MainWindow Slots
    connect(grid_unit, SIGNAL(valueChanged(int)),
            this, SLOT(onGridUnitChanged(int)));
    connect(retry_button, &QPushButton::clicked, this, &MainWindow::on_retry_clicked);
    connect(jump_button, &QPushButton::clicked, this, &MainWindow::on_jump_clicked);
    connect(duck_button, &QPushButton::clicked, this, &MainWindow::on_duck_clicked);

    // Game to MainWindow Slots (Score updates)
    connect(main_frame, &Game::scoreChanged, this, &MainWindow::on_scoreChanged);
    connect(main_frame, &Game::highScoreChanged, this, &MainWindow::on_highScoreChanged);

    // Pause button directly to Game::togglePause
    connect(pause_button, &QPushButton::clicked, main_frame, &Game::togglePause);

    // Initial setup
    hscore_value_label->setText(QString::number(main_frame->getHighScore()));
    main_frame->setFocus();
}

MainWindow::~MainWindow() {
    // No need to delete ui pointer anymore
}

// --- SLOT IMPLEMENTATIONS ---

void MainWindow::onGridUnitChanged(int value) {
    main_frame->setGridUnit(value);
}

void MainWindow::on_jump_clicked() {
    main_frame->jump();
    main_frame->setFocus();
}

void MainWindow::on_duck_clicked() {
    main_frame->duck();
    main_frame->setFocus();
}

void MainWindow::on_retry_clicked() {
    main_frame->retryGame();
    pause_button->setText("Pause");
    main_frame->setFocus();
}

void MainWindow::on_scoreChanged(int val) {
    score_value_label->setText(QString::number(val));
}

void MainWindow::on_highScoreChanged(int val) {
    hscore_value_label->setText(QString::number(val));
}
