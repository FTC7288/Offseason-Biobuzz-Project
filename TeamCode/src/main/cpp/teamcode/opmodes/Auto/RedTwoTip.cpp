#include "sdk/Sdk.h"
#include "lib/CustomLib.h"
#include "teamcode/global/Robot.hpp"

using namespace linearOpMode;
using namespace gamepads;
using namespace Autonomous;
using namespace std::chrono;


extern "C" void RedTwoTip(JNIEnv* env, jobject thiz)
{
    initSDK(env, thiz);
    Robot::init();
    Robot::robotChassis->toggleBrakeMode();

    double shooterPower = 0, shooterVelocity = 0;
    bool atSpeed = false;

    Pose2D startPose {54.9 * Robot::Constants::CM,8.8 * Robot::Constants::CM, -M_PI_2};
    Pose2D cornerPollenPose {7.97 * Robot::Constants::CM, 7.51 * Robot::Constants::CM, -M_PI_2};
    Pose2D flowerOnePose {9.09 * Robot::Constants::CM, 46.94 * Robot::Constants::CM, M_PI};
    Pose2D secondLaunchPose {61.2 * Robot::Constants::CM,136 * Robot::Constants::CM, M_PI_2};
    Pose2D flowerTwoPose {45.17 * Robot::Constants::CM, 134.47 * Robot::Constants::CM, M_PI_2};
    Pose2D endPose {12.8 * Robot::Constants::CM,90.2 * Robot::Constants::CM,0};

    Pose2D cpFlowerToSecondLaunchOne {10.64 * Robot::Constants::CM, 117.76 * Robot::Constants::CM};
    Pose2D cpFlowerToSecondLaunchTwo {64.36 * Robot::Constants::CM, 104.97 * Robot::Constants::CM};
    Pose2D cpSecondLaunchToFlower {52.54 * Robot::Constants::CM, 107.89 * Robot::Constants::CM};
    Pose2D cpToCorner {28.41 * Robot::Constants::CM, 25.84 * Robot::Constants::CM};
    Pose2D cpToEnd {75.67 * Robot::Constants::CM, 120.51 * Robot::Constants::CM};

    Path startToCornerPath {startPose, cpToCorner, cornerPollenPose};
    Path cornerToStartPath {cornerPollenPose, cpToCorner, startPose};
    Path startToFirstFlowerPath {startPose, flowerOnePose};
    Path firstFlowerToSecondLaunchPath {flowerOnePose, cpFlowerToSecondLaunchOne,cpFlowerToSecondLaunchTwo, secondLaunchPose};
    Path secondLaunchToFlowerPath {secondLaunchPose, cpSecondLaunchToFlower, flowerTwoPose};
    Path flowerToSecondLaunchPath {flowerTwoPose, cpSecondLaunchToFlower, secondLaunchPose};
    Path secondLaunchToEndPath {secondLaunchPose, cpToEnd, endPose};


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
        curTimeStep = duration<double,std::milli>(time.time_since_epoch()).count();
        telemetry::addData("Time Step", std::to_string(curTimeStep - prevTimeStep).c_str());
        telemetry::addData("State", std::to_string(autonomousState).c_str());

        double velocity = Robot::shooter->getVelocity();
        // TODO: Check timing for everything
        switch (autonomousState)
        {
            default:
                break;
            case 1:
                prevTimeStep = curTimeStep;
                autonomousState++;
                break;
            case 2:
                Robot::launch(velocity);
                Autonomous::nextState(3000);
                break;
            case 3:
                Robot::follower->update();
                Robot::shooter->setPower(0.5);
                Robot::stop->setPosition(Robot::Constants::STOP_UP_POS);
                Autonomous::nextState(2000);
                break;
            case 4:
                Robot::follower->update();
                Autonomous::nextState(&cornerToStartPath, 1, 1000);
                break;
            case 5:
                Robot::launch(velocity);
                Autonomous::nextState(&startToFirstFlowerPath,1,2000);
                break;
            case 6:
                Robot::flowerLeft->setPosition(Robot::Constants::FLOWER_SERVO_LEFT_DOWN_POS);
                Robot::flowerRight->setPosition(Robot::Constants::FLOWER_SERVO_RIGHT_DOWN_POS);
                Robot::follower->update();
                Autonomous::nextState(&firstFlowerToSecondLaunchPath,1,2000);
                break;
            case 7:
                Robot::off();
                Robot::flowerLeft->setPosition(Robot::Constants::FLOWER_SERVO_LEFT_UP_POS);
                Robot::flowerRight->setPosition(Robot::Constants::FLOWER_SERVO_RIGHT_UP_POS);
                Robot::follower->update();
                Autonomous::nextState(Robot::follower->isDone(), 5000);
                break;
            case 8:
                Robot::launch(velocity);
                Autonomous::nextState(&secondLaunchToFlowerPath,1,3000);
                break;
            case 9:
                Robot::flowerLeft->setPosition(Robot::Constants::FLOWER_SERVO_LEFT_DOWN_POS);
                Robot::flowerRight->setPosition(Robot::Constants::FLOWER_SERVO_RIGHT_DOWN_POS);
                Robot::follower->update();
                Autonomous::nextState(&flowerToSecondLaunchPath,1,3000);
                break;
            case 10:
                Robot::flowerLeft->setPosition(Robot::Constants::FLOWER_SERVO_LEFT_UP_POS);
                Robot::flowerRight->setPosition(Robot::Constants::FLOWER_SERVO_RIGHT_UP_POS);
                Robot::follower->update();
                Autonomous::nextState(Robot::follower->isDone(), 5000);
                break;
            case 11:
                Robot::launch(velocity);
                Autonomous::nextState(&secondLaunchToEndPath,1,3000);
                break;
            case 12:
                Robot::off();
                Robot::shooter->setPower(0);
                Robot::follower->update();
                break;
        }
    }

    Robot::shutdown();
    clearSDK(env);
}

Autonomous(RedTwoTip, dummy)
