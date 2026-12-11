#include "Robot.hpp"

void Robot::init()
{
    Robot::frontLeft = std::make_shared<DcMotorEx>("fl",
                                                   Constants::DRIVE_MOTOR_POWER_TOLERANCE);
    Robot::frontRight = std::make_shared<DcMotorEx>("fr",
                                                    Constants::DRIVE_MOTOR_POWER_TOLERANCE);
    Robot::backLeft = std::make_shared<DcMotorEx>("bl",
                                                  Constants::DRIVE_MOTOR_POWER_TOLERANCE);
    Robot::backRight = std::make_shared<DcMotorEx>("br",
                                                   Constants::DRIVE_MOTOR_POWER_TOLERANCE);
    frontLeft->setDirection(&DcMotorEx::Direction::FORWARD);
    frontRight->setDirection(&DcMotorEx::Direction::REVERSE);
    backLeft->setDirection(&DcMotorEx::Direction::FORWARD);
    backRight->setDirection(&DcMotorEx::Direction::REVERSE);


    Robot::robotChassis = std::make_shared<MecanumChassis>(frontLeft.get(), frontRight.get(),
                                                           backLeft.get(), backRight.get());
    Robot::robotChassis->toggleFloatMode();

    Robot::shooter = std::make_unique<DcMotorEx>("shooter", 0);
    Robot::shooter->setDirection(&DcMotorEx::Direction::REVERSE);

    Robot::intakeLeft = std::make_unique<DcMotorEx>("intakeLeft", 0);
    Robot::intakeRight = std::make_unique<DcMotorEx>("intakeRight", 0);
    Robot::intakeLeft->setDirection(&DcMotorEx::Direction::REVERSE);
    Robot::intakeRight->setDirection(&DcMotorEx::Direction::FORWARD);

    Robot::stop = std::make_unique<Servo>("stop", 0);
    Robot::flowerLeft = std::make_unique<Servo>("flowerLeft", 0);
    Robot::flowerRight = std::make_unique<Servo>("flowerRight", 0);
    Robot::flowerLeft->setPosition(Robot::Constants::FLOWER_SERVO_LEFT_UP_POS);
    Robot::flowerRight->setPosition(Robot::Constants::FLOWER_SERVO_RIGHT_UP_POS);

    Robot::imu = std::make_unique<IMU>("imu");
    imu->initialize(Parameters::IMU::FacingDirection::RIGHT,
                    Parameters::IMU::FacingDirection::UP);


    Robot::otos = std::make_unique<SparkFunOTOS>("otos");
    otos->setAngularUnit(&AngleUnit::RADIANS);
    otos->setAngularScalar(1.0034);
    otos->setLinearUnit(&DistanceUnit::CM);
    otos->setLinearScalar(1);
    otos->setOffset(&Constants::OFFSET_POSE);
    otos->calibrateImu();
    otos->begin();

    Robot::controlHub = std::make_unique<LynxModule>("Control Hub");
    Robot::expansionHub = std::make_unique<LynxModule>("Expansion Hub 2");
    controlHub->setBulkCachingMode(&LynxModule::BulkCachingMode::AUTO);
    expansionHub->setBulkCachingMode(&LynxModule::BulkCachingMode::AUTO);

    Robot::drivePIDF = std::make_shared<PIDF>(&Constants::DRIVE_PIDF_COEFFS, 1, -1);
    Robot::headingPIDF = std::make_shared<PIDF>(&Constants::HEADING_PIDF_COEFFS, 1, -1);
    Robot::flywheelPIDF = std::make_shared<PIDF>(&Constants::FLYWHEEL_PIDF_COEFFS, 1, -1);
    Robot::follower = std::make_unique<Follower>(Robot::robotChassis.get(), Robot::otos.get(), Robot::drivePIDF.get(), Robot::headingPIDF.get());
}

void Robot::shutdown()
{
    robotChassis.reset();
    frontLeft.reset();
    frontRight.reset();
    backLeft.reset();
    backRight.reset();
    shooter.reset();
    intakeRight.reset();
    intakeLeft.reset();
    stop.reset();
    flowerLeft.reset();
    flowerRight.reset();
    imu.reset();
    otos.reset();
    controlHub.reset();
    expansionHub.reset();
}

void Robot::launch(double velocity)
{
    Robot::shooter->setPower(Robot::flywheelPIDF->update(Robot::Constants::DESIRED_SHOOTER_VELOCITY, velocity));
    if (velocity > Robot::Constants::DESIRED_SHOOTER_VELOCITY - 10 && velocity < Robot::Constants::DESIRED_SHOOTER_VELOCITY + 10)
    {
        Robot::stop->setPosition(Robot::Constants::STOP_DOWN_POS);
        Robot::intakeLeft->setPower(Robot::Constants::INTAKE_POWER);
        Robot::intakeRight->setPower(Robot::Constants::INTAKE_POWER);
    }
}

void Robot::off()
{
    Robot::intakeLeft->setPower(Robot::Constants::INTAKE_OFF_POWER);
    Robot::intakeRight->setPower(Robot::Constants::INTAKE_OFF_POWER);
    Robot::stop->setPosition(Robot::Constants::STOP_UP_POS);
}


void Autonomous::nextState(double waitTime)
{
    if (curTimeStep - prevTimeStep > waitTime)
    {
        prevTimeStep = curTimeStep;
        autonomousState++;
    }
}


void Autonomous::nextState(bool isDone, double waitTime)
{
    if (isDone || curTimeStep - prevTimeStep > waitTime)
    {
        prevTimeStep = curTimeStep;
        autonomousState++;
    }
}

void Autonomous::nextState(Path* path, double pathSpeed, double waitTime)
{
    if (Robot::follower->isDone() || curTimeStep - prevTimeStep > waitTime)
    {
        Robot::follower->followPath(std::make_unique<Path>(*path), HeadingType::LINEAR, pathSpeed);
        prevTimeStep = curTimeStep;
        autonomousState++;
    }
}
