#ifndef GAME_APP_H
#define GAME_APP_H

// ⚠️ 关键：必须先包含 raylib，禁止任何 windows.h！
#define RAYLIB_IMPLEMENTATION
#include "raylib.h"
#include "raymath.h"

// ENet 网络库（C 接口）
#ifdef __cplusplus
extern "C" {
#endif
#include <enet/enet.h>
#ifdef __cplusplus
}
#endif

#include <vector>
#include <string>
#include <unordered_map>
#include <mutex>
#include <thread>
#include <queue>
#include <random>
#include <ctime>
#include <cmath>
#include <sstream>
#include <atomic>
#include <functional>
#include <algorithm>

// ===== 基础对象 =====
class GameObject {
protected:
    Vector2 position;
    Vector2 size;
    Color color;
    bool active;

public:
    GameObject(Vector2 pos, Vector2 sz, Color col, bool act = true)
        : position(pos), size(sz), color(col), active(act) {
    }

    virtual ~GameObject() = default;

    virtual void Update() {}
    virtual void Draw() const {
        DrawRectangleV(position, size, color);
    }

    Rectangle GetRect() const {
        return { position.x, position.y, size.x, size.y };
    }

    Vector2 GetPosition() const { return position; }
    void SetPosition(Vector2 pos) { position = pos; }

    bool IsActive() const { return active; }
    void SetActive(bool act) { active = act; }

    Color GetColor() const { return color; }
    void SetColor(Color col) { color = col; }
};

class Ball : public GameObject {
private:
    Vector2 velocity;
    float radius;
    bool launched;
    int scoreValue;
    float speedFactor;

public:
    Ball(Vector2 pos, Vector2 vel, float rad, Color col, bool act, int scrVal)
        : GameObject(pos, { rad * 2, rad * 2 }, col, act),
        velocity(vel), radius(rad), launched(false), scoreValue(scrVal), speedFactor(1.0f) {
    }

    void Launch() { launched = true; }
    void ResetLaunchState() { launched = false; }

    bool IsLaunched() const { return launched; }
    void SetLaunched(bool l) { launched = l; }

    float GetRadius() const { return radius; }
    Vector2 GetVelocity() const { return velocity; }
    void SetVelocity(Vector2 vel) { velocity = vel; }

    int GetScoreValue() const { return scoreValue; }

    void SetSpeedFactor(float factor) {
        speedFactor = factor;
        if (factor == 2.0f) {
            color = GREEN;
        }
        else {
            color = RED;
        }
    }

    void Update() override {
        if (!active || !launched) return;

        Vector2 movement = { velocity.x * speedFactor, velocity.y * speedFactor };
        position.x += movement.x;
        position.y += movement.y;

        // 边界碰撞
        if (position.x <= 0 || position.x + size.x >= GetScreenWidth()) {
            velocity.x *= -1;
            position.x = position.x <= 0 ? 0 : GetScreenWidth() - size.x;
        }
        if (position.y <= 0) {
            velocity.y *= -1;
            position.y = 0;
        }

        if (position.y > GetScreenHeight()) {
            active = false;
        }
    }

    void Draw() const override {
        DrawCircleV(position, radius, color);
    }

    bool BounceRect(const Rectangle& rect) {
        if (!launched) return false;

        Vector2 ballCenter = { position.x + radius, position.y + radius };

        float closestX = Clamp(ballCenter.x, rect.x, rect.x + rect.width);
        float closestY = Clamp(ballCenter.y, rect.y, rect.y + rect.height);

        float distanceX = ballCenter.x - closestX;
        float distanceY = ballCenter.y - closestY;

        float distanceSquared = distanceX * distanceX + distanceY * distanceY;

        if (distanceSquared < radius * radius) {
            float overlapLeft = (ballCenter.x + radius) - rect.x;
            float overlapRight = (rect.x + rect.width) - (ballCenter.x - radius);
            float overlapTop = (ballCenter.y + radius) - rect.y;
            float overlapBottom = (rect.y + rect.height) - (ballCenter.y - radius);

            float minOverlap = std::min({ overlapLeft, overlapRight, overlapTop, overlapBottom });

            if (minOverlap == overlapLeft || minOverlap == overlapRight) {
                velocity.x *= -1;
            }
            else {
                velocity.y *= -1;
            }

            if (minOverlap == overlapLeft) position.x = rect.x - size.x;
            else if (minOverlap == overlapRight) position.x = rect.x + rect.width;
            else if (minOverlap == overlapTop) position.y = rect.y - size.y;
            else if (minOverlap == overlapBottom) position.y = rect.y + rect.height;

            return true;
        }
        return false;
    }

private:
    float Clamp(float value, float min, float max) {
        return (value < min) ? min : ((value > max) ? max : value);
    }
};

class Paddle : public GameObject {
private:
    float speed;
    float minWidth, maxWidth;
    float leftBound, rightBound;
    bool controlEnabled;

public:
    Paddle(float x, float y, float w, float h, Color col)
        : GameObject({ x, y }, { w, h }, col, true),
        speed(5.0f), minWidth(40.0f), maxWidth(200.0f),
        leftBound(0.0f), rightBound(GetScreenWidth()), controlEnabled(true) {
    }

    void SetSpeed(float spd) { speed = spd; }
    void SetBounds(float left, float right) {
        leftBound = left;
        rightBound = right;
    }

    void SetControlEnabled(bool enabled) { controlEnabled = enabled; }
    bool IsControlEnabled() const { return controlEnabled; }

    void SetWidth(float width) {
        size.x = std::max(minWidth, std::min(maxWidth, width));
    }

    float GetWidth() const { return size.x; }

    float GetCenterX() const {
        return position.x + size.x / 2.0f;
    }

    void SetCenterX(float centerX) {
        position.x = centerX - size.x / 2.0f;
        if (position.x < leftBound) position.x = leftBound;
        if (position.x + size.x > rightBound) position.x = rightBound - size.x;
    }

    void Update() override {
        if (!controlEnabled) return;

        if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) {
            position.x -= speed;
            if (position.x < leftBound) position.x = leftBound;
        }
        if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) {
            position.x += speed;
            if (position.x + size.x > rightBound) position.x = rightBound - size.x;
        }
    }

    void Draw() const override {
        DrawRectangleV(position, size, color);
        DrawRectangleV({ position.x + 2, position.y + 2 }, { size.x - 4, size.y / 3 }, Fade(WHITE, 0.3f));
    }
};

enum class BrickType {
    Normal = 0,
    Golden = 1
};

class Brick : public GameObject {
private:
    BrickType type;
    bool golden;

public:
    Brick(float x, float y, float w, float h, Color col)
        : GameObject({ x, y }, { w, h }, col, true), type(BrickType::Normal), golden(false) {
        if (rand() % 20 == 0) {
            golden = true;
            type = BrickType::Golden;
            color = YELLOW;
        }
    }

    bool IsGolden() const { return golden; }
    BrickType GetType() const { return type; }

    void Draw() const override {
        DrawRectangleV(position, size, color);
        if (golden) {
            DrawRectangleV({ position.x + 2, position.y + 2 }, { size.x - 4, 2 }, WHITE);
        }
    }
};

enum class PowerUpType {
    SplitBalls = 0,
    WidePaddle = 1,
    Frenzy = 2
};

class PowerUp : public GameObject {
private:
    PowerUpType type;

public:
    PowerUp(Vector2 pos, PowerUpType tp)
        : GameObject(pos, { 20, 20 }, PURPLE, true), type(tp) {
        switch (tp) {
        case PowerUpType::WidePaddle: color = ORANGE; break;
        case PowerUpType::Frenzy: color = GREEN; break;
        default: color = PURPLE; break;
        }
    }

    PowerUpType GetType() const { return type; }

    void Update() override {
        position.y += 1.0f;
        if (position.y > GetScreenHeight()) active = false;
    }

    void Draw() const override {
        DrawRectangleV(position, size, color);
        if (type == PowerUpType::SplitBalls) DrawText("S", (int)(position.x + 6), (int)(position.y + 4), 10, WHITE);
        else if (type == PowerUpType::WidePaddle) DrawText("W", (int)(position.x + 6), (int)(position.y + 4), 10, WHITE);
        else if (type == PowerUpType::Frenzy) DrawText("F", (int)(position.x + 6), (int)(position.y + 4), 10, WHITE);
    }
};

struct DifficultyConfig {
    int lives = 3;
    int rows = 5;
    float paddleWidth = 100.0f;
    Vector2 ballSpeed = { 3.0f, 3.0f };
};

enum class Difficulty {
    Easy, Normal, Hard
};

DifficultyConfig GetDifficultyConfig(Difficulty diff) {
    switch (diff) {
    case Difficulty::Easy: return { 5, 3, 120.0f, { 2.5f, 2.5f } };
    case Difficulty::Hard: return { 1, 7, 80.0f, { 4.0f, 4.0f } };
    case Difficulty::Normal: default: return { 3, 5, 100.0f, { 3.0f, 3.0f } };
    }
}

const char* GetDifficultyLabel(Difficulty diff) {
    switch (diff) {
    case Difficulty::Easy: return "Easy";
    case Difficulty::Hard: return "Hard";
    case Difficulty::Normal: default: return "Normal";
    }
}

class ScoreCalculator {
public:
    int CalculateScore(int brickType, int consecutiveHits = 0) {
        int baseScore = (brickType == 2) ? 50 : 10;
        if (consecutiveHits > 1) baseScore *= consecutiveHits;
        return baseScore;
    }
};

enum class NetMode {
    Offline = 0,
    Host = 1,
    Client = 2
};

enum class PacketType {
    ClientInput = 0,
    HostStart = 1,
    Snapshot = 2
};

#pragma pack(push, 1)
struct PacketClientInput {
    uint8_t type;
    float centerX;
    uint8_t launchPressed;
};

struct PacketHostStart {
    uint8_t type;
    uint8_t difficulty;
    uint32_t seed;
};

struct PacketBallData {
    float x, y, vx, vy;
    uint8_t launched;
};

struct PacketPowerUpData {
    float x, y;
    uint8_t type;
};

struct PacketSnapshot {
    uint8_t type;
    uint8_t gameState;
    int score;
    int lives;
    uint8_t widePaddleActive;
    uint8_t frenzyActive;
    float hostPaddleCenterX;
    float clientPaddleCenterX;
    float hostPaddleWidth;
    float clientPaddleWidth;
    uint8_t ballCount;
    PacketBallData balls[8];
    uint8_t powerUpCount;
    PacketPowerUpData powerUps[16];
    uint8_t brickCount;
    uint8_t brickActive[200];
};
#pragma pack(pop)

template<typename T>
class ThreadSafeQueue {
private:
    mutable std::mutex mtx;
    std::queue<T> q;

public:
    void PushItem(const T& item) {
        std::lock_guard<std::mutex> guard(mtx);
        q.push(item);
    }

    bool TryPopItem(T& item) {
        std::lock_guard<std::mutex> guard(mtx);
        if (q.empty()) return false;
        item = q.front();
        q.pop();
        return true;
    }
};

class GameApp {
private:
    ThreadSafeQueue<std::function<void()>> m_mainThreadTasks;
    std::thread m_loaderThread;
    std::mutex m_stateMutex;
    bool m_loading = false;

public:
    GameApp() = default;

    ~GameApp() {
        if (m_loaderThread.joinable()) m_loaderThread.join();
    }

    void QueueResourceLoad(const std::vector<std::string>&) {
        std::lock_guard<std::mutex> lk(m_stateMutex);
        m_loading = true;
        m_loaderThread = std::thread([this]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            m_mainThreadTasks.PushItem([this]() {
                std::lock_guard<std::mutex> lk(m_stateMutex);
                m_loading = false;
                });
            });
    }

    void ProcessMainThreadTasks() {
        std::function<void()> task;
        while (m_mainThreadTasks.TryPopItem(task)) {
            task();
        }
    }

public:
    int Run() {
        srand((unsigned int)time(nullptr));

        ScoreCalculator scoreCalculator;
        printf("普通砖块得分: %d\n", scoreCalculator.CalculateScore(1));
        printf("金色砖块+3连击得分: %d\n", scoreCalculator.CalculateScore(2, 3));

        const int screenWidth = 800;
        const int screenHeight = 600;
        InitWindow(screenWidth, screenHeight, "Brick Breaker Game");
        SetExitKey(KEY_NULL);
        SetTargetFPS(60);

        bool enetReady = (enet_initialize() == 0);

        Difficulty selectedDifficulty = Difficulty::Normal;
        DifficultyConfig config = GetDifficultyConfig(selectedDifficulty);
        NetMode netMode = NetMode::Offline;

        struct NetContext {
            ENetHost* host = nullptr;
            ENetPeer* peer = nullptr;
            bool connected = false;
            float remoteCenterX = 600.0f;
            bool remoteLaunchPressed = false;
            uint32_t sessionSeed = 0;
            bool autoReconnect = true;
            float nextReconnectTime = 0.0f;
            char statusText[160];
            NetContext() {
                snprintf(statusText, sizeof(statusText), "Network: idle");
            }
        } net;

        std::vector<GameObject*> objects;
        std::vector<Brick*> bricks;
        std::vector<Ball*> balls;
        std::vector<PowerUp*> powerUps;
        Paddle* hostPaddle = nullptr;
        Paddle* clientPaddle = nullptr;
        Paddle* localPaddle = nullptr;

        float brickWidth = 60.0f;
        float brickHeight = 18.0f;
        const int wallThickness = 5;
        const int gapX = 8;
        const int gapY = 6;
        int rowsCount = config.rows;

        int score = 0;
        int lives = config.lives;
        int scoreMultiplier = 1;
        bool widePaddleActive = false;
        bool frenzyActive = false;
        float widePaddleEndTime = 0.0f;
        float frenzyEndTime = 0.0f;
        float basePaddleWidth = config.paddleWidth;

        enum class State { Start, Playing, Settings, Victory, GameOver };
        State state = State::Start;

        auto ClearObjects = [&]() {
            for (GameObject* object : objects) delete object;
            objects.clear();
            bricks.clear();
            balls.clear();
            powerUps.clear();
            hostPaddle = nullptr;
            clientPaddle = nullptr;
            localPaddle = nullptr;
            };

        auto RemoveObject = [&](GameObject* target) {
            auto it = std::find(objects.begin(), objects.end(), target);
            if (it != objects.end()) {
                objects.erase(it);
            }
            };

        auto SpawnBall = [&](Vector2 pos, Vector2 velocity, int scoreValue, bool launched = false) {
            Ball* newBall = new Ball(pos, velocity, 10, RED, true, scoreValue);
            if (frenzyActive) newBall->SetSpeedFactor(2.0f);
            if (launched) newBall->Launch();
            balls.push_back(newBall);
            objects.push_back(newBall);
            };

        auto CreateBricks = [&]() {
            int usableWidth = screenWidth - 2 * wallThickness;
            int cols = (usableWidth + gapX) / (static_cast<int>(brickWidth) + gapX);
            if (cols < 1) cols = 1;

            int totalBricksWidth = cols * static_cast<int>(brickWidth) + (cols - 1) * gapX;
            float startX = wallThickness + (usableWidth - totalBricksWidth) / 2.0f;
            float startY = 80.0f;

            Color palette[] = {
                { 255, 100, 100, 255 },
                { 255, 160,  64, 255 },
                { 255, 220,  80, 255 },
                { 120, 220, 100, 255 },
                {  80, 200, 255, 255 },
                { 140, 100, 255, 255 },
                { 255, 120, 200, 255 }
            };
            int paletteCount = sizeof(palette) / sizeof(palette[0]);

            for (int r = 0; r < rowsCount; ++r) {
                for (int c = 0; c < cols; ++c) {
                    float x = startX + c * (brickWidth + gapX);
                    float y = startY + r * (brickHeight + gapY);
                    Color rowColor = palette[r % paletteCount];
                    Brick* brick = new Brick(x, y, brickWidth, brickHeight, rowColor);
                    bricks.push_back(brick);
                    objects.push_back(brick);
                }
            }
            };

        auto CreateGameObjects = [&]() {
            ClearObjects();
            config = GetDifficultyConfig(selectedDifficulty);
            rowsCount = config.rows;
            basePaddleWidth = config.paddleWidth;
            SpawnBall({ (float)screenWidth / 2, (float)screenHeight / 2 }, config.ballSpeed, 10, false);

            if (netMode == NetMode::Offline) {
                hostPaddle = new Paddle(350, 550, basePaddleWidth, 20, BLUE);
                hostPaddle->SetBounds(5.0f, (float)screenWidth - 5.0f);
                hostPaddle->SetControlEnabled(true);
                objects.push_back(hostPaddle);
                localPaddle = hostPaddle;
            }
            else {
                float paddleWidthNet = basePaddleWidth * 0.9f;
                hostPaddle = new Paddle(120, 550, paddleWidthNet, 20, { 70, 210, 255, 255 });
                clientPaddle = new Paddle(560, 550, paddleWidthNet, 20, { 255, 100, 190, 255 });

                hostPaddle->SetBounds(5.0f, screenWidth * 0.5f - 8.0f);
                clientPaddle->SetBounds(screenWidth * 0.5f + 8.0f, (float)screenWidth - 5.0f);

                hostPaddle->SetControlEnabled(netMode == NetMode::Host);
                clientPaddle->SetControlEnabled(netMode == NetMode::Client);

                if (netMode == NetMode::Host) localPaddle = hostPaddle;
                else localPaddle = clientPaddle;

                objects.push_back(hostPaddle);
                objects.push_back(clientPaddle);
            }

            CreateBricks();
            score = 0;
            lives = config.lives;
            scoreMultiplier = 1;
            widePaddleActive = false;
            frenzyActive = false;
            widePaddleEndTime = 0.0f;
            frenzyEndTime = 0.0f;
            };

        auto ResetBall = [&]() {
            for (auto it = balls.begin(); it != balls.end(); ++it) {
                RemoveObject(*it);
                delete* it;
            }
            balls.clear();

            if (netMode == NetMode::Offline && hostPaddle) {
                Rectangle paddleRect = hostPaddle->GetRect();
                SpawnBall({ paddleRect.x + paddleRect.width / 2, paddleRect.y - 20 }, config.ballSpeed, 10, false);
            }
            else {
                SpawnBall({ (float)screenWidth / 2, 530 }, config.ballSpeed, 10, false);
            }
            };

        auto ShutdownNetwork = [&]() {
            if (net.peer) { enet_peer_disconnect_now(net.peer, 0); net.peer = nullptr; }
            if (net.host) { enet_host_destroy(net.host); net.host = nullptr; }
            net.connected = false;
            snprintf(net.statusText, sizeof(net.statusText), "Network: disconnected");
            };

        auto StartAsHost = [&](int port) {
            ShutdownNetwork();
            if (!enetReady) {
                snprintf(net.statusText, sizeof(net.statusText), "Network unavailable: ENet init failed");
                return false;
            }
            ENetAddress address = { 0 };
            address.host = ENET_HOST_ANY;
            address.port = (enet_uint16)port;
            net.host = enet_host_create(&address, 1, 2, 0, 0);
            if (!net.host) {
                snprintf(net.statusText, sizeof(net.statusText), "Host init failed on port %d", port);
                return false;
            }
            net.connected = false;
            snprintf(net.statusText, sizeof(net.statusText), "Hosting on port %d...", port);
            return true;
            };

        auto StartAsClient = [&](const char* hostIp, int hostPort) {
            ShutdownNetwork();
            if (!enetReady) {
                snprintf(net.statusText, sizeof(net.statusText), "Network unavailable: ENet init failed");
                return false;
            }
            net.host = enet_host_create(nullptr, 1, 2, 0, 0);
            if (!net.host) {
                snprintf(net.statusText, sizeof(net.statusText), "Client init failed");
                return false;
            }

            ENetAddress address = { 0 };
            if (enet_address_set_host(&address, hostIp) != 0) {
                ShutdownNetwork();
                snprintf(net.statusText, sizeof(net.statusText), "Invalid server ip: %s", hostIp);
                return false;
            }
            address.port = (enet_uint16)hostPort;
            net.peer = enet_host_connect(net.host, &address, 2, 0);
            if (!net.peer) {
                ShutdownNetwork();
                snprintf(net.statusText, sizeof(net.statusText), "Connect create failed: %s:%d", hostIp, hostPort);
                return false;
            }
            net.connected = false;
            snprintf(net.statusText, sizeof(net.statusText), "Connecting to %s:%d", hostIp, hostPort);
            return true;
            };

        char hostPortText[16] = "7777";
        char clientIpText[64] = "127.0.0.1";
        char clientPortText[16] = "7777";
        enum class InputField { None, HostPort, ClientIp, ClientPort };
        InputField activeInput = InputField::None;

        auto PushTextChar = [&](char* dst, int cap, int* len, int codepoint, bool onlyDigits, bool allowDot) {
            if (codepoint < 32 || codepoint > 126) return;
            char c = (char)codepoint;
            if (onlyDigits && (c < '0' || c > '9')) return;
            if (!onlyDigits && allowDot && c != '.' && (c < '0' || c > '9')) return;
            if (*len < cap - 1) {
                dst[*len] = c;
                (*len)++;
                dst[*len] = '\0';
            }
            };

        auto ReconnectOnline = [&]() {
            if (netMode == NetMode::Host) return StartAsHost(atoi(hostPortText));
            if (netMode == NetMode::Client) return StartAsClient(clientIpText, atoi(clientPortText));
            return true;
            };

        auto SendHostStart = [&]() {
            if (net.peer && net.connected) {
                PacketHostStart packetData = { (uint8_t)PacketType::HostStart, (uint8_t)selectedDifficulty, net.sessionSeed };
                ENetPacket* packet = enet_packet_create(&packetData, sizeof(packetData), ENET_PACKET_FLAG_RELIABLE);
                enet_peer_send(net.peer, 0, packet);
                enet_host_flush(net.host);
            }
            };

        auto SendClientInput = [&](float centerX, bool launchPressed) {
            if (net.peer && net.connected) {
                PacketClientInput inputData = { (uint8_t)PacketType::ClientInput, centerX, (uint8_t)launchPressed };
                ENetPacket* packet = enet_packet_create(&inputData, sizeof(inputData), 0);
                enet_peer_send(net.peer, 0, packet);
            }
            };

        auto SendSnapshot = [&]() {
            if (netMode != NetMode::Host || !net.peer || !net.connected) return;

            PacketSnapshot ss = { 0 };
            ss.type = (uint8_t)PacketType::Snapshot;
            ss.gameState = (state == State::Victory) ? 1 : ((state == State::GameOver) ? 2 : 0);
            ss.score = score;
            ss.lives = lives;
            ss.widePaddleActive = widePaddleActive ? 1 : 0;
            ss.frenzyActive = frenzyActive ? 1 : 0;
            ss.hostPaddleCenterX = hostPaddle ? hostPaddle->GetCenterX() : 200.0f;
            ss.clientPaddleCenterX = clientPaddle ? clientPaddle->GetCenterX() : 600.0f;
            ss.hostPaddleWidth = hostPaddle ? hostPaddle->GetWidth() : basePaddleWidth;
            ss.clientPaddleWidth = clientPaddle ? clientPaddle->GetWidth() : basePaddleWidth;

            int bCount = std::min((int)balls.size(), 8);
            ss.ballCount = (uint8_t)bCount;
            for (int i = 0; i < bCount; ++i) {
                Vector2 p = balls[i]->GetPosition();
                Vector2 v = balls[i]->GetVelocity();
                ss.balls[i] = { p.x, p.y, v.x, v.y, (uint8_t)balls[i]->IsLaunched() };
            }

            int pCount = std::min((int)powerUps.size(), 16);
            ss.powerUpCount = (uint8_t)pCount;
            for (int i = 0; i < pCount; ++i) {
                Vector2 p = powerUps[i]->GetPosition();
                ss.powerUps[i] = { p.x, p.y, (uint8_t)powerUps[i]->GetType() };
            }

            int brickCount = std::min((int)bricks.size(), 200);
            ss.brickCount = (uint8_t)brickCount;
            for (int i = 0; i < brickCount; ++i) {
                ss.brickActive[i] = bricks[i]->IsActive() ? 1 : 0;
            }

            ENetPacket* packet = enet_packet_create(&ss, sizeof(ss), 0);
            enet_peer_send(net.peer, 0, packet);
            };

        auto ApplySnapshot = [&](const PacketSnapshot& ss) {
            score = ss.score;
            lives = ss.lives;
            widePaddleActive = ss.widePaddleActive != 0;
            frenzyActive = ss.frenzyActive != 0;

            if (hostPaddle) {
                hostPaddle->SetWidth(ss.hostPaddleWidth);
                hostPaddle->SetCenterX(ss.hostPaddleCenterX);
            }
            if (clientPaddle) {
                clientPaddle->SetWidth(ss.clientPaddleWidth);
                clientPaddle->SetCenterX(ss.clientPaddleCenterX);
            }

            int targetBallCount = ss.ballCount;
            while ((int)balls.size() > targetBallCount) {
                Ball* b = balls.back();
                RemoveObject(b);
                delete b;
                balls.pop_back();
            }
            while ((int)balls.size() < targetBallCount) {
                SpawnBall({ 400, 300 }, config.ballSpeed, 10, false);
            }

            for (int i = 0; i < targetBallCount; ++i) {
                balls[i]->SetPosition({ ss.balls[i].x, ss.balls[i].y });
                balls[i]->SetVelocity({ ss.balls[i].vx, ss.balls[i].vy });
                if (ss.balls[i].launched) balls[i]->Launch();
                else balls[i]->ResetLaunchState();
                if (frenzyActive) balls[i]->SetSpeedFactor(2.0f);
                else balls[i]->SetSpeedFactor(1.0f);
            }

            int targetPowerCount = ss.powerUpCount;
            while ((int)powerUps.size() > targetPowerCount) {
                PowerUp* p = powerUps.back();
                RemoveObject(p);
                delete p;
                powerUps.pop_back();
            }
            while ((int)powerUps.size() < targetPowerCount) {
                PowerUp* p = new PowerUp({ 0, 0 }, PowerUpType::SplitBalls);
                powerUps.push_back(p);
                objects.push_back(p);
            }

            for (int i = 0; i < targetPowerCount; ++i) {
                powerUps[i]->SetPosition({ ss.powerUps[i].x, ss.powerUps[i].y });
                if (powerUps[i]->GetType() != (PowerUpType)ss.powerUps[i].type) {
                    RemoveObject(powerUps[i]);
                    delete powerUps[i];
                    PowerUp* p = new PowerUp({ ss.powerUps[i].x, ss.powerUps[i].y }, (PowerUpType)ss.powerUps[i].type);
                    powerUps[i] = p;
                    objects.push_back(p);
                }
            }

            int bc = std::min((int)ss.brickCount, (int)bricks.size());
            for (int i = 0; i < bc; ++i) {
                bricks[i]->SetActive(ss.brickActive[i] != 0);
            }

            state = (ss.gameState == 1) ? State::Victory : ((ss.gameState == 2) ? State::GameOver : State::Playing);
            };

        auto ProcessNetworkEvents = [&]() {
            if (!net.host) return;

            ENetEvent ev;
            while (enet_host_service(net.host, &ev, 0) > 0) {
                if (ev.type == ENET_EVENT_TYPE_CONNECT) {
                    net.peer = ev.peer;
                    net.connected = true;
                    net.autoReconnect = false;
                    snprintf(net.statusText, sizeof(net.statusText), "Network: connected");
                }
                else if (ev.type == ENET_EVENT_TYPE_DISCONNECT) {
                    net.connected = false;
                    net.peer = nullptr;
                    net.remoteLaunchPressed = false;
                    if (netMode == NetMode::Client) {
                        net.autoReconnect = true;
                        net.nextReconnectTime = (float)GetTime() + 1.0f;
                        snprintf(net.statusText, sizeof(net.statusText), "Disconnected, retrying...");
                    }
                    else {
                        snprintf(net.statusText, sizeof(net.statusText), "Client disconnected");
                    }
                    state = State::Start;
                }
                else if (ev.type == ENET_EVENT_TYPE_RECEIVE) {
                    if (ev.packet->dataLength >= 1) {
                        uint8_t type = ev.packet->data[0];

                        if (netMode == NetMode::Host && type == (uint8_t)PacketType::ClientInput && ev.packet->dataLength == sizeof(PacketClientInput)) {
                            PacketClientInput inData;
                            memcpy(&inData, ev.packet->data, sizeof(inData));
                            net.remoteCenterX = inData.centerX;
                            net.remoteLaunchPressed = inData.launchPressed != 0;
                        }
                        else if (netMode == NetMode::Client && type == (uint8_t)PacketType::HostStart && ev.packet->dataLength == sizeof(PacketHostStart)) {
                            PacketHostStart startPacket;
                            memcpy(&startPacket, ev.packet->data, sizeof(startPacket));
                            selectedDifficulty = (Difficulty)startPacket.difficulty;
                            net.sessionSeed = startPacket.seed;
                            srand(net.sessionSeed);
                            CreateGameObjects();
                            state = State::Playing;
                        }
                        else if (netMode == NetMode::Client && type == (uint8_t)PacketType::Snapshot) {
                            if (ev.packet->dataLength >= sizeof(PacketSnapshot) - sizeof(((PacketSnapshot*)0)->brickActive) + sizeof(uint8_t) * 200) {
                                PacketSnapshot ss;
                                memcpy(&ss, ev.packet->data, sizeof(ss));
                                ApplySnapshot(ss);
                            }
                            else {
                                PacketSnapshot ss = { 0 };
                                size_t copySize = std::min(ev.packet->dataLength, sizeof(ss));
                                memcpy(&ss, ev.packet->data, copySize);
                                ss.ballCount = std::min(ss.ballCount, (uint8_t)8);
                                ss.powerUpCount = std::min(ss.powerUpCount, (uint8_t)16);
                                ss.brickCount = std::min(ss.brickCount, (uint8_t)200);
                                ApplySnapshot(ss);
                            }
                        }
                    }
                    enet_packet_destroy(ev.packet);
                }
            }
            };

        ClearObjects();

        // UI rectangles
        Rectangle startButton = { (float)(screenWidth / 2 - 100), (float)(screenHeight / 2 - 30), 200.0f, 60.0f };
        Rectangle offlineButton = { (float)(screenWidth / 2 - 220), (float)(screenHeight / 2 - 95), 140.0f, 44.0f };
        Rectangle hostButton = { (float)(screenWidth / 2 - 70), (float)(screenHeight / 2 - 95), 140.0f, 44.0f };
        Rectangle clientButton = { (float)(screenWidth / 2 + 80), (float)(screenHeight / 2 - 95), 140.0f, 44.0f };
        Rectangle reconnectButton = { (float)(screenWidth / 2 - 110), (float)(screenHeight / 2 + 156), 220.0f, 38.0f };
        Rectangle easyButton = { (float)(screenWidth / 2 - 220), (float)(screenHeight / 2 + 50), 120.0f, 50.0f };
        Rectangle normalButton = { (float)(screenWidth / 2 - 60), (float)(screenHeight / 2 + 50), 120.0f, 50.0f };
        Rectangle hardButton = { (float)(screenWidth / 2 + 100), (float)(screenHeight / 2 + 50), 120.0f, 50.0f };
        Rectangle menuButton = { (float)(screenWidth / 2 - 100), (float)(screenHeight / 2 - 90), 200.0f, 50.0f };
        Rectangle restartButton = { (float)(screenWidth / 2 - 100), (float)(screenHeight / 2 - 30), 200.0f, 60.0f };
        Rectangle quitButton = { (float)(screenWidth / 2 - 100), (float)(screenHeight / 2 + 40), 200.0f, 50.0f };

        const Color neonCyan = { 40, 240, 255, 255 };
        const Color neonBlue = { 60, 140, 255, 255 };
        const Color neonPink = { 255, 70, 180, 255 };
        const Color panelDark = { 10, 18, 34, 220 };
        const Color panelEdge = { 55, 170, 255, 220 };

        auto DrawSciFiBackground = [&](float timeNow) {
            DrawRectangleGradientV(0, 0, screenWidth, screenHeight, { 5, 8, 22, 255 }, { 2, 2, 10, 255 });
            float xPulse = fmodf(timeNow * 55.0f, 42.0f);
            float yPulse = fmodf(timeNow * 35.0f, 32.0f);
            for (int x = -42; x < screenWidth + 42; x += 42) {
                Color c = (x / 42) % 4 == 0 ? Fade(neonBlue, 0.25f) : Fade(neonCyan, 0.12f);
                DrawLine(x + (int)xPulse, 0, x + (int)xPulse, screenHeight, c);
            }
            for (int y = -32; y < screenHeight + 32; y += 32) {
                Color c = (y / 32) % 3 == 0 ? Fade(neonBlue, 0.18f) : Fade(neonCyan, 0.08f);
                DrawLine(0, y + (int)yPulse, screenWidth, y + (int)yPulse, c);
            }
            };

        auto DrawPanel = [&](Rectangle rect) {
            DrawRectangleRounded(rect, 0.15f, 8, panelDark);
            DrawRectangleRoundedLines(rect, 0.15f, 8, panelEdge);
            Rectangle inner = { rect.x + 6, rect.y + 6, rect.width - 12, rect.height - 12 };
            DrawRectangleRoundedLines(inner, 0.15f, 8, Fade(neonCyan, 0.45f));
            };

        auto DrawNeonButton = [&](Rectangle rect, const char* text, bool hover, bool selected, Color accent) {
            Color edge = selected ? accent : (hover ? Fade(accent, 0.95f) : Fade(accent, 0.65f));
            Color fill = selected ? Fade(accent, 0.25f) : Fade(accent, hover ? 0.18f : 0.1f);
            Rectangle glow = { rect.x - 3, rect.y - 3, rect.width + 6, rect.height + 6 };
            DrawRectangleRounded(glow, 0.20f, 6, Fade(edge, hover || selected ? 0.18f : 0.08f));
            DrawRectangleRounded(rect, 0.20f, 6, fill);
            DrawRectangleRoundedLines(rect, 0.20f, 6, edge);
            int fontSize = (int)(rect.height * 0.42f);
            int labelWidth = MeasureText(text, fontSize);
            DrawText(text, (int)(rect.x + rect.width / 2 - labelWidth / 2), (int)(rect.y + rect.height / 2 - fontSize / 2), fontSize, RAYWHITE);
            };

        auto DrawHudCard = [&](Rectangle rect, const char* text, Color accent) {
            DrawRectangleRounded(rect, 0.2f, 6, Fade(panelDark, 0.9f));
            DrawRectangleRoundedLines(rect, 0.2f, 6, Fade(accent, 0.85f));
            DrawText(text, (int)rect.x + 12, (int)rect.y + 8, 20, RAYWHITE);
            };

        double collisionAccumMs = 0.0;
        int collisionSamples = 0;
        double lastCollisionReportTime = GetTime();

        while (!WindowShouldClose()) {
            Vector2 mp = GetMousePosition();
            float uiTime = (float)GetTime();

            ProcessNetworkEvents();
            ProcessMainThreadTasks();

            if (netMode == NetMode::Client && state == State::Start && !net.connected && net.autoReconnect && (float)GetTime() >= net.nextReconnectTime) {
                ReconnectOnline();
                net.nextReconnectTime = (float)GetTime() + 2.0f;
            }

            if (state == State::Start) {
                BeginDrawing();
                DrawSciFiBackground(uiTime);

                Rectangle menuPanel = { 120, 80, 560, 440 };
                DrawPanel(menuPanel);

                const char* title = "Ball & Brick & Paddle";
                int titleSize = 46;
                int titleWidth = MeasureText(title, titleSize);
                DrawText(title, screenWidth / 2 - titleWidth / 2 + 2, 112, titleSize, Fade(neonPink, 0.45f));
                DrawText(title, screenWidth / 2 - titleWidth / 2, 110, titleSize, RAYWHITE);

                bool hoverModeOffline = CheckCollisionPointRec(mp, offlineButton);
                bool hoverModeHost = CheckCollisionPointRec(mp, hostButton);
                bool hoverModeClient = CheckCollisionPointRec(mp, clientButton);
                DrawNeonButton(offlineButton, "OFFLINE", hoverModeOffline, netMode == NetMode::Offline, neonBlue);
                DrawNeonButton(hostButton, "HOST", hoverModeHost, netMode == NetMode::Host, RED);
                DrawNeonButton(clientButton, "CLIENT", hoverModeClient, netMode == NetMode::Client, neonBlue);

                if (netMode == NetMode::Host) {
                    DrawText("Port", 220, 164, 18, Fade(neonCyan, 0.9f));
                    Rectangle hostPortInput = { 220, 184, 130, 34 };
                    DrawRectangleRounded(hostPortInput, 0.2f, 6, Fade(panelDark, 0.95f));
                    DrawRectangleRoundedLines(hostPortInput, 0.2f, 6, activeInput == InputField::HostPort ? neonCyan : Fade(neonBlue, 0.75f));
                    DrawText(hostPortText, 230, 192, 20, RAYWHITE);
                }
                else if (netMode == NetMode::Client) {
                    DrawText("Server IP", 220, 164, 18, Fade(neonCyan, 0.9f));
                    DrawText("Port", 500, 164, 18, Fade(neonCyan, 0.9f));
                    Rectangle clientIpInput = { 220, 184, 260, 34 };
                    Rectangle clientPortInput = { 500, 184, 90, 34 };
                    DrawRectangleRounded(clientIpInput, 0.2f, 6, Fade(panelDark, 0.95f));
                    DrawRectangleRoundedLines(clientIpInput, 0.2f, 6, activeInput == InputField::ClientIp ? neonCyan : Fade(neonBlue, 0.75f));
                    DrawText(clientIpText, 230, 192, 20, RAYWHITE);
                    DrawRectangleRounded(clientPortInput, 0.2f, 6, Fade(panelDark, 0.95f));
                    DrawRectangleRoundedLines(clientPortInput, 0.2f, 6, activeInput == InputField::ClientPort ? neonCyan : Fade(neonBlue, 0.75f));
                    DrawText(clientPortText, 510, 192, 20, RAYWHITE);
                }

                bool hover = CheckCollisionPointRec(mp, startButton);
                const char* startLabel = (netMode == NetMode::Client) ? "WAIT HOST" : "START";
                DrawNeonButton(startButton, startLabel, hover, false, neonCyan);

                if (netMode != NetMode::Offline && !net.connected) {
                    bool hoverReconnect = CheckCollisionPointRec(mp, reconnectButton);
                    DrawNeonButton(reconnectButton, "RECONNECT", hoverReconnect, false, neonPink);
                }

                const char* difficultyTitle = "SELECT DIFFICULTY";
                int difficultyTitleSize = 22;
                int difficultyTitleWidth = MeasureText(difficultyTitle, difficultyTitleSize);
                DrawText(difficultyTitle, screenWidth / 2 - difficultyTitleWidth / 2, (int)easyButton.y - 35, difficultyTitleSize, Fade(neonCyan, 0.9f));

                bool hoverEasy = CheckCollisionPointRec(mp, easyButton);
                bool hoverNormal = CheckCollisionPointRec(mp, normalButton);
                bool hoverHard = CheckCollisionPointRec(mp, hardButton);

                DrawNeonButton(easyButton, "EASY", hoverEasy, selectedDifficulty == Difficulty::Easy, Color{ 80, 255, 170, 255 });
                DrawNeonButton(normalButton, "NORMAL", hoverNormal, selectedDifficulty == Difficulty::Normal, neonCyan);
                DrawNeonButton(hardButton, "HARD", hoverHard, selectedDifficulty == Difficulty::Hard, neonPink);

                if (netMode == NetMode::Client) {
                    DrawText("Difficulty from host", screenWidth / 2 - 86, (int)hardButton.y + 104, 16, Fade(RAYWHITE, 0.8f));
                }

                const char* currentLabel = GetDifficultyLabel(selectedDifficulty);
                char selectedText[64];
                snprintf(selectedText, sizeof(selectedText), "Current: %s", currentLabel);
                int selectedTextSize = 18;
                int selectedTextWidth = MeasureText(selectedText, selectedTextSize);
                DrawText(selectedText, screenWidth / 2 - selectedTextWidth / 2, (int)hardButton.y + 70, selectedTextSize, Fade(neonCyan, 0.95f));

                if (netMode != NetMode::Offline) {
                    DrawText(net.statusText, 160, 160, 18, net.connected ? Fade(neonCyan, 0.9f) : Fade(neonPink, 0.9f));
                }

                EndDrawing();

                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    if (hoverModeOffline) { netMode = NetMode::Offline; ShutdownNetwork(); activeInput = InputField::None; snprintf(net.statusText, sizeof(net.statusText), "Offline mode"); }
                    if (hoverModeHost) { netMode = NetMode::Host; ReconnectOnline(); }
                    if (hoverModeClient) { netMode = NetMode::Client; net.autoReconnect = true; net.nextReconnectTime = (float)GetTime() + 0.2f; ReconnectOnline(); }

                    if (netMode == NetMode::Host && CheckCollisionPointRec(mp, { 220, 184, 130, 34 })) activeInput = InputField::HostPort;
                    else if (netMode == NetMode::Client && CheckCollisionPointRec(mp, { 220, 184, 260, 34 })) activeInput = InputField::ClientIp;
                    else if (netMode == NetMode::Client && CheckCollisionPointRec(mp, { 500, 184, 90, 34 })) activeInput = InputField::ClientPort;
                    else activeInput = InputField::None;

                    if (hoverEasy) selectedDifficulty = Difficulty::Easy;
                    if (hoverNormal) selectedDifficulty = Difficulty::Normal;
                    if (hoverHard) selectedDifficulty = Difficulty::Hard;

                    if (CheckCollisionPointRec(mp, reconnectButton) && netMode != NetMode::Offline && !net.connected) ReconnectOnline();

                    if (hover) {
                        if (netMode == NetMode::Client) {
                            // wait for host
                        }
                        else {
                            net.sessionSeed = (uint32_t)rand();
                            srand(net.sessionSeed);
                            CreateGameObjects();
                            if (netMode == NetMode::Host) SendHostStart();
                            state = State::Playing;
                        }
                    }
                }

                int key = GetKeyPressed();
                if (activeInput != InputField::None) {
                    int len = 0;
                    char* targetStr = nullptr;
                    int cap = 0;
                    bool digitsOnly = false;
                    bool allowDot = false;

                    switch (activeInput) {
                    case InputField::HostPort: targetStr = hostPortText; cap = sizeof(hostPortText) - 1; digitsOnly = true; break;
                    case InputField::ClientIp: targetStr = clientIpText; cap = sizeof(clientIpText) - 1; allowDot = true; break;
                    case InputField::ClientPort: targetStr = clientPortText; cap = sizeof(clientPortText) - 1; digitsOnly = true; break;
                    default: break;
                    }

                    if (targetStr && key >= 32 && key <= 126) {
                        len = strlen(targetStr);
                        if (digitsOnly && (key < '0' || key > '9')) continue;
                        if (!digitsOnly && allowDot && key != '.' && (key < '0' || key > '9')) continue;
                        if (len < cap - 1) {
                            targetStr[len] = (char)key;
                            targetStr[len + 1] = '\0';
                        }
                    }
                    else if (key == KEY_BACKSPACE && targetStr && len > 0) {
                        targetStr[--len] = '\0';
                    }
                }

                continue;
            }

            if (IsKeyPressed(KEY_ESCAPE)) {
                state = State::Settings;
                continue;
            }

            bool authoritativeSim = (netMode != NetMode::Client);
            bool launchPressedLocal = IsKeyPressed(KEY_SPACE);

            double tCollStart = GetTime();

            if (authoritativeSim) {
                if (clientPaddle && netMode == NetMode::Host) {
                    clientPaddle->SetCenterX(net.remoteCenterX);
                }

                for (GameObject* object : objects) {
                    object->Update();
                }

                bool launchPressed = launchPressedLocal || (netMode == NetMode::Host && net.remoteLaunchPressed);
                net.remoteLaunchPressed = false;
                if (launchPressed) {
                    for (Ball* ball : balls) {
                        if (!ball->IsLaunched()) ball->Launch();
                    }
                }

                if (!balls.empty()) {
                    Ball* anchorBall = balls[0];
                    if (!anchorBall->IsLaunched()) {
                        if (netMode == NetMode::Offline && hostPaddle) {
                            Rectangle paddleRect = hostPaddle->GetRect();
                            anchorBall->SetPosition({ paddleRect.x + paddleRect.width / 2, paddleRect.y - anchorBall->GetRadius() - 1.0f });
                        }
                        else {
                            anchorBall->SetPosition({ (float)screenWidth / 2, 530.0f });
                        }
                    }
                }

                // Collision: Paddle bounce
                if (authoritativeSim && hostPaddle) {
                    Rectangle paddleHostRect = hostPaddle->GetRect();
                    Rectangle paddleClientRect = clientPaddle ? clientPaddle->GetRect() : Rectangle{ 0,0,0,0 };

                    for (Ball* ball : balls) {
                        if (!ball->IsLaunched()) continue;
                        bool bounced = ball->BounceRect(paddleHostRect);
                        if (!bounced && clientPaddle) ball->BounceRect(paddleClientRect);
                    }

                    // Collision: Ball hitting bricks
                    for (Ball* ball : balls) {
                        if (!ball->IsLaunched()) continue;
                        bool hitBrick = false;
                        for (Brick* brick : bricks) {
                            if (!brick->IsActive()) continue;
                            if (ball->BounceRect(brick->GetRect())) {
                                brick->SetActive(false);
                                int brickType = brick->IsGolden() ? 2 : 1;
                                score += scoreCalculator.CalculateScore(brickType, 0) * scoreMultiplier;

                                if ((rand() % 5) == 0) {
                                    PowerUpType type = (PowerUpType)(rand() % 3);
                                    Vector2 pos = brick->GetPosition();
                                    PowerUp* pu = new PowerUp(pos, type);
                                    powerUps.push_back(pu);
                                    objects.push_back(pu);
                                }
                                hitBrick = true;
                                break;
                            }
                        }
                        if (hitBrick) continue;
                    }

                    // Power-up pickup
                    for (size_t i = 0; i < powerUps.size();) {
                        PowerUp* pu = powerUps[i];
                        bool removePowerUp = false;

                        bool pickedByHost = CheckCollisionRecs(pu->GetRect(), paddleHostRect);
                        bool pickedByClient = clientPaddle && CheckCollisionRecs(pu->GetRect(), paddleClientRect);
                        if (pickedByHost || pickedByClient) {
                            PowerUpType type = pu->GetType();
                            if (type == PowerUpType::SplitBalls) {
                                if (!balls.empty()) {
                                    Ball* source = balls[0];
                                    Vector2 sourcePos = source->GetPosition();
                                    Vector2 sourceVel = source->GetVelocity();
                                    Vector2 v1 = { sourceVel.x * 0.6f - sourceVel.y * 0.8f, sourceVel.x * 0.8f + sourceVel.y * 0.6f };
                                    Vector2 v2 = { sourceVel.x * 0.6f + sourceVel.y * 0.8f, -sourceVel.x * 0.8f + sourceVel.y * 0.6f };
                                    SpawnBall(sourcePos, v1, source->GetScoreValue(), true);
                                    SpawnBall(sourcePos, v2, source->GetScoreValue(), true);
                                }
                            }
                            else if (type == PowerUpType::WidePaddle) {
                                Paddle* targetPaddle = pickedByHost ? hostPaddle : clientPaddle;
                                if (targetPaddle) {
                                    targetPaddle->SetWidth(targetPaddle->GetWidth() * 1.5f);
                                    widePaddleActive = true;
                                    widePaddleEndTime = GetTime() + 10.0;
                                }
                            }
                            else if (type == PowerUpType::Frenzy) {
                                frenzyActive = true;
                                frenzyEndTime = GetTime() + 15.0;
                                for (Ball* ball : balls) ball->SetSpeedFactor(2.0f);
                            }
                            removePowerUp = true;
                        }

                        if (pu->GetPosition().y > screenHeight) removePowerUp = true;

                        if (removePowerUp) {
                            RemoveObject(pu);
                            delete pu;
                            powerUps.erase(powerUps.begin() + i);
                        }
                        else {
                            ++i;
                        }
                    }

                    // Ball lost
                    for (size_t i = 0; i < balls.size();) {
                        if (!balls[i]->IsActive()) {
                            RemoveObject(balls[i]);
                            delete balls[i];
                            balls.erase(balls.begin() + i);
                        }
                        else {
                            ++i;
                        }
                    }

                    // Win/lose
                    bool allBricksBroken = true;
                    for (Brick* brick : bricks) {
                        if (brick->IsActive()) { allBricksBroken = false; break; }
                    }
                    if (allBricksBroken) state = State::Victory;

                    if (balls.empty()) {
                        lives--;
                        if (lives <= 0) state = State::GameOver;
                        else ResetBall();
                    }

                    // Power-up duration
                    double currentTime = GetTime();
                    if (widePaddleActive && currentTime > widePaddleEndTime) {
                        widePaddleActive = false;
                        if (hostPaddle) hostPaddle->SetWidth(basePaddleWidth);
                        if (clientPaddle) clientPaddle->SetWidth(basePaddleWidth);
                    }
                    if (frenzyActive && currentTime > frenzyEndTime) {
                        frenzyActive = false;
                        for (Ball* ball : balls) ball->SetSpeedFactor(1.0f);
                    }
                }
            }
            else {
                if (net.connected && localPaddle) {
                    SendClientInput(localPaddle->GetCenterX(), launchPressedLocal);
                }
            }

            double tCollEnd = GetTime();
            collisionAccumMs += (tCollEnd - tCollStart) * 1000.0;
            collisionSamples++;
            if (tCollEnd - lastCollisionReportTime > 2.0) {
                if (collisionSamples > 0) {
                    TraceLog(LOG_INFO, "Avg collision time: %.2f ms over %d samples", collisionAccumMs / collisionSamples, collisionSamples);
                }
                collisionAccumMs = 0.0;
                collisionSamples = 0;
                lastCollisionReportTime = tCollEnd;
            }

            if (netMode == NetMode::Host && net.connected) SendSnapshot();

            BeginDrawing();
            DrawSciFiBackground(uiTime);

            for (GameObject* obj : objects) {
                if (obj->IsActive()) obj->Draw();
            }

            // HUD
            char hudText[128];
            snprintf(hudText, sizeof(hudText), "Score: %d", score);
            DrawHudCard({ 10, 10, 150, 40 }, hudText, neonCyan);

            snprintf(hudText, sizeof(hudText), "Lives: %d", lives);
            DrawHudCard({ 10, 60, 150, 40 }, hudText, neonPink);

            if (widePaddleActive) {
                float remaining = std::max(0.0f, widePaddleEndTime - GetTime());
                snprintf(hudText, sizeof(hudText), "Wide Paddle: %.1fs", remaining);
                DrawHudCard({ 10, 110, 180, 40 }, hudText, Color{ 255, 165, 0, 255 });
            }
            if (frenzyActive) {
                float remaining = std::max(0.0f, frenzyEndTime - GetTime());
                snprintf(hudText, sizeof(hudText), "Frenzy: %.1fs", remaining);
                DrawHudCard({ 10, 160, 180, 40 }, hudText, GREEN);
            }

            if (netMode != NetMode::Offline) {
                const char* modeText = (netMode == NetMode::Host) ? "HOST" : "CLIENT";
                DrawHudCard({ screenWidth - 160, 10, 150, 40 }, modeText, net.connected ? neonCyan : RED);
                if (net.connected) {
                    snprintf(hudText, sizeof(hudText), "Ping: %.1fms", net.host ? (float)(enet_host_get_average_round_trip_time(net.host) * 1000) : 0.0f);
                    DrawHudCard({ screenWidth - 160, 60, 150, 40 }, hudText, neonBlue);
                }
            }

            EndDrawing();
        }

        ShutdownNetwork();
        enet_deinitialize();
        CloseWindow();
        return 0;
    }
};

#endif // GAME_APP_H
