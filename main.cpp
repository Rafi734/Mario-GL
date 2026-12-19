/*
    RUN AND JUMP  |  Computer Graphics project, C++ and FreeGLUT

    Hold Left or Right to run. Tap Space for a hop, hold it for a high jump.
    You can steer in the air. Press R to return to the starting point.

    Reading order for the animation
    1. main() at the bottom connects the functions to FreeGLUT.
    2. Parts 1 to 3 store the position, read the keys and calculate motion.
    3. Parts 4 and 5 draw the character in its current pose.
    4. Part 6 draws the original scenery. Part 7 puts everything on screen.

    The level uses the original 1600 by 800 coordinates. X increases to
    the right and Y increases upward. One tick means one call to update().
*/

#include <GL/freeglut.h> // OpenGL drawing, GLU projection and FreeGLUT events
#include <cmath>      // sin() for running, sin() and cos() for the sun

// ===================== 1. Position and level data =====================

const int WIDTH = 1600;
const int HEIGHT = 800;
const int GROUND = 80;          // Y of the line between soil and grass
const int FOOT_REACH = 18;      // Half-width used for landing checks
const int RUN_SPEED = 8;        // Horizontal units per tick
const int JUMP_SPEED = 30;      // Initial upward speed
const int GRAVITY = 1;          // Downward change in speed each tick
const int TICK_MS = 16;         // Ask FreeGLUT for an update about every 16 ms

// The position is the midpoint between the soles of the two boots.
int playerX = 370;
int playerY = GROUND;
int speedY = 0;                 // Positive means rising, negative means falling
int facing = 1;                 // 1 faces right and -1 faces left
bool onSurface = true;          // True on the ground, a platform or a block
bool leftHeld = false;
bool rightHeld = false;
bool running = false;
float stepAngle = 0;            // Angle in radians for the repeating run cycle

// Each row describes one wooden platform in the original picture.
// The player lands on the top. The narrow post is only decoration.
struct Platform
{
    int left, right, top;
    int postLeft, postRight;
};

const Platform platforms[] =
{
    // left, right, top, postLeft, postRight
    {  20,  145, 420,   65,   80},
    { 400,  490, 480,  440,  455},
    { 615,  770, 440,  690,  710},
    {1075, 1230, 410, 1140, 1155},
    {1230, 1385, 480, 1310, 1325}
};

// Both kinds of square block have the same size and landing rule.
struct Block
{
    int left, bottom;
    bool isBrick;               // false draws a yellow exclamation block
};

const int BLOCK_SIZE = 60;
const Block blocks[] =
{
    { 985, 230, false},         // Single yellow block
    {1230, 230, true},          // Start of the row of five blocks
    {1290, 230, false},
    {1350, 230, true},
    {1410, 230, false},
    {1470, 230, true},
    {1355, 490, false}          // Highest block
};

// ======================== 2. Keyboard input ==========================

// FreeGLUT sends arrow keys separately from ordinary characters.
// A key press starts movement and a key release stops it.
void arrowDown(int key, int, int)
{
    if (key == GLUT_KEY_LEFT)  leftHeld = true;
    if (key == GLUT_KEY_RIGHT) rightHeld = true;
}

void arrowUp(int key, int, int)
{
    if (key == GLUT_KEY_LEFT)  leftHeld = false;
    if (key == GLUT_KEY_RIGHT) rightHeld = false;
}

// The last two parameters of each key callback are unused mouse coordinates.
void keyDown(unsigned char key, int, int)
{
    // Jump only when the feet are supported. This prevents a second jump in air.
    if (key == ' ' && onSurface)
    {
        speedY = JUMP_SPEED;
        onSurface = false;
    }

    // Reset the player and the animation for another demonstration.
    if (key == 'r' || key == 'R')
    {
        playerX = 370;
        playerY = GROUND;
        speedY = 0;
        facing = 1;
        onSurface = true;
        leftHeld = rightHeld = running = false;
        stepAngle = 0;
    }
}

// Releasing Space early cuts the upward speed for a shorter jump.
void keyUp(unsigned char key, int, int)
{
    if (key == ' ' && speedY > 12)
        speedY = 12;
}

// ==================== 3. Movement and landing =======================

// One-way landing rule. A player can jump up through a platform.
// On the way down, the feet must overlap it and cross its top edge.
void checkLanding(int oldY, int left, int right, int top)
{
    bool overTop = playerX + FOOT_REACH > left && playerX - FOOT_REACH < right;
    bool crossedTop = oldY >= top && playerY <= top;

    if (speedY <= 0 && overTop && crossedTop)
    {
        playerY = top;          // Put both feet exactly on the surface
        speedY = 0;             // Stop falling
        onSurface = true;
    }
}

// The timer calls this function once per tick. Drawing happens in display().
void update(int)
{
    // A. Move horizontally. Holding both directions cancels the movement.
    int oldX = playerX;
    if (leftHeld)  playerX -= RUN_SPEED;
    if (rightHeld) playerX += RUN_SPEED;

    // Leave room at each edge for the hands during a jump.
    if (playerX < 64)         playerX = 64;
    if (playerX > WIDTH - 64) playerX = WIDTH - 64;

    if (playerX > oldX) facing = 1;
    if (playerX < oldX) facing = -1;

    // B. Gravity reduces speed first. Then speed changes the height.
    // For a full jump from the ground, the first tick gives 80 + 29 = 109.
    int oldY = playerY;
    speedY -= GRAVITY;
    playerY += speedY;

    // Stop at the upper edge. The hood reaches 148 units above the feet.
    if (playerY > HEIGHT - 148)
    {
        playerY = HEIGHT - 148;
        speedY = 0;
    }

    // C. Test support again every tick so walking off an edge starts a fall.
    // We use the same coordinates here and in drawLevel().
    // Read "const Platform& p" as one platform from the list, left unchanged.
    onSurface = false;
    checkLanding(oldY, 0, WIDTH, GROUND);

    for (const Platform& p : platforms)
        checkLanding(oldY, p.left, p.right, p.top);

    for (const Block& b : blocks)
        checkLanding(oldY, b.left, b.left + BLOCK_SIZE, b.bottom + BLOCK_SIZE);

    // D. Animate only when the player actually moves along a surface.
    running = onSurface && playerX != oldX;
    if (running)
        stepAngle += 0.30f;
    else
        stepAngle = 0;

    // E. Ask for a new picture. A GLUT timer runs once, so schedule it again.
    glutPostRedisplay();
    glutTimerFunc(TICK_MS, update, 0);
}

// ===================== 4. Two drawing helpers ========================

// Supply opposite corners. Four vertices in order make one filled rectangle.
// glColor3f() sets the red, green and blue intensities before each shape.
void drawBox(float left, float bottom, float right, float top)
{
    glBegin(GL_QUADS);
        glVertex2f(left,  bottom);
        glVertex2f(right, bottom);
        glVertex2f(right, top);
        glVertex2f(left,  top);
    glEnd();
}

// GL_LINE_LOOP joins the last vertex back to the first one.
void drawBorder(float left, float bottom, float right, float top)
{
    glBegin(GL_LINE_LOOP);
        glVertex2f(left,  bottom);
        glVertex2f(right, bottom);
        glVertex2f(right, top);
        glVertex2f(left,  top);
    glEnd();
}

// ===================== 5. Player animation ===========================

// Move the local origin to the hip. A rotation about the Z axis swings
// the leg in the XY plane. The boot follows because it uses the same matrix.
void drawLeg(float hipX, float angle, float bootX)
{
    glPushMatrix();
    glTranslatef(hipX, 35, 0);
    glRotatef(angle, 0, 0, 1);              // OpenGL takes degrees here

    // Shade the far leg. bootX shifts the toe relative to the ankle.
    if (running && hipX < 0)
        glColor3f(0.0, 0.28, 0.52);
    else
        glColor3f(0.0, 0.40, 0.70);
    drawBox(-7.5, -23, 7.5, 2);

    glColor3f(0.30, 0.15, 0.05);           // Boot
    drawBox(bootX - 10, -35, bootX + 10, -23);
    glPopMatrix();                          // Restore the player's coordinates
}

// The sleeve and hand turn around the same shoulder.
void drawArm(float shoulderX, float angle)
{
    glPushMatrix();
    glTranslatef(shoulderX, 70, 0);
    glRotatef(angle, 0, 0, 1);

    glColor3f(0.90, 0.15, 0.13);           // Red sleeve
    drawBox(-5, -15, 5, 5);
    glColor3f(1.00, 0.85, 0.70);           // Hand
    drawBox(-5, -25, 5, -15);
    glPopMatrix();
}

// All of these coordinates are measured from the player's feet at (0, 0).
// For example, the original head started at (350, 155). Subtracting
// the starting point (370, 80) gives the local corner (-20, 75).
void drawBody()
{
    glColor3f(0.00, 0.40, 0.70);           // Blue tunic
    drawBox(-27, 35, 27, 75);
    glColor3f(0.35, 0.18, 0.05);           // Belt
    drawBox(-27, 42, 27, 48);
    glColor3f(1.00, 0.80, 0.10);           // Gold buckle
    drawBox(-4, 40, 4, 50);

    glColor3f(1.00, 0.85, 0.70);           // Face
    drawBox(-20, 75, 20, 115);
    glColor3f(0.90, 0.15, 0.13);           // Hood band and pointed tip
    drawBox(-24, 110, 24, 125);
    glBegin(GL_TRIANGLES);
        glVertex2f(-24, 125);
        glVertex2f(24, 125);
        glVertex2f(-35, 148);
    glEnd();

    // Look in the direction of travel. The whole face is mirrored on a left turn.
    glPushMatrix();
    if (running || !onSurface)
        glTranslatef(7, 0, 0);
    glColor3f(0, 0, 0);                    // Eyes
    drawBox(-10, 92, -5, 100);
    drawBox(5, 92, 10, 100);
    glColor3f(0.40, 0.15, 0.05);           // Mouth
    glBegin(GL_LINES);
        glVertex2f(-5, 86);
        glVertex2f(5, 86);
    glEnd();
    glPopMatrix();
}

// Translation places the player in the world. A negative X scale mirrors
// the whole pose around its own vertical axis when the player faces left.
void drawPlayer()
{
    glPushMatrix();                         // Save the scenery's matrix
    glTranslatef(playerX, playerY, 0);
    glScalef(facing, 1, 1);

    if (!onSurface)
    {
        // Jump pose. Spread the legs and raise the forward hand.
        drawLeg(-10, -45, 3);
        drawLeg(10, 35, 3);
        drawBody();
        drawArm(-30, -55);
        drawArm(30, 135);
    }
    else if (running)
    {
        // sin() moves between -1 and 1. Opposite signs give opposite swings.
        // Draw the far arm behind the tunic and the near arm in front.
        float swing = std::sin(stepAngle);
        // The hips dip a few units as the feet spread apart.
        glTranslatef(0, 2 - 4 * swing * swing, 0);
        drawLeg(-1, -42 * swing, 3);
        drawLeg(1, 42 * swing, 3);

        // Lean the upper body forward. Swing the near arm against the near leg.
        glRotatef(-6, 0, 0, 1);
        drawArm(12, 70 * swing);
        drawBody();
        drawArm(-12, -70 * swing);
    }
    else
    {
        // Standing pose. Zero rotation leaves the limbs pointing down.
        drawLeg(-12.5, 0, -2.5);
        drawLeg(12.5, 0, 2.5);
        drawBody();
        drawArm(-32, 0);
        drawArm(32, 0);
    }

    glPopMatrix();                          // Keep the world still
}

// ================== 6. Original scenery and platforms =================

// Reuse the same two rectangles for each cloud.
void drawCloud(int x, int y)
{
    glColor3f(1, 1, 1);
    drawBox(x, y, x + 177, y + 40);
    drawBox(x + 33, y + 40, x + 143, y + 71);
}

// The centre of the sun is (1485, 720). Points at radius r are
// x = cx + r*cos(angle), y = cy + r*sin(angle). Here angles are in radians.
void drawSun()
{
    const float PI = 3.14159265f;
    const int cx = 1485;
    const int cy = 720;

    // A triangle fan joins the centre to adjacent points on the circle.
    glColor3f(1, 1, 0);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(cx, cy);
        for (int i = 0; i <= 360; i++)
        {
            float angle = i * PI / 180;
            glVertex2f(cx + 40 * std::cos(angle), cy + 40 * std::sin(angle));
        }
    glEnd();

    // Twelve equally spaced triangles make the orange rays.
    glColor3f(1, 0.5, 0);
    glBegin(GL_TRIANGLES);
        for (int i = 0; i < 12; i++)
        {
            float angle = i * 2 * PI / 12;
            glVertex2f(cx + 40 * std::cos(angle - 0.15), cy + 40 * std::sin(angle - 0.15));
            glVertex2f(cx + 65 * std::cos(angle),        cy + 65 * std::sin(angle));
            glVertex2f(cx + 40 * std::cos(angle + 0.15), cy + 40 * std::sin(angle + 0.15));
        }
    glEnd();
}

// Keep the original five hill outlines. Each fan starts with a base point.
// Draw the distant hills first so the nearer ones cover them.
void drawHills()
{
    // Middle hill
    glColor3f(0.45, 0.82, 0.60);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(370, 250);
        glVertex2f(80, 250);
        glVertex2f(105, 300);
        glVertex2f(135, 350);
        glVertex2f(175, 390);
        glVertex2f(215, 425);
        glVertex2f(260, 455);
        glVertex2f(305, 475);
        glVertex2f(350, 485);
        glVertex2f(395, 480);
        glVertex2f(440, 465);
        glVertex2f(480, 440);
        glVertex2f(520, 405);
        glVertex2f(555, 360);
        glVertex2f(590, 300);
        glVertex2f(620, 250);
    glEnd();

    // Third hill - right background
    glColor3f(0.40, 0.78, 0.56);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(1030, 250);
        glVertex2f(750, 250);
        glVertex2f(790, 300);
        glVertex2f(830, 350);
        glVertex2f(875, 395);
        glVertex2f(920, 430);
        glVertex2f(965, 455);
        glVertex2f(1010, 470);
        glVertex2f(1055, 475);
        glVertex2f(1100, 465);
        glVertex2f(1145, 440);
        glVertex2f(1185, 405);
        glVertex2f(1220, 360);
        glVertex2f(1250, 300);
        glVertex2f(1280, 250);
    glEnd();

    // First hill
    glColor3f(0.51, 0.90, 0.69);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(200, 250);
        glVertex2f(0, 250);
        glVertex2f(10, 290);
        glVertex2f(30, 330);
        glVertex2f(60, 360);
        glVertex2f(90, 385);
        glVertex2f(120, 400);
        glVertex2f(150, 410);
        glVertex2f(180, 415);
        glVertex2f(210, 410);
        glVertex2f(240, 400);
        glVertex2f(270, 380);
        glVertex2f(300, 350);
        glVertex2f(330, 310);
        glVertex2f(350, 250);
    glEnd();

    // Second hill
    glColor3f(0.45, 0.85, 0.62);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(700, 250);
        glVertex2f(300, 250);
        glVertex2f(340, 300);
        glVertex2f(380, 350);
        glVertex2f(420, 390);
        glVertex2f(460, 420);
        glVertex2f(500, 440);
        glVertex2f(540, 450);
        glVertex2f(580, 440);
        glVertex2f(620, 410);
        glVertex2f(660, 370);
        glVertex2f(700, 320);
        glVertex2f(750, 250);
    glEnd();

    // Fourth hill - right foreground
    glColor3f(0.51, 0.90, 0.69);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(1250, 250);
        glVertex2f(950, 250);
        glVertex2f(985, 290);
        glVertex2f(1025, 330);
        glVertex2f(1065, 365);
        glVertex2f(1110, 390);
        glVertex2f(1155, 410);
        glVertex2f(1200, 420);
        glVertex2f(1245, 425);
        glVertex2f(1290, 415);
        glVertex2f(1335, 395);
        glVertex2f(1375, 365);
        glVertex2f(1410, 325);
        glVertex2f(1440, 280);
        glVertex2f(1470, 250);
    glEnd();
}

// The bottom of the grass is also the player's ground level.
void drawGround()
{
    glColor3f(0.55, 0.27, 0.07);           // Soil and its dark top edge
    drawBox(0, 0, WIDTH, GROUND);
    glColor3f(0.40, 0.18, 0.04);
    drawBox(0, 72, WIDTH, GROUND);

    // Shift the lower row by half a tile to make a brick pattern.
    glLineWidth(2);
    glBegin(GL_LINES);
        glVertex2f(0, 40);
        glVertex2f(WIDTH, 40);
        for (int x = 0; x < WIDTH; x += 80)
        {
            glVertex2f(x, 40);
            glVertex2f(x, 72);
            glVertex2f(x + 40, 0);
            glVertex2f(x + 40, 40);
        }
        glVertex2f(WIDTH, 40);
        glVertex2f(WIDTH, 72);
    glEnd();
    glLineWidth(1);

    // Strips of different greens give the field depth.
    glColor3f(0.40, 0.85, 0.35);
    drawBox(0, GROUND, WIDTH, 300);
    glColor3f(0.45, 0.90, 0.40);
    drawBox(0, 220, WIDTH, 280);
    glColor3f(0.35, 0.80, 0.30);
    drawBox(0, 150, WIDTH, 220);
}

// The three bushes use their original outlines.
void drawBushes()
{
    glColor3f(0.10, 0.40, 0.15);

    // Bush 1
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(100, 85);
        glVertex2f(50, 85);
        glVertex2f(55, 115);
        glVertex2f(75, 130);
        glVertex2f(100, 115);
        glVertex2f(125, 135);
        glVertex2f(150, 115);
        glVertex2f(170, 85);
    glEnd();

    // Bush 2
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(350, 85);
        glVertex2f(290, 85);
        glVertex2f(300, 115);
        glVertex2f(325, 135);
        glVertex2f(350, 115);
        glVertex2f(380, 140);
        glVertex2f(410, 110);
        glVertex2f(430, 85);
    glEnd();

    // Bush 3
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(700, 85);
        glVertex2f(640, 85);
        glVertex2f(650, 115);
        glVertex2f(680, 130);
        glVertex2f(710, 115);
        glVertex2f(740, 135);
        glVertex2f(770, 110);
        glVertex2f(790, 85);
    glEnd();
}

// Move this small tree to either side of the scene by changing x.
void drawSmallTree(int x, int eyeX)
{
    glPushMatrix();
    glTranslatef(x, 0, 0);

    glColor3f(0.45, 0.20, 0.07);           // Trunk
    drawBox(-15, 80, 15, 180);
    glColor3f(0.35, 0.75, 0.15);           // Convex outline of the leaves
    glBegin(GL_POLYGON);
        glVertex2f(-35, 175);
        glVertex2f(-35, 205);
        glVertex2f(-20, 225);
        glVertex2f(-5, 235);
        glVertex2f(15, 230);
        glVertex2f(35, 215);
        glVertex2f(45, 190);
        glVertex2f(35, 170);
        glVertex2f(10, 155);
        glVertex2f(-15, 160);
    glEnd();

    glColor3f(0.05, 0.20, 0.05);           // Eyes
    drawBox(-10, 195, -5, 205);
    drawBox(eyeX, 195, eyeX + 5, 205);
    glPopMatrix();
}

// The taller middle tree has a different outline.
void drawTallTree()
{
    glColor3f(0.45, 0.20, 0.07);           // Trunk
    drawBox(570, 80, 615, 230);
    glColor3f(0.30, 0.72, 0.10);           // Leaves
    glBegin(GL_POLYGON);
        glVertex2f(550, 215);
        glVertex2f(550, 245);
        glVertex2f(565, 275);
        glVertex2f(590, 295);
        glVertex2f(615, 285);
        glVertex2f(635, 260);
        glVertex2f(640, 230);
        glVertex2f(625, 205);
        glVertex2f(600, 195);
        glVertex2f(575, 200);
    glEnd();

    glColor3f(0.05, 0.20, 0.05);           // Eyes
    drawBox(575, 245, 582, 258);
    drawBox(605, 245, 612, 258);
}

// Draw the posts first, then the horizontal bars in front.
void drawFences()
{
    glColor3f(0.35, 0.15, 0.05);
    for (int x = 780; x <= 910; x += 65)
        drawBox(x, 80, x + 35, 180);
    for (int x = 1320; x <= 1420; x += 50)
        drawBox(x, 80, x + 25, 145);

    glColor3f(0.55, 0.27, 0.08);
    drawBox(765, 125, 960, 145);
    drawBox(765, 95, 960, 115);
    drawBox(1310, 115, 1455, 130);
    drawBox(1310, 90, 1455, 105);

    glColor3f(0.20, 0.08, 0.02);
    drawBorder(765, 125, 960, 145);
    drawBorder(765, 95, 960, 115);
}

// Draw a block relative to its lower left corner. Changing its position
// in the blocks array moves the drawing and its landing surface together.
void drawBlock(Block b)
{
    glPushMatrix();
    glTranslatef(b.left, b.bottom, 0);

    if (b.isBrick)
    {
        glColor3f(0.80, 0.45, 0.22);
        drawBox(0, 0, BLOCK_SIZE, BLOCK_SIZE);

        // Lines between the four staggered rows of bricks.
        glColor3f(0.40, 0.18, 0.06);
        glLineWidth(2);
        glBegin(GL_LINES);
            for (int y = 15; y < BLOCK_SIZE; y += 15)
            {
                glVertex2f(0, y);
                glVertex2f(BLOCK_SIZE, y);
            }
            for (int y = 0; y < BLOCK_SIZE; y += 30)
            {
                glVertex2f(15, y);       glVertex2f(15, y + 15);
                glVertex2f(45, y);       glVertex2f(45, y + 15);
                glVertex2f(30, y + 15);  glVertex2f(30, y + 30);
            }
        glEnd();
        glLineWidth(1);
    }
    else
    {
        glColor3f(1.0, 0.78, 0.10);        // Yellow square
        drawBox(0, 0, BLOCK_SIZE, BLOCK_SIZE);
        glColor3f(1.0, 0.97, 0.88);        // Exclamation mark
        drawBox(24, 22, 36, 54);
        drawBox(24, 6, 36, 16);
    }
    glPopMatrix();
}

// A range-based loop reads one row at a time from the arrays in Part 1.
void drawLevel()
{
    for (const Platform& p : platforms)
    {
        glColor3f(0.75, 0.35, 0.25);        // Post
        drawBox(p.postLeft, 290, p.postRight, p.top - 30);
        glColor3f(0.95, 0.65, 0.45);        // Wooden top
        drawBox(p.left, p.top - 30, p.right, p.top);
        glColor3f(0.55, 0.25, 0.15);        // Border
        drawBorder(p.left, p.top - 30, p.right, p.top);
    }

    for (const Block& b : blocks)
        drawBlock(b);
}

// =================== 7. Window and main loop =========================

// Orthographic projection keeps the same size for all objects.
// The model-view matrix is used for moving and rotating the shapes.
void init()
{
    glClearColor(0.07, 0.12, 0.18, 1);      // Border when the window is resized
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, WIDTH, 0, HEIGHT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// Fit the original 2:1 scene inside any window without stretching the sun.
void reshape(int w, int h)
{
    int viewW = w;
    int viewH = w / 2;
    if (viewH > h)
    {
        viewH = h;
        viewW = h * 2;
    }
    glViewport((w - viewW) / 2, (h - viewH) / 2, viewW, viewH);
}

// Draw from back to front. Later shapes cover earlier ones.
void display()
{
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();                        // Start with no previous movement

    glColor3f(0.4, 0.7, 1.0);               // Sky
    drawBox(0, 0, WIDTH, HEIGHT);
    drawSun();
    drawCloud(332, 565);
    drawCloud(682, 515);
    drawCloud(932, 645);
    drawHills();
    drawGround();
    drawBushes();
    drawSmallTree(150, 15);
    drawTallTree();
    drawSmallTree(1205, 10);
    drawFences();
    drawLevel();
    drawPlayer();                            // Foreground

    // Double buffering shows the finished frame in one swap.
    glutSwapBuffers();
}

int main(int argc, char** argv)
{
    // Create a window that fits a typical laptop screen.
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(1200, 600);
    glutCreateWindow("Run and Jump  |  Left / Right to run    Space to jump    R to reset");
    init();

    // Tell FreeGLUT which functions should handle each event.
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutIgnoreKeyRepeat(1);                  // One jump per press, even if held
    glutSpecialFunc(arrowDown);
    glutSpecialUpFunc(arrowUp);
    glutKeyboardFunc(keyDown);
    glutKeyboardUpFunc(keyUp);
    glutTimerFunc(TICK_MS, update, 0);       // Start the first update

    glutMainLoop();                          // Wait for events and call the handlers
    return 0;
}
