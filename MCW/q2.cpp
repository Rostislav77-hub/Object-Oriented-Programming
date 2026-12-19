#include <iostream>
#include <map>
 
struct KeyFrame {
    double angle;
    double scale;
};
 
int main() {
    // Час у секундах -> параметри ключового кадру
    std::map<double, KeyFrame> anim;
 
    // Додаємо кадри у довільному порядку
    anim.insert({ 2.5, { 180.0, 1.5 } });
    anim.insert({ 0.0, { 0.0, 1.0 } });
    anim[5.0] = { 360.0, 1.0 };
    anim[1.0] = { 90.0, 1.2 };
 
    // Обхід автоматично відбувається у порядку зростання часу
    std::cout << "Ключові кадри (відсортовані за часом):\n";
    for (auto it = anim.begin(); it != anim.end(); ++it) {
        std::cout << "t = " << it->first << "s -> angle="
                  << it->second.angle << ", scale=" << it->second.scale << "\n";
    }
 
    // Безпечний пошук конкретного кадру без створення зайвих вузлів
    double t = 2.5;
    auto found = anim.find(t);
    if (found != anim.end()) {
        std::cout << "\nЗнайдено кадр на " << t << "s: angle="
                  << found->second.angle << "\n";
    }
 
    // Використання впорядкованості: пошук найближчого кадру >= 1.8s
    auto nextFrame = anim.lower_bound(1.8);
    if (nextFrame != anim.end()) {
        std::cout << "Найближчий кадр після 1.8s знаходиться на t = "
                  << nextFrame->first << "s\n";
    }
 
    // Видалення кадру за ключем
    anim.erase(1.0);
    std::cout << "Кількість кадрів після erase(1.0): " << anim.size() << "\n";
 
    return 0;
}
