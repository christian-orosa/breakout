#ifndef GAMEOBJECT_H
#define GAMEOBJECT_H

#include <glad/glad.h>
#include "glm/glm.hpp"
#include <tuple>

#include "texture.h"
#include "sprite_renderer.h"

// Forward declaration to avoid circular includes
class BallObject;

// Container object for holding all state relevant for a single
// game object entity. Each object in the game likely needs the
// minimal of state as described within GameObject.
class GameObject
{
public:

    enum Direction {
        UP,
        RIGHT,
        DOWN,
        LEFT
    };

    Direction VectorDirection(glm::vec2 target);

    typedef std::tuple<bool, Direction, glm::vec2> Collision;

    // object state
    glm::vec2   Position, Size, Velocity;
    glm::vec3   Color;
    float       Rotation;
    bool        IsSolid;
    bool        Destroyed;
    // render state
    Texture2D   Sprite;
    // constructor(s)
    GameObject();
    GameObject(glm::vec2 pos, glm::vec2 size, Texture2D sprite, glm::vec3 color = glm::vec3(1.0f), glm::vec2 velocity = glm::vec2(0.0f, 0.0f));
    // draw sprite
    virtual void Draw(SpriteRenderer& renderer);
};

// free-function declarations (collision utilities)
GameObject::Collision CheckCollision(BallObject& one, GameObject& two); // AABB - Circle collision
float clamp(float value, float min, float max);

#endif

