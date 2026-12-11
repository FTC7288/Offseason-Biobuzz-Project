#pragma once
#include <chrono>
#include <optional>


struct PIDFCoefficents
{
public:
    double kP, kI, kD, kF, integralMax, integralMin;
    PIDFCoefficents();
    PIDFCoefficents(double kP, double kI, double kD, double kF, double integralMax, double integralMin);
};



class PIDF
{
private:

    double integralMax, integralMin, max, min;
    double previousError = 0;
    double previousTimeStep = 0;
    double integral = 0;
public:
    const PIDFCoefficents *coeffs;

    PIDF(const PIDFCoefficents *coeffs, double max, double min);

    void setCoeffiecents(const PIDFCoefficents *coeffs, double max, double min);

    double update(double targetVal, double curVal);
};

