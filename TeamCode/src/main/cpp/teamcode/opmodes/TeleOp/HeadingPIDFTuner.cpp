#include "sdk/Sdk.h"
#include "lib/CustomLib.h"
#include "teamcode/global/Robot.hpp"

using namespace linearOpMode;
using namespace gamepads;

double normalizeAnglePiToPi(double angle)
{
    constexpr double PI_2 = 2 * M_PI;
    return std::remainder(angle, PI_2);
}

extern "C" void HeadingPIDFTuner(JNIEnv* env, jobject thiz)
{
    initSDK(env, thiz);
    Robot::init();

    Pose2D setPoint {0,0,0};
    PIDFCoefficents pidfCoefficents {-1.7,0,-0.1,0,0,0};
    PIDF pidf {&pidfCoefficents,1,-1};



    double P = pidfCoefficents.kP,I = pidfCoefficents.kI,D = pidfCoefficents.kD,F = pidfCoefficents.kF;
    std::vector<double> stepSizes {1,0,0.1,0.01,0.001,0.0001};
    int stepIndex = 0;
    int term = 0;

    bool lastB = false, lastX = false, lastUp = false, lastDown = false;
    double multi = 1;

    waitForStart();

    while (opModeIsActive()) {
        gamepads::update();
        telemetry::update();

        if (gamepad1->b && !lastB) stepIndex = (stepIndex + 1) % static_cast<int>(stepSizes.size());

        if (gamepad1->x && !lastX) term = (term + 1) % 4;


        if ((gamepad1->dpad_up && !lastUp) || (gamepad1->dpad_down && !lastDown))
        {
            multi = gamepad1->dpad_up ? 1 : -1;
            switch (term) {
                default:
                    break;
                case 0:
                    P += stepSizes.at(stepIndex) * multi;
                    break;
                case 1:
                    I += stepSizes.at(stepIndex) * multi;
                    break;
                case 2:
                    D += stepSizes.at(stepIndex) * multi;
                    break;
                case 3:
                    F += stepSizes.at(stepIndex) * multi;
                    break;
            }
        }

        telemetry::addData("Term",std::to_string(term + 1).c_str());
        telemetry::addData("Step Size",std::to_string(stepSizes.at(stepIndex)).c_str());
        telemetry::addData("P",std::to_string(P).c_str());
        telemetry::addData("I",std::to_string(I).c_str());
        telemetry::addData("D",std::to_string(D).c_str());
        telemetry::addData("F",std::to_string(F).c_str());


        pidfCoefficents.kP = P;
        pidfCoefficents.kI = I;
        pidfCoefficents.kD = D;
        pidfCoefficents.kF = F;
        pidf.setCoeffiecents(&pidfCoefficents,1,-1);


        double otosX = Robot::otos->getPosition()->x;
        double otosY = Robot::otos->getPosition()->y;
        double otosH = Robot::otos->getPosition()->h;


        double headingError = normalizeAnglePiToPi(M_PI_2 - otosH);
        double power = pidf.update(0, headingError);


        Robot::robotChassis->driveFieldCentric(0, 0, power, otosH);


        telemetry::addData("Heading Error",std::to_string(headingError).c_str());
        telemetry::addData("X Pos",std::to_string(otosX).c_str());
        telemetry::addData("Y Pos",std::to_string(otosY).c_str());
        telemetry::addData("Heading",std::to_string(otosH).c_str());
        telemetry::addData("Power",std::to_string(power).c_str());

        lastB = gamepad1->b; lastX = gamepad1->x;
        lastUp = gamepad1->dpad_up; lastDown = gamepad1->dpad_down;
    }
    Robot::shutdown();
}

//Tele O p(HeadingPIDFTuner, dummy)

