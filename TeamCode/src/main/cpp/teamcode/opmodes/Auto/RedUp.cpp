#include "sdk/Sdk.h"
#include "lib/CustomLib.h"
#include "teamcode/global/Robot.hpp"

using namespace linearOpMode;
using namespace gamepads;
using namespace std::chrono;

extern "C" void RedUp(JNIEnv* env, jobject thiz)
{
    initSDK(env, thiz);
    Robot::init();
    Robot::robotChassis->toggleBrakeMode();

    double prevTimeStep = 1;
    double shooterVelocity = 0;
    double shooterPower = 0;
    bool atSpeed = false;
    int state = 1;

    Pose2D startPose {54.9 * Robot::Constants::CM,8.8 * Robot::Constants::CM, -M_PI_2};
    Pose2D cornerPollenPose {7.97 * Robot::Constants::CM, 7.51 * Robot::Constants::CM, 0};
    Pose2D endPose {12.09 * Robot::Constants::CM,95.92 * Robot::Constants::CM,-M_PI};

    Pose2D cpToCorner {28.41 * Robot::Constants::CM, 25.84 * Robot::Constants::CM};
    Pose2D cpToEnd {15.59 * Robot::Constants::CM, 21.39 * Robot::Constants::CM};

    Path startToCornerPath {startPose, cpToCorner, cornerPollenPose};
    Path cornerToStartPath {cornerPollenPose, cpToCorner, startPose};
    Path startToEndPath {startPose, cpToEnd, endPose};


    Robot::stop->setPosition(Robot::Constants::STOP_DOWN_POS);
    Robot::otos->begin();

    Robot::follower->setFollowerOffset(&Robot::Constants::OFFSET_POSE);
    Robot::follower->setFollowerPosition(&startPose);

    Robot::follower->followPath(std::make_unique<Path>(startToCornerPath), HeadingType::LINEAR, 1);

    waitForStart();

    while (opModeIsActive())
    {
        telemetry::update();
        gamepads::update();
        auto time = steady_clock::now();
        double curTimeStep = duration<double,std::milli>(time.time_since_epoch()).count();
        telemetry::addData("Time Step", std::to_string(curTimeStep - prevTimeStep).c_str());
        telemetry::addData("State", std::to_string(state).c_str());

        double velocity = Robot::shooter->getVelocity();
        switch (state)
        {
            default:
                break;
            case 1:
                prevTimeStep = curTimeStep;
                state++;
                break;
            case 2:
                Robot::shooter->setPower(Robot::flywheelPIDF->update(1140, velocity));
                if (velocity > 1140 - 10 && velocity < 1140 + 10)
                {
                    Robot::stop->setPosition(Robot::Constants::STOP_DOWN_POS);
                    Robot::intakeLeft->setPower(Robot::Constants::INTAKE_POWER);
                    Robot::intakeRight->setPower(Robot::Constants::INTAKE_POWER);
                }
                if (curTimeStep - prevTimeStep > 3000)
                {
                    prevTimeStep = curTimeStep;
                    state++;
                }
                break;
            case 3:
                Robot::follower->update();
                Robot::shooter->setPower(0.5);
                Robot::stop->setPosition(Robot::Constants::STOP_UP_POS);
                if (Robot::follower->isDone() || curTimeStep - prevTimeStep > 4000)
                {
                    Robot::follower->followPath(std::make_unique<Path>(cornerToStartPath), HeadingType::LINEAR, 1);
                    prevTimeStep = curTimeStep;
                    state++;
                }
                break;
            case 4:
                Robot::follower->update();
                if (Robot::follower->isDone() || curTimeStep - prevTimeStep > 2000)
                {
                    prevTimeStep = curTimeStep;
                    state++;
                }
                break;
            case 5:
                Robot::shooter->setPower(Robot::flywheelPIDF->update(1140, velocity));
                if (velocity > 1140 - 10 && velocity < 1140 + 10)
                {
                    Robot::stop->setPosition(Robot::Constants::STOP_DOWN_POS);
                    Robot::intakeLeft->setPower(Robot::Constants::INTAKE_POWER);
                    Robot::intakeRight->setPower(Robot::Constants::INTAKE_POWER);
                }
                if (curTimeStep - prevTimeStep > 2000)
                {
                    Robot::follower->followPath(std::make_unique<Path>(startToEndPath), HeadingType::LINEAR, 1);
                    prevTimeStep = curTimeStep;
                    state++;
                }
                break;
            case 6:
                Robot::follower->update();
                if (Robot::follower->isDone())
                {
                    prevTimeStep = curTimeStep;
                    state++;
                }
                break;
            case 7:
                Robot::follower->update();
                Robot::shooter->setPower(0);
                Robot::stop->setPosition(Robot::Constants::STOP_UP_POS);
                Robot::intakeLeft->setPower(Robot::Constants::INTAKE_OFF_POWER);
                Robot::intakeRight->setPower(Robot::Constants::INTAKE_OFF_POWER);
                break;
        }
    }

    Robot::shutdown();
    clearSDK(env);
}

Autonomous(RedUp, dummy)
