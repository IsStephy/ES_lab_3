#ifndef THERMICSENSE_H
#define THERMICSENSE_H

class ThermicSense {
public:
    ThermicSense(int pin);
    void Init();
    float ConvertToTemperature(int adc);

private:
    int _pin;
};

#endif