#include "sdk/Sdk.h"
#include "lib/CustomLib.h"
#include "teamcode/global/Robot.hpp"

using namespace linearOpMode;
using namespace gamepads;

extern "C" void Testing(JNIEnv* env, jobject thiz)
{
    initSDK(env, thiz);
    Robot::init();

    double frPos = 0.98;
    double flPos = 0.02;


    constexpr double CM = 2.54;

    // Heading is between -PI and PI
    Pose2D startPose {88.5 * CM,130.7 * CM, M_PI_2};
    Pose2D cp1 { 44.32 * CM, 94.45 * CM};
    Pose2D cp2 {103.55 * CM, 137.39 * CM};
    Pose2D endPose { 127.81 * CM,94.74 * CM, 0};

    Path path {startPose, cp1, cp2, endPose};


    PIDFCoefficents headingPidfCoeffs {-0.5,0,-0.08,0,0,0};

    PIDFCoefficents drivePidfCoeffs {0.03,0,0.003,0,0,0};

    PIDF headingPidf {&headingPidfCoeffs,1,-1};

    PIDF drivePidf {&drivePidfCoeffs,1,-1};

    Follower follower {Robot::robotChassis.get(), Robot::otos.get(), &drivePidf, &headingPidf};

    // TODO: Fix issue with pose not being normalized correctly
    follower.setFollowerOffset(&Robot::Constants::OFFSET_POSE);
    follower.setFollowerPosition(&startPose);
    follower.followPath(std::make_unique<Path>(path), HeadingType::LINEAR,0.5);


    waitForStart();

    while (opModeIsActive()) {
        gamepads::update();
        telemetry::update();


        follower.update();
        telemetry::addData("X Coeff Size", std::to_string(path.xCoeffs.size()).c_str());
        telemetry::addData("Y Coeff Size", std::to_string(path.yCoeffs.size()).c_str());
        telemetry::addData("X Pos", std::to_string(Robot::otos->getPosition()->x).c_str());
        telemetry::addData("Y Pos", std::to_string(Robot::otos->getPosition()->y).c_str());
        telemetry::addData("Heading", std::to_string(Robot::otos->getPosition()->h).c_str());
        telemetry::addData("Best Guess T", std::to_string(follower.getCurT(Robot::otos->getPosition()->x,Robot::otos->getPosition()->y)).c_str());
        telemetry::addData("Target X", std::to_string(follower.targetX).c_str());
        telemetry::addData("Target Y", std::to_string(follower.targetY).c_str());
        telemetry::addData("Drive X", std::to_string(follower.driveX).c_str());
        telemetry::addData("Drive Y", std::to_string(follower.driveY).c_str());
        telemetry::addData("Is Done", std::to_string(follower.isDone()).c_str());
        telemetry::addData("Distance Error", std::to_string(follower.distanceErrorTotal).c_str());
        telemetry::addData("Power", std::to_string(follower.power).c_str());
        telemetry::addData("Power", std::to_string(follower.fieldHeading).c_str());
        telemetry::addData("Power", std::to_string(follower.headingCorrection).c_str());


    }
    Robot::shutdown();
}

//Tele O p(Testing, dummy)
