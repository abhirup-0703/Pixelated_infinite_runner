#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSpinBox>
#include <QLabel>
#include <QPushButton>
#include "Game.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onGridUnitChanged(int value);
    void on_jump_clicked();
    void on_duck_clicked();
    void on_retry_clicked();
    void on_scoreChanged(int val);
    void on_highScoreChanged(int val);

private:
    // Declare all widgets previously defined in the .ui file
    Game *main_frame;
    QSpinBox *grid_unit;
    QLabel *grid_unit_label;
    QPushButton *jump_button;
    QPushButton *retry_button;
    QPushButton *pause_button;
    QPushButton *duck_button;
    QLabel *score_value_label; // Corresponds to <QLabel name="score">
    QLabel *hscore_value_label; // Corresponds to <QLabel name="hscore">
    QLabel *score_label; // Corresponds to <QLabel name="score_l">
    QLabel *hscore_label; // Corresponds to <QLabel name="hscore_l">
};

#endif // MAINWINDOW_H
