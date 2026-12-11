#include "sdk/Sdk.h"
#include "lib/CustomLib.h"

namespace Robot
{
    namespace Constants
    {
        const inline PIDFCoefficents HEADING_PIDF_COEFFS {-0.75,0,-0.1,0,0,0};
        const inline PIDFCoefficents DRIVE_PIDF_COEFFS {0.055,0,0.006,0,0,0};
        const inline PIDFCoefficents FLYWHEEL_PIDF_COEFFS {20,0,0,0.00048,0,0};

        const inline Pose2D OFFSET_POSE {0, 10, -M_PI_2};
        const inline Pose2D BLUE_LOCALIZE_POSE {265, 149, 0};
        const inline Pose2D RED_LOCALIZE_POSE {95.83, 210, M_PI};
        // FIXME: Goal poses need to be double checked
        const inline Pose2D BLUE_TOP_GOAL_POSE {214.04, 241.07};
        const inline Pose2D BLUE_BOTTOM_GOAL_POSE {214.04, 117.88};
        const inline Pose2D RED_TOP_GOAL_POSE {146.73, 241.07};
        const inline Pose2D RED_BOTTOM_GOAL_POSE {146.73, 117.88};

        constexpr double CM = 2.54;
        constexpr double DESIRED_SHOOTER_VELOCITY = 1160;
        constexpr double DRIVE_MOTOR_POWER_TOLERANCE = 0.05;
        constexpr double STOP_DOWN_POS = 0.4;
        constexpr double STOP_UP_POS = 0.75;
        constexpr double INTAKE_POWER = -1;
        constexpr double OUTTAKE_POWER = 1;
        constexpr double INTAKE_OFF_POWER = 0;
        constexpr double FLOWER_SERVO_RIGHT_DOWN_POS = 0.26;
        constexpr double FLOWER_SERVO_LEFT_DOWN_POS = 0.74;
        constexpr double FLOWER_SERVO_RIGHT_UP_POS = 0.98;
        constexpr double FLOWER_SERVO_LEFT_UP_POS = 0.02;
    }


    inline std::shared_ptr<DcMotorEx> frontLeft = nullptr;
    inline std::shared_ptr<DcMotorEx> frontRight = nullptr;
    inline std::shared_ptr<DcMotorEx> backLeft = nullptr;
    inline std::shared_ptr<DcMotorEx> backRight = nullptr;
    inline std::unique_ptr<DcMotorEx> shooter = nullptr;
    inline std::unique_ptr<DcMotorEx> intakeRight = nullptr;
    inline std::unique_ptr<DcMotorEx> intakeLeft = nullptr;
    inline std::unique_ptr<Servo> stop = nullptr;
    inline std::unique_ptr<Servo> flowerLeft = nullptr;
    inline std::unique_ptr<Servo> flowerRight = nullptr;
    inline std::unique_ptr<IMU> imu = nullptr;
    inline std::shared_ptr<SparkFunOTOS> otos = nullptr;
    inline std::unique_ptr<LynxModule> controlHub = nullptr;
    inline std::unique_ptr<LynxModule> expansionHub = nullptr;

    inline std::shared_ptr<MecanumChassis> robotChassis = nullptr;

    inline std::shared_ptr<PIDF> drivePIDF = nullptr;
    inline std::shared_ptr<PIDF> flywheelPIDF = nullptr;
    inline std::shared_ptr<PIDF> headingPIDF = nullptr;
    inline std::unique_ptr<Follower> follower = nullptr;

    void init();
    void shutdown();
    void launch(double velocity);
    void off();
}

namespace Autonomous
{
    int autonomousState = 1;
    double curTimeStep = 0, prevTimeStep = 0;

    void nextState(double waitTime);
    void nextState(bool isDone, double waitTime);
    void nextState(Path* path, double pathSpeed, double waitTime);
}