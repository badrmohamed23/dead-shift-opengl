// =====================================================================
//  DMET502 - Project 2: "Dark Passenger"
//  Two rooms (Dexter's apartment and the kill room), built on the
//  Lab 4 template (model loading) and the Lab 5 lighting (multiple lights).
//
//  Controls
//    W / S          move forward / backward
//    A / D          move left / right
//    Arrow keys     turn the view left / right / up / down
//    E              interact with the object you are looking at
//    Tab            switch room
//    1 / 2 / 3      top / front / side view
//    4              perspective: switch first <-> third person
//                   (from top/front/side it goes back to normal navigation)
//    L              change the ceiling lamp colour
//    H              horror mode on / off
//    Esc            quit
//  The four view buttons at the bottom of the screen can also be clicked.
// =====================================================================
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "shader.h"
#include "model.h"

// miniaudio: a one-file sound library (like stb_image). Bonus: sound effects.
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

// ---------------------------------------------------------------------
// settings
// ---------------------------------------------------------------------
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

const float ROOM_HALF_SIZE = 5.0f;  // each room is 10 x 10 metres
const float ROOM_HEIGHT = 3.2f;
const float WALL_MARGIN = 0.4f;     // how close the player can get to a wall

const float MOVE_SPEED = 2.5f;      // metres per second
const float TURN_SPEED = 90.0f;     // degrees per second
const float EYE_HEIGHT = 1.65f;
const float INTERACTION_TIME = 3.0f; // seconds the camera stays on an object

// ---------------------------------------------------------------------
// game state
// ---------------------------------------------------------------------
enum Room { APARTMENT = 0, KILL_ROOM = 1 };
enum View { VIEW_NORMAL = 0, VIEW_TOP = 1, VIEW_FRONT = 2, VIEW_SIDE = 3 };
enum Animation { NONE, MOVE, SPIN, GROW, GLOW }; // the 4 interaction types

int currentRoom = APARTMENT;
int currentView = VIEW_NORMAL;
bool firstPerson = true;   // the "Perspective" button toggles this
bool horrorMode = false;
int lampColour = 0;        // changed with L

// the player
glm::vec3 playerPos(0.0f, 0.0f, 3.2f);
float playerYaw = -90.0f;  // -90 = looking towards -z (same as Lab 4)
float playerPitch = 0.0f;

// interaction
int activeObject = -1;     // index of the object being inspected, -1 = none
float interactionTimer = 0.0f;

// timing (same as the labs)
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// sound
ma_engine audio;
bool audioReady = false;
float stepTimer = 0.0f;
float bumpTimer = 0.0f;

void playSound(const char* file)
{
    if (audioReady)
        ma_engine_play_sound(&audio, file, NULL);
}

// ---------------------------------------------------------------------
// scene objects: every imported model in a room is one SceneObject
// ---------------------------------------------------------------------
struct SceneObject {
    std::string name;
    std::string file;     // path of the model file
    int room;             // APARTMENT or KILL_ROOM
    glm::vec3 position;   // where its bottom centre stands
    float rotationY;      // turn around the vertical axis (degrees)
    float size;           // length of its longest side in metres

    // interaction (only used when animation != NONE)
    Animation animation;
    float range;          // how close the player must be (metres)
    float viewAngle;      // how far off-centre the player may look (degrees)
    float cameraDistance; // inspection camera: how far from the object (metres)
    float cameraAngle;    // inspection camera: from which side (degrees, 0 = from +z)

    Model* model;         // filled in by loadModels()
};

// Every object in the game. Each room has 9-10 different models, 4 of them interactive.
std::vector<SceneObject> objects = {
    //  name             file                                    room       position                       rotY   size   animation range angle  cam.dist cam.angle
    // ---- Dexter's apartment ----
    { "Sofa",           "models/sofa/scene.gltf",           APARTMENT, glm::vec3( 0.0f, 0.0f,  1.5f),  180.0f, 2.2f,  NONE },
    { "Coffee table",   "models/coffee_table/scene.gltf",   APARTMENT, glm::vec3( 0.0f, 0.0f, -0.6f),    0.0f, 1.2f,  NONE },
    { "TV",             "models/tv/scene.gltf",             APARTMENT, glm::vec3( 0.0f, 0.0f, -4.5f),    0.0f, 0.9f,  NONE },
    { "AC unit",        "models/ac_unit/scene.gltf",        APARTMENT, glm::vec3(-4.7f, 1.3f,  0.0f),   90.0f, 0.7f,  NONE },
    { "Mjolnir",        "models/mjolnir/scene.gltf",        APARTMENT, glm::vec3(-1.6f, 0.0f,  1.0f),    0.0f, 0.4f,  NONE },
    { "Raccoon plush",  "models/raccoon/scene.gltf",        APARTMENT, glm::vec3(-3.8f, 0.0f, -3.8f),   45.0f, 0.5f,  NONE },
    { "Shisha",         "models/shisha/scene.gltf",         APARTMENT, glm::vec3( 1.6f, 0.0f, -0.6f),    0.0f, 0.9f,  GLOW, 2.5f, 30.0f, 1.3f,    0.0f },
    { "Tul8te cutout",  "models/tul8te/tul8te.obj",         APARTMENT, glm::vec3( 3.8f, 0.0f, -3.8f),  -45.0f, 1.8f,  GROW, 3.0f, 25.0f, 2.4f,  -45.0f },
    { "Blood slides",   "models/slide_stash/scene.gltf",    APARTMENT, glm::vec3(-4.5f, 1.0f,  0.0f),   90.0f, 0.35f, MOVE, 2.0f, 30.0f, 0.7f,   90.0f },
    { "Walkman",        "models/walkman/scene.gltf",        APARTMENT, glm::vec3( 0.3f, 0.45f,-0.6f),    0.0f, 0.15f, SPIN, 2.0f, 35.0f, 0.35f,   0.0f },
    // ---- The kill room ----
    { "Autopsy table",  "models/autopsy_table/scene.gltf",  KILL_ROOM, glm::vec3( 0.0f, 0.0f, -1.0f),    0.0f, 2.2f,  NONE },
    { "Knife",          "models/knife/scene.gltf",          KILL_ROOM, glm::vec3(-3.0f, 0.0f, -4.6f),    0.0f, 0.35f, NONE },
    { "Bleach",         "models/bleach/scene.gltf",         KILL_ROOM, glm::vec3( 3.9f, 0.0f,  3.9f),    0.0f, 0.35f, NONE },
    { "Duct tape",      "models/duct_tape/scene.gltf",      KILL_ROOM, glm::vec3( 1.6f, 0.0f,  0.4f),    0.0f, 0.15f, NONE },
    { "Chainsaw",       "models/chainsaw/scene.gltf",       KILL_ROOM, glm::vec3(-3.8f, 0.0f, -3.6f),   30.0f, 0.8f,  NONE },
    { "Surgical lamp",  "models/surgical_lamp/scene.gltf",  KILL_ROOM, glm::vec3( 2.0f, 0.0f, -1.0f),  -90.0f, 2.0f,  GLOW, 3.0f, 30.0f, 2.6f,    0.0f },
    { "Katanas",        "models/katanas/scene.gltf",        KILL_ROOM, glm::vec3( 4.7f, 1.2f,  1.5f),  -90.0f, 1.0f,  SPIN, 2.5f, 30.0f, 1.4f,  -90.0f },
    { "M99 syringe",    "models/syringe/scene.gltf",        KILL_ROOM, glm::vec3(-3.0f, 0.0f,  2.5f),    0.0f, 0.25f, GROW, 2.0f, 35.0f, 0.45f,   0.0f },
    { "Garbage bag",    "models/garbage_bag/scene.gltf",    KILL_ROOM, glm::vec3(-3.8f, 0.0f,  3.8f),   90.0f, 0.8f,  MOVE, 2.5f, 30.0f, 1.3f,  135.0f },
};

// The player's own model (drawn in third person and in the top/front/side views).
Model* playerModel = nullptr;
const float PLAYER_HEIGHT = 1.8f;

// ---------------------------------------------------------------------
// helpers
// ---------------------------------------------------------------------

// Direction the player looks at, from yaw and pitch (same maths as Lab 4).
glm::vec3 lookDirection()
{
    glm::vec3 front;
    front.x = cos(glm::radians(playerYaw)) * cos(glm::radians(playerPitch));
    front.y = sin(glm::radians(playerPitch));
    front.z = sin(glm::radians(playerYaw)) * cos(glm::radians(playerPitch));
    return glm::normalize(front);
}

// Same, but flat on the floor (used for walking, so looking up doesn't make you fly).
glm::vec3 walkDirection()
{
    return glm::normalize(glm::vec3(cos(glm::radians(playerYaw)), 0.0f, sin(glm::radians(playerYaw))));
}

// How much the model file must be scaled so its longest side is "size" metres.
float scaleFor(Model* model, float size)
{
    glm::vec3 extent = model->maxCorner - model->minCorner;
    float longest = glm::max(extent.x, glm::max(extent.y, extent.z));
    return size / longest;
}

// Builds a model matrix: translation, rotation and scale.
// The last translate moves the model's bottom centre to (0,0,0) first, so
// "position" is where the object stands on the floor.
glm::mat4 modelMatrix(Model* model, glm::vec3 position, float rotationY, float scale)
{
    glm::vec3 bottomCentre((model->minCorner.x + model->maxCorner.x) / 2.0f,
                           model->minCorner.y,
                           (model->minCorner.z + model->maxCorner.z) / 2.0f);
    glm::mat4 matrix = glm::mat4(1.0f);
    matrix = glm::translate(matrix, position);
    matrix = glm::rotate(matrix, glm::radians(rotationY), glm::vec3(0.0f, 1.0f, 0.0f));
    matrix = glm::scale(matrix, glm::vec3(scale));
    matrix = glm::translate(matrix, -bottomCentre);
    return matrix;
}

// Middle of an object in the world (the camera looks here during an interaction).
glm::vec3 objectCentre(const SceneObject& object)
{
    float scale = scaleFor(object.model, object.size);
    float height = (object.model->maxCorner.y - object.model->minCorner.y) * scale;
    return object.position + glm::vec3(0.0f, height / 2.0f, 0.0f);
}

// Finds the interactive object the player is close to AND looking at.
// Returns its index, or -1 if there is none.
int findTarget()
{
    int best = -1;
    float bestDistance = 1000.0f;
    for (int i = 0; i < (int)objects.size(); i++)
    {
        SceneObject& object = objects[i];
        if (object.room != currentRoom || object.animation == NONE)
            continue;

        glm::vec3 toObject = object.position - playerPos;
        toObject.y = 0.0f;
        float distance = glm::length(toObject);
        if (distance > object.range)
            continue; // too far away

        float angle = glm::degrees(acos(glm::dot(walkDirection(), glm::normalize(toObject))));
        if (angle > object.viewAngle)
            continue; // not looking at it

        if (distance < bestDistance)
        {
            bestDistance = distance;
            best = i;
        }
    }
    return best;
}

// ---------------------------------------------------------------------
// the room: floor, ceiling and 4 walls drawn as stretched cubes (Lab 5 cube)
// ---------------------------------------------------------------------
float cubeVertices[] = {
    // positions          // normals           // texture coords
    -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 0.0f,
     0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 0.0f,
     0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 1.0f,
     0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 1.0f,
    -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 1.0f,
    -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 0.0f,

    -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 0.0f,
     0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 0.0f,
     0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 1.0f,
     0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 1.0f,
    -0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 1.0f,
    -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 0.0f,

    -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 0.0f,
    -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 1.0f,
    -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
    -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
    -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 0.0f,
    -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 0.0f,

     0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f,
     0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
     0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 0.0f,
     0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f,

    -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 1.0f,
     0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 0.0f,
     0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 0.0f,
    -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 0.0f,
    -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 1.0f,

    -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 1.0f,
     0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 1.0f,
     0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.0f,
     0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.0f,
    -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 0.0f,
    -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 1.0f,
};
unsigned int cubeVAO;
unsigned int floorTexture[2], wallTexture[2]; // one per room

void drawBox(Shader& shader, glm::vec3 centre, glm::vec3 size, glm::vec2 uvScale)
{
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, centre);
    model = glm::scale(model, size);
    shader.setMat4("model", model);
    shader.setVec2("uvScale", uvScale);
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
}

void drawRoom(Shader& shader)
{
    float s = ROOM_HALF_SIZE;
    shader.setVec3("tint", glm::vec3(1.0f));
    shader.setInt("material.texture_diffuse1", 0);
    glActiveTexture(GL_TEXTURE0);

    // floor (the ground the player walks on)
    glBindTexture(GL_TEXTURE_2D, floorTexture[currentRoom]);
    drawBox(shader, glm::vec3(0.0f, -0.05f, 0.0f), glm::vec3(2 * s, 0.1f, 2 * s), glm::vec2(5.0f, 5.0f));

    glBindTexture(GL_TEXTURE_2D, wallTexture[currentRoom]);
    // the ceiling and the wall closest to the camera are hidden in the
    // top/front/side views, so those views can show the whole room
    if (currentView == VIEW_NORMAL)
        drawBox(shader, glm::vec3(0.0f, ROOM_HEIGHT + 0.05f, 0.0f), glm::vec3(2 * s, 0.1f, 2 * s), glm::vec2(4.0f, 4.0f));
    drawBox(shader, glm::vec3(0.0f, ROOM_HEIGHT / 2, -s), glm::vec3(2 * s, ROOM_HEIGHT, 0.1f), glm::vec2(4.0f, 1.5f)); // back
    if (currentView != VIEW_FRONT)
        drawBox(shader, glm::vec3(0.0f, ROOM_HEIGHT / 2, s), glm::vec3(2 * s, ROOM_HEIGHT, 0.1f), glm::vec2(4.0f, 1.5f)); // front
    drawBox(shader, glm::vec3(-s, ROOM_HEIGHT / 2, 0.0f), glm::vec3(0.1f, ROOM_HEIGHT, 2 * s), glm::vec2(1.5f, 4.0f)); // left
    if (currentView != VIEW_SIDE)
        drawBox(shader, glm::vec3(s, ROOM_HEIGHT / 2, 0.0f), glm::vec3(0.1f, ROOM_HEIGHT, 2 * s), glm::vec2(1.5f, 4.0f)); // right
}

// ---------------------------------------------------------------------
// the four on-screen view buttons
// ---------------------------------------------------------------------
float buttonVertices[] = {
    // positions   // texture coords
    // (the image's top row is v = 0, so v is flipped here)
    -1.0f, -1.0f,  0.0f, 1.0f,
     1.0f, -1.0f,  1.0f, 1.0f,
     1.0f,  1.0f,  1.0f, 0.0f,
     1.0f,  1.0f,  1.0f, 0.0f,
    -1.0f,  1.0f,  0.0f, 0.0f,
    -1.0f, -1.0f,  0.0f, 1.0f,
};
unsigned int buttonVAO;
unsigned int buttonTexture[4];
// centre of each button on the screen (-1..1) and its half size
glm::vec2 buttonCentre[4] = { glm::vec2(-0.69f, -0.9f), glm::vec2(-0.23f, -0.9f), glm::vec2(0.23f, -0.9f), glm::vec2(0.69f, -0.9f) };
glm::vec2 buttonHalfSize(0.2f, 0.06f);

void drawButtons(Shader& shader)
{
    glDisable(GL_DEPTH_TEST); // buttons are always on top
    shader.use();
    shader.setVec2("size", buttonHalfSize);
    shader.setInt("buttonTexture", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(buttonVAO);
    for (int i = 0; i < 4; i++)
    {
        // buttons 0..2 = top/front/side, button 3 = perspective (normal view)
        bool selected = (i < 3) ? (currentView == i + 1) : (currentView == VIEW_NORMAL);
        shader.setVec2("offset", buttonCentre[i]);
        shader.setBool("selected", selected);
        glBindTexture(GL_TEXTURE_2D, buttonTexture[i]);
        glDrawArrays(GL_TRIANGLES, 0, 6);
    }
    glEnable(GL_DEPTH_TEST);
}

// What a view button (or the keys 1-4) does.
void pressViewButton(int button)
{
    if (button == 3) // "Perspective"
    {
        if (currentView == VIEW_NORMAL)
            firstPerson = !firstPerson;   // toggle first <-> third person
        else
            currentView = VIEW_NORMAL;    // back to normal navigation
    }
    else
    {
        currentView = button + 1;         // VIEW_TOP, VIEW_FRONT or VIEW_SIDE
    }
    playSound("sounds/click.wav");
}

// ---------------------------------------------------------------------
// input
// ---------------------------------------------------------------------

// Held keys: movement and turning, checked every frame (like the labs).
void processInput(GLFWwindow* window)
{
    if (activeObject != -1)
        return; // the camera is busy showing an object

    // turning with the arrow keys
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)  playerYaw -= TURN_SPEED * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) playerYaw += TURN_SPEED * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)    playerPitch += TURN_SPEED * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)  playerPitch -= TURN_SPEED * deltaTime;
    playerPitch = glm::clamp(playerPitch, -60.0f, 60.0f);

    // walking: speed * deltaTime, so the speed is the same at any frame rate
    glm::vec3 forward = walkDirection();
    glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));
    glm::vec3 move(0.0f);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) move += forward;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) move -= forward;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) move += right;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) move -= right;
    if (glm::length(move) == 0.0f)
        return;
    playerPos += glm::normalize(move) * MOVE_SPEED * deltaTime;

    // footstep sound every 0.45 seconds while walking
    stepTimer -= deltaTime;
    if (stepTimer <= 0.0f)
    {
        playSound("sounds/step.wav");
        stepTimer = 0.45f;
    }

    // room boundaries: the player cannot leave the room
    float limit = ROOM_HALF_SIZE - WALL_MARGIN;
    glm::vec3 inside = glm::clamp(playerPos, glm::vec3(-limit, 0.0f, -limit), glm::vec3(limit, 0.0f, limit));
    bumpTimer -= deltaTime;
    if (inside != playerPos && bumpTimer <= 0.0f)
    {
        playSound("sounds/bump.wav");
        bumpTimer = 0.6f;
    }
    playerPos = inside;
}

// Single key presses (happen once per press).
void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (action != GLFW_PRESS)
        return;

    if (key == GLFW_KEY_ESCAPE)
        glfwSetWindowShouldClose(window, true);

    // E: interact, only if an object is in range and in view
    if (key == GLFW_KEY_E && activeObject == -1)
    {
        int target = findTarget();
        if (target != -1)
        {
            activeObject = target;
            interactionTimer = 0.0f;
            playSound("sounds/interact.wav");
        }
    }

    // Tab: switch room (any time, in any order)
    if (key == GLFW_KEY_TAB)
    {
        currentRoom = (currentRoom == APARTMENT) ? KILL_ROOM : APARTMENT;
        playerPos = glm::vec3(0.0f, 0.0f, 3.2f);
        playerYaw = -90.0f;
        playerPitch = 0.0f;
        activeObject = -1;
        playSound("sounds/whoosh.wav");
    }

    // 1-4: the view buttons
    if (key >= GLFW_KEY_1 && key <= GLFW_KEY_4)
        pressViewButton(key - GLFW_KEY_1);

    // L: change the ceiling lamp colour
    if (key == GLFW_KEY_L)
    {
        lampColour = (lampColour + 1) % 3;
        playSound("sounds/click.wav");
    }

    // H: horror mode
    if (key == GLFW_KEY_H)
    {
        horrorMode = !horrorMode;
        if (horrorMode)
            playSound("sounds/horror.wav");
    }
}

// Mouse clicks on the view buttons.
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
    if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS)
        return;

    double x, y;
    int width, height;
    glfwGetCursorPos(window, &x, &y);
    glfwGetWindowSize(window, &width, &height);
    // mouse position in pixels -> screen coordinates (-1..1), y pointing up
    glm::vec2 click(2.0f * (float)x / width - 1.0f, 1.0f - 2.0f * (float)y / height);

    for (int i = 0; i < 4; i++)
    {
        glm::vec2 distance = glm::abs(click - buttonCentre[i]);
        if (distance.x < buttonHalfSize.x && distance.y < buttonHalfSize.y)
            pressViewButton(i);
    }
}

void framebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

// ---------------------------------------------------------------------
// lights (Lab 5): one directional, one point and one spot light
// ---------------------------------------------------------------------
void setLights(Shader& shader, float time)
{
    // the 3 colours the L key cycles through: warm, cold blue, green
    glm::vec3 lampColours[3] = { glm::vec3(1.0f, 0.85f, 0.6f), glm::vec3(0.5f, 0.7f, 1.0f), glm::vec3(0.5f, 1.0f, 0.6f) };
    glm::vec3 lamp = lampColours[lampColour];
    float moon = 0.35f;

    if (horrorMode)
    {
        // light effects: the lamp turns red and flickers, the moonlight dims
        float flicker = 0.55f + 0.45f * sin(time * 23.0f) * sin(time * 7.0f);
        lamp = glm::vec3(1.0f, 0.1f, 0.05f) * flicker;
        moon = 0.12f;
    }

    // directional light: moonlight through the window
    shader.setVec3("dirLight.direction", -0.3f, -1.0f, -0.4f);
    shader.setVec3("dirLight.ambient", glm::vec3(0.08f) * moon / 0.35f);
    shader.setVec3("dirLight.diffuse", glm::vec3(0.55f, 0.6f, 0.8f) * moon);
    shader.setVec3("dirLight.specular", glm::vec3(0.3f));

    // point light: the ceiling lamp. In horror mode it also swings around.
    glm::vec3 lampPos(0.0f, ROOM_HEIGHT - 0.3f, 0.0f);
    if (horrorMode)
        lampPos += glm::vec3(sin(time * 1.5f) * 1.2f, 0.0f, cos(time * 1.1f) * 1.2f);
    shader.setVec3("pointLight.position", lampPos);
    shader.setVec3("pointLight.ambient", lamp * 0.1f);
    shader.setVec3("pointLight.diffuse", lamp * 1.2f);
    shader.setVec3("pointLight.specular", lamp);
    shader.setFloat("pointLight.constant", 1.0f);
    shader.setFloat("pointLight.linear", 0.09f);
    shader.setFloat("pointLight.quadratic", 0.032f);

    // spotlight: Dexter's flashlight, pointing where the player looks
    shader.setVec3("spotLight.position", playerPos + glm::vec3(0.0f, EYE_HEIGHT - 0.2f, 0.0f));
    shader.setVec3("spotLight.direction", lookDirection());
    shader.setVec3("spotLight.ambient", 0.0f, 0.0f, 0.0f);
    shader.setVec3("spotLight.diffuse", 1.0f, 1.0f, 0.9f);
    shader.setVec3("spotLight.specular", 1.0f, 1.0f, 1.0f);
    shader.setFloat("spotLight.constant", 1.0f);
    shader.setFloat("spotLight.linear", 0.09f);
    shader.setFloat("spotLight.quadratic", 0.032f);
    shader.setFloat("spotLight.cutOff", glm::cos(glm::radians(12.5f)));
    shader.setFloat("spotLight.outerCutOff", glm::cos(glm::radians(17.5f)));
}

// ---------------------------------------------------------------------
// camera: returns the view matrix and fills in the projection
// ---------------------------------------------------------------------
glm::mat4 setupCamera(Shader& shader, float aspect, float time, glm::vec3& cameraPos)
{
    glm::mat4 view, projection;
    glm::vec3 eye = playerPos + glm::vec3(0.0f, EYE_HEIGHT, 0.0f);

    if (activeObject != -1)
    {
        // interaction: the camera jumps to the object's own camera position,
        // given by a distance and a viewing angle, looking down at 30 degrees
        SceneObject& object = objects[activeObject];
        glm::vec3 centre = objectCentre(object);
        float angle = glm::radians(object.cameraAngle);
        float down = glm::radians(30.0f);
        glm::vec3 direction(sin(angle) * cos(down), sin(down), cos(angle) * cos(down));
        cameraPos = centre + direction * object.cameraDistance;
        view = glm::lookAt(cameraPos, centre, glm::vec3(0.0f, 1.0f, 0.0f));
        projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.0f);
    }
    else if (currentView == VIEW_NORMAL)
    {
        if (firstPerson)
            cameraPos = eye;   // the camera is the player's eyes
        else                   // behind and over the right shoulder
            cameraPos = eye - walkDirection() * 1.8f + glm::vec3(0.0f, 0.4f, 0.0f)
                      + glm::normalize(glm::cross(walkDirection(), glm::vec3(0.0f, 1.0f, 0.0f))) * 0.5f;

        // keep the camera inside the room (otherwise it can end up behind a wall)
        float limit = ROOM_HALF_SIZE - 0.1f;
        cameraPos.x = glm::clamp(cameraPos.x, -limit, limit);
        cameraPos.z = glm::clamp(cameraPos.z, -limit, limit);

        // horror: camera shake
        if (horrorMode)
            cameraPos += glm::vec3(sin(time * 31.0f), sin(time * 47.0f), 0.0f) * 0.03f;

        view = glm::lookAt(cameraPos, cameraPos + lookDirection(), glm::vec3(0.0f, 1.0f, 0.0f));
        projection = glm::perspective(glm::radians(60.0f), aspect, 0.1f, 100.0f);
    }
    else
    {
        // top / front / side: orthographic views that frame the whole room (Lab 4)
        float halfHeight = (currentView == VIEW_TOP) ? 6.2f : 3.0f;
        float halfWidth = halfHeight * aspect;
        if (currentView == VIEW_TOP)
        {
            cameraPos = glm::vec3(0.0f, 20.0f, 0.0f);
            view = glm::lookAt(cameraPos, glm::vec3(0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
        }
        else if (currentView == VIEW_FRONT)
        {
            cameraPos = glm::vec3(0.0f, 1.6f, 20.0f);
            view = glm::lookAt(cameraPos, glm::vec3(0.0f, 1.6f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        }
        else
        {
            cameraPos = glm::vec3(20.0f, 1.6f, 0.0f);
            view = glm::lookAt(cameraPos, glm::vec3(0.0f, 1.6f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        }
        projection = glm::ortho(-halfWidth, halfWidth, -halfHeight, halfHeight, 0.1f, 100.0f);
    }

    shader.setMat4("projection", projection);
    shader.setMat4("view", view);
    return view;
}

// ---------------------------------------------------------------------
// drawing the objects (with their interaction and horror animations)
// ---------------------------------------------------------------------
void drawObjects(Shader& shader, float time, unsigned int whiteTexture)
{
    shader.setVec2("uvScale", glm::vec2(1.0f));

    for (int i = 0; i < (int)objects.size(); i++)
    {
        SceneObject& object = objects[i];
        if (object.room != currentRoom)
            continue;

        glm::vec3 position = object.position;
        float rotation = object.rotationY;
        float scale = scaleFor(object.model, object.size);
        glm::vec3 tint(1.0f);

        if (i == activeObject)
        {
            // progress goes 0 -> 1 -> 0 during the interaction, so the object
            // is back in its initial state (position, size, colour) at the end
            float t = interactionTimer / INTERACTION_TIME;
            float progress = sin(t * 3.14159f);
            // the direction the object's front points to (its +z turned by rotationY)
            glm::vec3 facing(sin(glm::radians(object.rotationY)), 0.0f, cos(glm::radians(object.rotationY)));
            if (object.animation == MOVE) position += facing * 0.6f * progress;                     // slides out
            if (object.animation == SPIN) rotation += 360.0f * t;                                   // one full turn
            if (object.animation == GROW) scale *= 1.0f + 0.8f * progress;                          // grows
            if (object.animation == GLOW) tint = glm::mix(glm::vec3(1.0f), glm::vec3(3.0f, 0.6f, 0.2f), progress); // glows red/orange
        }
        else if (horrorMode)
        {
            // horror: objects move slowly by themselves
            rotation += 10.0f * sin(time * 0.8f + i);
            position.y += 0.03f * (1.0f + sin(time * 1.3f + i));
        }

        shader.setMat4("model", modelMatrix(object.model, position, rotation, scale));
        shader.setVec3("tint", tint);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, whiteTexture); // for parts of a model that have no texture
        object.model->Draw(shader);
    }

    // the player model: hidden in first person (the camera is inside his head)
    bool showPlayer = !(currentView == VIEW_NORMAL && firstPerson) || activeObject != -1;
    if (showPlayer)
    {
        float scale = PLAYER_HEIGHT / (playerModel->maxCorner.y - playerModel->minCorner.y);
        // the model file faces +z; turn it to face where the player looks
        float rotation = 90.0f - playerYaw;
        shader.setMat4("model", modelMatrix(playerModel, playerPos, rotation, scale));
        shader.setVec3("tint", glm::vec3(1.0f));
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, whiteTexture);
        playerModel->Draw(shader);
    }
}

// Shows the room, view and hints in the window title (like the Lab 4 camera code).
void updateTitle(GLFWwindow* window)
{
    const char* roomNames[2] = { "Dexter's apartment", "The kill room" };
    const char* viewNames[4] = { "", "Top view", "Front view", "Side view" };
    std::string title = "Dark Passenger | ";
    title += roomNames[currentRoom];
    title += " | ";
    if (currentView == VIEW_NORMAL)
        title += firstPerson ? "First person" : "Third person";
    else
        title += viewNames[currentView];
    if (horrorMode)
        title += " | HORROR MODE";

    if (activeObject != -1)
        title += " | Inspecting: " + objects[activeObject].name;
    else
    {
        int target = findTarget();
        if (target != -1)
            title += " | Press E: " + objects[target].name;
    }

    static std::string lastTitle;
    if (title != lastTitle) // only update when it changes
    {
        glfwSetWindowTitle(window, title.c_str());
        lastTitle = title;
    }
}

// Makes a 1x1 white texture (used by model parts that have no texture).
unsigned int makeWhiteTexture()
{
    unsigned char white[3] = { 255, 255, 255 };
    unsigned int id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    return id;
}

// Creates a VAO for a vertex array (used for the room cube and the buttons).
unsigned int makeVAO(float* vertices, int sizeInBytes, bool is3D)
{
    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeInBytes, vertices, GL_STATIC_DRAW);
    if (is3D)
    {
        // position, normal, texture coords (8 floats per vertex, like Lab 5)
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
        glEnableVertexAttribArray(2);
    }
    else
    {
        // 2D position, texture coords (4 floats per vertex)
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
        glEnableVertexAttribArray(1);
    }
    glBindVertexArray(0);
    return VAO;
}

int main()
{
    // glfw: initialize and configure (same as the labs)
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Dark Passenger", nullptr, nullptr);
    if (!window)
    {
        std::cerr << "Failed to create window\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetKeyCallback(window, keyCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cerr << "Failed to init GLAD\n";
        return -1;
    }
    glEnable(GL_DEPTH_TEST);
    glfwSwapInterval(1);

    // shaders
    Shader sceneShader("model.vert", "model.frag");
    Shader buttonShader("button.vert", "button.frag");

    // load every model once
    for (SceneObject& object : objects)
        object.model = new Model(object.file);
    playerModel = new Model("models/player/scene.gltf");

    // room geometry and textures
    cubeVAO = makeVAO(cubeVertices, sizeof(cubeVertices), true);
    floorTexture[APARTMENT] = TextureFromFile("laminate_floor_02.jpg", "textures");
    wallTexture[APARTMENT] = TextureFromFile("painted_plaster_wall.jpg", "textures");
    floorTexture[KILL_ROOM] = TextureFromFile("concrete_floor_worn_001.jpg", "textures");
    wallTexture[KILL_ROOM] = TextureFromFile("damaged_plaster.jpg", "textures");
    unsigned int whiteTexture = makeWhiteTexture();

    // buttons
    buttonVAO = makeVAO(buttonVertices, sizeof(buttonVertices), false);
    buttonTexture[0] = TextureFromFile("button_top.png", "ui");
    buttonTexture[1] = TextureFromFile("button_front.png", "ui");
    buttonTexture[2] = TextureFromFile("button_side.png", "ui");
    buttonTexture[3] = TextureFromFile("button_perspective.png", "ui");

    // sound (bonus): background music loops the whole time
    ma_sound music;
    if (ma_engine_init(NULL, &audio) == MA_SUCCESS)
    {
        audioReady = true;
        if (ma_sound_init_from_file(&audio, "sounds/ambient.wav", 0, NULL, NULL, &music) == MA_SUCCESS)
        {
            ma_sound_set_looping(&music, MA_TRUE);
            ma_sound_set_volume(&music, 0.5f);
            ma_sound_start(&music);
        }
    }

    // render loop
    while (!glfwWindowShouldClose(window))
    {
        // per-frame time logic
        float currentFrame = (float)glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        // the interaction ends after INTERACTION_TIME seconds:
        // the camera returns to normal navigation
        if (activeObject != -1)
        {
            interactionTimer += deltaTime;
            if (interactionTimer >= INTERACTION_TIME)
                activeObject = -1;
        }

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        float aspect = (height > 0) ? (float)width / (float)height : 1.0f;

        glClearColor(0.02f, 0.02f, 0.03f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        sceneShader.use();
        glm::vec3 cameraPos;
        setupCamera(sceneShader, aspect, currentFrame, cameraPos);
        sceneShader.setVec3("viewPos", cameraPos);
        sceneShader.setFloat("material.shininess", 32.0f);
        setLights(sceneShader, currentFrame);

        drawRoom(sceneShader);
        drawObjects(sceneShader, currentFrame, whiteTexture);
        drawButtons(buttonShader);

        updateTitle(window);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    if (audioReady)
        ma_engine_uninit(&audio);
    glfwTerminate();
    return 0;
}
