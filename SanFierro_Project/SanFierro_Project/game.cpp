#include "game.h"

#include <tuple>
#include <memory>
#include <algorithm> // clamp

#include "resource_manager.h"
#include "sprite_renderer.h"
#include "game_object.h"
#include "BallObject.h"

// Renderer 
std::unique_ptr<SpriteRenderer> Renderer;

// Ball config
const glm::vec2 INITIAL_BALL_VELOCITY(100.0f, -350.0f);
const float BALL_RADIUS = 12.5f;

Game::Game(unsigned int width, unsigned int height)
    : State(GAME_ACTIVE),
    Keys(),
    Width(width),
    Height(height),
    Level(0),
    Player(nullptr),
    Ball(nullptr)
{
}

Game::~Game() = default;

void Game::Init()
{
    ResourceManager::LoadShader(
        "sprite.vs",
        "sprite.frag",
        nullptr,
        "sprite"
    );

    glm::mat4 projection = glm::ortho(
        0.0f,
        static_cast<float>(Width),
        static_cast<float>(Height),
        0.0f,
        -1.0f,
        1.0f
    );

    ResourceManager::GetShader("sprite")
        .Use()
        .SetInteger("image", 0);

    ResourceManager::GetShader("sprite")
        .SetMatrix4("projection", projection);

    Renderer = std::make_unique<SpriteRenderer>(
        ResourceManager::GetShader("sprite")
    );

    // Textures
    ResourceManager::LoadTexture("textures/background.jpg", false, "background");
    ResourceManager::LoadTexture("textures/face.png", true, "face");
    ResourceManager::LoadTexture("textures/block.png", false, "block");
    ResourceManager::LoadTexture("textures/block_solid.png", false, "block_solid");
    ResourceManager::LoadTexture("textures/paddle.png", true, "paddle");

    // Levels
    GameLevel one;   one.Load("levels/one.lvl", Width, Height / 2);
    GameLevel two;   two.Load("levels/two.lvl", Width, Height / 2);
    GameLevel three; three.Load("levels/three.lvl", Width, Height / 2);
    GameLevel four;  four.Load("levels/four.lvl", Width, Height / 2);

    Levels.clear();
    Levels.push_back(one);
    Levels.push_back(two);
    Levels.push_back(three);
    Levels.push_back(four);

    Level = 0;

    // Player
    glm::vec2 playerPos(
        Width / 2.0f - PLAYER_SIZE.x / 2.0f,
        Height - PLAYER_SIZE.y
    );

    Player = std::make_unique<GameObject>(
        playerPos,
        PLAYER_SIZE,
        ResourceManager::GetTexture("paddle")
    );

    // Ball
    glm::vec2 ballPos = playerPos + glm::vec2(
        PLAYER_SIZE.x / 2.0f - BALL_RADIUS,
        -BALL_RADIUS * 2.0f
    );

    Ball = std::make_unique<BallObject>(
        ballPos,
        BALL_RADIUS,
        INITIAL_BALL_VELOCITY,
        ResourceManager::GetTexture("face")
    );
}

void Game::Update(float dt)
{
    if (!Ball) return;

    Ball->Move(dt, Width);
    DoCollisions();

    if (Ball->Position.y >= Height)
    {
        ResetLevel();
        ResetPlayer();
    }
}

void Game::ProcessInput(float dt)
{
    if (State != GAME_ACTIVE)
        return;

    float velocity = PLAYER_VELOCITY * dt;

    if (Keys[GLFW_KEY_A])
    {
        Player->Position.x -= velocity;

        if (Player->Position.x < 0.0f)
            Player->Position.x = 0.0f;

        if (Ball->Stuck)
        {
            Ball->Position.x = Player->Position.x +
                Player->Size.x / 2.0f -
                Ball->Radius;
        }
    }

    if (Keys[GLFW_KEY_D])
    {
        Player->Position.x += velocity;

        float maxX = Width - Player->Size.x;

        if (Player->Position.x > maxX)
            Player->Position.x = maxX;

        if (Ball->Stuck)
        {
            Ball->Position.x = Player->Position.x +
                Player->Size.x / 2.0f -
                Ball->Radius;
        }
    }

    if (Keys[GLFW_KEY_SPACE])
        Ball->Stuck = false;
}

void Game::Render()
{
    if (State != GAME_ACTIVE)
        return;

    Renderer->DrawSprite(
        ResourceManager::GetTexture("background"),
        glm::vec2(0.0f),
        glm::vec2(Width, Height),
        0.0f
    );

    Levels[Level].Draw(*Renderer);

    Player->Draw(*Renderer);
    Ball->Draw(*Renderer);
}

void Game::DoCollisions()
{
    for (GameObject& box : Levels[Level].Bricks)
    {
        if (box.Destroyed)
            continue;

        GameObject::Collision collision = CheckCollision(*Ball, box);

        if (std::get<0>(collision))
        {
            if (!box.IsSolid)
                box.Destroyed = true;

            GameObject::Direction dir = std::get<1>(collision);
            glm::vec2 diff = std::get<2>(collision);

            if (dir == GameObject::Direction::LEFT ||
                dir == GameObject::Direction::RIGHT)
            {
                Ball->Velocity.x = -Ball->Velocity.x;

                float penetration = Ball->Radius - std::abs(diff.x);

                if (dir == GameObject::Direction::LEFT)
                    Ball->Position.x += penetration;
                else
                    Ball->Position.x -= penetration;
            }
            else
            {
                Ball->Velocity.y = -Ball->Velocity.y;

                float penetration = Ball->Radius - std::abs(diff.y);

                if (dir == GameObject::Direction::UP)
                    Ball->Position.y -= penetration;
                else
                    Ball->Position.y += penetration;
            }
        }
    }

    GameObject::Collision result = CheckCollision(*Ball, *Player);

    if (!Ball->Stuck && std::get<0>(result))
    {
        float center = Player->Position.x + Player->Size.x / 2.0f;

        float distance = (Ball->Position.x + Ball->Radius) - center;

        float percentage = distance / (Player->Size.x / 2.0f);
        percentage = glm::clamp(percentage, -1.0f, 1.0f);

        glm::vec2 oldVelocity = Ball->Velocity;

        Ball->Velocity.x = INITIAL_BALL_VELOCITY.x * percentage * 2.0f;
        Ball->Velocity.y = -std::abs(Ball->Velocity.y);

        Ball->Velocity = glm::normalize(Ball->Velocity) *
            glm::length(oldVelocity);
    }
}

void Game::ResetLevel()
{
    this->Levels[this->Level].Load(
        "levels/one.lvl",
        this->Width,
        this->Height / 2
    );
}

void Game::ResetPlayer()
{
    glm::vec2 playerPos(
        this->Width / 2.0f - Player->Size.x / 2.0f,
        this->Height - Player->Size.y
    );

    Player->Position = playerPos;

    Ball->Stuck = true;

    Ball->Position = playerPos + glm::vec2(
        Player->Size.x / 2.0f - Ball->Radius,
        -Ball->Radius * 2.0f
    );

    Ball->Velocity = INITIAL_BALL_VELOCITY;
}
