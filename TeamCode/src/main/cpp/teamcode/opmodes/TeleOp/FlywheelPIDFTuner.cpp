#include "sdk/Sdk.h"
#include "lib/CustomLib.h"
#include "teamcode/global/Robot.hpp"

using namespace linearOpMode;
using namespace gamepads;
using namespace std::chrono;

extern "C" void FlywheelPIDFTuner(JNIEnv* env, jobject thiz)
{
    initSDK(env, thiz);
    Robot::init();

    Pose2D setPoint {0,0,0};

    // TODO: Tune me properly not a fancy bang bang, make an actual pidf you chuddling, NO MAKING KP 20 WHEN THE MAXIMUM IS 1!!!!!
    PIDFCoefficents pidfCoefficents {0,0,0,0.00048,0,0};
    PIDF pidf {&pidfCoefficents,1,-1};



    double P = pidfCoefficents.kP,I = pidfCoefficents.kI,D = pidfCoefficents.kD,F = pidfCoefficents.kF;
    std::vector<double> stepSizes {1,0.1,0.01,0.001,0.0001,0.00001,0.000001};
    int stepIndex = 0;
    int term = 0;

    bool lastB = false, lastX = false, lastUp = false, lastDown = false;
    bool atSpeed = false;
    double multi = 1;

    double prevTimeStep = 0;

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

        if (Robot::shooter->getVelocity() < 1160 + 10 && Robot::shooter->getVelocity() > 1160 - 10 )
        {
            atSpeed = true;
        }

        double power = pidf.update(1160, Robot::shooter->getVelocity());

        if (gamepad1->a)
        {
            Robot::shooter->setPower(power);
            auto time = steady_clock::now();
            double curTimeStep = duration<double,std::milli>(time.time_since_epoch()).count();
            CSVLogger::writeCsvDirect("FlywheelData.csv", curTimeStep, Robot::shooter->getVelocity(), power);
        } else
        {
            atSpeed = false;
            Robot::shooter->setPower(0);
        }

        if (gamepad1->rightTriggerDown())
        {
            Robot::intakeLeft->setPower(Robot::Constants::INTAKE_POWER);
            Robot::intakeRight->setPower(Robot::Constants::INTAKE_POWER);
        }
        else if (gamepad1->leftTriggerDown())
        {
            Robot::intakeLeft->setPower(Robot::Constants::OUTTAKE_POWER);
            Robot::intakeRight->setPower(Robot::Constants::OUTTAKE_POWER);
        }
        else
        {
            Robot::intakeLeft->setPower(Robot::Constants::INTAKE_OFF_POWER);
            Robot::intakeRight->setPower(Robot::Constants::INTAKE_OFF_POWER);
        }

        if (atSpeed)
        {
            Robot::stop->setPosition(Robot::Constants::STOP_DOWN_POS);
        } else
        {
            Robot::stop->setPosition(Robot::Constants::STOP_UP_POS);
        }

        telemetry::addData("Shooter Power",std::to_string(power).c_str());
        telemetry::addData("At Speed",std::to_string(atSpeed).c_str());
        telemetry::addData("Cur Speed",std::to_string(Robot::shooter->getVelocity()).c_str());
        telemetry::addData("Desired Speed",std::to_string(1160).c_str());

        lastB = gamepad1->b; lastX = gamepad1->x;
        lastUp = gamepad1->dpad_up; lastDown = gamepad1->dpad_down;
    }
    Robot::shutdown();
}

TeleOp(FlywheelPIDFTuner, dummy)

