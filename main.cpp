#include <GL/glut.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <time.h>
#include <iostream>
#include <fstream>
#include <string>

using namespace std;

const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;
const int NUM_PLATFORMS = 6;

// Track window sizes for precise mouse clicking calculations
int currWindowWidth = WINDOW_WIDTH;
int currWindowHeight = WINDOW_HEIGHT;

struct Platform {
    float x, y;
    float width, height;
};

struct Ball {
    float x, y;
    float vx, vy;
    float radius;
    bool onGround;
};

enum GameState {
    STATE_MENU,
    STATE_GAME,
    STATE_ABOUT,
    STATE_HELP
};

GameState currentState = STATE_MENU;

Platform platforms[NUM_PLATFORMS];
Ball ball;

bool gameRunning = true;
bool gameOver = false;
bool gameInProgress = false;
bool isPaused = false;
char gameOverReason[100] = "";

float platformSpeed = 0.003f;
float gravity = -0.002f;
float jumpPower = 0.04f;
int score = 0;
int highScore = 0;

float randomFloat(float min, float max) {
    return min + (float)rand() / ((float)RAND_MAX / (max - min));
}

// ---------------------------------------------------------
// NEW SAVE/LOAD LOGIC USING FSTREAM AND getenv("HOME")
// ---------------------------------------------------------

void saveHighScore() {
    string path = string(getenv("HOME")) + "/rollingball_score.txt";
    ofstream myFile(path.c_str());

    if(!myFile.is_open()){
        cout << "Error opening file to save score!" << endl;
        return;
    }

    myFile << highScore << endl;
    myFile.close();
}

void loadHighScore() {
    string path = string(getenv("HOME")) + "/rollingball_score.txt";
    ifstream myFile(path.c_str());

    if(!myFile.is_open()){
        cout << "No saved score found! Starting fresh at 0." << endl;
        highScore = 0;
        return;
    }

    myFile >> highScore;
    myFile.close();
    cout << "Loaded High Score: " << highScore << endl;
}

// ---------------------------------------------------------

void endGame(const char* reason) {
    gameRunning = false;
    gameOver = true;
    gameInProgress = false;
    sprintf(gameOverReason, "GAME OVER - %s", reason);

    if (score > highScore) {
        highScore = score;
        saveHighScore();
    }
}

void initGame() {
    gameRunning = true;
    gameOver = false;
    gameInProgress = true;
    isPaused = false;
    score = 0;

    float spacing = 0.25f;
    for (int i = 0; i < NUM_PLATFORMS; i++) {
        platforms[i].x = randomFloat(-0.7f, 0.7f);
        platforms[i].y = -0.7f + (i * spacing);
        platforms[i].width = 0.25f;
        platforms[i].height = 0.04f;
    }

    ball.x = platforms[0].x;
    ball.y = platforms[0].y + (platforms[0].height / 2) + ball.radius;
    ball.vx = 0.0f;
    ball.vy = 0.0f;
    ball.radius = 0.06f;
    ball.onGround = true;
}

void updatePlatforms() {
    for (int i = 0; i < NUM_PLATFORMS; i++) {
        platforms[i].y += platformSpeed;

        if (platforms[i].y > 1.0f) {
            platforms[i].y = -1.0f;
            platforms[i].x = randomFloat(-0.7f, 0.7f);
            score++;

            // Instantly save the high score the moment it updates during gameplay
            if (score > highScore) {
                highScore = score;
                saveHighScore();
            }
        }
    }
}

void updateBall() {
    if (!gameRunning) return;

    ball.vy += gravity;
    ball.y += ball.vy;

    ball.vx *= 0.98f;
    ball.x += ball.vx;

    if (ball.x - ball.radius < -1.0f) {
        ball.x = -1.0f + ball.radius;
        ball.vx = 0;
    }
    if (ball.x + ball.radius > 1.0f) {
        ball.x = 1.0f - ball.radius;
        ball.vx = 0;
    }

    ball.onGround = false;

    for (int i = 0; i < NUM_PLATFORMS; i++) {
        float platformTop = platforms[i].y + (platforms[i].height / 2);
        float platformBottom = platforms[i].y - (platforms[i].height / 2);
        float platformLeft = platforms[i].x - (platforms[i].width / 2);
        float platformRight = platforms[i].x + (platforms[i].width / 2);

        if (ball.vy <= 0 &&
            ball.y - ball.radius <= platformTop &&
            ball.y + ball.radius >= platformBottom &&
            ball.x + ball.radius > platformLeft &&
            ball.x - ball.radius < platformRight) {

            float oldBottom = (ball.y - ball.radius) - ball.vy;
            if (oldBottom <= platformTop) {
                ball.y = platformTop + ball.radius;
                ball.vy = 0;
                ball.onGround = true;
                break;
            }
        }
    }

    if (ball.y + ball.radius > 1.0f) {
        endGame("TOP BORDER HIT!");
        return;
    }

    if (ball.y - ball.radius < -1.0f) {
        endGame("FELL OFF THE BOTTOM!");
        return;
    }
}

void jump() {
    if (gameRunning && ball.onGround) {
        ball.vy = jumpPower;
        ball.onGround = false;
    }
}

void moveLeft() {
    if (gameRunning) {
        ball.vx = -0.025f;
    }
}

void moveRight() {
    if (gameRunning) {
        ball.vx = 0.025f;
    }
}

void drawText(float x, float y, void* font, const char* text) {
    glRasterPos2f(x, y);
    for (const char* c = text; *c != '\0'; c++) {
        glutBitmapCharacter(font, *c);
    }
}

void drawRect(float x, float y, float width, float height) {
    glRectf(x - width/2, y - height/2,
            x + width/2, y + height/2);
}

void drawCircle(float cx, float cy, float radius) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= 360; i += 20) {
        float angle = i * 3.14159f / 180.0f;
        float x = cx + radius * cos(angle);
        float y = cy + radius * sin(angle);
        glVertex2f(x, y);
    }
    glEnd();
}

void displayMenu() {
    glColor3f(1.0f, 1.0f, 1.0f);
    drawText(-0.25f, 0.7f, GLUT_BITMAP_HELVETICA_18, "ROLLING BALL");

    char highScoreText[50];
    sprintf(highScoreText, "BEST SCORE: %d", highScore);
    drawText(-0.35f, 0.55f, GLUT_BITMAP_HELVETICA_18, highScoreText);

    glColor3f(0.8f, 0.8f, 0.2f);

    drawText(-0.4f, 0.3f, GLUT_BITMAP_HELVETICA_18, "NEW GAME");

    if (gameInProgress && !gameOver) {
        drawText(-0.4f, 0.15f, GLUT_BITMAP_HELVETICA_18, "CONTINUE");
    } else {
        glColor3f(0.4f, 0.4f, 0.4f);
        drawText(-0.4f, 0.15f, GLUT_BITMAP_HELVETICA_18, "CONTINUE (UNAVAILABLE)");
        glColor3f(0.8f, 0.8f, 0.2f);
    }

    drawText(-0.4f, 0.0f, GLUT_BITMAP_HELVETICA_18, "ABOUT");
    drawText(-0.4f, -0.15f, GLUT_BITMAP_HELVETICA_18, "HELP");
    drawText(-0.4f, -0.3f, GLUT_BITMAP_HELVETICA_18, "QUIT");

    glColor3f(0.6f, 0.6f, 0.6f);
    drawText(-0.8f, -0.9f, GLUT_BITMAP_HELVETICA_10, "Use Mouse Clicks to select");
}

void displayAbout() {
    glColor3f(1.0f, 1.0f, 1.0f);
    drawText(-0.4f, 0.6f, GLUT_BITMAP_HELVETICA_18, "ABOUT");
    drawText(-0.7f, 0.4f, GLUT_BITMAP_HELVETICA_18, "Rolling Ball - Platform Jumper");
    drawText(-0.7f, 0.25f, GLUT_BITMAP_HELVETICA_18, "Avoid the top border and falling off");
    drawText(-0.7f, 0.1f, GLUT_BITMAP_HELVETICA_18, "Score points by making platforms respawn");
    drawText(-0.7f, -0.125f, GLUT_BITMAP_HELVETICA_18, "Developed by: wegen geremew DDU1601938");
    drawText(-0.7f, -0.2f, GLUT_BITMAP_HELVETICA_18, "Version 1.0");
    glColor3f(0.7f, 0.7f, 0.3f);
    drawText(-0.5f, -0.6f, GLUT_BITMAP_HELVETICA_10, "Click anywhere or press ESC to return");
}

void displayHelp() {
    glColor3f(1.0f, 1.0f, 1.0f);
    drawText(-0.4f, 0.6f, GLUT_BITMAP_HELVETICA_18, "HELP");
    drawText(-0.7f, 0.4f, GLUT_BITMAP_HELVETICA_18, "LEFT ARROW  : Move left");
    drawText(-0.7f, 0.25f, GLUT_BITMAP_HELVETICA_18, "RIGHT ARROW : Move right");
    drawText(-0.7f, 0.1f, GLUT_BITMAP_HELVETICA_18, "SPACE       : Jump");
    drawText(-0.7f, -0.05f, GLUT_BITMAP_HELVETICA_18, "P           : Pause/Resume");
    drawText(-0.7f, -0.2f, GLUT_BITMAP_HELVETICA_18, "ESC         : Return to menu (in game)");
    drawText(-0.7f, -0.35f, GLUT_BITMAP_HELVETICA_18, "R           : Restart (game over screen)");
    drawText(-0.7f, -0.55f, GLUT_BITMAP_HELVETICA_18, "Best score saved to HOME/rollingball_score.txt");
    glColor3f(0.7f, 0.7f, 0.3f);
    drawText(-0.5f, -0.8f, GLUT_BITMAP_HELVETICA_10, "Click anywhere or press ESC to return");
}

void displayGame() {
    if (gameRunning) {
        glColor3f(0.3f, 0.7f, 0.3f);
        for (int i = 0; i < NUM_PLATFORMS; i++) {
            drawRect(platforms[i].x, platforms[i].y,
                    platforms[i].width, platforms[i].height);
        }

        glColor3f(0.9f, 0.3f, 0.2f);
        drawCircle(ball.x, ball.y, ball.radius);

        glColor3f(1.0f, 0.8f, 0.6f);
        drawCircle(ball.x - ball.radius*0.2f,
                   ball.y + ball.radius*0.2f,
                   ball.radius*0.25f);

        glColor3f(1.0f, 1.0f, 1.0f);
        char scoreText[50];
        sprintf(scoreText, "SCORE: %d", score);
        drawText(-0.95f, 0.92f, GLUT_BITMAP_HELVETICA_18, scoreText);

        sprintf(scoreText, "BEST: %d", highScore);
        drawText(0.65f, 0.92f, GLUT_BITMAP_HELVETICA_18, scoreText);

        // Display Pause Overlay
        if (isPaused) {
            glColor3f(1.0f, 1.0f, 0.0f);
            drawText(-0.15f, 0.0f, GLUT_BITMAP_HELVETICA_18, "PAUSED");
        }

        glColor3f(0.7f, 0.7f, 0.7f);
        drawText(-0.95f, -0.95f, GLUT_BITMAP_HELVETICA_10,
                "Arrow Keys: Move | Space: Jump | P: Pause | ESC: Menu");
    }
    else if (gameOver) {
        glColor3f(0.8f, 0.2f, 0.2f);
        drawText(-0.45f, 0.4f, GLUT_BITMAP_HELVETICA_18, gameOverReason);

        glColor3f(1.0f, 1.0f, 1.0f);
        char scoreText[50];
        sprintf(scoreText, "FINAL SCORE: %d", score);
        drawText(-0.3f, 0.25f, GLUT_BITMAP_HELVETICA_18, scoreText);

        sprintf(scoreText, "BEST SCORE: %d", highScore);
        drawText(-0.3f, 0.1f, GLUT_BITMAP_HELVETICA_18, scoreText);

        glColor3f(0.7f, 0.7f, 0.3f);
        drawText(-0.55f, -0.1f, GLUT_BITMAP_HELVETICA_18, "PRESS R TO RESTART");
        drawText(-0.55f, -0.25f, GLUT_BITMAP_HELVETICA_18, "PRESS M FOR MENU");
    }
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    switch (currentState) {
        case STATE_MENU:
            displayMenu();
            break;
        case STATE_GAME:
            displayGame();
            break;
        case STATE_ABOUT:
            displayAbout();
            break;
        case STATE_HELP:
            displayHelp();
            break;
    }

    glutSwapBuffers();
}

void update(int value) {
    if (currentState == STATE_GAME && gameRunning && !isPaused) {
        updatePlatforms();
        updateBall();
    }
    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

// Handling mouse clicks
void mouse(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        float glX, glY;

        if (currWindowWidth <= currWindowHeight) {
            glX = (float)x / currWindowWidth * 2.0f - 1.0f;
            glY = -((float)y / currWindowHeight * 2.0f - 1.0f) * ((float)currWindowHeight / currWindowWidth);
        } else {
            glX = ((float)x / currWindowWidth * 2.0f - 1.0f) * ((float)currWindowWidth / currWindowHeight);
            glY = -((float)y / currWindowHeight * 2.0f - 1.0f);
        }

        if (currentState == STATE_MENU) {
            if (glX >= -0.5f && glX <= 0.5f) {
                if (glY >= 0.25f && glY <= 0.35f) {          // NEW GAME
                    initGame();
                    currentState = STATE_GAME;
                } else if (glY >= 0.10f && glY <= 0.20f) {   // CONTINUE
                    if (gameInProgress && !gameOver) {
                        isPaused = false;
                        currentState = STATE_GAME;
                    }
                } else if (glY >= -0.05f && glY <= 0.05f) {  // ABOUT
                    currentState = STATE_ABOUT;
                } else if (glY >= -0.20f && glY <= -0.10f) { // HELP
                    currentState = STATE_HELP;
                } else if (glY >= -0.35f && glY <= -0.25f) { // QUIT
                    exit(0);
                }
            }
        } else if (currentState == STATE_ABOUT || currentState == STATE_HELP) {
            currentState = STATE_MENU;
        }
    }
}

void keyboard(unsigned char key, int x, int y) {
    if (currentState == STATE_MENU) {
        if (key == 27) {
            exit(0);
        }
    }
    else if (currentState == STATE_GAME) {
        switch (key) {
            case ' ':
                if (!isPaused) jump();
                break;
            case 'p':
            case 'P':
                if (!gameOver) {
                    isPaused = !isPaused;
                }
                break;
            case 'r':
            case 'R':
                if (gameOver) {
                    initGame();
                    currentState = STATE_GAME;
                }
                break;
            case 'm':
            case 'M':
                currentState = STATE_MENU;
                break;
            case 27:
                currentState = STATE_MENU;
                break;
        }
    }
    else if (currentState == STATE_ABOUT || currentState == STATE_HELP) {
        if (key == 27) currentState = STATE_MENU;
    }
}

void specialKeys(int key, int x, int y) {
    if (currentState == STATE_GAME && gameRunning && !isPaused) {
        switch (key) {
            case GLUT_KEY_LEFT:
                moveLeft();
                break;
            case GLUT_KEY_RIGHT:
                moveRight();
                break;
        }
    }
}

void specialKeysUp(int key, int x, int y) {
    if (currentState == STATE_GAME && gameRunning && !isPaused) {
        switch (key) {
            case GLUT_KEY_LEFT:
                if (ball.vx < 0) ball.vx = 0;
                break;
            case GLUT_KEY_RIGHT:
                if (ball.vx > 0) ball.vx = 0;
                break;
        }
    }
}

void reshape(int w, int h) {
    currWindowWidth = w;
    currWindowHeight = h;

    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    if (w <= h) {
        gluOrtho2D(-1.0, 1.0, -1.0 * (float)h / (float)w, 1.0 * (float)h / (float)w);
    } else {
        gluOrtho2D(-1.0 * (float)w / (float)h, 1.0 * (float)w / (float)h, -1.0, 1.0);
    }

    glMatrixMode(GL_MODELVIEW);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutCreateWindow("Rolling Ball");

    glClearColor(0.1f, 0.1f, 0.2f, 1.0f);

    srand(time(NULL));

    // Attempt to load score using fstream and HOME directory
    loadHighScore();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutSpecialUpFunc(specialKeysUp);
    glutMouseFunc(mouse);

    glutTimerFunc(16, update, 0);

    glutMainLoop();

    return 0;
}

