#include <iostream>
#include <cmath>
 
// Цільовий інтерфейс (Target), який очікує клієнтський код
class ICanvas {
public:
    virtual ~ICanvas() {}
    virtual void DrawLine(double x1, double y1, double x2, double y2) = 0;
};
 
// Існуючий клас із несумісним інтерфейсом (Adaptee): цілі пікселі, вісь Y вниз
class OldPixelScreen {
    int width, height;
    int curX = 0, curY = 0;
public:
    OldPixelScreen(int w, int h) : width(w), height(h) {}
 
    int GetWidth() const { return width; }
    int GetHeight() const { return height; }
 
    void MoveTo(int x, int y) {
        curX = x;
        curY = y;
    }
 
    void LineTo(int x, int y) {
        std::cout << "Pixel line: (" << curX << ", " << curY
                  << ") -> (" << x << ", " << y << ")\n";
        curX = x;
        curY = y;
    }
};
 
// Адаптер об'єктів (Adapter): реалізує ICanvas і переводить координати в пікселі
class ScreenAdapter : public ICanvas {
    OldPixelScreen* screen;
 
    int ToPxX(double x) const {
        return static_cast<int>(std::round((x + 1.0) * 0.5 * screen->GetWidth()));
    }
 
    int ToPxY(double y) const {
        return static_cast<int>(std::round((1.0 - y) * 0.5 * screen->GetHeight()));
    }
 
public:
    ScreenAdapter(OldPixelScreen* s) : screen(s) {}
 
    void DrawLine(double x1, double y1, double x2, double y2) override {
        screen->MoveTo(ToPxX(x1), ToPxY(y1));
        screen->LineTo(ToPxX(x2), ToPxY(y2));
    }
};
 
// Клієнтська функція працює тільки з ICanvas і нічого не знає про пікселі
void DrawAxes(ICanvas& canvas) {
    canvas.DrawLine(-1.0, 0.0, 1.0, 0.0); // вісь X
    canvas.DrawLine(0.0, -1.0, 0.0, 1.0); // вісь Y
}
 
int main() {
    OldPixelScreen oldScreen(800, 600);
    ScreenAdapter adapter(&oldScreen);
 
    DrawAxes(adapter);
    return 0;
}
