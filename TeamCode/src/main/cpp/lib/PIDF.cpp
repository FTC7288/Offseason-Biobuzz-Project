#include "PIDF.h"

using namespace std::chrono;

PIDFCoefficents::PIDFCoefficents(double kP, double kI, double kD, double kF, double integralMax, double integralMin)
{
    this->kP = kP;
    this->kI = kI;
    this->kD = kD;
    this->kF = kF;
    this->integralMax = integralMax;
    this->integralMin = integralMin;
}

PIDFCoefficents::PIDFCoefficents()
{
    this->kP = 0;
    this->kI = 0;
    this->kD = 0;
    this->kF = 0;
    this->integralMax = 0;
    this->integralMin = 0;
}



PIDF::PIDF(const PIDFCoefficents *coeffs, double max, double min)
{
    this->coeffs = coeffs;
    this->integralMax = coeffs->integralMax;
    this->integralMin = coeffs->integralMin;
    this->max = max;
    this->min = min;
}


void PIDF::setCoeffiecents(const PIDFCoefficents *coeffs, double max, double min)
{
    this->coeffs = coeffs;
    this->integralMax = coeffs->integralMax;
    this->integralMin = coeffs->integralMin;
    this->max = max;
    this->min = min;
}


double PIDF::update(double targetVal, double curVal)
{
    auto time = steady_clock::now();
    double curTimeStep = duration<double>(time.time_since_epoch()).count();
    double dt = curTimeStep - previousTimeStep;

    if (dt <= 0 || dt > 0.5) {
        previousTimeStep = curTimeStep;
        previousError = targetVal - curVal;
        return 0;
    }

    double error = targetVal - curVal;


    integral += error * dt;
    if (integral > integralMax) integral = integralMax;
    else if (integral < integralMin) integral = integralMin;

    double P = coeffs->kP * error;
    double I = coeffs->kI * integral;
    double D = coeffs->kD * (error - previousError) / dt;


    double F = coeffs->kF * targetVal;

    double output = P + I + D + F;


    if (output > max) output = max;
    if (output < min) output = min;

    previousError = error;
    previousTimeStep = curTimeStep;

    return output;
}

