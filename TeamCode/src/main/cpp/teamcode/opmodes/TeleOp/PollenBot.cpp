#include "sdk/Sdk.h"
#include "lib/CustomLib.h"
#include "teamcode/global/Robot.hpp"

using namespace linearOpMode;
using namespace gamepads;

extern "C" void PollenBot(JNIEnv* env, jobject thiz)
{
    initSDK(env, thiz);

    const double driveMotorPowerTolerance = 0.05;

    DcMotorEx frontLeft {"fl" , driveMotorPowerTolerance};
    DcMotorEx frontRight {"fr" , driveMotorPowerTolerance};
    DcMotorEx backLeft {"bl" , driveMotorPowerTolerance};
    DcMotorEx backRight {"br" , driveMotorPowerTolerance};

    frontLeft.setDirection(&DcMotorEx::Direction::FORWARD);
    frontRight.setDirection(&DcMotorEx::Direction::REVERSE);
    backLeft.setDirection(&DcMotorEx::Direction::FORWARD);
    backRight.setDirection(&DcMotorEx::Direction::REVERSE);

    frontLeft.setZeroPowerMode(&DcMotorEx::ZeroPowerMode::BRAKE);
    frontRight.setZeroPowerMode(&DcMotorEx::ZeroPowerMode::BRAKE);
    backLeft.setZeroPowerMode(&DcMotorEx::ZeroPowerMode::BRAKE);
    backRight.setZeroPowerMode(&DcMotorEx::ZeroPowerMode::BRAKE);

    MecanumChassis robotChassis = MecanumChassis(
            &frontLeft,
            &frontRight,
            &backLeft,
            &backRight
    );

    double desiredVelocity = 1140;
    double shooterVelocity = 0;
    double shooterPower = 0;
    bool atSpeed = false;
    DcMotorEx shooter {"shooter", 0};
    shooter.setDirection(&DcMotorEx::Direction::REVERSE);

    double intakePower = 0;
    DcMotorEx intakeLeft {"intakeLeft", 0};
    DcMotorEx intakeRight {"intakeRight", 0};
    intakeLeft.setDirection(&DcMotorEx::Direction::REVERSE);
    intakeRight.setDirection(&DcMotorEx::Direction::FORWARD);


    double servoValLeft = Robot::Constants::FLOWER_SERVO_LEFT_UP_POS;
    double servoValRight = Robot::Constants::FLOWER_SERVO_RIGHT_UP_POS;

    const double downPos = 0.4;
    const double upPos = 0.75;

    Servo stop {"stop", 0};

    bool dPadUp = false;
    bool dPadDown = false;
    bool pos = true;
    bool pos2 = true;
    Servo flowerLeft {"flowerLeft", 0};
    Servo flowerRight {"flowerRight", 0};

    std::unique_ptr<IMU> imu = std::make_unique<IMU>("imu");

    LOG_INFO("---------- initialized IMU -------");
    imu->initialize(Parameters::IMU::FacingDirection::RIGHT, Parameters::IMU::FacingDirection::UP);

    SparkFunOTOS otos {"otos"};
    otos.setAngularUnit(&AngleUnit::DEGREES);
    otos.setAngularScalar(1.0034);
    otos.setLinearUnit(&DistanceUnit::CM);
    otos.setLinearScalar(1);
    otos.setPosition(new Pose2D(-9.651,0,180));

    waitForStart();

    otos.begin();

    while (opModeIsActive())
    {
        telemetry::update();
        gamepads::update();

        if (gamepad1->start)
        {
            imu->resetYaw();
        }

        telemetry::addData("Pose X", std::to_string(otos.getPosition()->x).c_str());
        telemetry::addData("Pose Y", std::to_string(otos.getPosition()->y).c_str());
        telemetry::addData("Heading", std::to_string(otos.getPosition()->h).c_str());



        double imuAngle = imu->getYawPitchRollAngles()->getYaw(AngleUnit::RADIANS);
        robotChassis.driveFieldCentric(-gamepad1->left_stick_y, -gamepad1->left_stick_x, -gamepad1->right_stick_x,imuAngle);


        shooterVelocity = shooter.getVelocity();
        telemetry::addData("Shooter Velocity", std::to_string(shooterVelocity).c_str());
        telemetry::addData("Desired Velocity", std::to_string(desiredVelocity).c_str());

        if (shooterVelocity < desiredVelocity - 10)
        {
            shooterPower = 1;
        } else if (shooterVelocity > desiredVelocity + 10)
        {
            shooterPower = 0;
        } else
        {
            atSpeed = true;
            shooterPower = 0;
        }

        if (gamepad1->b)
        {
            shooter.setPower(shooterPower);
        }
        else
        {
            atSpeed = false;
            shooter.setPower(0);
        }

        telemetry::addData("Shooter Power", std::to_string(shooterPower).c_str());




        if (gamepad1->right_bumper && !pos && pos2)
        {
            flowerLeft.setPosition(Robot::Constants::FLOWER_SERVO_LEFT_UP_POS);
            flowerRight.setPosition(Robot::Constants::FLOWER_SERVO_RIGHT_UP_POS);
            pos2 = false;
        }
        else if (gamepad1->right_bumper && !pos && !pos2)
        {
            flowerLeft.setPosition(Robot::Constants::FLOWER_SERVO_LEFT_DOWN_POS);
            flowerRight.setPosition(Robot::Constants::FLOWER_SERVO_RIGHT_DOWN_POS);
            pos2 = true;
        }




        if (gamepad1->rightTriggerDown() || atSpeed)
        {
            intakePower = -1;
        }
        else if (gamepad1->leftTriggerDown())
        {
            intakePower = 1;
        }
        else
        {
            intakePower = 0;
        }
        intakeLeft.setPower(intakePower);
        intakeRight.setPower(intakePower);

        if (atSpeed)
        {
            stop.setPosition(downPos);
        }
        else
        {
            stop.setPosition(upPos);
        }

        pos = gamepad1->right_bumper;
    }

    clearSDK(env);
}

//Tele O p(PollenBot, dummy)