#ifndef OCEANS_SLIDER_H
#define OCEANS_SLIDER_H
#include <string>
#include "raylib.h"

class Slider
{
public:
    Slider(std::string label, Rectangle bounds, float min = 0, float max = 1, float value = 1);

    bool Update(float delta);
    void Draw() const;

    float GetValue() const;
    void SetValue(float value);
private:

    float Normalized() const;

    std::string m_Label;
    Rectangle m_Bounds;
    float m_Min;
    float m_Max;
    float m_Value;
    bool m_Dragging{false};

};


#endif //OCEANS_SLIDER_H