#include "Game.h"
#include <QPainter>
#include <QTimer>
#include <QPushButton>
#include <QKeyEvent>
#include <iostream>
#include <QSettings>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <algorithm> // Required for std::remove_if
#include <cstdlib>   // Required for rand()
#include <cmath>     // Required for round()

int t=70;

Game::Game(QWidget *parent)
    : QWidget(parent),
    gridUnit(10),
    obsOffset(-100),
    dinoOffset(0),
    velocity(0),
    state(PlayerState::Ground),
    gameOver(false),
    paused(false),
    score(0),
    highScore(0),
    timer(nullptr),
    jumpTimer(nullptr),
    inverted(false),
    invertAllow(false),
    nightMode(true),
    invertMsg(false),
    shield(0) {

    setFocusPolicy(Qt::StrongFocus);

    int h=567;
    int w=1024;
    // The obstacle definitions determine their type:
    // Negative y: Obstacles starting BELOW ground (coming UP from the water/floor)
    // Positive y: Obstacles starting ABOVE ground (coming DOWN from the air/ceiling)
    //
    // Obstacle.kind: 0 = kelp, 1 = pillar/coral, 2 = plane (sky), 3 = shark (underwater)
    //
    // Fields are: { y, height, width, kind }

    obstacles = {
        // Kelp (rising from seabed)
        {-10, h/gridUnit, 2, 0}, // tall kelp
        {-7,  h/gridUnit, 3, 0}, // medium
        {-5,  h/gridUnit, 5, 0}, // low

        // Coral / Pillar (bridge-like obstacles spanning area)
        {-(h-335)/gridUnit-1, (h-335)/gridUnit+17, 2, 1},
        {-(h-335)/gridUnit-1, (h-335)/gridUnit+15, 3, 1},
        {-(h-335)/gridUnit-1, (h-335)/gridUnit+12, 5, 1},

        // Planes (flying obstacles above the submarine)
        // y positive -> above ground; height small, width larger for wingspan
        {6, 2, 6, 2},
        {10, 2, 5, 2},

        // Sharks (underwater obstacles, start well below surface)
        {-12, 3, 6, 3},
        {-9, 2, 5, 3}
    };

    activeObstacles.push_back({(width() - 100) / gridUnit, rand() % (int)obstacles.size()});

    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &Game::updateObstacle);
    timer->start(t);

    // jump
    jumpTimer = new QTimer(this);
    connect(jumpTimer, &QTimer::timeout, this, &Game::updateDino);

    retryGame();
    loadHighScore();
}

void Game::setGridUnit(int size) {
    gridUnit = size;
    // setFocus();
    update();  // repaint grid
}

void Game::updateObstacle() {
    if (gameOver) return;

    if (shield) {
        shield -= 1;
    }
    score += 1;
    if(t > 45) {
        if(score % 20 == 0) {
            t=std::max(t-1, 40);
            timer->start(t);
            // ensure jumpTimer continues if player state requires it
            if (state != PlayerState::Ground) jumpTimer->start(std::max(t, 40));
        }
    }
    else {
        if(score % 50 == 0) {
            t=std::max(t-1, 20);
            timer->start(t);
            if (state != PlayerState::Ground) jumpTimer->start(std::max(t, 40));
        }
    }
    if (score % 500 == 450) {
        invertMsg = true;
    }
    if (score % 500 == 0) {
        invertAllow = !invertAllow;
        invertMsg = false;
    }
    if (score % 335 == 0) {
        nightMode = !nightMode;
    }
    if(state == PlayerState::Ground) {
        inverted = invertAllow;
    }
    emit scoreChanged(score);

    // --- Dynamic Mountain Parallax Logic ---
    const float parallax_speed = 0.25f; // Mountains move 1/4 the speed of obstacles

    // 1. Move mountains left
    for (auto &m : activeMountains) {
        m.x -= parallax_speed;
    }

    // 2. Remove mountains that have moved completely off-screen to the left (x + width < 0)
    // We check against 0 because x is the left edge of the mountain.
    activeMountains.erase(
        std::remove_if(activeMountains.begin(), activeMountains.end(),
                       [](const ActiveMountain &m){ return m.x + m.width < -1.0f; }),
        activeMountains.end()
        );

    // 3. New Mountain generation (from the right)
    int w_in_grid = width() / gridUnit; // Width of the viewport in grid units (approx 102)

    // Check if a new mountain is needed (if the rightmost mountain is close to or off the right edge)
    if (activeMountains.empty() || activeMountains.back().x * gridUnit < w_in_grid * gridUnit) {

        // Find the rightmost X position of the last mountain (or the screen edge if empty)
        float last_mountain_right_x = activeMountains.empty() ? (float)w_in_grid : activeMountains.back().x + activeMountains.back().width;

        // Add a random gap after the last mountain (5 to 15 grid units)
        float new_mountain_start_x = last_mountain_right_x + (5 + (rand() % 11));

        // Random dimensions for new mountain
        int mountain_h = 10 + (rand() % 15); // Height between 10 and 24 grid units
        int mountain_w = 20 + (rand() % 30); // Width between 20 and 49 grid units

        ActiveMountain m = {new_mountain_start_x, mountain_h, mountain_w};
        activeMountains.push_back(m);
    }
    // ---------------------------------------


    // Move each active obstacle
    for (auto &ao : activeObstacles) {
        // Planes should move slightly faster visually sometimes
        // (we keep the same -1 grid movement; their shape gives perception of speed)
        ao.offset -= 1;
    }

    // Remove obstacle
    activeObstacles.erase(
        std::remove_if(activeObstacles.begin(), activeObstacles.end(),
                       [](const ActiveObstacle &ao){ return 100 + ao.offset * 15 < -50; }),
        activeObstacles.end()
        );

    // new obstacles
    int nextGap = 35 + rand() % 21;

    if (activeObstacles.empty() || activeObstacles.back().offset < (width() / gridUnit) - nextGap) {
        activeObstacles.push_back({(width() - 100) / gridUnit, rand() % (int)obstacles.size()});
    }

    // Collision check
    QRect dinoRect(100, 335 + (dinoOffset - 3) * gridUnit, 3 * gridUnit, 3 * gridUnit);
    for (auto &ao : activeObstacles) {
        auto &obs = obstacles[ao.index];

        // Use the same reduced size factor for collision detection to match visuals
        const float size_factor = 0.8f;
        int obs_w = (int)(obs.width * gridUnit * size_factor);
        int obs_h = (int)(obs.height * gridUnit * size_factor);

        int obs_x_offset = (int)(obs.width * gridUnit * (1.0f - size_factor) / 2.0f);
        int obs_y_offset = (int)(obs.height * gridUnit * (1.0f - size_factor) / 2.0f);

        QRect obsRect(100 + ao.offset * gridUnit + obs_x_offset,
                      335 - obs.height * gridUnit - gridUnit * obs.y + obs_y_offset,
                      obs_w,
                      obs_h);

        if (dinoRect.intersects(obsRect)) {
            if (shield) continue;
            gameOver = true;
            timer->stop();
            jumpTimer->stop();
            if (score > highScore) {
                highScore = score;
                saveHighScore();
                emit highScoreChanged(highScore);
            }
            break;
        }
    }

    if (rand() % 234 == 0) {
        PowerUp p = {width() / gridUnit, 8, rand() % 3, true};
        activePowerUps.push_back(p);
    }
    for (auto &p : activePowerUps) p.x -= 1;
    activePowerUps.erase(
        std::remove_if(activePowerUps.begin(), activePowerUps.end(),
                       [](const PowerUp &p){ return p.x * 10 < -50; }),
        activePowerUps.end()
        );
    for (auto &p : activePowerUps) {
        QRect pRect(100 + p.x * gridUnit, 335 - p.y * gridUnit, 2 * gridUnit, 2 * gridUnit);
        if (dinoRect.intersects(pRect) && p.active) {
            p.active = false;
            activatePowerUp(p.type);
        }
    }

    update();
}

void Game::loadHighScore() {
    QFile file("highscore.txt");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        highScore = 0;   // file not found
        emit highScoreChanged(highScore);
        return;
    }

    QTextStream in(&file);
    in >> highScore;
    file.close();
    emit highScoreChanged(highScore);
}
void Game::saveHighScore() {
    QFile file("highscore.txt");
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return;

    QTextStream out(&file);
    out << highScore;
    file.close();
}

void Game::activatePowerUp(int type) {
    switch (type) {
    case 0: shield = 50; break;
    case 1: t = std::min(t + 5, 120); timer->start(t); break; // slow motion
    case 2: score += 50; break; // instant points
    }
}

void Game::retryGame() {
    dinoOffset = 0;
    velocity = 0;
    state = PlayerState::Ground;
    score = 0;
    gameOver = false;
    paused = false;
    inverted = false;
    invertAllow = false;
    nightMode = true;
    invertMsg = false;
    shield = 0;
    emit scoreChanged(score);

    activeObstacles.clear();  // clear obstacles
    activePowerUps.clear(); // clear power-ups
    activeMountains.clear(); // Clear mountains

    // spawn initial mountains to fill the screen
    int w_in_grid = width() / gridUnit; // Width of the viewport in grid units (approx 102)
    int current_x = w_in_grid; // Start mountains from the right edge, moving backward

    // Generate initial mountains to fill the screen backward
    while (current_x > -10) { // Keep generating until mountains cover just beyond the left edge
        // Random dimensions for new mountains
        int mountain_h = 10 + (rand() % 15); // Height between 10 and 24 grid units
        int mountain_w = 20 + (rand() % 30); // Width between 20 and 49 grid units

        // Position X is the left edge of the new mountain
        current_x -= mountain_w;

        ActiveMountain m = {(float)current_x, mountain_h, mountain_w};
        activeMountains.push_back(m);

        // Add a random gap between mountains (5 to 15 grid units)
        current_x -= 5 + (rand() % 11);
    }
    std::reverse(activeMountains.begin(), activeMountains.end()); // Reverse to draw from left to right

    // spawn initial obstacle
    activeObstacles.push_back({(width() - 100) / gridUnit, rand() % (int)obstacles.size()});

    t = 70;
    timer->start(t);
    emit highScoreChanged(highScore);
    update();
}

void Game::jump() {
    if (gameOver || paused) return;

    // If currently diving (inWater), pressing jump starts a smooth rise back to surface
    if (state == PlayerState::Diving) {
        // start smooth rise
        state = PlayerState::Rising;
        // strong upward velocity (full jump force) to counteract dive
        velocity = -6.0f; // FIX: Increased velocity from -2.5f to -6.0f to immediately overpower dive momentum
        jumpTimer->start(std::max(t, 40));
        return;
    }

    // if currently falling/rising/jumping, ignore jump presses
    if (state == PlayerState::Jumping || state == PlayerState::Falling || state == PlayerState::Rising) return;

    // Normal jump from ground
    state = PlayerState::Jumping;
    velocity = -6; // jump speed
    jumpTimer->start(std::max(t, 40));
}

// duck/dive behaviour: if Jumping, start a smooth fall (doesn't teleport).
// If Rising and the user presses duck, convert to Falling.
// If on ground, enter Diving (dip).
void Game::duck() {
    if (gameOver || paused) return;

    if (state == PlayerState::Jumping) {
        // BEGIN FIX: Cancel jump immediately and return to ground state
        state = PlayerState::Ground;
        dinoOffset = 0;
        velocity = 0;
        jumpTimer->stop();
        update(); // Force a repaint to update the position immediately
        return;
        // END FIX
    }

    if (state == PlayerState::Rising) {
        // user quickly pressed duck while rising — change direction to falling
        state = PlayerState::Falling;
        // set downward velocity but avoid huge jump from negative velocity
        velocity = std::max(2.5f, std::abs(velocity));
        jumpTimer->start(std::max(t, 40));
        return;
    }

    if (state == PlayerState::Falling) {
        // already falling — ignore
        return;
    }

    if (state == PlayerState::Diving) {
        // already diving — ignore or extend dip
        return;
    }

    if (state == PlayerState::Ground) {
        // normal duck/dive from ground
        state = PlayerState::Diving;
        velocity = 5;
        jumpTimer->start(std::max(t, 40));
        return;
    }
}

void Game::updateDino() {
    if(gameOver || paused) return;

    // clamp limits (in grid units). Prevent going off-screen
    const int maxDiveOffset = 20;   // how deep (in grid units) submarine can dive
    const int maxAirOffset = -20;   // how high (negative) submarine can go (in grid units)

    switch (state) {
    case PlayerState::Falling:
        // smooth fall toward ground
        dinoOffset += velocity;
        velocity += 0.6f; // accelerate downward

        // clamp upward limit if weird
        if (dinoOffset < maxAirOffset) dinoOffset = maxAirOffset;

        // If reached or passed ground, clamp and transition into Diving (as earlier behaviour)
        if (dinoOffset >= 0) {
            dinoOffset = 0;
            // After falling triggered by duck while jumping, we go into Diving automatically
            state = PlayerState::Diving;
            // set typical dive velocity for the dip
            velocity = 5;
            jumpTimer->start(std::max(t, 40));
        }
        break;

    case PlayerState::Rising:
        // smooth rise toward surface
        dinoOffset += velocity;
        // upward velocity decreases toward zero
        velocity += 0.6f;

        if (dinoOffset < maxAirOffset) dinoOffset = maxAirOffset;

        // If we've reached surface (dinoOffset <= 0) clamp and go to Ground
        if (dinoOffset <= 0) {
            dinoOffset = 0;
            state = PlayerState::Ground;
            velocity = 0;
            jumpTimer->stop();
        }
        break;

    case PlayerState::Jumping:
        dinoOffset += velocity;
        velocity += 0.6f; // gravity

        if (dinoOffset > 0) dinoOffset = 0; // clamp shouldn't pass ground

        if (dinoOffset == 0) {  // landed
            state = PlayerState::Ground;
            jumpTimer->stop();
            velocity = 0;
        }
        break;

    case PlayerState::Diving:
        dinoOffset += velocity;
        velocity -= 0.6f; // decelerate dive

        // clamp maximum dive depth to avoid going off-screen
        if (dinoOffset > maxDiveOffset) {
            dinoOffset = maxDiveOffset;
            velocity = 0;
        }

        // when the dip finishes (velocity crosses zero and offset returns to 0), come back to ground
        if (dinoOffset <= 0) {
            dinoOffset = 0;
            state = PlayerState::Ground;
            velocity = 0;
            jumpTimer->stop();
        }
        break;

    case PlayerState::Ground:
    default:
        // nothing to update; ensure stable
        break;
    }

    update();
}

void Game::keyPressEvent(QKeyEvent *event) {
    if(!inverted) {
        if (event->key() == Qt::Key_Up || event->key() == Qt::Key_W) {
            jump();
        }
        if (event->key() == Qt::Key_Down || event->key() == Qt::Key_S) {
            duck();
        }
    }
    else {
        if (event->key() == Qt::Key_Down || event->key() == Qt::Key_S) {
            jump();
        }
        if (event->key() == Qt::Key_Up || event->key() == Qt::Key_W) {
            duck();
        }
    }
    if (event->key() == Qt::Key_R) {
        retryGame();
    }
    if (event->key() == Qt::Key_P) {
        togglePause();
    }
}

void Game::togglePause() {
    if (gameOver) return;

    if (!paused) {
        timer->stop();
        if (state != PlayerState::Ground) jumpTimer->stop();
        paused = true;
        setFocus();
    } else {
        timer->start(t);
        if (state != PlayerState::Ground) jumpTimer->start(std::max(t, 40));
        paused = false;
        setFocus();
    }

    auto btn = qobject_cast<QPushButton*>(sender());
    if (btn) {
        btn->setText(paused ? "Resume" : "Pause");
    }

    update();
}

void Game::paintEvent(QPaintEvent *) {
    QPainter painter(this);

    QColor water = Qt::darkCyan;
    QColor boundary = Qt::cyan;
    if (inverted) {
        painter.translate(0, height());
        painter.scale(1, -1);
    }

    if (nightMode) {
        painter.fillRect(rect(), QColor(0, 0, 0));
    }
    else {
        painter.fillRect(rect(), QColor(250, 250, 250));
        water = water.lighter(160);
        boundary = Qt::blue;
    }

    // --- Draw Parallax Mountains (Pixelated) ---
    QColor mountainColor = QColor(100, 100, 100).darker(nightMode ? 100 : 150);
    painter.setPen(Qt::NoPen);

    // Pixel size chosen relative to gridUnit but kept small for uniform look.
    int pixelSize = std::min(6, std::max(2, gridUnit / 2));

    for (const auto &m : activeMountains) {
        // Convert float grid units to pixel coordinates
        float draw_x = m.x * gridUnit;
        float base_x_end = (m.x + m.width) * gridUnit;
        float peak_x = (m.x + m.width/2.0f) * gridUnit;

        int baseY = 335;
        int peakY = 335 - m.height * gridUnit;

        // Avoid degenerate mountains
        if (peakY >= baseY) continue;

        // Rasterize the triangle from peakY to baseY using blocks of pixelSize.
        // For each raster line y, compute the left/right X interpolation between peak and base edges.
        for (int y = peakY; y <= baseY; y += pixelSize) {
            // t = 0 at peak, 1 at base
            float t = float(y - peakY) / float(baseY - peakY);

            // Interpolate left and right X positions for the horizontal span at this y
            float leftX  = peak_x + (draw_x     - peak_x) * t;
            float rightX = peak_x + (base_x_end - peak_x) * t;

            // Ensure integer stepping aligned to pixelSize for a consistent block grid
            int startX = (int)std::floor(leftX);
            int endX   = (int)std::ceil(rightX);

            // Snap startX so blocks align on pixelSize grid to keep mountains visually uniform
            int alignOffset = startX % pixelSize;
            if (alignOffset < 0) alignOffset += pixelSize;
            startX -= alignOffset;

            for (int x = startX; x <= endX; x += pixelSize) {
                painter.fillRect(x, y, pixelSize, pixelSize, mountainColor);
            }
        }
    }
    // -------------------------------

    painter.fillRect(0, 335, width(), height() - 335, water);
    painter.fillRect(0, 335, width(), 1, boundary);

    // ====================================================================
    // --- Submarine/Player Drawing Logic (PIXELATED) ---

    // Submarine dimensions (roughly 4 grid units wide, 2 high)
    const int sub_width = 4 * gridUnit;
    const int sub_height = 2 * gridUnit;
    const int player_x = 100;
    const int player_y = 335 + (dinoOffset - 3) * gridUnit;

    // Pixelation block size for player (use same pixelSize as mountains for consistency)
    int px = std::max(2, std::min(pixelSize, gridUnit / 2));

    // We'll rasterize an ellipse-ish capsule into blocks to create a pixelated sub.
    QColor subColor = nightMode ? Qt::darkGray : Qt::gray;
    painter.setPen(Qt::NoPen);
    painter.setBrush(subColor);

    // center and radii in pixels
    int cx = player_x + sub_width / 2;
    int cy = player_y + sub_height / 2 + gridUnit/4;
    float rx = sub_width / 2.0f;
    float ry = sub_height / 2.0f;

    for (int yy = player_y; yy < player_y + sub_height + gridUnit/2; yy += px) {
        for (int xx = player_x; xx < player_x + sub_width; xx += px) {
            // Normalize to ellipse equation
            float nx = (xx + px/2.0f - cx) / rx;
            float ny = (yy + px/2.0f - cy) / ry;
            if (nx*nx + ny*ny <= 1.1f) { // a little tolerance
                painter.fillRect(xx, yy, px, px, subColor);
            }
        }
    }

    // Cockpit (pixel)
    painter.setBrush(Qt::cyan);
    int cockpit_w = std::max(px, px*2);
    int cockpit_x = player_x + (int)(sub_width * 0.65f);
    int cockpit_y = player_y + (int)(sub_height * 0.55f);
    for (int yy = cockpit_y; yy < cockpit_y + cockpit_w; yy += px) {
        for (int xx = cockpit_x; xx < cockpit_x + cockpit_w; xx += px) {
            painter.fillRect(xx, yy, px, px, Qt::cyan);
        }
    }

    // Fire Jet (when jumping) - pixelated flame
    if (state == PlayerState::Jumping) {
        int jet_x = player_x + sub_width / 2;
        int jet_y = player_y + sub_height + gridUnit / 2;
        int flame_height = gridUnit + (int)(std::abs(velocity) * gridUnit / 3.0f);

        // outer yellow
        painter.setBrush(Qt::yellow);
        for (int y = jet_y; y < jet_y + flame_height; y += px) {
            int half_w = std::max(1, (flame_height - (y-jet_y)) / (px*2) + 1);
            for (int x = jet_x - half_w*px; x <= jet_x + half_w*px; x += px) {
                painter.fillRect(x, y, px, px, Qt::yellow);
            }
        }
        // inner red
        painter.setBrush(Qt::red);
        for (int y = jet_y; y < jet_y + flame_height*0.7; y += px) {
            int half_w = std::max(1.0, (flame_height*0.7 - (y-jet_y)) / (px*2) + 1);
            for (int x = jet_x - half_w*px; x <= jet_x + half_w*px; x += px) {
                painter.fillRect(x, y, px, px, Qt::red);
            }
        }
    }

    // ====================================================================

    // Draw Shield effect (now around the submarine)
    if (shield) {
        QPen pen(Qt::yellow, std::max(2, gridUnit/2));
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(player_x - 5, player_y - 5, sub_width + 10, sub_height + gridUnit + 10);
        painter.setPen(Qt::NoPen);
    }

    // --- Draw Obstacles (including newly added planes and sharks) ---
    const float size_factor = 0.8f; // 80% size for pixelated look
    painter.setPen(Qt::black);

    for (auto &ao : activeObstacles) {
        auto &obs = obstacles[ao.index];

        int total_w = obs.width * gridUnit;
        int total_h = obs.height * gridUnit;

        int obs_w = (int)(total_w * size_factor);
        int obs_h = (int)(total_h * size_factor);

        // Calculate the drawing position of the centered, scaled obstacle
        int obs_x_pos = 100 + ao.offset * gridUnit + (total_w - obs_w) / 2;
        int obs_y_pos = 335 - obs.height * gridUnit - gridUnit * obs.y + (total_h - obs_h) / 2;

        QRect drawRect(obs_x_pos, obs_y_pos, obs_w, obs_h);

        // For pixelated obstacles we reuse px (pixel block size)
        painter.setPen(Qt::NoPen);

        switch (obs.kind) {
        case 0: { // Kelp / seaweed (rising from sea floor) - existing look
            QColor kelpColor = nightMode ? QColor(50, 150, 50) : QColor(0, 80, 0);
            painter.setBrush(kelpColor);

            // Draw the main, slightly curved stalk
            painter.drawRoundedRect(drawRect, gridUnit / 4, gridUnit / 4);

            // Add small "leaves" or "fronds" for realism
            painter.setBrush(kelpColor.lighter(130));
            int leaf_size = gridUnit / 2;
            int num_leaves = obs_h / gridUnit;
            for (int i = 0; i < num_leaves; ++i) {
                int leaf_y = obs_y_pos + i * gridUnit;
                if (i % 2 == 0) {
                    painter.drawRect(obs_x_pos - leaf_size, leaf_y, leaf_size, leaf_size);
                } else {
                    painter.drawRect(obs_x_pos + obs_w, leaf_y, leaf_size, leaf_size);
                }
            }
            break;
        }
        case 1: { // Coral / pillar - existing look
            QColor coralColor = nightMode ? QColor(180, 90, 90) : QColor(120, 50, 50);
            painter.setBrush(coralColor);

            // Draw the main, rough pillar block
            painter.drawRect(drawRect);

            // Add irregular edges/texture for a rock/coral look
            painter.setBrush(coralColor.darker(150));
            int texture_block = gridUnit / 3;

            // Texture for top/bottom edge (gives a jagged, realistic look)
            painter.drawRect(obs_x_pos, obs_y_pos, texture_block, texture_block);
            painter.drawRect(obs_x_pos + obs_w - texture_block, obs_y_pos, texture_block, texture_block);
            painter.drawRect(obs_x_pos + obs_w - texture_block, obs_y_pos + obs_h - texture_block, texture_block, texture_block);
            painter.drawRect(obs_x_pos, obs_y_pos + obs_h - texture_block, texture_block, texture_block);

            // Add small internal details
            painter.setBrush(coralColor.lighter(150));
            painter.drawRect(obs_x_pos + obs_w / 3, obs_y_pos + obs_h / 3, texture_block * 2, texture_block * 2);
            break;
        }
        case 2: { // Plane - PIXELATED
            QColor planeColor = nightMode ? QColor(220, 220, 220) : QColor(80, 80, 80);
            painter.setBrush(planeColor);

            // plane body: draw blocks in an elliptical body plus pixel wings
            for (int y = obs_y_pos; y < obs_y_pos + obs_h; y += px) {
                for (int x = obs_x_pos; x < obs_x_pos + obs_w; x += px) {
                    // ellipse body center approx
                    float nx = (x + px/2.0f - (obs_x_pos + obs_w/2.0f)) / (obs_w / 2.0f);
                    float ny = (y + px/2.0f - (obs_y_pos + obs_h/2.0f)) / (obs_h / 2.0f);
                    if (nx*nx + ny*ny <= 1.1f) {
                        painter.fillRect(x, y, px, px, planeColor);
                    }
                }
            }
            // wings (pixel rectangles)
            painter.fillRect(obs_x_pos + obs_w/4, obs_y_pos + obs_h/2, obs_w/2, px, planeColor);
            painter.fillRect(obs_x_pos + obs_w/8, obs_y_pos + obs_h/2 + px, obs_w/2, px, planeColor);

            // tail (small block)
            painter.fillRect(obs_x_pos + obs_w - px*2, obs_y_pos + obs_h/4, px*2, px*2, planeColor);

            // contrail: small pixel dashes behind the plane
            painter.setBrush(Qt::white);
            int cx = obs_x_pos - gridUnit;
            int cy = obs_y_pos + obs_h/2;
            for (int i = 0; i < 6; ++i) {
                painter.fillRect(cx - i * gridUnit * 1.2, cy, px, px/2 + 1, Qt::white);
            }
            break;
        }
        case 3: { // Shark - PIXELATED
            QColor sharkBody = nightMode ? QColor(130, 130, 140) : QColor(60, 60, 80);
            painter.setBrush(sharkBody);

            // simple torpedo body (pixel ellipse)
            for (int y = obs_y_pos; y < obs_y_pos + obs_h; y += px) {
                for (int x = obs_x_pos; x < obs_x_pos + obs_w; x += px) {
                    float nx = (x + px/2.0f - (obs_x_pos + obs_w/2.0f)) / (obs_w / 2.0f);
                    float ny = (y + px/2.0f - (obs_y_pos + obs_h/2.0f)) / (obs_h / 2.0f);
                    if (nx*nx + ny*ny <= 1.2f) {
                        painter.fillRect(x, y, px, px, sharkBody);
                    }
                }
            }

            // fin (pixel triangle)
            painter.setBrush(sharkBody.darker(120));
            int fin_x = obs_x_pos + obs_w/3;
            int fin_y = obs_y_pos + obs_h/4;
            painter.fillRect(fin_x, fin_y - px, px*2, px*2, sharkBody.darker(120));
            painter.fillRect(fin_x + px, fin_y - px*2, px, px*2, sharkBody.darker(120));

            // tail (blocks)
            painter.fillRect(obs_x_pos + obs_w, obs_y_pos + obs_h/4, px, px, sharkBody.darker(120));
            painter.fillRect(obs_x_pos + obs_w + px, obs_y_pos + obs_h/4 - px, px, px, sharkBody.darker(120));
            painter.fillRect(obs_x_pos + obs_w + px, obs_y_pos + obs_h/2 + px, px, px, sharkBody.darker(120));

            // eye
            painter.setBrush(Qt::white);
            painter.fillRect(obs_x_pos + obs_w/4, obs_y_pos + obs_h/4, px, px, Qt::white);
            painter.setBrush(Qt::black);
            painter.fillRect(obs_x_pos + obs_w/4 + px/3, obs_y_pos + obs_h/4 + px/3, px/2, px/2, Qt::black);

            // teeth (small white pixels)
            painter.setBrush(Qt::white);
            int teeth_x = obs_x_pos + obs_w/2;
            int teeth_y = obs_y_pos + obs_h - px;
            for (int i = 0; i < 3; ++i) {
                painter.fillRect(teeth_x + i * (px), teeth_y, px/2, px/2, Qt::white);
            }
            break;
        }
        default:
            // fallback to simple rectangle if unknown
            painter.setBrush(Qt::magenta);
            painter.drawRect(drawRect);
            break;
        }
    }
    // -----------------------------------


    if (gameOver) {
        painter.save();
        painter.resetTransform();

        QFont font("Arial", 18, QFont::Bold);
        painter.setFont(font);

        QString text = "GAME OVER!\nPress R to Retry";

        painter.setPen(QPen(Qt::black, 1));
        for (int dx = -1; dx <= 1; ++dx) {
            for (int dy = -1; dy <= 1; ++dy) {
                if (dx == 0 && dy == 0) continue;
                painter.drawText(rect().translated(dx, dy), Qt::AlignCenter, text);
            }
        }

        painter.setPen(Qt::white);
        painter.drawText(rect(), Qt::AlignCenter, text);
        painter.restore();
    }

    // --- POWER-UPS (bigger + more noticeable, with glyph icon) ---
    for (auto &p : activePowerUps) {
        if (!p.active) continue;

        // larger size: 3 grid units (was 2). You can tweak this constant to change visual size.
        int puSize = std::max(2, 3 * gridUnit / 1); // drives pixel size of power-up box
        QRect r(100 + p.x * gridUnit - puSize/4,
                335 - p.y * gridUnit - puSize/4,
                puSize,
                puSize);

        QColor baseColor = (p.type == 0) ? Qt::yellow : (p.type == 1) ? Qt::cyan : Qt::magenta;

        // Glow: draw a slightly bigger translucent rect behind
        painter.setPen(Qt::NoPen);
        QColor glow = baseColor;
        glow.setAlpha(100);
        painter.setBrush(glow);
        painter.drawRoundedRect(r.adjusted(-puSize/4, -puSize/4, puSize/4, puSize/4), puSize/4, puSize/4);

        // Main box
        painter.setBrush(baseColor);
        painter.setPen(QPen(Qt::black, std::max(1, gridUnit/6)));
        painter.drawRoundedRect(r, puSize/6, puSize/6);

        // Icon glyphs (font size scales with gridUnit)
        QFont f("Arial", std::max(8, gridUnit), QFont::Bold);
        painter.setFont(f);
        painter.setPen(Qt::black);

        QString symbol =
            (p.type == 0) ? "◆" :     // shield (Diamond)
                (p.type == 1) ? "⏱" :    // slow motion (Stopwatch)
                "★";   // instant points (Star)

        painter.drawText(r, Qt::AlignCenter, symbol);
    }

    if(invertMsg && !gameOver) {
        painter.save();
        painter.resetTransform();

        QFont font("Arial", 16, QFont::Bold);
        painter.setFont(font);

        QString text = "Gravity will be reversed";

        painter.setPen(QPen(Qt::black, 1));
        for (int dx = -1; dx <= 1; ++dx) {
            for (int dy = -1; dy <= 1; ++dy) {
                if (dx == 0 && dy == 0) continue;
                painter.drawText(rect().translated(dx, dy), Qt::AlignCenter, text);
            }
        }

        painter.setPen(Qt::white);
        painter.drawText(rect(), Qt::AlignCenter, text);
        painter.restore();
    }
}
