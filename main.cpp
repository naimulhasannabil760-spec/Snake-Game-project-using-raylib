#include <iostream>
#include <raylib.h>
#include <deque>
#include <raymath.h>

using namespace std;

static bool allowMove = false;
Color green = {173, 204, 96, 255};
Color darkGreen = {43, 51, 24, 255};

int cellSize = 30;
int cellCount = 25;
int offset = 75;

double lastUpdateTime = 0;
double gameInterval = 0.2;


enum GameState { MENU, PLAYING, GAME_OVER };
GameState gameState = MENU;

bool ElementInDeque(Vector2 element, deque<Vector2> deque)
{
    for (unsigned int i = 0; i < deque.size(); i++)
    {
        if (Vector2Equals(deque[i], element))
        {
            return true;
        }
    }
    return false;
}

bool EventTriggered(double interval)
{
    double currentTime = GetTime();
    if (currentTime - lastUpdateTime >= interval)
    {
        lastUpdateTime = currentTime;
        return true;
    }
    return false;
}

class Snake
{
public:
    deque<Vector2> body = {Vector2{6, 9}, Vector2{5, 9}, Vector2{4, 9}};
    Vector2 direction = {1, 0};
    bool addSegment = false;

    void Draw()
    {
        for (unsigned int i = 0; i < body.size(); i++)
        {
            float x = body[i].x;
            float y = body[i].y;
            Rectangle segment = Rectangle{offset + x * cellSize, offset + y * cellSize, (float)cellSize, (float)cellSize};
            DrawRectangleRounded(segment, 0.5, 6, darkGreen);
        }
    }

    void Update()
    {
        body.push_front(Vector2Add(body[0], direction));
        if (addSegment == true)
        {
            addSegment = false;
        }
        else
        {
            body.pop_back();
        }
    }

    void Reset()
    {
        body = {Vector2{6, 9}, Vector2{5, 9}, Vector2{4, 9}};
        direction = {1, 0};
    }
};

class Food
{
public:
    Vector2 position;
    Texture2D texture;

    Food(deque<Vector2> snakeBody)
    {
        Image image = LoadImage("Graphics/food.png");
        texture = LoadTextureFromImage(image);
        UnloadImage(image);
        position = GenerateRandomPos(snakeBody);
    }

    ~Food()
    {
        UnloadTexture(texture);
    }

    void Draw()
    {
        DrawTexture(texture, offset + position.x * cellSize, offset + position.y * cellSize, WHITE);
    }

    Vector2 GenerateRandomCell()
    {
        float x = GetRandomValue(0, cellCount - 1);
        float y = GetRandomValue(0, cellCount - 1);
        return Vector2{x, y};
    }

    Vector2 GenerateRandomPos(deque<Vector2> snakeBody)
    {
        Vector2 position = GenerateRandomCell();
        while (ElementInDeque(position, snakeBody))
        {
            position = GenerateRandomCell();
        }
        return position;
    }
};

class Game
{
public:
    Snake snake = Snake();
    Food food = Food(snake.body);
    bool running = true;
    int score = 0;
    Sound eatSound;
    Sound wallSound;

    Game()
    {
        InitAudioDevice();
        eatSound = LoadSound("Sounds/eat.mp3");
        wallSound = LoadSound("Sounds/wall.mp3");
    }

    ~Game()
    {
        UnloadSound(eatSound);
        UnloadSound(wallSound);
        CloseAudioDevice();
    }

    void Draw()
    {
        food.Draw();
        snake.Draw();
    }

    void Update()
    {
        if (running)
        {
            snake.Update();
            CheckCollisionWithFood();
            CheckCollisionWithEdges();
            CheckCollisionWithTail();
        }
    }

    void CheckCollisionWithFood()
    {
        if (Vector2Equals(snake.body[0], food.position))
        {
            food.position = food.GenerateRandomPos(snake.body);
            snake.addSegment = true;
            score++;
            PlaySound(eatSound);
        }
    }

    void CheckCollisionWithEdges()
    {
        if (snake.body[0].x == cellCount || snake.body[0].x == -1)
        {
            GameOver();
        }
        if (snake.body[0].y == cellCount || snake.body[0].y == -1)
        {
            GameOver();
        }
    }

    void GameOver()
    {
        snake.Reset();
        food.position = food.GenerateRandomPos(snake.body);
        running = false;
        score = 0;
        PlaySound(wallSound);
        gameState = GAME_OVER;
    }

    void CheckCollisionWithTail()
    {
        deque<Vector2> headlessBody = snake.body;
        headlessBody.pop_front();
        if (ElementInDeque(snake.body[0], headlessBody))
        {
            GameOver();
        }
    }
};


void DrawMenu()
{
    int sw = 2 * offset + cellSize * cellCount;
    int sh = 2 * offset + cellSize * cellCount;

    ClearBackground(green);

    
    const char* title = "Retro Snake";
    DrawText(title, sw / 2 - MeasureText(title, 50) / 2, sh / 4, 50, darkGreen);

    const char* sub = "Select Difficulty";
    DrawText(sub, sw / 2 - MeasureText(sub, 25) / 2, sh / 4 + 70, 25, darkGreen);

    
    Rectangle easyBtn = {(float)sw/2 - 100, (float)sh/2 - 70, 200, 50};
    DrawRectangleRounded(easyBtn, 0.4, 6, darkGreen);
    DrawText("EASY", sw/2 - MeasureText("EASY", 30)/2, sh/2 - 58, 30, green);

    
    Rectangle medBtn = {(float)sw/2 - 100, (float)sh/2, 200, 50};
    DrawRectangleRounded(medBtn, 0.4, 6, darkGreen);
    DrawText("MEDIUM", sw/2 - MeasureText("MEDIUM", 30)/2, sh/2 + 12, 30, green);

    
    Rectangle hardBtn = {(float)sw/2 - 100, (float)sh/2 + 70, 200, 50};
    DrawRectangleRounded(hardBtn, 0.4, 6, darkGreen);
    DrawText("HARD", sw/2 - MeasureText("HARD", 30)/2, sh/2 + 82, 30, green);

    
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
    {
        Vector2 mouse = GetMousePosition();

        if (CheckCollisionPointRec(mouse, easyBtn))
        {
            gameInterval = 0.2;
            gameState = PLAYING;
        }
        if (CheckCollisionPointRec(mouse, medBtn))
        {
            gameInterval = 0.13;
            gameState = PLAYING;
        }
        if (CheckCollisionPointRec(mouse, hardBtn))
        {
            gameInterval = 0.07; 
            gameState = PLAYING;
        }
    }
}


void DrawGameOver()
{
    int sw = 2 * offset + cellSize * cellCount;
    int sh = 2 * offset + cellSize * cellCount;

    DrawRectangle(0, 0, sw, sh, Fade(BLACK, 0.55f));
    DrawText("GAME OVER!", sw/2 - MeasureText("GAME OVER!", 60)/2, sh/2 - 80, 60, RED);

    const char* retry = "Press R to retry  |  M for Menu";
    DrawText(retry, sw/2 - MeasureText(retry, 20)/2, sh/2 + 10, 20, WHITE);

    if (IsKeyPressed(KEY_R))
    {
        gameState = PLAYING;
    }
    if (IsKeyPressed(KEY_M))
    {
        gameState = MENU;
    }
}


int main()
{
    cout << "Starting the game..." << endl;
    InitWindow(2 * offset + cellSize * cellCount, 2 * offset + cellSize * cellCount, "Retro Snake");
    SetTargetFPS(60);

    Game game = Game();

    while (WindowShouldClose() == false)
    {
        BeginDrawing();

        if (gameState == MENU)
        {
            DrawMenu();
        }
        else if (gameState == PLAYING)
        {
            if (EventTriggered(gameInterval))
            {
                allowMove = true;
                game.Update();
            }

            if (IsKeyPressed(KEY_UP) && game.snake.direction.y != 1 && allowMove)
            {
                game.snake.direction = {0, -1};
                game.running = true;
                allowMove = false;
            }
            if (IsKeyPressed(KEY_DOWN) && game.snake.direction.y != -1 && allowMove)
            {
                game.snake.direction = {0, 1};
                game.running = true;
                allowMove = false;
            }
            if (IsKeyPressed(KEY_LEFT) && game.snake.direction.x != 1 && allowMove)
            {
                game.snake.direction = {-1, 0};
                game.running = true;
                allowMove = false;
            }
            if (IsKeyPressed(KEY_RIGHT) && game.snake.direction.x != -1 && allowMove)
            {
                game.snake.direction = {1, 0};
                game.running = true;
                allowMove = false;
            }

            ClearBackground(green);
            DrawRectangleLinesEx(Rectangle{(float)offset - 5, (float)offset - 5, (float)cellSize * cellCount + 10, (float)cellSize * cellCount + 10}, 5, darkGreen);
            DrawText("Retro Snake", offset - 5, 20, 40, darkGreen);
            DrawText(TextFormat("Score: %i", game.score), offset - 5, offset + cellSize * cellCount + 10, 40, darkGreen);
            game.Draw();
        }
        else if (gameState == GAME_OVER)
        {
            
            ClearBackground(green);
            DrawRectangleLinesEx(Rectangle{(float)offset - 5, (float)offset - 5, (float)cellSize * cellCount + 10, (float)cellSize * cellCount + 10}, 5, darkGreen);
            DrawText("Retro Snake", offset - 5, 20, 40, darkGreen);
            game.Draw();
            DrawGameOver();

            
            if (IsKeyPressed(KEY_R))
            {
                game.snake.Reset();
                game.score = 0;
                game.running = true;
            }
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
