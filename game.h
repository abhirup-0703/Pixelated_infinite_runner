#ifndef GAME_H
#define GAME_H

#include <QWidget>
#include <QTimer>
#include <vector>
#include <algorithm> // Required for std::max

class Game : public QWidget {
    Q_OBJECT

public:
    explicit Game(QWidget *parent = nullptr);
    void setGridUnit(int size);
    void jump();
    void duck();
    void retryGame();
    void togglePause();
    void loadHighScore();
    void saveHighScore();

    int getHighScore() const { return highScore; }

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void updateObstacle();
    void updateDino();
    void activatePowerUp(int type);

signals:
    void scoreChanged(int);
    void highScoreChanged(int);

private:
    int gridUnit;
    int obsOffset;
    int dinoOffset;
    float velocity;

    // Single state machine for player vertical state
    enum class PlayerState { Ground, Jumping, Diving, Falling, Rising };
    PlayerState state;

    bool gameOver;
    bool paused;
    int score;
    int highScore;
    QTimer *timer;
    QTimer *jumpTimer;

    struct Obstacle {
        int y;      // positive => above ground (sky), negative => below ground (underwater)
        int height; // in grid units
        int width;  // in grid units
        int kind;   // 0 = kelp, 1 = coral/pillar, 2 = plane (sky), 3 = shark (underwater)
    };

    std::vector<Obstacle> obstacles;
    int currentObstacleIndex;

    struct ActiveObstacle {
        int offset;
        int index;
    };

    std::vector<ActiveObstacle> activeObstacles;

    bool inverted;
    bool invertAllow;
    bool nightMode;
    bool invertMsg;

    struct PowerUp {
        int x;
        int y;
        int type; // 0: shield, 1: slow-motion, 2: instant points
        bool active;
    };
    std::vector<PowerUp> activePowerUps;
    int shield;

    // New struct for dynamically generated mountains
    struct ActiveMountain {
        float x;      // X position in grid units (using float for sub-grid movement)
        int height; // Height in grid units (randomized)
        int width;  // Base width in grid units (randomized)
    };
    std::vector<ActiveMountain> activeMountains;
};

#endif // GAME_H
