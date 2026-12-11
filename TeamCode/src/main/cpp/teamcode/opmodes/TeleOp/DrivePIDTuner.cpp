#include "sdk/Sdk.h"
#include "lib/CustomLib.h"
#include "teamcode/global/Robot.hpp"

using namespace linearOpMode;
using namespace gamepads;


extern "C" void DrivePIDFTuner(JNIEnv* env, jobject thiz)
{
    initSDK(env, thiz);
    Robot::init();

    Pose2D setPoint {0,0,0};
//    PIDFCoefficents pidfCoefficents {0.05,0,0.007,0,0,0};
    PIDFCoefficents pidfCoefficents {0,0,0,0,0,0};

    PIDF pidfX {&pidfCoefficents,1,-1};
    PIDF pidfY {&pidfCoefficents,1,-1};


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
        pidfX.setCoeffiecents(&pidfCoefficents,1,-1);
        pidfY.setCoeffiecents(&pidfCoefficents,1,-1);


        double otosX = Robot::otos->getPosition()->x;
        double otosY = Robot::otos->getPosition()->y;
        double otosH = Robot::otos->getPosition()->h;

        double deltaX = setPoint.x - otosX;
        double deltaY = setPoint.y - otosY;
        double distanceError = std::hypot(deltaX, deltaY);

        double power = pidfX.update(0,distanceError);
        double driveX = 0;
        double driveY = 0;

        if (distanceError > 0.01) {
            driveX = (deltaX / distanceError) * power;
            driveY = (deltaY / distanceError) * power;
        }

        Robot::robotChassis->driveFieldCentric(driveX, driveY, 0, otosH + (M_PI/2));


        telemetry::addData("X Pos",std::to_string(otosX).c_str());
        telemetry::addData("Y Pos",std::to_string(otosY).c_str());
        telemetry::addData("Heading",std::to_string(otosH).c_str());
        telemetry::addData("Distance Error",std::to_string(distanceError).c_str());
        telemetry::addData("Drive Power",std::to_string(power).c_str());

        lastB = gamepad1->b; lastX = gamepad1->x;
        lastUp = gamepad1->dpad_up; lastDown = gamepad1->dpad_down;
    }
    Robot::shutdown();
}

//Tele O p(DrivePIDFTuner, dummy)
