#include <raylib.h>
#include <vector>
#include <memory>

struct ColorStepper
{
    unsigned char rStep;
    unsigned char gStep;
    unsigned char bStep;
};

struct Bobber
{
    float baseX;
    float baseY;
    float maxXBob;
    float maxYBob;
};

class BaseEntity
{
protected:
    BaseEntity(Rectangle rect, Color color)
        : m_rect(rect), m_color(color)
    {
    }

public:
    void Draw()
    {
        DrawRectangle(m_rect.x, m_rect.y, m_rect.width, m_rect.height, m_color);
    }

    virtual void Update() = 0;

protected:
    Rectangle m_rect;
    Color m_color;
};

class BobbingEntity : public BaseEntity
{
public:
    BobbingEntity(Rectangle rect, Color color, Bobber bobber)
        : BaseEntity(rect, color), m_bobber(bobber)
    {
    }

    void Update() override
    {
        // Bob.
        m_rect.x = m_bobber.baseX + m_bobber.maxXBob * cos(GetTime());
        m_rect.y = m_bobber.baseY + m_bobber.maxYBob * sin(GetTime());
    }

protected:
    Bobber m_bobber;
};

class ColorSteppingEntity : public BaseEntity
{
public:
    ColorSteppingEntity(Rectangle rect, Color color, ColorStepper colorStepper)
        : BaseEntity(rect, color), m_colorStepper(colorStepper)
    {
    }

    void Update() override
    {
        // Change colors.
        m_color.r += m_colorStepper.rStep;
        m_color.g += m_colorStepper.gStep;
        m_color.b += m_colorStepper.rStep;
    }

protected:
    ColorStepper m_colorStepper;
};

int main()
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(0, 0, "NoECS Demo");

    SetTargetFPS(0);

    // Window dimensions
    const int screenWidth = GetScreenWidth();
    const int screenHeight = GetScreenHeight();

    // Entities.
    const int entitiesPerAxis = 548; // ~300k entities

    // Shape sizes.
    const float rectWidth  = 3.0f;
    const float rectHeight = 3.0f;

    // Create a vector for entities.
    std::vector<std::unique_ptr<BaseEntity>> entities;

    for (int i = 0; i < entitiesPerAxis; i++) {
        for (int j = 0; j < entitiesPerAxis; j++) {

            float rectX = static_cast<float>(i) * (static_cast<float>(screenWidth) / entitiesPerAxis) + (rectWidth / 2.0f);
            float rectY = static_cast<float>(j) * (static_cast<float>(screenHeight) / entitiesPerAxis) + (rectHeight / 2.0f);

            Color color {
                .r = static_cast<unsigned char>((i * j) % 256),
                .g = static_cast<unsigned char>(((i * j) + 85) % 256),
                .b = static_cast<unsigned char>(((i * j) + 170) % 256),
                .a = 255
            };

            Rectangle rect {
                .x = rectX,
                .y = rectY,
                .width = rectWidth,
                .height = rectHeight
            };

            // Only create a color stepping entity if exactly ONE of i and j are odd.
            if ((i % 2 + j % 2) == 1) {
                ColorStepper colorStepper {
                    .rStep = static_cast<unsigned char>((i * j) % 5),
                    .gStep = static_cast<unsigned char>(((i * j) + 85) % 5),
                    .bStep = static_cast<unsigned char>(((i * j) + 170) % 5)
                };

                entities.emplace_back(
                    std::make_unique<ColorSteppingEntity>(rect, color, colorStepper)
                );
            }
            // Otherwise create a bobbing entity.
            else {
                Bobber bobber {
                    .baseX = rectX,
                    .baseY = rectY,
                    .maxXBob = static_cast<float>((i * j) % 100),
                    .maxYBob = static_cast<float>(((i * j) + 85) % 100)
                };

                entities.emplace_back(
                    std::make_unique<BobbingEntity>(rect, color, bobber)
                );
            }
        }
    }

    bool renderEnabled = true;
    while (!WindowShouldClose())
    {
        if (IsKeyPressed(KEY_R)) {
            renderEnabled = !renderEnabled;
        }

        BeginDrawing();
        ClearBackground(BLACK);

        // Process color stepping entities.
        for (auto& entity : entities) {
            // Update entity.
            entity->Update();

            if (renderEnabled) {
                entity->Draw();
            }
        }

        const char* text = TextFormat("FPS: %i", (int)(1.0f / GetFrameTime()));
        int x = GetScreenWidth() - 220;
        int y = 40;
        int fontSize = 40;

        for (int dx = -1; dx <= 1; dx++) {
            for (int dy = -1; dy <= 1; dy++) {
                if (dx != 0 || dy != 0) {
                    DrawText(text, x + dx, y + dy, fontSize, BLACK);
                }
            }
        }
        DrawText(text, x, y, fontSize, GREEN);

        EndDrawing();
    }
    CloseWindow();

    return 0;
}
