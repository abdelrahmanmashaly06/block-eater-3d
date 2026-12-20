/*
 ============================================================
  BLOCK EATER 3D   (a simple maze game, OpenGL + GLUT)
 ============================================================

  HOW TO PLAY
    Arrow keys or W A S D : move
    ESC                   : quit
    Yellow block          : score + 1
    Red block             : score - 1   (avoid it)
    Eat all the yellow blocks before the time ends to win.

  WHERE EACH PROJECT REQUIREMENT IS
    1. Timer on screen ............ drawScoreAndTimer()
    2. Score on screen ............ drawScoreAndTimer()
    3. Patterned background ....... drawBackground()
    4. Player with 3+ shapes ...... drawPlayer(), keyboard(), special()
    5. Menu with Start and Exit ... drawMenu(), mouseClick()
    6. Score and timer logic ...... eatBlock(), countdown()
    7. 3D game .................... init3D(), reshape(), drawGame()
 ============================================================
*/

#ifdef _WIN32
#include <windows.h>    // needed on Windows before the OpenGL files
#endif
#include <stdlib.h>     // exit()
#include <stdio.h>      // sprintf()
#include <string.h>     // strlen()
#include <GL/glut.h>    // OpenGL + GLUT


// ============================================================
//  SECTION 1: GLOBAL VARIABLES
//  They are global because many functions need to use them.
// ============================================================

// --- Window size in pixels (reshape() updates it) ---
int phyWidth  = 800;
int phyHeight = 700;

// --- Logical size, used for the 2D things (text and buttons) ---
// The screen goes from 0 to 100 in x and from 0 to 100 in y.
int logWidth  = 100;
int logHeight = 100;

// --- Which screen are we on? ---
// 0 = main menu,  1 = playing,  2 = you win,  3 = time is up
int status = 0;

// --- Score and time ---
int score      = 0;
int timeLeft   = 60;    // seconds left
int blocksLeft = 0;     // yellow blocks still in the maze

// --- The maze ---
// 0 = empty,  1 = wall,  2 = yellow block,  3 = red block
// You can change these numbers to design your own maze.
const int ROWS = 11;
const int COLS = 13;

int startMaze[ROWS][COLS] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,2,2,3,2,2,1,2,2,2,2,2,1},
    {1,2,1,1,1,2,1,2,1,1,1,2,1},
    {1,2,2,2,2,2,2,2,2,2,2,2,1},
    {1,2,1,1,2,1,2,1,2,1,1,2,1},
    {1,2,2,2,2,2,3,2,2,2,2,2,1},
    {1,2,1,1,2,1,1,1,2,1,1,2,1},
    {1,2,2,2,2,2,0,2,2,2,2,2,1},     // the 0 is where the player starts
    {1,2,1,1,1,2,1,2,1,1,1,2,1},
    {1,2,2,2,2,2,1,2,2,3,2,2,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1}
};

// The copy we play on. Eaten blocks become 0 here, and
// startMaze stays the same so we can play again.
int maze[ROWS][COLS];

// --- The player ---
int   playerRow = 7;        // the cell the player is in (or going to)
int   playerCol = 6;
float playerX   = 6;        // where we draw the player. It slides
float playerZ   = 7;        // smoothly to (playerCol, playerRow).
float playerAngle = 0;      // which way the face is looking (degrees)
float speed = 0.0625;       // how much it slides each frame (1/16 of a cell)
                            // allowed: 0.03125 (slow), 0.0625, 0.125 (fast)

int dirRow  = 0, dirCol  = 0;   // the direction it is moving now
int wantRow = 0, wantCol = 0;   // the direction of the last key pressed

// --- Animation ---
float angle = 0;            // makes the blocks spin

// --- Menu buttons (center of each button, in logical units) ---
int buttonWid    = 30;
int buttonHeight = 10;
int startX = 50, startY = 50;
int exitX  = 50, exitY  = 33;


// ============================================================
//  SECTION 2: SETUP
// ============================================================

// init3D(): runs once at the start.
// Turns on depth (near things hide far things) and the light.
void init3D()
{
    glClearColor(0.05, 0.05, 0.15, 0);
    glEnable(GL_DEPTH_TEST);

    glEnable(GL_LIGHTING);          // main switch for the light
    glEnable(GL_LIGHT0);            // turn on light number 0
    glEnable(GL_COLOR_MATERIAL);    // lets glColor3f work with lighting
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_NORMALIZE);         // keeps the light correct after scaling

    // Colors of the light
    GLfloat ambient[]  = {0.3, 0.3, 0.3, 1.0};   // light from everywhere
    GLfloat diffuse[]  = {1.0, 1.0, 1.0, 1.0};   // the main light
    GLfloat specular[] = {1.0, 1.0, 1.0, 1.0};   // the shiny spot
    glLightfv(GL_LIGHT0, GL_AMBIENT,  ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE,  diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specular);

    // Make the shapes a little shiny
    GLfloat shine[] = {0.4, 0.4, 0.4, 1.0};
    glMaterialfv(GL_FRONT, GL_SPECULAR, shine);
    glMateriali(GL_FRONT, GL_SHININESS, 50);
}

// reshape(): GLUT calls it when the window opens or changes size.
// It sets the 3D camera lens (perspective), so far things look smaller.
void reshape(int w, int h)
{
    if (h == 0) h = 1;              // so we never divide by zero
    phyWidth  = w;                  // save the new size for the mouse
    phyHeight = h;

    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (float)w / h, 1.0, 100.0);
    glMatrixMode(GL_MODELVIEW);
}

// startGame(): resets everything and starts a new game.
// Called when the player clicks the Start button.
void startGame()
{
    score      = 0;
    timeLeft   = 60;
    blocksLeft = 0;

    // Copy the maze and count the yellow blocks
    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < COLS; col++) {
            maze[row][col] = startMaze[row][col];
            if (maze[row][col] == 2) blocksLeft++;
        }
    }

    // Put the player back at the start, not moving
    playerRow = 7;   playerCol = 6;
    playerX   = 6;   playerZ   = 7;
    playerAngle = 0;
    dirRow  = 0;     dirCol  = 0;
    wantRow = 0;     wantCol = 0;

    status = 1;      // go to the playing screen
}


// ============================================================
//  SECTION 3: 2D DRAWING (background, text, buttons)
// ============================================================

// begin2D(): switches from 3D to a flat 100 x 100 screen.
// We use it before drawing text, buttons and the background.
void begin2D()
{
    glDisable(GL_LIGHTING);         // flat things don't need light
    glDisable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();                 // save the 3D lens
    glLoadIdentity();
    gluOrtho2D(0.0, logWidth, 0.0, logHeight);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();                 // save the 3D camera
    glLoadIdentity();
}

// end2D(): goes back to 3D after begin2D().
void end2D()
{
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();                  // bring back the 3D lens
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();                  // bring back the 3D camera

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

// printSome(): writes text on the screen at (x, y).
// It draws the letters one by one. Set the color before calling it.
void printSome(const char *str, int x, int y)
{
    glRasterPos2d(x, y);
    for (int i = 0; i < (int)strlen(str); i++)
        glutBitmapCharacter(GLUT_BITMAP_TIMES_ROMAN_24, str[i]);
}

// drawBackground(): the pattern behind the game.
// Two loops draw a grid of diamonds, and the color changes
// from one diamond to the next.
void drawBackground()
{
    begin2D();
    for (int row = 0; row <= 10; row++) {
        for (int col = 0; col <= 10; col++) {
            int x = col * 10;       // center of this diamond
            int y = row * 10;

            if ((row + col) % 2 == 0) glColor3f(0.16, 0.10, 0.32);  // purple
            else                      glColor3f(0.08, 0.14, 0.30);  // dark blue

            glBegin(GL_POLYGON);
                glVertex2f(x - 5, y);       // left
                glVertex2f(x,     y - 5);   // bottom
                glVertex2f(x + 5, y);       // right
                glVertex2f(x,     y + 5);   // top
            glEnd();
        }
    }
    end2D();
}

// drawButton(): draws one button (a rectangle with text on it).
// cx, cy = center of the button.   textX = where the text starts.
void drawButton(int cx, int cy, const char *text, int textX)
{
    glBegin(GL_POLYGON);
        glVertex2f(cx - buttonWid/2, cy - buttonHeight/2);
        glVertex2f(cx + buttonWid/2, cy - buttonHeight/2);
        glVertex2f(cx + buttonWid/2, cy + buttonHeight/2);
        glVertex2f(cx - buttonWid/2, cy + buttonHeight/2);
    glEnd();

    glColor3f(1.0, 1.0, 1.0);
    printSome(text, textX, cy - 1);
}

// drawMenu(): draws the menu with the Start and Exit buttons.
// After a game ends, the same menu also shows the result.
void drawMenu()
{
    char text[50];

    begin2D();

    glColor3f(1.0, 0.85, 0.2);
    printSome("BLOCK EATER 3D", 36, 80);

    glColor3f(1.0, 1.0, 1.0);
    if (status == 0) {
        printSome("Eat the yellow blocks, avoid the red ones", 25, 68);
    }
    if (status == 2) {
        sprintf(text, "YOU WIN!  Score: %d", score);
        printSome(text, 37, 68);
    }
    if (status == 3) {
        sprintf(text, "TIME IS UP!  Score: %d", score);
        printSome(text, 36, 68);
    }

    glColor3f(0.1, 0.6, 0.3);                       // green button
    drawButton(startX, startY, "Start Game", 43);

    glColor3f(0.75, 0.2, 0.2);                      // red button
    drawButton(exitX, exitY, "Exit", 47);

    end2D();
}

// drawScoreAndTimer(): writes the score and the time at the top.
// sprintf puts the number inside the text.
void drawScoreAndTimer()
{
    char text[50];

    begin2D();

    glColor3f(1.0, 1.0, 1.0);
    sprintf(text, "Score: %d", score);
    printSome(text, 5, 94);

    if (timeLeft <= 10) glColor3f(1.0, 0.3, 0.3);   // red in the last 10 seconds
    sprintf(text, "Time: %d", timeLeft);
    printSome(text, 82, 94);

    end2D();
}


// ============================================================
//  SECTION 4: 3D DRAWING (maze and player)
//  Every cell of the maze is 1 unit wide, so the cell (row, col)
//  is drawn at x = col and z = row.
// ============================================================

// drawMaze(): draws the floor, the walls and the blocks.
// It looks at every cell and draws a cube depending on its number.
void drawMaze()
{
    // The floor: one big flat square under the maze
    glColor3f(0.12, 0.12, 0.2);
    glBegin(GL_QUADS);
        glNormal3f(0, 1, 0);                        // the floor faces up
        glVertex3f(-0.5,        -0.5, -0.5);
        glVertex3f(-0.5,        -0.5, ROWS - 0.5);
        glVertex3f(COLS - 0.5,  -0.5, ROWS - 0.5);
        glVertex3f(COLS - 0.5,  -0.5, -0.5);
    glEnd();

    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < COLS; col++) {

            glPushMatrix();
            glTranslatef(col, 0, row);              // go to this cell

            if (maze[row][col] == 1) {              // wall
                glColor3f(0.1, 0.55, 0.6);
                glTranslatef(0, -0.3, 0);           // sit on the floor
                glScalef(1.0, 0.4, 1.0);            // short, so it hides nothing
                glutSolidCube(1.0);
            }
            if (maze[row][col] == 2) {              // yellow block
                glRotatef(angle, 0, 1, 0);          // spin
                glColor3f(1.0, 0.85, 0.2);
                glutSolidCube(0.3);
            }
            if (maze[row][col] == 3) {              // red block
                glRotatef(angle, 0, 1, 0);
                glColor3f(0.9, 0.15, 0.15);
                glutSolidCube(0.45);
            }

            glPopMatrix();
        }
    }
}

// drawPlayer(): draws the player. It is made of 6 shapes:
// 1 ball (body) + 2 white balls (eyes) + 2 black balls (pupils)
// + 1 cone (hat).
// The shapes are between one glPushMatrix and glPopMatrix,
// so they all move and turn together.
void drawPlayer()
{
    glPushMatrix();
    glTranslatef(playerX, 0, playerZ);      // go to the player's place
    glRotatef(playerAngle, 0, 1, 0);        // look where it is going

    // Body
    glColor3f(1.0, 0.45, 0.1);
    glutSolidSphere(0.42, 30, 30);

    // Eyes: i = -1 is the left eye, i = 1 is the right eye
    for (int i = -1; i <= 1; i += 2) {
        glPushMatrix();
        glTranslatef(i * 0.17, 0.2, 0.3);
        glColor3f(1.0, 1.0, 1.0);
        glutSolidSphere(0.12, 20, 20);      // white part
        glTranslatef(0, 0.04, 0.08);
        glColor3f(0.0, 0.0, 0.0);
        glutSolidSphere(0.07, 20, 20);      // black part
        glPopMatrix();
    }

    // Hat: a cone points to +z, so we rotate it to stand up
    glPushMatrix();
    glTranslatef(0, 0.32, -0.08);
    glRotatef(-90, 1, 0, 0);
    glColor3f(0.5, 0.2, 0.8);
    glutSolidCone(0.25, 0.5, 20, 20);
    glPopMatrix();

    glPopMatrix();
}

// drawGame(): sets the camera and the light, then draws the 3D scene.
void drawGame()
{
    glLoadIdentity();

    // Camera: above the maze and a bit in front, looking at its center
    gluLookAt(6, 11, 12.5,     // where the camera is
              6, 0, 5.2,       // the point it looks at
              0, 1, 0);        // up is the y axis

    // Light position: set after the camera so it stays in its place
    GLfloat lightPos[] = {2.0, 12.0, 10.0, 1.0};
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    drawMaze();
    drawPlayer();
}

// display(): GLUT calls it to draw every frame.
// It checks "status" to know which screen to draw.
void display()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    drawBackground();               // first, so it is behind everything

    if (status == 1) {
        drawGame();
        drawScoreAndTimer();        // last, so it is in front
    } else {
        drawMenu();
    }

    glutSwapBuffers();
}


// ============================================================
//  SECTION 5: GAME LOGIC
// ============================================================

// collision(): THE COLLISION DETECTION FUNCTION (not in the labs).
// Before the player moves to a cell, we ask: is there a wall?
// true = wall, can't go there.   false = free, can go.
bool collision(int row, int col)
{
    if (maze[row][col] == 1) return true;
    return false;
}

// eatBlock(): collision between the player and the blocks.
// Looks at the cell the player is standing on. If there is a
// block, it changes the score and makes the cell empty.
void eatBlock()
{
    if (maze[playerRow][playerCol] == 2) {      // yellow block
        score++;
        blocksLeft--;
        maze[playerRow][playerCol] = 0;
    }
    if (maze[playerRow][playerCol] == 3) {      // red block
        if (score > 0) score--;                 // never below zero
        maze[playerRow][playerCol] = 0;
    }
    if (blocksLeft == 0) status = 2;            // ate everything: win
}

// movePlayer(): moves the player a little. timer() calls it every frame.
void movePlayer()
{
    // PART 1: still sliding to the next cell? Move a small step.
    if (playerX < playerCol) playerX += speed;
    if (playerX > playerCol) playerX -= speed;
    if (playerZ < playerRow) playerZ += speed;
    if (playerZ > playerRow) playerZ -= speed;

    // PART 2: reached the center of the cell? Eat, then choose the next cell.
    if (playerX == playerCol && playerZ == playerRow) {

        eatBlock();

        // Turn to the direction of the last key, if there is no wall there
        if (!collision(playerRow + wantRow, playerCol + wantCol)) {
            dirRow = wantRow;
            dirCol = wantCol;
        }

        // Keep going in our direction, if there is no wall in front
        if (!collision(playerRow + dirRow, playerCol + dirCol)) {
            playerRow += dirRow;
            playerCol += dirCol;
        }

        // Turn the face to the direction of moving
        if (dirRow ==  1) playerAngle = 0;      // down
        if (dirCol ==  1) playerAngle = 90;     // right
        if (dirRow == -1) playerAngle = 180;    // up
        if (dirCol == -1) playerAngle = 270;    // left
    }
}


// ============================================================
//  SECTION 6: TIMERS
//  glutTimerFunc calls a function only once, so each timer
//  function calls itself again at the end.
// ============================================================

// timer(): runs about 60 times per second.
// It spins the blocks, moves the player and redraws the screen.
void timer(int value)
{
    angle += 2;
    if (angle >= 360) angle -= 360;

    if (status == 1) movePlayer();      // move only while playing

    glutPostRedisplay();                // draw again
    glutTimerFunc(16, timer, 0);        // call me again after 16 ms
}

// countdown(): runs once every second.
// It takes 1 from the time. When the time is 0, the game ends.
void countdown(int value)
{
    if (status == 1) {
        timeLeft--;
        if (timeLeft == 0) status = 3;  // time is up
    }
    glutTimerFunc(1000, countdown, 0);  // call me again after 1 second
}


// ============================================================
//  SECTION 7: KEYBOARD AND MOUSE
// ============================================================

// keyboard(): normal keys (W A S D and ESC).
// It only saves the direction. movePlayer() does the moving.
void keyboard(unsigned char key, int x, int y)
{
    switch (key) {
        case 'w': case 'W': wantRow = -1; wantCol =  0; break;   // up
        case 's': case 'S': wantRow =  1; wantCol =  0; break;   // down
        case 'a': case 'A': wantRow =  0; wantCol = -1; break;   // left
        case 'd': case 'D': wantRow =  0; wantCol =  1; break;   // right
        case 27: exit(0);                                        // ESC
    }
}

// special(): the arrow keys. Same job as W A S D.
void special(int key, int x, int y)
{
    switch (key) {
        case GLUT_KEY_UP:    wantRow = -1; wantCol =  0; break;
        case GLUT_KEY_DOWN:  wantRow =  1; wantCol =  0; break;
        case GLUT_KEY_LEFT:  wantRow =  0; wantCol = -1; break;
        case GLUT_KEY_RIGHT: wantRow =  0; wantCol =  1; break;
    }
}

// insideButton(): is the mouse inside the button with center (cx, cy)?
bool insideButton(int mouseX, int mouseY, int cx, int cy)
{
    return mouseX >= cx - buttonWid/2    && mouseX <= cx + buttonWid/2 &&
           mouseY >= cy - buttonHeight/2 && mouseY <= cy + buttonHeight/2;
}

// mouseClick(): runs when a mouse button is clicked.
// It changes the mouse place from pixels to our 0..100 units,
// then checks which menu button was clicked.
void mouseClick(int btn, int state, int x, int y)
{
    if (status == 1) return;            // no buttons while playing

    if (btn == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        int mouseX = 0.5 + 1.0 * x * logWidth / phyWidth;
        // y is flipped: the mouse has y = 0 at the top, OpenGL at the bottom
        int mouseY = 0.5 + 1.0 * (phyHeight - y) * logHeight / phyHeight;

        if (insideButton(mouseX, mouseY, startX, startY)) startGame();
        else if (insideButton(mouseX, mouseY, exitX, exitY)) exit(0);
    }
}


// ============================================================
//  SECTION 8: MAIN
//  The program starts here. It opens the window and tells GLUT
//  which function to call for each event.
// ============================================================
int main(int argc, char *argv[])
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(phyWidth, phyHeight);
    glutInitWindowPosition(100, 50);
    glutCreateWindow("Block Eater 3D");

    init3D();

    glutDisplayFunc(display);           // drawing
    glutReshapeFunc(reshape);           // window size changed
    glutKeyboardFunc(keyboard);         // normal keys
    glutSpecialFunc(special);           // arrow keys
    glutMouseFunc(mouseClick);          // mouse clicks
    glutTimerFunc(0, timer, 0);         // start the animation
    glutTimerFunc(1000, countdown, 0);  // start the seconds counter

    glutMainLoop();                     // runs until we exit
    return 0;
}
