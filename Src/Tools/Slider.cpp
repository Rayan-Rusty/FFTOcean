#include "Slider.h"

#include <algorithm>

Slider::Slider(std::string label, Rectangle bounds, float min, float max, float value)
    : m_Label(label), m_Bounds(bounds), m_Min(min), m_Max(max), m_Value(value)
{
    SetValue(value);
}

bool Slider::Update(float delta)
{
    const Vector2 mouse = GetMousePosition();

    const Rectangle hitBox = { m_Bounds.x - 8, m_Bounds.y - 10,
                               m_Bounds.width + 16, m_Bounds.height + 20 };


    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, hitBox))
        m_Dragging = true;

    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
        m_Dragging = false;
    if (!m_Dragging) return false;

    const float t = std::clamp((mouse.x - m_Bounds.x) / m_Bounds.width, 0.0f, 1.0f);
    const float newValue = m_Min + t * (m_Max -m_Min);
    const bool changed = newValue != m_Value;
    m_Value = newValue;
    return changed;
}


void Slider::Draw() const
{
    const float t       = Normalized();
    const float handleX = m_Bounds.x + t * m_Bounds.width;
    const float centerY = m_Bounds.y + m_Bounds.height * 0.5f;

    DrawText(TextFormat("%s: %.2f", m_Label.c_str(), m_Value),
             static_cast<int>(m_Bounds.x), static_cast<int>(m_Bounds.y - 24), 18, RAYWHITE);

    DrawRectangleRounded(m_Bounds, 1.0f, 8, { 60, 70, 90, 255 });

    Rectangle fill = m_Bounds;
    fill.width = std::max(t * m_Bounds.width, m_Bounds.height);
    DrawRectangleRounded(fill, 1.0f, 8, SKYBLUE);

    DrawCircle(static_cast<int>(handleX), static_cast<int>(centerY), m_Bounds.height * 1.1f, m_Dragging ? WHITE : LIGHTGRAY);

    DrawText(TextFormat("%.1f", m_Min), static_cast<int>(m_Bounds.x), static_cast<int>(m_Bounds.y + m_Bounds.height + 8), 12, GRAY);
    const char* maxText = TextFormat("%.1f", m_Max);
    DrawText(maxText, static_cast<int>(m_Bounds.x + m_Bounds.width) - MeasureText(maxText, 12),
             static_cast<int>(m_Bounds.y + m_Bounds.height + 8), 12, GRAY);
}


float Slider::GetValue() const
{
    return m_Value;
}

void Slider::SetValue(float value)
{
    m_Value = std::clamp(value, m_Min, m_Max);
}

float Slider::Normalized() const
{
    return (m_Value - m_Min) / (m_Max - m_Min);
}
