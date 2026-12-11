#include "sdk/Sdk.h"
#include "lib/CustomLib.h"
#include "teamcode/global/Robot.hpp"

using namespace linearOpMode;
using namespace gamepads;
using namespace std::chrono;

extern "C" void RedDown(JNIEnv* env, jobject thiz)
{
    initSDK(env, thiz);
    Robot::init();
    Robot::robotChassis->toggleBrakeMode();

    double prevTimeStep = 1;
    double shooterVelocity = 0;
    double shooterPower = 0;
    bool atSpeed = false;
    int state = 1;

    Pose2D startPose {61.2 * Robot::Constants::CM,136 * Robot::Constants::CM, M_PI_2};
    Pose2D endPose {10.33 * Robot::Constants::CM,120.46 * Robot::Constants::CM,0};
    Pose2D flowerPose {45.17 * Robot::Constants::CM, 134.47 * Robot::Constants::CM, M_PI};

    Pose2D cpStartToFlower {52.54 * Robot::Constants::CM, 107.89 * Robot::Constants::CM};
    Pose2D cpStartToEnd {59.6 * Robot::Constants::CM, 110.37 * Robot::Constants::CM};

    Path startToFlowerPath {startPose, cpStartToFlower, flowerPose};
    Path flowerToStartPath {flowerPose, cpStartToEnd, startPose};
    Path startToEndPath {startPose, cpStartToEnd, endPose};

    Robot::stop->setPosition(Robot::Constants::STOP_UP_POS);
    Robot::otos->begin();

    Robot::follower->setFollowerOffset(&Robot::Constants::OFFSET_POSE);
    Robot::follower->setFollowerPosition(&startPose);
    Robot::follower->followPath(std::make_unique<Path>(startToFlowerPath), HeadingType::LINEAR, 1);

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
                Robot::shooter->setPower(0.5);
                if (curTimeStep - prevTimeStep > 13000)
                {
                    prevTimeStep = curTimeStep;
                    state++;
                }
                break;
            case 3:
                Robot::shooter->setPower(Robot::flywheelPIDF->update(1140, velocity));
                if (velocity > 1140 - 10 && velocity < 1140 + 10)
                {
                    Robot::stop->setPosition(Robot::Constants::STOP_DOWN_POS);
                    Robot::intakeLeft->setPower(Robot::Constants::INTAKE_POWER);
                    Robot::intakeRight->setPower(Robot::Constants::INTAKE_POWER);
                }
                if (curTimeStep - prevTimeStep > 2000)
                {
                    prevTimeStep = curTimeStep;
                    state++;
                }
                break;
            case 4:
                Robot::follower->update();
                Robot::shooter->setPower(0.5);
                Robot::stop->setPosition(Robot::Constants::STOP_UP_POS);
                Robot::flowerLeft->setPosition(Robot::Constants::FLOWER_SERVO_LEFT_DOWN_POS);
                Robot::flowerRight->setPosition(Robot::Constants::FLOWER_SERVO_RIGHT_DOWN_POS);
                if (curTimeStep - prevTimeStep > 4000)
                {
                    Robot::follower->followPath(std::make_unique<Path>(flowerToStartPath), HeadingType::LINEAR, 0.75);
                    prevTimeStep = curTimeStep;
                    state++;
                }
                break;
            case 5:
                Robot::flowerLeft->setPosition(Robot::Constants::FLOWER_SERVO_LEFT_UP_POS);
                Robot::flowerRight->setPosition(Robot::Constants::FLOWER_SERVO_RIGHT_UP_POS);
                Robot::follower->update();
                if (Robot::follower->isDone() || curTimeStep - prevTimeStep > 2000)
                {
                    prevTimeStep = curTimeStep;
                    state++;
                }
                break;
            case 6:
                Robot::shooter->setPower(Robot::flywheelPIDF->update(1140, velocity));
                if (velocity > 1140 - 10 && velocity < 1140 + 10)
                {
                    Robot::stop->setPosition(Robot::Constants::STOP_DOWN_POS);
                    Robot::intakeLeft->setPower(Robot::Constants::INTAKE_POWER);
                    Robot::intakeRight->setPower(Robot::Constants::INTAKE_POWER);
                }
                if (curTimeStep - prevTimeStep > 2000)
                {
                    Robot::follower->followPath(std::make_unique<Path>(startToEndPath), HeadingType::LINEAR, 0.75);
                    prevTimeStep = curTimeStep;
                    state++;
                }
                break;
            case 7:
                Robot::follower->update();
                if (Robot::follower->isDone())
                {
                    prevTimeStep = curTimeStep;
                    state++;
                }
                break;
            case 8:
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

Autonomous(RedDown, dummy)
