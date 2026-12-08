#include <iostream>
#include <string>
 
//Спільний базовий клас (вершина ромба)
class SceneObject {
protected:
    std::string name;
public:
    SceneObject(std::string n = "noname") : name(n) {}
    virtual ~SceneObject() {}
 
    virtual void Info() const {
        std::cout << "Object: " << name << "\n";
    }
};
 
// Два незалежні інтерфейси з віртуальним успадкуванням від SceneObject
class IDrawable : virtual public SceneObject {
public:
    virtual void Draw() const = 0;
};
 
class IMovable : virtual public SceneObject {
public:
    virtual void Move(double dx, double dy) = 0;
};
 
// Похідний клас поєднує обидва інтерфейси і має лише одну копію SceneObject
class CubeObject : public IDrawable, public IMovable {
    double x = 0.0;
    double y = 0.0;
public:
    CubeObject(std::string n) : SceneObject(n) {}
 
    void Draw() const override {
        std::cout << "Draw " << name << " at (" << x << ", " << y << ")\n";
    }
 
    void Move(double dx, double dy) override {
        x += dx;
        y += dy;
    }
 
    void Info() const override {
        std::cout << "Cube '" << name << "', pos=(" << x << ", " << y << ")\n";
    }
};
 
// Функція працює з IDrawable*, але перевіряє підтримку IMovable* через dynamic_cast
void UpdateAndDraw(IDrawable* obj) {
    IMovable* mov = dynamic_cast<IMovable*>(obj);
    if (mov != nullptr) {
        mov->Move(2.5, -1.0);
    }
    obj->Draw();
}
 
int main() {
    CubeObject cube("Box_1");
 
    SceneObject* basePtr = &cube;
    IDrawable* drawPtr = &cube;
    IMovable* movePtr = &cube;
 
    // Виведе різні адреси через зсув вказівника для другого базового класу
    std::cout << "IDrawable* address: " << drawPtr << "\n";
    std::cout << "IMovable*  address: " << movePtr << "\n\n";
 
    UpdateAndDraw(drawPtr);
    basePtr->Info();
 
    return 0;
}
