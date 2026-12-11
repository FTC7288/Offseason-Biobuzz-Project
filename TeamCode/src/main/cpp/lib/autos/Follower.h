#pragma once
#include "sdk/Sdk.h"
#include "lib/MecanumChassis.h"
#include "lib/PIDF.h"
#include "Path.h"

// TODO: get tangential heading to work
enum HeadingType
{
    TANGENTIAL,
    LINEAR
};

class Follower
{
private:

    MecanumChassis* robotChassis = nullptr;
    SparkFunOTOS* otos = nullptr;

    PIDF* drivePidf = nullptr;
    PIDF* headingPidf = nullptr;
    std::unique_ptr<Path> curPath = nullptr;
    HeadingType headingType;

    Pose2D offset {};
    Pose2D endPose {};
    Pose2D otosPose {};

    double curT = 0;
    double nextT = 0.05; // TODO: Make dynamic to how tight a corner is
    double maxSpeed = 1;

    double normalizeAnglePiToPi(double angle);
    double normalizeAngleZeroToTwoPi(double angle);
    double evalPoly(const std::vector<double> &coeffVec, double t);
    double evalPolyFirstDerivative(const std::vector<double> &coeffVec, double t);
    static double evalPolySecondDerivative(const std::vector<double> &coeffVec, double t);
    double f(double t, double x, double y);
    double fPrime(double t, double x, double y);
public:
    // TODO: hide global variables
    double driveX = 0, driveY = 0, distanceErrorTotal = 0, power = 0;
    double targetX = 0, targetY = 0;
    double headingCorrection = 0, fieldHeading = 0;



    explicit Follower(MecanumChassis* robotChassis, SparkFunOTOS* otos, PIDF* drivePidf, PIDF* headingPidf);

    void setFollowerOffset(const Pose2D *offset);

    void setFollowerPosition(const Pose2D *pose);

    void update();

    void followPath(std::unique_ptr<Path> path, HeadingType headingType, double maxSpeed);

    [[nodiscard]] bool isDone() const;

    double getCurT(double x, double y);
};

