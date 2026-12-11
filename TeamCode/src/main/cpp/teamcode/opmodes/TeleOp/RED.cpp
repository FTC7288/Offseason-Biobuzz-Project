#include "sdk/Sdk.h"
#include "lib/CustomLib.h"
#include "teamcode/global/Robot.hpp"

using namespace linearOpMode;
using namespace gamepads;

namespace RobotState
{
    constexpr uint8_t BASE_STATE = 0;
    constexpr uint8_t LAUNCH_STATE = 1;
    constexpr uint8_t INTAKE_STATE = 2;
    constexpr uint8_t OUTTAKE_STATE = 4;
    constexpr uint8_t FLOWER_STATE = 8;
    constexpr uint8_t LOCALIZE_STATE = 16;
};


extern "C" void RED(JNIEnv* env, jobject thiz)
{
    initSDK(env, thiz);
    Robot::init();

    uint8_t robotState = 0;
    constexpr uint8_t LAUNCH_BIT = 0;
    constexpr uint8_t INTAKE_BIT = 1;
    constexpr uint8_t OUTTAKE_BIT = 2;
    constexpr uint8_t FLOWER_BIT = 3;
    constexpr uint8_t LOCALIZE_BIT = 4;

    uint8_t upOrDown = 0;
    uint8_t flowerServoState = 0;
    constexpr uint8_t LAST_PRESSED_BIT = 0;
    constexpr uint8_t UP_OR_DOWN_BIT = 1;

    double autoAlignOutput = 0;
    PIDFCoefficents headingPidfCoeffs {1,0,0.1,0,0,0};
    PIDF headingPIDF {&headingPidfCoeffs,1,-1};

    waitForStart();

    Robot::stop->setPosition(Robot::Constants::STOP_UP_POS);
    Robot::flowerLeft->setPosition(Robot::Constants::FLOWER_SERVO_LEFT_UP_POS);
    Robot::flowerRight->setPosition(Robot::Constants::FLOWER_SERVO_RIGHT_UP_POS);

    while (opModeIsActive()) {
        gamepads::update();
        telemetry::update();

        auto otosPose = Robot::otos->getPosition();

        Robot::robotChassis->driveFieldCentric(
                gamepad1->left_stick_y,
                -gamepad1->left_stick_x,
                (robotState == RobotState::LAUNCH_STATE) ? autoAlignOutput : -gamepad1->right_stick_x,
                Robot::imu->getYawPitchRollAngles()->getYaw(AngleUnit::RADIANS)
        );

        robotState = (gamepad1->b << LAUNCH_BIT)
                | (gamepad1->rightTriggerDown() << INTAKE_BIT)
                | (gamepad1->leftTriggerDown() << OUTTAKE_BIT)
                | (gamepad1->left_bumper << FLOWER_BIT)
                | (gamepad1->start << LOCALIZE_BIT);

        double shooterVelocity = Robot::shooter->getVelocity();
        double topAngle = std::atan2(Robot::Constants::RED_TOP_GOAL_POSE.y - otosPose->y, Robot::Constants::RED_TOP_GOAL_POSE.x - otosPose->x);
        double bottomAngle = std::atan2(Robot::Constants::RED_BOTTOM_GOAL_POSE.y- otosPose->y, Robot::Constants::RED_BOTTOM_GOAL_POSE.x - otosPose->x);
        double angle = (otosPose->y > 70.75 * Robot::Constants::CM) ? topAngle: bottomAngle;
        switch (robotState)
        {
            default:
                break;
            case RobotState::BASE_STATE:
                autoAlignOutput = 0;
                Robot::shooter->setPower(0.5);
                Robot::off();
                break;
            case RobotState::LAUNCH_STATE:
                autoAlignOutput = headingPIDF.update(0,otosPose->h - angle);
                Robot::launch(shooterVelocity);
                break;
            case RobotState::INTAKE_STATE:
                Robot::intakeLeft->setPower(Robot::Constants::INTAKE_POWER);
                Robot::intakeRight->setPower(Robot::Constants::INTAKE_POWER);
                break;
            case RobotState::OUTTAKE_STATE:
                Robot::intakeLeft->setPower(Robot::Constants::OUTTAKE_POWER);
                Robot::intakeRight->setPower(Robot::Constants::OUTTAKE_POWER);
                break;
            case RobotState::FLOWER_STATE:
                if (flowerServoState == 0)
                {
                    Robot::flowerRight->setPosition(Robot::Constants::FLOWER_SERVO_RIGHT_DOWN_POS);
                    Robot::flowerLeft->setPosition(Robot::Constants::FLOWER_SERVO_LEFT_DOWN_POS);
                    upOrDown = 1;
                }
                else if (flowerServoState == 2)
                {
                    Robot::flowerRight->setPosition(Robot::Constants::FLOWER_SERVO_RIGHT_UP_POS);
                    Robot::flowerLeft->setPosition(Robot::Constants::FLOWER_SERVO_LEFT_UP_POS);
                    upOrDown = 0;
                }
                break;
            case RobotState::LOCALIZE_STATE:
                // TODO: Test to make sure the heading for the localize pose is correct and that the auto align is working
                Robot::otos->setPosition(&Robot::Constants::RED_LOCALIZE_POSE);
                Robot::imu->resetYaw();
                break;
        }

        flowerServoState = (gamepad1->left_bumper << LAST_PRESSED_BIT) | (upOrDown << UP_OR_DOWN_BIT);
        telemetry::addData("Robot State", std::to_string(robotState).c_str());
        telemetry::addData("Robot Heading", std::to_string(Robot::otos->getPosition()->h).c_str());
        telemetry::addData("Forward", std::to_string(gamepad1->left_stick_y).c_str());
        telemetry::addData("Strafe", std::to_string(gamepad1->left_stick_x).c_str());
        telemetry::addData("X", std::to_string(otosPose->x).c_str());
        telemetry::addData("Y", std::to_string(otosPose->y).c_str());
        telemetry::addData("H", std::to_string(otosPose->h).c_str());
        telemetry::addData("Top Angle", std::to_string(topAngle).c_str());
        telemetry::addData("Bottom Angle", std::to_string(-bottomAngle).c_str());
        telemetry::addData("Which Used Angle", std::to_string(angle).c_str());
        telemetry::addData("Error", std::to_string(otosPose->h + angle).c_str());
    }
    Robot::shutdown();
}

TeleOp(RED, dummy)
