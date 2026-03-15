#ifndef BUTTON_H
#define BUTTON_H

class Button {
public:
    Button(int pin);
    void Init();
    bool IsPressed();

private:
    int _pin;
};

#endif